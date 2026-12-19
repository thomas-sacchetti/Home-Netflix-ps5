#include "app/local_player.hpp"
#include "app/view.hpp"
#include "integrity.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
extern "C" {
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include "evo_audio_resample.h"
#include "evo_vdec.h"
#include "pp_audio_clock.h"
}

namespace hn {
namespace {
using State = evo::PlaybackState;
constexpr int64_t Second = 1000000;
constexpr size_t Pixels = size_t(Width)*Height;
std::atomic_flag running = ATOMIC_FLAG_INIT;
int64_t now() {
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
int64_t pts(int64_t value, AVRational base) {
    return value == AV_NOPTS_VALUE ? INT64_MIN : av_rescale_q(value,base,AVRational{1,1000000});
}
int readFile(void* opaque, uint8_t* data, int bytes) {
    auto rc = read(*static_cast<int*>(opaque),data,bytes);
    return rc > 0 ? static_cast<int>(rc) : rc == 0 ? AVERROR_EOF : AVERROR(errno);
}
int64_t seekFile(void* opaque, int64_t offset, int mode) {
    const int fd = *static_cast<int*>(opaque);
    if (mode == AVSEEK_SIZE) {
        struct stat st{};
        return fstat(fd,&st) == 0 ? st.st_size : AVERROR(errno);
    }
    const auto rc = lseek(fd,offset,mode & ~AVSEEK_FORCE);
    return rc < 0 ? AVERROR(errno) : rc;
}
} // namespace

class Decoder {
    LocalPlayer& p;
    int fd = -1;
    AVFormatContext* format = nullptr;
    AVIOContext* io = nullptr;
    AVCodecContext* audio = nullptr;
    AVFrame* pcm = nullptr;
    AVPacket* packet = nullptr;
    evo_vdec* video = nullptr;
    SwsContext* scaler = nullptr;
    pp_audio_clock clock{};
    std::vector<uint32_t> back;
    std::vector<int16_t> samples;
    int vi = -1, ai = -1;
    bool opened = false, primed = false, audioPaused = false;
    bool seen = false;
    int64_t anchor = -1, skip = 0, origin = 0;

    bool interrupted() const { return p.cancel_ || p.target_ >= 0; }
    bool waitPause() {
        while (!interrupted() && p.paused_) {
            if (!audioPaused) {
                if (opened) p.audio_.pauseAudio(true);
                if (primed) pp_audio_clock_pause(&clock);
                audioPaused = true;
            }
            usleep(3000);
        }
        if (audioPaused && !interrupted()) {
            if (opened) p.audio_.pauseAudio(false);
            if (primed) pp_audio_clock_resume(&clock);
            anchor = -1;
            audioPaused = false;
        }
        return !interrupted();
    }
    MediaError open() {
        fd = ::open(p.source_.url.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
        struct stat info{};
        if (fd < 0 || fstat(fd,&info) || !S_ISREG(info.st_mode) || info.st_size <= 0)
            return MediaError::File;
        if (verifyFile(fd,p.size_,p.digest_) != DigestResult::Match) return MediaError::File;
        if (p.cancel_) return MediaError::None;
        auto* buffer = static_cast<uint8_t*>(av_malloc(32768));
        if (!buffer) return MediaError::Resource;
        io = avio_alloc_context(buffer,32768,0,&fd,readFile,nullptr,seekFile);
        if (!io) { av_free(buffer); return MediaError::Resource; }
        format = avformat_alloc_context();
        if (!format) return MediaError::Resource;
        format->pb = io;
        format->flags |= AVFMT_FLAG_CUSTOM_IO;
        format->max_streams = 32;
        format->probesize = 2*1024*1024;
        format->max_analyze_duration = 3*Second;
        format->interrupt_callback = {[](void* user) -> int {
            return static_cast<Decoder*>(user)->p.cancel_ ? 1 : 0;
        }, this};
        // One already-open descriptor. Reject secondary media, playlists and URLs.
        format->io_open = [](AVFormatContext*, AVIOContext**, const char*, int, AVDictionary**) {
            return AVERROR(EACCES);
        };
        auto* mov = av_find_input_format("mov");
        if (!mov || avformat_open_input(&format,nullptr,mov,nullptr) < 0 ||
            avformat_find_stream_info(format,nullptr) < 0) return MediaError::Format;
        vi = av_find_best_stream(format,AVMEDIA_TYPE_VIDEO,-1,-1,nullptr,0);
        ai = av_find_best_stream(format,AVMEDIA_TYPE_AUDIO,-1,vi,nullptr,0);
        if (vi < 0 || format->duration <= 0 || format->duration > 86400*Second)
            return MediaError::Format;
        origin = format->start_time == AV_NOPTS_VALUE ? 0 : format->start_time;
        if (origin < -86400*Second || origin > 86400*Second) return MediaError::Format;
        auto* cp = format->streams[vi]->codecpar;
        if (cp->width <= 0 || cp->height <= 0 || cp->width > Width || cp->height > Height ||
            (cp->codec_id != AV_CODEC_ID_MPEG4 && cp->codec_id != AV_CODEC_ID_H264 &&
             cp->codec_id != AV_CODEC_ID_HEVC)) return MediaError::Format;
        evo_vdec_open_params args{};
        args.backend = EVO_VDEC_BACKEND_FFMPEG;
        args.codec_id = cp->codec_id;
        args.width = cp->width;
        args.height = cp->height;
        args.avctx_params = cp;
        args.thread_count = 2;
        args.thread_type = args.skip_loop_filter = args.skip_idct = args.skip_frame = EVO_VDEC_KEEP;
        evo_vdec_backend selected{};
        video = evo_vdec_open(&args,&selected);
        if (!video || selected != EVO_VDEC_BACKEND_FFMPEG) return MediaError::Format;
        packet = av_packet_alloc();
        if (!packet) return MediaError::Resource;
        pp_audio_clock_init(&clock,48000,2);
        if (ai >= 0) {
            auto* ac = format->streams[ai]->codecpar;
            const auto* codec = avcodec_find_decoder(ac->codec_id);
            if (!codec || ac->ch_layout.nb_channels > 8) return MediaError::Format;
            audio = avcodec_alloc_context3(codec);
            pcm = av_frame_alloc();
            if (!pcm || !audio) return MediaError::Resource;
            if (avcodec_parameters_to_context(audio,ac) < 0 ||
                avcodec_open2(audio,codec,nullptr) < 0) return MediaError::Format;
            opened = p.audio_.openAudio();
            if (!opened) return MediaError::Output;
        }
        p.duration_ = format->duration;
        p.audioIndex_ = ai;
        p.videoIndex_ = vi;
        back.resize(Pixels);
        return MediaError::None;
    }

    bool seek(int64_t target) {
        target = std::clamp<int64_t>(target,0,std::max<int64_t>(0,p.duration_-100000));
        if (av_seek_frame(format,-1,origin+target,AVSEEK_FLAG_BACKWARD) < 0) return false;
        evo_vdec_flush(video);
        if (audio) {
            avcodec_flush_buffers(audio);
            prospero_audio_resampler_reset();
            p.audio_.clearAudio();
        }
        pp_audio_clock_begin_seek(&clock);
        primed = seen = false;
        skip = target;
        anchor = -1;
        return true;
    }

    bool pushAudio(int count, int64_t time) {
        if (count <= 0) return count == 0;
        const int discard = time < skip ? static_cast<int>(std::min<int64_t>(
            count, av_rescale_rnd(skip-time,48000,Second,AV_ROUND_UP))) : 0;
        if (count == discard) return true;
        if (!primed) {
            pp_audio_clock_prime(&clock,std::max<int64_t>(skip,time));
            pp_audio_clock_mark_running(&clock);
            primed = true;
        }
        auto start = now();
        while (p.audio_.queuedFrames() > 12000) {
            const bool paused = p.paused_;
            if (!waitPause()) return true;
            if (paused) start = now();
            if (now()-start > 3000000) return false;
            usleep(2000);
        }
        if (!p.audio_.queueAudio(samples.data()+2*discard,count-discard)) return false;
        pp_audio_clock_note_submitted(&clock,count-discard);
        return true;
    }

    bool audioPacket(AVPacket* pkt) {
        if (avcodec_send_packet(audio,pkt) < 0) return false;
        while (!interrupted()) {
            const int rc = avcodec_receive_frame(audio,pcm);
            if (rc == AVERROR(EAGAIN) || rc == AVERROR_EOF) break;
            if (rc < 0 || pcm->nb_samples <= 0 || pcm->nb_samples > 65536 ||
                !prospero_audio_resampler_configure(pcm,2,audio)) return false;
            auto* swr = prospero_audio_resampler_ctx();
            const int capacity = swr_get_out_samples(swr,pcm->nb_samples);
            if (capacity <= 0 || capacity > 131072) return false;
            samples.resize(capacity*2);
            uint8_t* out = reinterpret_cast<uint8_t*>(samples.data());
            const int n = swr_convert(swr,&out,capacity,
                const_cast<const uint8_t**>(pcm->extended_data),pcm->nb_samples);
            auto t = pts(pcm->best_effort_timestamp,format->streams[ai]->time_base);
            if (t == INT64_MIN) t = origin + skip;
            if (t < -172800*Second || t > 172800*Second || !pushAudio(n,t-origin)) return false;
        }
        if (!pkt && primed) {
            auto* swr = prospero_audio_resampler_ctx();
            samples.resize(8192);
            uint8_t* out = reinterpret_cast<uint8_t*>(samples.data());
            for (;;) {
                const int n = swr_convert(swr,&out,4096,nullptr,0);
                if (n < 0 || interrupted()) return n >= 0;
                if (!n) break;
                if (!pushAudio(n,skip)) return false;
            }
        }
        return true;
    }

    bool draw(int64_t time) {
        if (time == INT64_MIN || time < -172800*Second || time > 172800*Second) return false;
        time -= origin;
        if (time < skip) return true;
        auto* frame = static_cast<AVFrame*>(evo_vdec_ffmpeg_avframe(video));
        if (!frame || frame->width <= 0 || frame->height <= 0 ||
            frame->width > Width || frame->height > Height || frame->decode_error_flags) return false;
        // The audio queue is the clock while it contains samples. Fall back
        // to monotonic time for silent files, startup and interleave gaps.
        if (anchor < 0) anchor = now()-time;
        auto deadline = now()+3*Second;
        while (waitPause()) {
            if (anchor < 0) deadline = now()+3*Second;
            if (now() > deadline) return false;
            if (anchor < 0) anchor = now()-time;
            const auto queued = primed ? p.audio_.queuedFrames() : 0;
            int64_t delta = time-(now()-anchor);
            if (queued) {
                pp_audio_clock_set_device_latency_samples(&clock,queued);
                delta = time-pp_audio_clock_media_us(&clock);
                if (seen && delta < -clock.late_drop_us) return true;
            }
            if (delta <= 2000) break;
            if (delta > 2*Second) return false;
            usleep(static_cast<unsigned>(std::min<int64_t>(delta,4000)));
        }
        if (interrupted()) return true;
        int w = Width, h = Height;
        if (frame->width*Height > frame->height*Width) h = Width*frame->height/frame->width;
        else w = Height*frame->width/frame->height;
        if (w < 2 || h < 2) return false;
        scaler = sws_getCachedContext(scaler,frame->width,frame->height,
            static_cast<AVPixelFormat>(frame->format),w,h,AV_PIX_FMT_BGRA,SWS_BILINEAR,
            nullptr,nullptr,nullptr);
        if (!scaler) return false;
        if (w != Width || h != Height) std::fill(back.begin(),back.end(),0xff000000u);
        uint8_t* dst[] = {reinterpret_cast<uint8_t*>(back.data()+(Height-h)/2*Width+(Width-w)/2),nullptr,nullptr,nullptr};
        const int strides[] = {Width*4,0,0,0};
        if (sws_scale(scaler,frame->data,frame->linesize,0,frame->height,dst,strides) != h) return false;
        {
            std::lock_guard<std::mutex> guard(p.pixelsMutex_);
            p.pixels_.swap(back);
            p.updated_ = true;
        }
        seen = true;
        p.position_ = std::min(time,p.duration_.load());
        p.state_ = State::Playing;
        return true;
    }

    bool videoPacket(AVPacket* pkt) {
        auto tb = format->streams[vi]->time_base;
        const int sent = evo_vdec_send_ts(video,pkt ? pkt->data : nullptr,pkt ? pkt->size : 0,
            pkt ? pts(pkt->pts,tb) : INT64_MIN,pkt ? pts(pkt->dts,tb) : INT64_MIN);
        if (sent != 0) return false; // Each packet below is drained fully.
        pp_frame f{};
        while (!interrupted()) {
            const int rc = evo_vdec_receive(video,&f);
            if (rc <= 0) return rc == 0;
            if (!draw(f.pts_us)) return false;
        }
        return true;
    }

public:
    explicit Decoder(LocalPlayer& owner) : p(owner) {}
    ~Decoder() {
        if (opened) p.audio_.closeAudio();
        prospero_audio_resampler_destroy();
        sws_freeContext(scaler);
        if (video) evo_vdec_close(video);
        avcodec_free_context(&audio);
        av_frame_free(&pcm);
        av_packet_free(&packet);
        avformat_close_input(&format);
        if (io) { av_freep(&io->buffer); avio_context_free(&io); }
        if (fd >= 0) close(fd);
    }

    MediaError run() {
        auto error = open();
        if (error != MediaError::None) return error;
        while (!p.cancel_) {
            const auto target = p.target_.exchange(-1);
            if (target >= 0 && !seek(target)) return MediaError::Seek;
            if (!waitPause()) continue;
            const int rc = av_read_frame(format,packet);
            if (rc == AVERROR_EOF) {
                if (!videoPacket(nullptr) || (audio && !audioPacket(nullptr))) return MediaError::Decode;
                auto start = now();
                while (opened && p.audio_.queuedFrames() && !interrupted()) {
                    const bool paused = p.paused_;
                    if (!waitPause()) break;
                    if (paused) start = now();
                    if (now()-start > 3000000) return MediaError::Output;
                    usleep(2000);
                }
                if (interrupted()) continue;
                if (!seen || (audio && !primed) || p.position_+500000 < p.duration_)
                    return MediaError::Decode;
                return MediaError::None;
            }
            if (rc < 0 || (packet->flags & AV_PKT_FLAG_CORRUPT)) return MediaError::Decode;
            bool ok = true;
            if (packet->stream_index == vi) ok = videoPacket(packet);
            else if (packet->stream_index == ai) ok = audioPacket(packet);
            av_packet_unref(packet);
            if (!ok) return MediaError::Decode;
        }
        return MediaError::None;
    }
};

LocalPlayer::LocalPlayer(AudioOutput& output, std::string allowed, uint64_t size, std::string digest)
    : audio_(output), allowed_(std::move(allowed)), size_(size), digest_(std::move(digest)) {
    fsm_.addState(State::Stopped,"Stopped").addState(State::Opening,"Opening")
        .addState(State::Playing,"Playing").addState(State::Paused,"Paused")
        .addState(State::Seeking,"Seeking").addState(State::Finished,"Finished")
        .addState(State::Error,"Error");
}

void* LocalPlayer::worker(void* arg) {
    auto& p = *static_cast<LocalPlayer*>(arg);
    MediaError error;
    {
        Decoder decoder(p);
        error = decoder.run();
    }
    if (!p.cancel_) {
        p.error_ = error;
        p.state_ = error == MediaError::None ? State::Finished : State::Error;
    }
    return nullptr;
}

bool LocalPlayer::startPlayback(const std::string& path, double offset) {
    evo::PlaybackSource src;
    src.url = path;
    src.no_history = true;
    return startPlaybackSource(src,offset);
}

bool LocalPlayer::startPlaybackSource(const evo::PlaybackSource& src, double offset) {
    if (join_ || src.url != allowed_ || allowed_.empty() || allowed_[0] != '/' ||
        allowed_.find('\0') != std::string::npos || allowed_.find(':') != std::string::npos ||
        allowed_.find("/../") != std::string::npos || !src.no_history || src.is_live ||
        src.isProvider() || !src.item_id.empty() || !src.subtitleUrl.empty() ||
        !std::isfinite(offset) || offset < 0 || offset > 86400 || running.test_and_set())
        return false;
    source_ = src;
    position_ = 0;
    duration_ = 0;
    target_ = offset > 0 ? std::llround(offset*Second) : -1;
    videoIndex_ = audioIndex_ = -1;
    paused_ = cancel_ = updated_ = false;
    pixels_.assign(Pixels,0xff08090cu);
    error_ = MediaError::None;
    state_ = State::Opening;
    join_ = pthread_create(&thread_,nullptr,worker,this) == 0;
    if (!join_) {
        running.clear();
        error_ = MediaError::Resource;
        state_ = State::Error;
    }
    return join_;
}

void LocalPlayer::stopPlayback() {
    if (join_) {
        cancel_ = true;
        pthread_join(thread_,nullptr);
        join_ = false;
        running.clear();
    }
    cancelScrub();
    paused_ = updated_ = false;
    state_ = State::Stopped;
    std::vector<uint32_t>().swap(pixels_);
}

bool LocalPlayer::isActive() const {
    const State s = state_;
    return s == State::Opening || s == State::Playing || s == State::Paused || s == State::Seeking;
}
void LocalPlayer::setPaused(bool pause) {
    if (!isActive()) return;
    paused_ = pause;
}
void LocalPlayer::seekTo(double seconds) {
    if (!isActive() || !std::isfinite(seconds) || duration_ <= 0) return;
    auto state = state_.load();
    while (state == State::Playing || state == State::Paused || state == State::Seeking) {
        if (state_.compare_exchange_weak(state,State::Seeking)) {
            target_ = std::llround(std::clamp(seconds,0.,getDurationSeconds())*Second);
            return;
        }
    }
}
bool LocalPlayer::copyFrame(uint32_t* destination) {
    std::lock_guard<std::mutex> guard(pixelsMutex_);
    if (!destination || pixels_.empty()) return false;
    std::memcpy(destination,pixels_.data(),Pixels*sizeof(uint32_t));
    updated_ = false;
    return true;
}
bool LocalPlayer::replay() {
    stopPlayback();
    return startPlaybackSource(source_);
}
double LocalPlayer::getPercentage() const {
    const auto duration = getDurationSeconds();
    return duration > 0 ? getPositionSeconds()*100/duration : 0;
}
void LocalPlayer::moveScrub(double seconds) {
    if (isScrubbing() && std::isfinite(seconds))
        scrub_ = std::clamp(scrub_+seconds,0.,getDurationSeconds());
}
bool LocalPlayer::confirmScrub() {
    if (!isScrubbing() || !isActive() || duration_ <= 0) return false;
    seekTo(scrub_);
    cancelScrub();
    return true;
}
evo::ViewMode LocalPlayer::getViewMode() const { return evo::ViewMode::Fit; }
evo::IStateMachine* LocalPlayer::getStateMachine() {
    fsm_.setState(getPlaybackState(),false);
    return &fsm_;
}
const evo::IStateMachine* LocalPlayer::getStateMachine() const {
    fsm_.setState(getPlaybackState(),false);
    return &fsm_;
}
} // namespace hn

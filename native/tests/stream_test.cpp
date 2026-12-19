// Isolated transport experiment: TLS over a bounded memory BIO pair.
// No network, provider, HTTP, playback URL or trust settings from the app.
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#include <openssl/err.h>
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include "transfer_guard.hpp"
#include <sqlite3.h>
#include <fcntl.h>
#include <unistd.h>

extern "C" {
#include <libavformat/avformat.h>
#include "evo_vdec.h"
}

namespace {
constexpr int Window = 32768;

struct Channel {
    SSL_CTX* server = SSL_CTX_new(TLS_server_method());
    SSL_CTX* client = SSL_CTX_new(TLS_client_method());
    SSL* tx = nullptr;
    SSL* rx = nullptr;
    FILE* input = nullptr;
    int delivered = 0, sent = 0;
    bool interrupted = false;

    Channel(const char* hostname, bool trust) {
        assert(client && server);
        assert(SSL_CTX_use_certificate_file(server,"cert.pem",SSL_FILETYPE_PEM) == 1);
        assert(SSL_CTX_use_PrivateKey_file(server,"key.pem",SSL_FILETYPE_PEM) == 1);
        assert(SSL_CTX_check_private_key(server));
        SSL_CTX_set_verify(client,SSL_VERIFY_PEER,nullptr);
        if (trust) assert(SSL_CTX_load_verify_locations(client,"cert.pem",nullptr));
        tx = SSL_new(server);
        rx = SSL_new(client);
        assert(tx && rx && SSL_set1_host(rx,hostname));
        BIO *a = nullptr, *b = nullptr;
        assert(BIO_new_bio_pair(&a,Window,&b,Window));
        SSL_set_bio(tx,a,a);
        SSL_set_bio(rx,b,b);
        SSL_set_connect_state(rx);
        SSL_set_accept_state(tx);
    }
    Channel(const Channel&) = delete;
    ~Channel() {
        if (input) std::fclose(input);
        SSL_free(rx);
        SSL_free(tx);
        SSL_CTX_free(client);
        SSL_CTX_free(server);
        ERR_clear_error();
    }
    bool connect() {
        for (int i=0; i<32; ++i) {
            for (auto* side : {rx,tx}) {
                ERR_clear_error();
                const int rc = SSL_do_handshake(side);
                if (rc != 1) {
                    const int error = SSL_get_error(side,rc);
                    if (error != SSL_ERROR_WANT_READ && error != SSL_ERROR_WANT_WRITE)
                        return false;
                }
            }
            if (SSL_is_init_finished(rx) && SSL_is_init_finished(tx))
                return SSL_get_verify_result(rx) == X509_V_OK;
        }
        return false;
    }
    static int receive(void* opaque, uint8_t* buf, int size) {
        auto& self = *static_cast<Channel*>(opaque);
        if (self.interrupted) return AVERROR(ETIMEDOUT);
        for (int i=0; i<4; ++i) {
            ERR_clear_error();
            const int n = SSL_read(self.rx,buf,size);
            if (n > 0) { self.delivered += n; return n; }
            const int error = SSL_get_error(self.rx,n);
            if (error == SSL_ERROR_ZERO_RETURN) return AVERROR_EOF;
            if (error != SSL_ERROR_WANT_READ) return AVERROR(EIO);
            unsigned char block[4096];
            const auto count = std::fread(block,1,sizeof block,self.input);
            if (!count) {
                if (std::ferror(self.input) || SSL_shutdown(self.tx) < 0) return AVERROR(EIO);
                continue;
            }
            const int written = SSL_write(self.tx,block,static_cast<int>(count));
            if (written != static_cast<int>(count)) return AVERROR(EIO);
            self.sent += written;
        }
        return AVERROR(ETIMEDOUT);
    }
};

void decode(bool interrupt) {
    Channel stream("fixture.invalid",true);
    assert(stream.connect());
    stream.input = std::fopen("stream.mp4","rb");
    assert(stream.input && !std::fseek(stream.input,0,SEEK_END));
    const auto length = std::ftell(stream.input);
    assert(length > Window);
    std::rewind(stream.input);
    auto* buf = static_cast<uint8_t*>(av_malloc(Window));
    assert(buf);
    auto* io = avio_alloc_context(buf,Window,0,&stream,Channel::receive,nullptr,nullptr);
    auto* format = avformat_alloc_context();
    assert(io && !io->seekable && format);
    format->pb = io;
    format->flags |= AVFMT_FLAG_CUSTOM_IO;
    format->max_analyze_duration = 250000;
    format->probesize = Window;
    auto* mov = av_find_input_format("mov");
    assert(mov && avformat_open_input(&format,nullptr,mov,nullptr) == 0);
    assert(avformat_find_stream_info(format,nullptr) >= 0);
    int index = av_find_best_stream(format,AVMEDIA_TYPE_VIDEO,-1,-1,nullptr,0);
    assert(index >= 0);
    auto* track = format->streams[index];
    auto* params = track->codecpar;
    evo_vdec_open_params args{};
    args.backend = EVO_VDEC_BACKEND_FFMPEG;
    args.codec_id = params->codec_id;
    args.width = params->width;
    args.height = params->height;
    args.avctx_params = params;
    args.thread_count = 1;
    args.thread_type = args.skip_loop_filter = args.skip_idct = args.skip_frame = EVO_VDEC_KEEP;
    evo_vdec_backend selected{};
    auto* video = evo_vdec_open(&args,&selected);
    assert(video && selected == EVO_VDEC_BACKEND_FFMPEG);
    auto* packet = av_packet_alloc();
    assert(packet);
    int frames = 0;
    auto submit = [&](AVPacket* pkt) {
        const auto pts = pkt ? av_rescale_q(pkt->pts,track->time_base,AVRational{1,1000000}) : INT64_MIN;
        assert(!evo_vdec_send(video,pkt ? pkt->data : nullptr,pkt ? pkt->size : 0,pts));
        pp_frame frame{};
        int rc;
        while ((rc = evo_vdec_receive(video,&frame)) > 0) {
            if (++frames != 1) continue;
            assert(stream.sent < length && stream.delivered <= stream.sent);
            std::printf("First decoded frame after %d bytes sent of %ld\n",stream.sent,length);
            stream.interrupted = interrupt;
        }
        assert(rc == 0);
    };
    int rc;
    while ((rc = av_read_frame(format,packet)) >= 0) {
        if (packet->flags & AV_PKT_FLAG_CORRUPT) {
            assert(interrupt);
            break;
        }
        if (packet->stream_index == index) submit(packet);
        av_packet_unref(packet);
    }
    if (interrupt) {
        assert(io->error == AVERROR(ETIMEDOUT) && frames > 0 && frames < 144 && stream.sent < length);
    } else {
        assert(rc == AVERROR_EOF && stream.sent == length && stream.delivered == length);
        submit(nullptr);
        assert(frames == 144);
    }
    evo_vdec_close(video);
    av_packet_free(&packet);
    avformat_close_input(&format);
    av_freep(&io->buffer);
    avio_context_free(&io);
}
void transfer(const char* fullDigest, const char* prefixDigest) {
    using namespace hn;
    using Result = TransferResult;
    const MediaKey key{"episode","synthetic-1"};
    RemoteAccess access{key,true,true,false,true};
    const std::string volume = "temporary";
    const Bytes split = 32768;
    Channel initial("fixture.invalid",true);
    assert(initial.connect());
    initial.input = std::fopen("stream.mp4","rb");
    assert(initial.input && !std::fseek(initial.input,0,SEEK_END));
    const Bytes length = std::ftell(initial.input);
    assert(length > split);
    std::rewind(initial.input);
    const DirectReference selected{key,"fixture-320","\"fixture-a\"",length,fullDigest};
    auto current = selected;
    sqlite3* db = nullptr;
    assert(sqlite3_open("jobs.sqlite",&db) == SQLITE_OK);
    int fd = open("movie.part",O_CREAT|O_EXCL|O_RDWR,0600);
    std::vector<PartialFile> jobs;
    {
        DownloadQueue queue(db);
        assert(queue.initialize() && queue.enqueue({access},volume) && queue.pending(jobs));
        const RangeReply first{206,selected.etag,0,split-1,length,split,true};
        assert(fd >= 0 && jobs.size() == 1);
        assert(receiveRange(queue,jobs[0],selected,current,access,first,volume,fd,"",
            probeSpace("/tmp"),0,Channel::receive,&initial) == Result::Checkpointed);
        assert(initial.delivered == static_cast<int>(split));
    }
    assert(!close(fd) && sqlite3_close(db) == SQLITE_OK);
    Channel resumed("fixture.invalid",true);
    assert(resumed.connect());
    resumed.input = std::fopen("stream.mp4","rb");
    assert(resumed.input && !std::fseek(resumed.input,split,SEEK_SET));
    fd = open("movie.part",O_RDWR|O_NOFOLLOW);
    assert(fd >= 0 && sqlite3_open("jobs.sqlite",&db) == SQLITE_OK);
    DownloadQueue queue(db);
    assert(queue.pending(jobs) && jobs.size() == 1 && jobs[0].committed == split);
    RangeReply last{206,selected.etag,split,length-1,length,length-split,true};
    auto space = probeSpace("/tmp");
    auto resume = [&] {
        return receiveRange(queue,jobs[0],selected,current,access,last,volume,fd,
                            prefixDigest,space,0,Channel::receive,&resumed);
    };
    access.session_valid = false;
    assert(resume() == Result::Denied);
    access.session_valid = true;
    current.variant = "fixture-other";
    assert(resume() == Result::Changed);
    current = selected;
    current.full_sha256 = prefixDigest;
    assert(resume() == Result::Changed);
    current = selected;
    last.status = 200;
    assert(resume() == Result::InvalidPartial);
    last.status = 206;
    space.available = length-split-1;
    assert(resume() == Result::NoSpace);
    space = probeSpace("/tmp");
    uint8_t original = 0;
    assert(pread(fd,&original,1,6) == 1);
    const uint8_t corrupt = original ^ 1;
    assert(pwrite(fd,&corrupt,1,6) == 1 && resume() == Result::IntegrityError);
    assert(pwrite(fd,&original,1,6) == 1 && resumed.sent == 0);
    resumed.interrupted = true;
    assert(resume() == Result::Interrupted && resumed.sent == 0);
    resumed.interrupted = false;
    assert(resume() == Result::ReadyForFormatCheck);
    assert(queue.pending(jobs) && jobs[0].committed == length);
    assert(!close(fd));

    // Simulate a failure after a write but before the next durable checkpoint.
    // Preserve unconfirmed bytes and never append on a second invocation.
    const RemoteAccess other{{"movie","interrupted"},true,true,false,true};
    assert(queue.enqueue({other},volume) && queue.pending(jobs) && jobs.size() == 2);
    auto otherRef = selected;
    otherRef.key = other.key;
    Channel cut("fixture.invalid",true);
    assert(cut.connect());
    cut.input = std::fopen("stream.mp4","rb");
    assert(cut.input);
    fd = open("interrupted.part",O_CREAT|O_EXCL|O_RDWR,0600);
    const RangeReply first{206,selected.etag,0,split-1,length,split,true};
    auto attempt = [&] {
        return receiveRange(queue,jobs[1],otherRef,otherRef,other,first,volume,fd,"",
            space,0,[](void* ctx,uint8_t* buf,int cap) {
                if (static_cast<Channel*>(ctx)->delivered >= 8192) return AVERROR(ETIMEDOUT);
                return Channel::receive(ctx,buf,cap);
            },&cut);
    };
    assert(fd >= 0 && attempt() == Result::Interrupted && cut.delivered == 8192);
    assert(queue.pending(jobs) && jobs[1].committed == 0);
    assert(attempt() == Result::InvalidPartial && lseek(fd,0,SEEK_END) == 8192);
    assert(!close(fd) && sqlite3_close(db) == SQLITE_OK);
    std::puts("PASS: TLS body, SQLite reopen, renewed access, variant, space, prefix and complete digest");
}
} // namespace

int main(int argc, char** argv) {
    assert(argc == 3);
    {
        Channel wrong("wrong.invalid",true);
        assert(!wrong.connect() && SSL_get_verify_result(wrong.rx) == X509_V_ERR_HOSTNAME_MISMATCH);
    }
    {
        Channel unknown("fixture.invalid",false);
        assert(!unknown.connect() && SSL_get_verify_result(unknown.rx) != X509_V_OK);
    }
    decode(false);
    decode(true);
    transfer(argv[1],argv[2]);
    std::puts("PASS: TLS trust and hostname rejection, progressive decode, 144 frames, injected timeout");
}

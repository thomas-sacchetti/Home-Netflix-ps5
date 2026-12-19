#pragma once
#include "evo_playback.hpp"
#include <evo/fsm/StateMachine.hpp>
#include <atomic>
#include <mutex>
#include <pthread.h>
#include <vector>

namespace hn {

// PCM frames are signed 16-bit, stereo, 48 kHz. Only the worker touches audio.
class AudioOutput {
public:
    virtual ~AudioOutput() = default;
    virtual bool openAudio() = 0;
    virtual bool queueAudio(const int16_t* pcm, unsigned frames) = 0;
    virtual unsigned queuedFrames() const = 0;
    virtual void pauseAudio(bool paused) = 0;
    virtual void clearAudio() = 0;
    virtual void closeAudio() = 0;
};

enum class MediaError { None, File, Format, Decode, Output, Seek, Resource };
class Decoder;

// One local movie at a time: EVO's audio resampler is process-wide. The
// caller supplies a single authorized absolute filename, never a network URL.
class LocalPlayer final : public evo::IPlaybackController {
    using State = evo::PlaybackState;
    friend class Decoder;
public:
    LocalPlayer(AudioOutput& output, std::string allowed, uint64_t size, std::string digest);
    ~LocalPlayer() override { stopPlayback(); }
    LocalPlayer(const LocalPlayer&) = delete;
    LocalPlayer& operator=(const LocalPlayer&) = delete;
    bool startPlayback(const std::string& path, double offset = 0) override;
    bool startCheck(double offset) { return startPlayback(allowed_,offset); }
    bool startPlaybackSource(const evo::PlaybackSource&, double offset = 0) override;
    void stopPlayback() override;
    void togglePause() override { setPaused(!isPaused()); }
    void setPaused(bool value) override;
    void seekTo(double seconds) override;
    bool isActive() const override;
    bool isPaused() const override { return paused_; }
    State getPlaybackState() const override {
        const auto state = state_.load();
        return state == State::Playing && paused_ ? State::Paused : state;
    }
    double getPositionSeconds() const override { return position_ / 1e6; }
    double getDurationSeconds() const override { return duration_ / 1e6; }
    double getPercentage() const override;
    const evo::PlaybackSource& getSource() const override { return source_; }
    const std::string& getCurrentFilePath() const override { return source_.url; }
    const std::string& getDisplayTitle() const override { return source_.title; }
    MediaError error() const { return error_; }
    bool frameReady() const { return updated_; }
    bool copyFrame(uint32_t* destination);
    bool replay() override;
    void beginScrub() override { scrub_ = getPositionSeconds(); }
    void moveScrub(double seconds) override;
    bool confirmScrub() override;
    void cancelScrub() override { scrub_ = -1; }
    bool isScrubbing() const override { return scrub_ >= 0; }
    double getScrubTargetSeconds() const override { return scrub_; }
    void updateScrubHold(uint32_t) override {} // Input repeat handled by evo_input.
    void tickScrubAutoCommit() override {} // Explicit confirmation only.
    evo::IStateMachine* getStateMachine() override;
    const evo::IStateMachine* getStateMachine() const override;
    // This local profile does not advertise chapters, adaptive variants,
    // a playlist, music, or a second history store.
    bool isLiveSource() const override { return false; }
    bool isMusicMode() const override { return false; }
    const uint32_t* musicCover(int*,int*,unsigned*) const override { return nullptr; }
    void jumpChapter(int) override {}
    void jumpToChapter(int) override {}
    void cycleViewMode() override {}
    void setViewMode(evo::ViewMode) override {}
    evo::ViewMode getViewMode() const override;
    void saveResumePosition() override {} // PlaybackSession owns this.
    double loadResumePosition(const std::string&) const override { return 0; }
    int loadResumeAudioStream(const std::string&) const override { return -1; }
    bool playNextVideo() override { return false; }
    std::vector<AudioTrackInfo> getAudioTracks() const override { return {}; }
    int getActiveAudioStream() const override { return audioIndex_; }
    bool switchAudioTrack(int) override { return false; }
    std::vector<VideoVariantInfo> getVideoVariants() const override { return {}; }
    int getActiveVideoStream() const override { return videoIndex_; }
    bool isVideoQualityPinned() const override { return false; }
    bool switchVideoVariant(int) override { return false; }

private:
    AudioOutput& audio_;
    const std::string allowed_;
    const uint64_t size_;
    const std::string digest_;
    evo::PlaybackSource source_;
    mutable evo::StateMachine<State,evo::PlaybackEvent> fsm_{State::Stopped,"HomePlayback"};
    std::atomic<State> state_{State::Stopped};
    std::atomic<MediaError> error_{MediaError::None};
    std::atomic<int64_t> position_{0}, duration_{0}, target_{-1};
    std::atomic<int> videoIndex_{-1}, audioIndex_{-1};
    std::atomic<bool> paused_{false}, cancel_{false}, updated_{false};
    double scrub_ = -1;
    pthread_t thread_{};
    bool join_ = false;
    std::mutex pixelsMutex_;
    std::vector<uint32_t> pixels_;
    static void* worker(void*);
};
} // namespace hn

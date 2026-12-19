#pragma once
#include "evo_playback.hpp"
#include <cstdlib>

// Host-only test double. Unexpected operations fail the test immediately.
struct PlayerFixture final : evo::IPlaybackController {
    evo::PlaybackSource source;
    evo::PlaybackState state = evo::PlaybackState::Stopped;
    double position = 0, duration = 0;
    int stops = 0, starts = 0;
    bool reject = false;
    bool startPlaybackSource(const evo::PlaybackSource& input, double offset) override {
        ++starts;
        if (reject) return false;
        source = input;
        position = offset;
        state = evo::PlaybackState::Playing;
        return true;
    }
    void stopPlayback() override { ++stops; state = evo::PlaybackState::Stopped; }
    const evo::PlaybackSource& getSource() const override { return source; }
    const std::string& getCurrentFilePath() const override { return source.url; }
    bool isActive() const override { return state != evo::PlaybackState::Stopped; }
    evo::PlaybackState getPlaybackState() const override { return state; }
    double getPositionSeconds() const override { return position; }
    double getDurationSeconds() const override { return duration; }
    bool isScrubbing() const override { return state == evo::PlaybackState::Scrubbing; }

    evo::IStateMachine* getStateMachine() override { std::abort(); }
    const evo::IStateMachine* getStateMachine() const override { std::abort(); }
    bool startPlayback(const std::string&, double) override { std::abort(); }
    const std::string& getDisplayTitle() const override { std::abort(); }
    bool isLiveSource() const override { std::abort(); }
    void togglePause() override { std::abort(); }
    void setPaused(bool) override { std::abort(); }
    bool isPaused() const override { std::abort(); }
    bool isMusicMode() const override { std::abort(); }
    const uint32_t* musicCover(int*, int*, unsigned*) const override { std::abort(); }
    double getPercentage() const override { std::abort(); }
    void seekTo(double) override { std::abort(); }
    void beginScrub() override { std::abort(); }
    void moveScrub(double) override { std::abort(); }
    bool confirmScrub() override { std::abort(); }
    void cancelScrub() override { std::abort(); }
    double getScrubTargetSeconds() const override { std::abort(); }
    void updateScrubHold(uint32_t) override { std::abort(); }
    void tickScrubAutoCommit() override { std::abort(); }
    void jumpChapter(int) override { std::abort(); }
    void jumpToChapter(int) override { std::abort(); }
    void cycleViewMode() override { std::abort(); }
    evo::ViewMode getViewMode() const override { std::abort(); }
    void setViewMode(evo::ViewMode) override { std::abort(); }
    void saveResumePosition() override { std::abort(); }
    double loadResumePosition(const std::string&) const override { std::abort(); }
    int loadResumeAudioStream(const std::string&) const override { std::abort(); }
    bool playNextVideo() override { std::abort(); }
    bool replay() override { std::abort(); }
    std::vector<AudioTrackInfo> getAudioTracks() const override { std::abort(); }
    int getActiveAudioStream() const override { std::abort(); }
    bool switchAudioTrack(int) override { std::abort(); }
    std::vector<VideoVariantInfo> getVideoVariants() const override { std::abort(); }
    int getActiveVideoStream() const override { std::abort(); }
    bool isVideoQualityPinned() const override { std::abort(); }
    bool switchVideoVariant(int) override { std::abort(); }
};

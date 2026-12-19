#pragma once

#include "app/view.hpp"
#include "app/session.hpp"
#include "app/local_player.hpp"
#include <evo/interfaces/IApplication.hpp>
#include <evo/screens/ScreenManager.hpp>
#include <evo_input.h>

namespace hn {

struct Frame {
    uint64_t now_ms = 0;
    double delta_ms = 0;
    uint32_t buttons = 0;
    int x = 128, y = 128;
    bool refresh = false;
};

class Platform {
public:
    virtual ~Platform() = default;
    virtual bool start() = 0;
    virtual bool next(Frame&) = 0;
    virtual bool present(const uint32_t*) = 0;
    virtual bool terminated() const = 0;
    virtual LocalPlayer* localPlayer() { return nullptr; }
    virtual evo::IPlaybackController* player() { return localPlayer(); }
    virtual void stop() = 0;
};

} // namespace hn

namespace evo {

// Development profile of EVO's application. Its lifecycle methods are built
// from the pinned upstream checkout by profile.py, never from a second SDK.
class HomeApplication final : public IApplication {
public:
    HomeApplication();
    ~HomeApplication() override;
    HomeApplication(const HomeApplication&) = delete;
    HomeApplication& operator=(const HomeApplication&) = delete;
    int execute(hn::Platform& platform, const std::string& dbPath);
    bool initialize(int argc, char** argv) override;
    int run() override;
    void shutdown() override;
    void requestExit() override;

    IStateMachine* getStateMachine() override { return &m_appFsm; }
    const IStateMachine* getStateMachine() const override { return &m_appFsm; }
    ApplicationState getApplicationState() const override { return m_appFsm.getCurrentState(); }
    ScreenManager* getScreenManager() const override { return m_screenManager.get(); }
    // Explicitly unavailable in this profile. Screens must never offer actions
    // for a service that is absent.
    ISettingsService* getSettingsService() const override { return nullptr; }
    IMediaMetadataService* getMediaMetadataService() const override { return nullptr; }
    ICoverArtService* getCoverArtService() const override { return nullptr; }
    ISoundEffectEngine* getSoundEffectEngine() const override { return nullptr; }
    ISurroundTestService* getSurroundTestService() const override { return nullptr; }
    IFileSystemBrowser* getFileSystemBrowser() const override { return nullptr; }
    IPlaybackController* getPlaybackController() const override {
        return m_platform ? m_platform->player() : nullptr;
    }
    bool trackOpenedLocal(const hn::MediaItem& item, const hn::LocalCopy& copy);
    IFileTransferService* getFileTransferService() const override { return nullptr; }

    const hn::Snapshot& snapshot() const { return m_snapshot; }
    hn::Canvas& canvas() { return m_canvas; }
    void invalidate() { m_dirty = true; }
    void startCheck();
    void endCheck();
    hn::LocalPlayer* localPlayer() { return m_platform->localPlayer(); }

private:
    void initStateMachine();
    bool initHardware();
    bool initServices();
    bool initScreens();
    void releaseServices();
    uint32_t buttons(const hn::Frame& frame);

    StateMachine<ApplicationState, ApplicationEvent> m_appFsm;
    std::unique_ptr<ScreenManager> m_screenManager;
    hn::Platform* m_platform = nullptr;
    hn::Canvas m_canvas;
    hn::Snapshot m_snapshot;
    std::string m_dbPath;
    sqlite3* m_db = nullptr;
    sqlite3* m_diagnostics = nullptr;
    hn::PlaybackSession m_check;
    PlaybackState m_lastState = PlaybackState::Stopped;
    void tickPlayer();
    hn::PlaybackSession m_session;
    bool m_saved = true;
    evo_input m_input{};
    bool m_running = false;
    bool m_dirty = true;
    bool m_shutdownDone = false;
};

} // namespace evo

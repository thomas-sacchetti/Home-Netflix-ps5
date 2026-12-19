#define SDL_MAIN_HANDLED
#include "app/application.hpp"
#include <SDL.h>
#include "pad.hpp"
#include "fixture.hpp"
#include <algorithm>
#include <csignal>
#include <sys/stat.h>
#include <unistd.h>

extern "C" int scePadClose(int);

namespace {
volatile std::sig_atomic_t stopRequested = 0;
void onStop(int) { stopRequested = 1; }

class Console final : public hn::Platform, public hn::AudioOutput {
    SDL_AudioDeviceID device_ = 0;
    hn::LocalPlayer player_{*this,"/app0/media/check.mp4",CheckSize,CheckDigest};
    SDL_Window* window_ = nullptr;
    SDL_Surface* bitmap_ = nullptr;
    int pad_ = -1;
    uint64_t previous_ = 0;
    uint64_t retry_ = 0;
    bool presented_ = false;

    void connect() {
        int users[4] = {-1,-1,-1,-1};
        if (sceUserServiceGetLoginUserIdList(users) == 0 && users[0] >= 0)
            pad_ = scePadOpen(users[0], 0, 0, nullptr);
    }
public:
    hn::LocalPlayer* localPlayer() override { return &player_; }
    bool openAudio() override {
        if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
        SDL_AudioSpec want{};
        want.freq = 48000;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 1024;
        device_ = SDL_OpenAudioDevice(nullptr,0,&want,nullptr,0);
        if (!device_) return false;
        SDL_PauseAudioDevice(device_,0);
        return true;
    }
    bool queueAudio(const int16_t* pcm, unsigned frames) override {
        return SDL_QueueAudio(device_,pcm,frames*4) == 0;
    }
    unsigned queuedFrames() const override { return SDL_GetQueuedAudioSize(device_)/4; }
    void pauseAudio(bool paused) override { SDL_PauseAudioDevice(device_,paused); }
    void clearAudio() override { SDL_ClearQueuedAudio(device_); }
    void closeAudio() override { SDL_CloseAudioDevice(device_); device_ = 0; }
    bool start() override {
        SDL_SetMainReady();
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return false;
        window_ = SDL_CreateWindow("Home Netflix", 0, 0, hn::Width, hn::Height, SDL_WINDOW_SHOWN);
        if (!window_ || !SDL_GetWindowSurface(window_)) return false;
        sceUserServiceInitialize(nullptr);
        scePadInit();
        connect();
        previous_ = SDL_GetTicks64();
        return true;
    }
    bool next(hn::Frame& frame) override {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) return false;
            if (event.type == SDL_WINDOWEVENT) frame.refresh = true;
        }
        const auto elapsed = SDL_GetTicks64()-previous_;
        if (elapsed < 16) SDL_Delay(static_cast<Uint32>(16-elapsed));
        frame.now_ms = SDL_GetTicks64();
        frame.delta_ms = std::min<double>(100,frame.now_ms-previous_);
        previous_ = frame.now_ms;
        if (pad_ < 0 && frame.now_ms >= retry_) {
            connect();
            retry_ = frame.now_ms + 1000;
        }
        PS5_PadData state{};
        if (pad_ >= 0) {
            if (scePadReadState(pad_, &state) == 0) {
                frame.buttons = state.buttons;
                frame.x = state.leftStick.x;
                frame.y = state.leftStick.y;
            } else {
                scePadClose(pad_);
                pad_ = -1;
            }
        }
        return true;
    }
    bool present(const uint32_t* pixels) override {
        if (!bitmap_) bitmap_ = SDL_CreateRGBSurfaceWithFormatFrom(
            const_cast<uint32_t*>(pixels), hn::Width, hn::Height, 32, hn::Width*4, SDL_PIXELFORMAT_ARGB8888);
        auto* display = SDL_GetWindowSurface(window_);
        if (!display || !bitmap_ || SDL_BlitScaled(bitmap_, nullptr, display, nullptr) != 0 ||
            SDL_UpdateWindowSurface(window_) != 0) return false;
        if (!presented_) {
            sceSystemServiceHideSplashScreen();
            presented_ = true;
        }
        return true;
    }
    bool terminated() const override { return stopRequested != 0; }
    void stop() override {
        player_.stopPlayback();
        if (pad_ >= 0) scePadClose(pad_);
        if (bitmap_) SDL_FreeSurface(bitmap_);
        if (window_) SDL_DestroyWindow(window_);
        SDL_Quit();
    }
};
} // namespace

int main() {
    std::signal(SIGTERM, onStop);
    Console platform;
    evo::HomeApplication app;
    // The pinned EVO app documents /download0. Only use it when the
    // platform actually exposes a writable app directory.
    struct stat info{};
    const bool writable = lstat("/download0", &info) == 0 && S_ISDIR(info.st_mode) &&
                          access("/download0", W_OK | X_OK) == 0;
    return app.execute(platform, writable ? "/download0/home-netflix-v1.sqlite3" : "");
}

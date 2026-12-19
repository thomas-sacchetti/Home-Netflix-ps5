#include "app/application.hpp"
#include "player_fixture.hpp"
#include "fixture.hpp"
#include <sqlite3.h>
#include <png.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <functional>
#include <limits>
#include <chrono>
#include <unistd.h>
#include <algorithm>
extern "C" {
#include <libswscale/swscale.h>
}

using namespace hn;
using namespace evo;
using namespace evo::PadButtons;

static void saveFrame(const uint32_t* frame, const char* path) {
    png_image img{};
    img.version = PNG_IMAGE_VERSION;
    img.width = Width;
    img.height = Height;
    img.format = PNG_FORMAT_BGRA;
    assert(png_image_write_to_file(&img, path, 0, frame, 0, nullptr));
    png_image_free(&img);

    // Simulated 2x output from the app's fixed canvas. No claim of native
    // 4K rendering, SDL driver behavior or TV overscan.
    const std::string output = std::string(path).substr(0,std::string(path).size()-4)+"-2160p.png";
    std::vector<uint32_t> scaled(4*Width*Height);
    auto* scaler = sws_getContext(Width,Height,AV_PIX_FMT_BGRA,2*Width,2*Height,
        AV_PIX_FMT_BGRA,SWS_POINT,nullptr,nullptr,nullptr);
    const uint8_t* src[4] = {reinterpret_cast<const uint8_t*>(frame)};
    uint8_t* dst[4] = {reinterpret_cast<uint8_t*>(scaled.data())};
    const int stride[4] = {Width*4}, twice[4] = {Width*8};
    assert(scaler && sws_scale(scaler,src,stride,0,Height,dst,twice) == 2*Height);
    sws_freeContext(scaler);
    for (int y=0; y<Height; ++y) {
        for (int x=0; x<Width; ++x) {
            const auto color = frame[y*Width+x];
            const auto at = y*4*Width+x*2;
            assert(scaled[at] == color && scaled[at+1] == color &&
                   scaled[at+2*Width] == color && scaled[at+2*Width+1] == color);
        }
    }
    img.width = 2*Width;
    img.height = 2*Height;
    assert(png_image_write_to_file(&img,output.c_str(),0,scaled.data(),0,nullptr));
    png_image_free(&img);
}

class Host final : public Platform {
public:
    HomeApplication& app;
    std::vector<uint32_t> input;
    std::vector<int> screens;
    size_t cursor = 0;
    int stops = 0;
    bool failStart = false, failDraw = false, capture = false;
    Storage storage = Storage::Error;
    PlayerFixture* controller = nullptr;
    std::function<void(size_t)> tick;
    LocalPlayer* local = nullptr;
    LocalPlayer* localPlayer() override { return local; }
    IPlaybackController* player() override { return controller ? controller : Platform::player(); }
    explicit Host(HomeApplication& a) : app(a) {}
    bool start() override {
        assert(app.getApplicationState() == ApplicationState::InitializingHardware);
        return !failStart;
    }
    bool next(Frame& frame) override {
        assert(app.getApplicationState() == ApplicationState::Running);
        if (cursor >= input.size()) return false;
        if (tick) tick(cursor);
        frame.buttons = input[cursor++];
        if (frame.buttons == 0xffffffffu) { frame.buttons = 0; frame.x = 240; }
        frame.delta_ms = 16;
        frame.now_ms = 16*cursor;
        return true;
    }
    bool terminated() const override { return false; }
    void stop() override { ++stops; }
    bool present(const uint32_t* pixels) override {
        assert(pixels);
        const auto id = app.getScreenManager()->getCurrentScreenId();
        screens.push_back(static_cast<int>(id));
        storage = app.snapshot().storage;
        if (capture) {
            const auto number = screens.size();
            if (number == 1) saveFrame(pixels, "/out/home.png");
            if (number == 3) saveFrame(pixels, "/out/downloads.png");
            if (number == 5) assert(pixels[710*Width+977] == 0xffff4051);
            if (number == 7) saveFrame(pixels, "/out/continue.png");
        }
        return !failDraw;
    }
};

static void checkSession(const char* path) {
    sqlite3* db = nullptr;
    assert(sqlite3_open(path,&db) == SQLITE_OK);
    WatchStore store(db);
    MediaItem movie;
    movie.key = {"movie", "17"};
    movie.path = "test.mp4";
    LocalCopy copy{movie.key, "/fixture", movie.path, true, true, true, true, true};
    PlayerFixture player;
    player.duration = 102;
    copy.integrity_checked = false;
    assert(!resumeLocal(player, store, movie, copy) && player.starts == 0);
    copy.integrity_checked = true;
    player.reject = true;
    assert(!resumeLocal(player, store, movie, copy));
    player.reject = false;
    assert(resumeLocal(player, store, movie, copy) && player.position == 51);
    assert(player.source.no_history && player.source.url == "/fixture/test.mp4");
    HomeApplication app;
    Host host(app);
    host.controller = &player;
    host.input = {0,0,0,0,0,0};
    host.tick = [&](size_t i) {
        if (i == 0) {
            assert(app.trackOpenedLocal(movie, copy));
            assert(!app.trackOpenedLocal(movie, copy));
        }
        if (i == 1) { player.state = PlaybackState::Paused; player.position = 27.125; }
        if (i == 2) { player.state = PlaybackState::Scrubbing; player.position = 93; }
        if (i == 3) { player.state = PlaybackState::Playing; player.position = std::numeric_limits<double>::quiet_NaN(); }
        if (i == 4) player.position = 130;
        if (i == 5) { player.state = PlaybackState::Seeking; player.position = 95; }
    };
    assert(app.execute(host,path) == 0 && player.stops == 1);
    WatchPoint point;
    assert(store.read(movie.key,point) == ReadResult::Found && point.position_ms == 27125);
    assert(resumeLocal(player, store, movie, copy) && player.position == 27.125);
    PlaybackSession session;
    assert(session.attach(&player,movie,copy));
    player.source.url = "/fixture/other.mp4";
    player.position = 45;
    assert(session.close(store) && player.stops == 1);
    assert(store.read(movie.key,point) == ReadResult::Found && point.position_ms == 27125);
    assert(resumeLocal(player, store, movie, copy));
    assert(session.attach(&player,movie,copy));
    player.state = PlaybackState::Finished;
    assert(session.close(store) && player.stops == 2);
    assert(store.read(movie.key,point) == ReadResult::Found && point.finished);
    assert(resumeLocal(player,store,movie,copy) && player.position == 0);
    assert(session.attach(&player,movie,copy));
    player.position = 10;
    assert(sqlite3_exec(db,"PRAGMA query_only=ON",nullptr,nullptr,nullptr) == SQLITE_OK);
    assert(!session.close(store));
    assert(sqlite3_close(db) == SQLITE_OK);
    std::puts("PASS: IPlaybackController fixture, resume, sampling, source changes and close");
}

// Consume real decoded PCM against a simulated device clock. No speakers.
struct Sink final : AudioOutput {
    using Clock = std::chrono::steady_clock;
    Clock::time_point end{};
    std::atomic<int> opens{0}, closes{0}, clears{0}, pauses{0}, total{0};
    std::atomic<bool> signal{false};
    bool fail = false, paused = false;
    unsigned held = 0;
    bool openAudio() override {
        if (fail) return false;
        ++opens;
        paused = false;
        end = Clock::now();
        return true;
    }
    bool queueAudio(const int16_t* pcm, unsigned frames) override {
        if (std::any_of(pcm,pcm+2*frames,[](int16_t s){return s != 0;})) signal = true;
        end = std::max(end,Clock::now()) + std::chrono::microseconds(frames*1000000LL/48000);
        total += frames;
        return true;
    }
    unsigned queuedFrames() const override {
        if (paused) return held;
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(end-Clock::now()).count();
        return us > 0 ? unsigned(us*48000/1000000) : 0;
    }
    void pauseAudio(bool value) override {
        if (value) { ++pauses; held = queuedFrames(); }
        else end = Clock::now()+std::chrono::microseconds(held*1000000LL/48000);
        paused = value;
    }
    void clearAudio() override { ++clears; held = 0; end = Clock::now(); }
    void closeAudio() override { ++closes; }
};

static void checkDecoder() {
    Sink sink;
    const char* video = "/out/check.mp4";
    LocalPlayer player(sink,video,CheckSize,CheckDigest);
    assert(!player.startPlayback("https://example.invalid/a"));
    assert(!player.startPlayback("/tmp/other.mp4"));
    assert(!player.startCheck(-1));
    struct Case { const char* path; uint64_t size; const char* digest; MediaError error; };
    const Case cases[] = {
        {"/tmp/missing.mp4",CheckSize,CheckDigest,MediaError::File},
        {video,CheckSize,DamagedDigest,MediaError::File},
        {"/tmp/damaged.mp4",DamagedSize,DamagedDigest,MediaError::Format},
        {"/tmp/audio.mp4",AudioSize,AudioDigest,MediaError::Format},
        {video,CheckSize,CheckDigest,MediaError::Output}
    };
    for (const auto& test : cases) {
        sink.fail = true;
        LocalPlayer broken(sink,test.path,test.size,test.digest);
        assert(broken.startCheck(0));
        for (int i=0; i<500 && broken.isActive(); ++i) usleep(5000);
        assert(broken.getPlaybackState() == PlaybackState::Error);
        assert(broken.error() == test.error);
    }
    sink.fail = false;
    for (int i=0; i<4; ++i) {
        assert(player.startCheck(0));
        LocalPlayer second(sink,video,CheckSize,CheckDigest);
        assert(!second.startCheck(0));
        player.stopPlayback();
    }
    const char* dbPath = "/tmp/local.sqlite";
    int64_t resume = 0;
    for (int pass=0; pass<3; ++pass) {
        HomeApplication app;
        Host host(app);
        host.local = &player;
        host.input.resize(1000);
        host.input[1] = Square;
        int step = 0;
        size_t paused = 0;
        double frozen = 0;
        bool frame = false;
        host.tick = [&](size_t i) {
            usleep(10000);
            assert(player.getPlaybackState() != PlaybackState::Error);
            if (i <= 1) return;
            const auto time = player.getPositionSeconds();
            if (app.getScreenManager()->getCurrentScreenId() == ScreenId::MainMenu) {
                assert(pass != 0 && step == 3);
                step = 4;
                host.input.resize(i+1);
                return;
            }
            if (player.getPlaybackState() == PlaybackState::Playing && time > 0.1 && !frame) {
                assert(time*1000 >= resume-1);
                const auto* pixels = app.canvas().pixels();
                if (pixels[300*Width+132] == pixels[300*Width+1750]) return;
                frame = true;
                if (pass == 0) saveFrame(pixels,"/out/player.png");
            }
            if (!frame) return;
            if (pass == 0) {
                if (!step) { host.input[i] = Cross; paused = i; ++step; }
                else if (i == paused+6) {
                    assert(player.isPaused() && sink.pauses > 0);
                    frozen = time;
                } else if (i == paused+14) {
                    assert(time == frozen);
                    host.input[i] = Cross;
                    ++step;
                } else if (step == 2 && i > paused+16 && time > frozen) {
                    host.input[i] = Right;
                    ++step;
                } else if (step == 3 && time > frozen+1) {
                    host.input.resize(i+1); // app shutdown while playing
                    ++step;
                }
            } else if (pass == 1 && time > resume/1000.+0.1) {
                host.input[i] = Circle;
                step = 3;
            } else if (pass == 2) step = 3; // natural EOF
        };
        assert(app.execute(host,dbPath) == 0 && frame && step == 4);
        assert(!app.snapshot().checkError && app.snapshot().watching.empty());
        assert(player.getPlaybackState() == PlaybackState::Stopped && sink.opens == sink.closes);
        sqlite3* db = nullptr;
        assert(sqlite3_open("/tmp/local.sqlite.check",&db) == SQLITE_OK);
        WatchPoint point;
        assert(WatchStore(db).read({"movie","hn-check-v1"},point) == ReadResult::Found);
        assert(point.position_ms > resume && point.finished == (pass == 2));
        assert(sqlite3_close(db) == SQLITE_OK);
        resume = point.position_ms;
        std::printf("PASS: media cycle %d, position %lld ms, finished %d\n",
                    pass+1,static_cast<long long>(resume),point.finished);
    }
    assert(sink.signal && sink.total > 200000 && sink.clears >= 3);
    HomeApplication repeat;
    Host reopen(repeat);
    reopen.local = &player;
    reopen.input.resize(600);
    int returns = 0;
    reopen.tick = [&](size_t i) {
        usleep(10000);
        assert(player.getPlaybackState() != PlaybackState::Error);
        if (repeat.getScreenManager()->getCurrentScreenId() == ScreenId::MainMenu) {
            if (returns == 2) reopen.input.resize(i+1);
            else if (i && !reopen.input[i-1]) reopen.input[i] = Square;
        } else if (player.getPositionSeconds() > 0.1+returns*0.2 && player.isActive()) {
            assert(player.getPositionSeconds() < 2);
            reopen.input[i] = Circle;
            ++returns;
        }
    };
    assert(repeat.execute(reopen,dbPath) == 0 && returns == 2 && sink.opens == sink.closes);
    // Return from an unavailable file with the Download card still selected.
    HomeApplication error;
    Host recovery(error);
    LocalPlayer absent(sink,"/tmp/unavailable.mp4",CheckSize,CheckDigest);
    recovery.local = &absent;
    recovery.input.resize(300);
    recovery.input[1] = Right;
    recovery.input[3] = Square;
    size_t back = 0;
    recovery.tick = [&](size_t i) {
        usleep(10000);
        const auto id = error.getScreenManager()->getCurrentScreenId();
        if (id == ScreenId::Player && absent.getPlaybackState() == PlaybackState::Error) {
            if (!back) back = i+2;
            if (i == back) {
                saveFrame(error.canvas().pixels(),"/out/player-error.png");
                recovery.input[i] = Circle;
            }
        } else if (back && i == back+2) {
            assert(id == ScreenId::MainMenu && error.canvas().pixels()[710*Width+977] == 0xffff4051);
            saveFrame(error.canvas().pixels(),"/out/home-return.png");
            recovery.input[i] = Cross;
        } else if (back && i == back+3) {
            assert(static_cast<int>(id) == 100);
            recovery.input.resize(i+1);
        }
    };
    assert(error.execute(recovery,dbPath) == 0 && back && recovery.screens.back() == 100);
    std::puts("PASS: screen scaling, playback error, focus restoration and navigation");
    std::puts("PASS: EVO video, stereo PCM, pause, seek, exit, resume, back, EOF, failures, cleanup");
}

int main() {
    const char* path = "/tmp/app.sqlite";
    sqlite3* db = nullptr;
    assert(sqlite3_open(path,&db) == SQLITE_OK);
    WatchStore store(db);
    DownloadQueue queue(db);
    assert(store.initialize() && queue.initialize());
    const MediaKey film{"movie","17"};
    assert(store.save(film, {51000,102000,false}));
    assert(store.save({"episode","88-2"}, {30,30,true}));
    assert(queue.enqueue({{film,true,true,false,true},
                          {{"episode","14-1"},true,true,false,true}}, "test"));
    assert(queue.checkpoint({film,"test","\"v1\"",2,8}));
    assert(sqlite3_close(db) == SQLITE_OK);

    HomeApplication app;
    Host host(app);
    host.capture = true;
    host.input = {0,0,0xffffffffu,0,Cross,Cross,0,Down,0,Down,0,Circle,0,Left,0,Cross,0,Circle};
    assert(app.execute(host,path) == 0);
    assert(host.screens == std::vector<int>({0,0,100,100,0,0,12,0}));
    assert(app.getApplicationState() == ApplicationState::Terminated);
    assert(app.snapshot().watching.size() == 1 && app.snapshot().watching[0].percent == 50);
    assert(app.snapshot().downloads.size() == 2 && app.snapshot().downloads[0].percent == 25);
    assert(host.storage == Storage::Local);
    app.shutdown();
    assert(host.stops == 1 && app.execute(host,path) != 0);
    assert(sqlite3_open(path,&db) == SQLITE_OK);
    WatchPoint point;
    assert(WatchStore(db).read(film,point) == ReadResult::Found && point.position_ms == 51000);
    assert(sqlite3_close(db) == SQLITE_OK);

    checkSession(path);
    checkDecoder();
    for (int i=0; i<5; ++i) {
        HomeApplication test;
        Host platform(test);
        platform.failStart = i == 0;
        platform.failDraw = i == 1;
        platform.input = {0,Cross,0,Circle};
        const char* bad = "/tmp/bad.sqlite";
        if (i==4) std::ofstream(bad) << "broken";
        int rc = test.execute(platform, i==3 ? "/tmp/no-dir/file" : i==4 ? bad : "");
        assert((rc != 0) == (i<2));
        assert(platform.stops == 1 && test.getApplicationState() == ApplicationState::Terminated);
        if (i==2) assert(platform.storage == Storage::Temporary && platform.screens.size() == 3);
        if (i>=3) assert(platform.storage == Storage::Error && platform.screens.size() == 1);
        if (i==4) {
            std::ifstream input(bad);
            assert(std::string(std::istreambuf_iterator<char>(input), {}) == "broken");
        }
    }
    std::puts("PASS: EVO lifecycle, SQLite, focus, back, stick, D-pad, held confirm, errors and teardown");
}

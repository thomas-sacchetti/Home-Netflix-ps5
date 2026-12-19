#include "app/application.hpp"
#include <sqlite3.h>
#include <png.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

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
}

class Host final : public Platform {
public:
    Application& app;
    std::vector<uint32_t> input;
    std::vector<int> screens;
    size_t cursor = 0;
    int stops = 0;
    bool failStart = false, failDraw = false, capture = false;
    Storage storage = Storage::Error;
    explicit Host(Application& a) : app(a) {}
    bool start() override {
        assert(app.getApplicationState() == ApplicationState::InitializingHardware);
        return !failStart;
    }
    bool next(Frame& frame) override {
        assert(app.getApplicationState() == ApplicationState::Running);
        if (cursor >= input.size()) return false;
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
        }
        return !failDraw;
    }
};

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

    Application app;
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

    for (int i=0; i<5; ++i) {
        Application test;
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

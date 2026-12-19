#include "evo_playback.hpp"
#include "watch_store.hpp"
#include <sqlite3.h>
#include <cassert>
#include <cstdio>

using namespace hn;

static MediaItem fixture(std::string type, std::string id) {
    MediaItem item;
    item.key = {type, id};
    item.title = "Fixture";
    item.path = "Season 1/Fixture.mp4";
    item.progress = 47;
    return item;
}

static void testModes(const MediaItem& item) {
    LocalCopy copy{item.key, "/fixture/media", item.path, true, true, true, true, true};
    RemoteAccess remote{item.key, true, true, true, true};
    const auto both = availability(item, &copy, &remote);
    assert(both.choose(Mode::Automatic) == Route::Local);
    assert(both.choose(Mode::Streaming) == Route::RequestStream);
    assert(both.download && both.choose(Mode::Offline) == Route::Local);
    assert(availability(item, &copy, nullptr).choose(Mode::Automatic) == Route::Local);
    const auto source = localSource(item, copy);
    assert(source && source->url == "/fixture/media/Season 1/Fixture.mp4");
    assert(source->no_history && !source->isProvider() && source->title == item.title);

    for (bool* flag : {&copy.present_on_verified_volume, &copy.complete, &copy.integrity_checked,
                       &copy.compatible, &copy.offline_allowed}) {
        *flag = false;
        const auto restricted = availability(item, &copy, &remote);
        assert(restricted.choose(Mode::Automatic) == Route::RequestStream);
        assert(restricted.choose(Mode::Offline) == Route::Unavailable);
        assert(!localSource(item, copy));
        *flag = true;
    }
    remote.stream_allowed = false;
    auto choices = availability(item, &copy, &remote);
    assert(choices.download && choices.choose(Mode::Streaming) == Route::Unavailable);
    remote.stream_allowed = true;
    remote.download_allowed = false;
    choices = availability(item, nullptr, &remote);
    assert(!choices.download && choices.streaming && !choices.offline);
    remote.download_allowed = true;
    remote.session_valid = false;
    choices = availability(item, nullptr, &remote);
    assert(!choices.download && !choices.streaming);
    remote.session_valid = true;
    remote.online = false;
    assert(!availability(item, nullptr, &remote).streaming);
    remote.online = true;
    remote.key.id += "0";
    copy.key.id += "0";
    choices = availability(item, &copy, &remote);
    assert(!choices.streaming && !choices.offline && !choices.download);
}

static void testBadInputs() {
    auto item = fixture("movie", "14");
    LocalCopy copy{item.key, "/fixture", item.path, true, true, true, true, true};
    item.path = "changed.mp4";
    assert(!localSource(item, copy));
    for (const char* path : {"", "/", "../a", "a/../b", "/tmp/file", "a//b", "a/.",
                             "a/", "file:bad", "https://invalid.example", "a\\b", "a\nb"}) {
        item.path = copy.relative_path = path;
        assert(!localSource(item, copy));
    }
    item.path = copy.relative_path = std::string("a\0b", 3);
    assert(!localSource(item, copy));
    item.path = copy.relative_path = "fixture.mp4";
    copy.root = "/a/..";
    assert(!localSource(item, copy));
    for (const auto& invalid : {fixture("tv", "14"), fixture("movie", ""),
                                fixture("episode", std::string("a\0b", 3))}) {
        RemoteAccess remote{invalid.key, true, true, true, true};
        const auto choices = availability(invalid, nullptr, &remote);
        assert(!choices.streaming && !choices.download);
    }
}

static void testWatch(const char* dbPath) {
    const auto movie = fixture("movie", "14-22");
    const auto episode = fixture("episode", "14-22");
    const MediaKey quoted{"movie", "x' OR 1=1 --"};
    sqlite3* db = nullptr;
    WatchPoint point;
    assert(sqlite3_open(dbPath, &db) == SQLITE_OK);
    {
        WatchStore store(db);
        assert(store.initialize());
        assert(store.read(movie.key, point) == ReadResult::Missing);
        assert(store.save(movie.key, {71000, 120000, false}));
        assert(store.save(episode.key, {5200, 0, false}));
        assert(store.save(quoted, {10, 10, true}));
        assert(!store.save(movie.key, {-1, 120000, false}));
        assert(!store.save(movie.key, {120001, 120000, false}));
        assert(!store.save({"tv", "14"}, {45, 50, false}));
        assert(store.read(movie.key, point) == ReadResult::Found && point.position_ms == 71000);
        assert(store.save(movie.key, {22000, 120000, false})); // Seek backwards.
    }
    assert(sqlite3_close(db) == SQLITE_OK);
    assert(sqlite3_open(dbPath, &db) == SQLITE_OK);
    {
        WatchStore store(db);
        assert(store.initialize());
        assert(store.read(movie.key, point) == ReadResult::Found);
        assert(point.position_ms == 22000 && point.duration_ms == 120000 && !point.finished);
        assert(movie.progress == 47);
        assert(store.read(episode.key, point) == ReadResult::Found && point.position_ms == 5200);
        assert(store.read(quoted, point) == ReadResult::Found && point.finished);
        assert(store.read({"movie", "absent"}, point) == ReadResult::Missing);
        assert(point.position_ms == 0 && !point.finished);
        assert(sqlite3_exec(db, "PRAGMA query_only=ON", nullptr, nullptr, nullptr) == SQLITE_OK);
        assert(!store.save(movie.key, {100, 200, false}));
        assert(store.read(movie.key, point) == ReadResult::Found && point.position_ms == 22000);
    }
    assert(sqlite3_close(db) == SQLITE_OK);
    WatchStore closed(nullptr);
    assert(!closed.initialize() && closed.read(movie.key, point) == ReadResult::Error);
}

int main(int argc, char** argv) {
    assert(argc == 2);
    testModes(fixture("movie", "14"));
    testModes(fixture("episode", "14-22"));
    testBadInputs();
    testWatch(argv[1]);
    std::printf("PASS: movie, episode, input rejection, SQLite %s reopen and errors\n",
                sqlite3_libversion());
}

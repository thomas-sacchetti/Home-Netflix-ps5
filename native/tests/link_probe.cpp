#include "download_queue.hpp"
#include "watch_store.hpp"
#include <sqlite3.h>

// Exercises both tables in one transient DB. Only the Linux variant is run.
int main() {
    sqlite3* db = nullptr;
    if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
        sqlite3_close(db);
        return 1;
    }
    const hn::RemoteAccess access{{"movie", "sample"}, true, true, true, true};
    hn::WatchStore watch(db);
    hn::DownloadQueue queue(db);
    hn::WatchPoint point;
    std::vector<hn::PartialFile> jobs;
    const bool ok = watch.initialize() && queue.initialize() &&
        watch.save(access.key, {4500, 9000, false}) &&
        queue.enqueue({access}, "fixture") &&
        queue.checkpoint({access.key, "fixture", "\"v1\"", 10, 100}) &&
        watch.read(access.key, point) == hn::ReadResult::Found &&
        point.position_ms == 4500 && queue.pending(jobs) && jobs.size() == 1 &&
        jobs.front().key == access.key && jobs.front().committed == 10;
    return sqlite3_close(db) == SQLITE_OK && ok ? 0 : 1;
}

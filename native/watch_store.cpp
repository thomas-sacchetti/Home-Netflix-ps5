#include "watch_store.hpp"
#include <sqlite3.h>
#include <memory>

namespace hn {

bool WatchPoint::valid() const {
    return position_ms >= 0 && duration_ms >= 0 &&
           (duration_ms == 0 || position_ms <= duration_ms);
}

bool WatchStore::initialize() {
    return db_ && sqlite3_exec(db_, R"sql(
        CREATE TABLE IF NOT EXISTS hn_watch_v1 (
            type TEXT NOT NULL CHECK(type IN ('movie', 'episode')),
            id TEXT NOT NULL CHECK(length(id) > 0),
            position_ms INTEGER NOT NULL CHECK(position_ms >= 0),
            duration_ms INTEGER NOT NULL CHECK(duration_ms = 0 OR duration_ms >= position_ms),
            finished INTEGER NOT NULL CHECK(finished IN (0, 1)),
            PRIMARY KEY(type, id)
        ) WITHOUT ROWID
    )sql", nullptr, nullptr, nullptr) == SQLITE_OK;
}

namespace {
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

Statement prepare(sqlite3* db, const char* sql, const MediaKey& key) {
    sqlite3_stmt* raw = nullptr;
    if (!db || !key.playable() ||
        sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK)
        return Statement(nullptr, sqlite3_finalize);
    Statement stmt(raw, sqlite3_finalize);
    if (sqlite3_bind_text(raw, 1, key.type.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK ||
        sqlite3_bind_text(raw, 2, key.id.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK)
        stmt.reset();
    return stmt;
}
} // namespace

bool WatchStore::save(const MediaKey& key, const WatchPoint& point) {
    if (!point.valid()) return false;
    auto stmt = prepare(db_, R"sql(
        INSERT INTO hn_watch_v1(type,id,position_ms,duration_ms,finished)
        VALUES(?1,?2,?3,?4,?5)
        ON CONFLICT(type,id) DO UPDATE SET
            position_ms=excluded.position_ms,
            duration_ms=excluded.duration_ms,
            finished=excluded.finished
    )sql", key);
    return stmt &&
        sqlite3_bind_int64(stmt.get(), 3, point.position_ms) == SQLITE_OK &&
        sqlite3_bind_int64(stmt.get(), 4, point.duration_ms) == SQLITE_OK &&
        sqlite3_bind_int(stmt.get(), 5, point.finished) == SQLITE_OK &&
        sqlite3_step(stmt.get()) == SQLITE_DONE;
}

ReadResult WatchStore::read(const MediaKey& key, WatchPoint& point) const {
    point = {};
    auto stmt = prepare(db_,
        "SELECT position_ms,duration_ms,finished FROM hn_watch_v1 WHERE type=?1 AND id=?2",
        key);
    if (!stmt) return ReadResult::Error;
    const auto rc = sqlite3_step(stmt.get());
    if (rc == SQLITE_DONE) return ReadResult::Missing;
    if (rc != SQLITE_ROW) return ReadResult::Error;
    for (int i = 0; i < 3; ++i)
        if (sqlite3_column_type(stmt.get(), i) != SQLITE_INTEGER) return ReadResult::Error;
    const auto finished = sqlite3_column_int64(stmt.get(), 2);
    const WatchPoint row{sqlite3_column_int64(stmt.get(), 0),
                         sqlite3_column_int64(stmt.get(), 1), finished == 1};
    if (!row.valid() || (finished != 0 && finished != 1)) return ReadResult::Error;
    point = row;
    return ReadResult::Found;
}

} // namespace hn

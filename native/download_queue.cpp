#include "download_queue.hpp"
#include <sqlite3.h>
#include <limits>
#include <memory>
#include <utility>

namespace hn {
namespace {

using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

Statement prepare(sqlite3* db, const char* sql) {
    sqlite3_stmt* raw = nullptr;
    if (!db || sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK)
        return Statement(nullptr, sqlite3_finalize);
    return Statement(raw, sqlite3_finalize);
}

bool bindText(sqlite3_stmt* st, int index, const std::string& value) {
    return value.find('\0') == std::string::npos &&
        sqlite3_bind_text(st, index, value.c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK;
}

bool bindJob(sqlite3_stmt* st, const MediaKey& key, const std::string& volume) {
    return key.playable() && !volume.empty() &&
           bindText(st, 1, key.type) && bindText(st, 2, key.id) && bindText(st, 3, volume);
}

bool readText(sqlite3_stmt* st, int index, std::string& result) {
    if (sqlite3_column_type(st, index) != SQLITE_TEXT) return false;
    const auto* text = sqlite3_column_text(st, index);
    if (!text) return false;
    result.assign(reinterpret_cast<const char*>(text), sqlite3_column_bytes(st, index));
    return result.find('\0') == std::string::npos;
}

bool validCheckpoint(const PartialFile& file) {
    return file.committed > 0 && file.committed <= file.total &&
        file.total <= static_cast<Bytes>(std::numeric_limits<sqlite3_int64>::max()) &&
        strongValidator(file.etag);
}

} // namespace

bool DownloadQueue::initialize() {
    return db_ && sqlite3_exec(db_, R"sql(
        CREATE TABLE IF NOT EXISTS hn_pending_v1 (
            sequence INTEGER PRIMARY KEY,
            type TEXT NOT NULL CHECK(type IN ('movie','episode')),
            id TEXT NOT NULL CHECK(length(id) > 0),
            volume TEXT NOT NULL CHECK(length(volume) > 0),
            etag TEXT NOT NULL DEFAULT '',
            committed INTEGER NOT NULL DEFAULT 0,
            total INTEGER NOT NULL DEFAULT 0,
            CHECK(committed >= 0 AND total >= committed),
            UNIQUE(type,id)
        )
    )sql", nullptr, nullptr, nullptr) == SQLITE_OK;
}

bool DownloadQueue::enqueue(const std::vector<RemoteAccess>& items,
                            const std::string& volume) {
    if (!db_ || items.empty() || volume.empty()) return false;
    // A repeat on the same volume must match one row without resetting its
    // sequence or checkpoint. On a different volume SQLite reports zero
    // changes and the entire request is rolled back.
    auto insert = prepare(db_, R"sql(
        INSERT INTO hn_pending_v1(type,id,volume) VALUES(?1,?2,?3)
        ON CONFLICT(type,id) DO UPDATE SET volume=excluded.volume
        WHERE volume=excluded.volume
    )sql");
    if (!insert || sqlite3_exec(db_, "SAVEPOINT hn_batch", nullptr, nullptr, nullptr) != SQLITE_OK)
        return false;
    bool ok = true;
    for (const auto& item : items) {
        if (!item.online || !item.session_valid || !item.download_allowed ||
            !bindJob(insert.get(), item.key, volume) ||
            sqlite3_step(insert.get()) != SQLITE_DONE || sqlite3_changes(db_) != 1 ||
            sqlite3_reset(insert.get()) != SQLITE_OK) {
            ok = false;
            break;
        }
    }
    insert.reset();
    if (ok && sqlite3_exec(db_, "RELEASE hn_batch", nullptr, nullptr, nullptr) == SQLITE_OK)
        return true;
    sqlite3_exec(db_, "ROLLBACK TO hn_batch; RELEASE hn_batch", nullptr, nullptr, nullptr);
    return false;
}

bool DownloadQueue::checkpoint(const PartialFile& file) {
    // Call only after the storage manager confirms the durable byte count.
    if (!validCheckpoint(file)) return false;
    auto stmt = prepare(db_, R"sql(
        UPDATE hn_pending_v1 SET etag=?4, committed=?5, total=?6
        WHERE type=?1 AND id=?2 AND volume=?3 AND committed<=?5
          AND (committed=0 OR (etag=?4 AND total=?6))
    )sql");
    return stmt && bindJob(stmt.get(), file.key, file.volume_id) &&
           bindText(stmt.get(), 4, file.etag) &&
           sqlite3_bind_int64(stmt.get(), 5, file.committed) == SQLITE_OK &&
           sqlite3_bind_int64(stmt.get(), 6, file.total) == SQLITE_OK &&
           sqlite3_step(stmt.get()) == SQLITE_DONE && sqlite3_changes(db_) == 1;
}

bool DownloadQueue::pending(std::vector<PartialFile>& result, int limit) const {
    result.clear();
    auto stmt = prepare(db_, R"sql(
        SELECT type,id,volume,etag,committed,total FROM hn_pending_v1 ORDER BY sequence LIMIT ?1
    )sql");
    if (!stmt || limit < -1 || sqlite3_bind_int(stmt.get(), 1, limit) != SQLITE_OK) return false;
    std::vector<PartialFile> rows;
    int rc;
    while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
        PartialFile row;
        if (!readText(stmt.get(), 0, row.key.type) || !readText(stmt.get(), 1, row.key.id) ||
            !readText(stmt.get(), 2, row.volume_id) || !readText(stmt.get(), 3, row.etag) ||
            !row.key.playable() || row.volume_id.empty() ||
            sqlite3_column_type(stmt.get(), 4) != SQLITE_INTEGER ||
            sqlite3_column_type(stmt.get(), 5) != SQLITE_INTEGER) return false;
        row.committed = sqlite3_column_int64(stmt.get(), 4);
        row.total = sqlite3_column_int64(stmt.get(), 5);
        if (row.committed ? !validCheckpoint(row) : (row.total != 0 || !row.etag.empty()))
            return false;
        rows.push_back(std::move(row));
    }
    if (rc != SQLITE_DONE) return false;
    result.swap(rows);
    return true;
}

} // namespace hn

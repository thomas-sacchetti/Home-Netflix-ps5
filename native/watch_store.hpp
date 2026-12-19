#pragma once

#include "media.hpp"

struct sqlite3;

namespace hn {

struct WatchPoint {
    std::int64_t position_ms = 0;
    std::int64_t duration_ms = 0; // Zero means unknown.
    bool finished = false;
    bool valid() const;
};

enum class ReadResult { Found, Missing, Error };

// Borrow the application's dedicated local SQLite connection. The owner
// controls its lifetime, schema migration and serialization on the DB thread.
class WatchStore {
public:
    explicit WatchStore(sqlite3* db) : db_(db) {}
    bool initialize();
    bool save(const MediaKey& key, const WatchPoint& point);
    ReadResult read(const MediaKey& key, WatchPoint& point) const;
private:
    sqlite3* db_;
};

} // namespace hn

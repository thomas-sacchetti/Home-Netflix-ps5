#pragma once

#include "transfer.hpp"
#include <vector>

struct sqlite3;

namespace hn {

// One outstanding job per original content key. The caller supplies one
// authorized movie/episode or the ordered results for a season. Grants are
// intentionally not persisted and must be obtained again before transfer.
class DownloadQueue {
public:
    explicit DownloadQueue(sqlite3* db) : db_(db) {}
    bool initialize();
    bool enqueue(const std::vector<RemoteAccess>& items, const std::string& volume);
    bool checkpoint(const PartialFile& file);
    // A non-negative limit reads a prefix for the TV view only.
    bool pending(std::vector<PartialFile>& result, int limit = -1) const;

private:
    sqlite3* db_;
};

} // namespace hn

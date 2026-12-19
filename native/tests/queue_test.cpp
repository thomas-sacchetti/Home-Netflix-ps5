#include "download_queue.hpp"
#include "integrity.hpp"
#include <sqlite3.h>
#include <cassert>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

using namespace hn;

int main(int argc, char** argv) {
    assert(argc == 3);
    const RemoteAccess movie{{"movie", "9"}, true, true, false, true};
    const RemoteAccess first{{"episode", "1-12"}, true, true, false, true};
    const RemoteAccess second{{"episode", "1-13"}, true, true, false, true};
    const std::string volume = "fixture-volume";
    const PartialFile partial{first.key, volume, "\"version-a\"", 4, 8};
    std::vector<PartialFile> jobs;
    sqlite3* db = nullptr;
    assert(sqlite3_open(argv[1], &db) == SQLITE_OK);
    {
        DownloadQueue queue(db);
        assert(queue.initialize() && queue.pending(jobs) && jobs.empty());
        auto forbidden = second;
        forbidden.download_allowed = false;
        assert(!queue.enqueue({first, forbidden}, volume));
        assert(queue.pending(jobs) && jobs.empty());
        assert(!queue.enqueue({}, volume) && !queue.enqueue({first}, ""));
        assert(queue.enqueue({movie}, volume));
        assert(queue.enqueue({first, second}, volume));
        const int file = open(argv[2], O_CREAT | O_EXCL | O_RDWR, 0600);
        assert(file >= 0);
        assert(queue.pending(jobs) && jobs.size() == 3);
        assert(inspectPartial(jobs[1], volume, file) == PartialState::Empty);
        assert(write(file, "abcd", 4) == 4 && fsync(file) == 0);
        assert(inspectPartial(jobs[1], volume, file) == PartialState::Inconsistent);
        assert(queue.checkpoint(partial));
        assert(close(file) == 0);
        assert(queue.enqueue({first, second}, volume));
        assert(!queue.enqueue({first}, "another-volume"));
        assert(queue.pending(jobs) && jobs.size() == 3);
        auto changed = partial;
        changed.committed = 2;
        assert(!queue.checkpoint(changed));
        changed.committed = 5;
        changed.etag = "\"version-b\"";
        assert(!queue.checkpoint(changed));
        changed = partial;
        changed.total = 9;
        assert(!queue.checkpoint(changed));
        changed = partial;
        changed.volume_id = "another-volume";
        assert(!queue.checkpoint(changed));
    }
    assert(sqlite3_close(db) == SQLITE_OK);
    assert(sqlite3_open(argv[1], &db) == SQLITE_OK);
    {
        DownloadQueue recovered(db);
        assert(recovered.initialize() && recovered.pending(jobs));
        assert(jobs.size() == 3 && jobs[0].key == movie.key);
        assert(jobs[1].key == first.key && jobs[2].key == second.key);
        assert(jobs[0].committed == 0 && jobs[2].committed == 0);
        assert(jobs[1].committed == 4 && jobs[1].total == 8);
        const int file = open(argv[2], O_RDWR | O_APPEND | O_NOFOLLOW);
        assert(file >= 0);
        assert(inspectPartial(jobs[1], volume, file) == PartialState::NeedsRevalidation);
        const std::string prefix = "88d4266fd4e6338d13b845fcf289579d209c897823b9217da3e161936f031589";
        assert(verifyBytes(jobs[1], volume, file, prefix) == DigestResult::Match);
        assert(verifyBytes(jobs[1], volume, file, "") == DigestResult::MissingReference);
        assert(verifyBytes(jobs[1], volume, file, "bad") == DigestResult::InvalidReference);
        assert(verifyBytes(jobs[1], volume, file, std::string(64, 'x')) == DigestResult::InvalidReference);
        assert(verifyBytes(jobs[1], "other", file, prefix) == DigestResult::FileError);
        assert(lseek(file, 0, SEEK_CUR) == 0);
        assert(inspectPartial(jobs[1], "other", file) == PartialState::WrongVolume);
        assert(inspectPartial(jobs[1], volume, -1) == PartialState::Unreadable);
        const int dir = open("/tmp", O_RDONLY | O_DIRECTORY);
        assert(dir >= 0 && inspectPartial(jobs[1], volume, dir) == PartialState::Unreadable);
        assert(close(dir) == 0);
        auto ahead = jobs[1];
        ahead.committed = 5;
        assert(inspectPartial(ahead, volume, file) == PartialState::Inconsistent);
        const RangeReply range{206, partial.etag, 4, 7, 8, 4, true};
        auto expired = first;
        expired.session_valid = false;
        assert(checkResume(jobs[1], expired, volume, 4, range) == ResumeDecision::AccessDenied);
        assert(checkResume(jobs[1], first, volume, 4, range) == ResumeDecision::Append);
        assert(checkResume(jobs[1], first, volume, 3, range) == ResumeDecision::ReviewPartial);
        assert(write(file, "efgh", 4) == 4 && fsync(file) == 0);
        assert(inspectPartial(jobs[1], volume, file) == PartialState::Inconsistent);
        auto full = jobs[1];
        full.committed = full.total;
        assert(recovered.checkpoint(full) && recovered.pending(jobs) && jobs.size() == 3);
        assert(inspectPartial(jobs[1], volume, file) == PartialState::NeedsIntegrityCheck);
        const std::string digest = "9c56cc51b374c3ba189210d5b6d4bf57790d351c96c47c02190ecf1e430635ab";
        assert(verifyBytes(jobs[1], volume, file, digest) == DigestResult::Match);
        assert(close(file) == 0);
        const int changed = open(argv[2], O_RDWR | O_NOFOLLOW);
        assert(changed >= 0 && pwrite(changed, "x", 1, 0) == 1);
        assert(inspectPartial(jobs[1], volume, changed) == PartialState::NeedsIntegrityCheck);
        assert(verifyBytes(jobs[1], volume, changed, digest) == DigestResult::Mismatch);
        const std::string block(10000, 'a');
        for (int i = 0; i < 10; ++i)
            assert(write(changed, block.data(), block.size()) == 10000);
        assert(verifyBytes(jobs[1], volume, changed, digest) == DigestResult::FileError);
        auto large = jobs[1];
        large.committed = large.total = 100000;
        assert(verifyBytes(large, volume, changed,
            "6D1CF22D7CC09B085DFC25EE1A1F3AE0265804C607BC2074AD253BCC82FD81EE") == DigestResult::Match);
        assert(lseek(changed, 0, SEEK_CUR) == 100000);
        assert(close(changed) == 0);
        // A malformed row must never expose a partial list as a valid queue.
        assert(sqlite3_exec(db, "UPDATE hn_pending_v1 SET etag='invalid' WHERE committed>0",
                            nullptr, nullptr, nullptr) == SQLITE_OK);
        assert(!recovered.pending(jobs) && jobs.empty());
    }
    assert(sqlite3_close(db) == SQLITE_OK);
    std::puts("PASS: ordered queue, atomic season, deduplication, reopen, size and SHA-256 checks");
}

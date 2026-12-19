#include "transfer_guard.hpp"
#include "integrity.hpp"
#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <limits>
#include <unistd.h>

namespace hn {

TransferResult receiveRange(DownloadQueue& queue, const PartialFile& job,
    const DirectReference& selected, const DirectReference& current,
    const RemoteAccess& access, const RangeReply& reply, const std::string& volume,
    int fd, const std::string& prefixDigest, Space space, Bytes reserved,
    ReadBody readBody, void* context) {
    using Result = TransferResult;
    if (!job.key.playable() || !(access.key == job.key) || !access.online ||
        !access.session_valid || !access.download_allowed ||
        reply.status == 401 || reply.status == 403) return Result::Denied;
    if (reply.status == 408 || reply.status == 429 || reply.status >= 500) return Result::Retry;
    if (!(selected.key == job.key) || !(current.key == job.key) ||
        selected.variant.empty() || current.variant != selected.variant ||
        !strongValidator(selected.etag) || current.etag != selected.etag ||
        selected.total == 0 || selected.total > static_cast<Bytes>(std::numeric_limits<off_t>::max()) ||
        current.total != selected.total || current.full_sha256 != selected.full_sha256 ||
        selected.full_sha256.size() != 64 ||
        selected.full_sha256.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos ||
        reply.etag != selected.etag || reply.total != selected.total) return Result::Changed;
    if (!readBody || !reply.identity_encoding || !reply.body_size ||
        reply.first != job.committed || reply.last < reply.first || reply.last >= reply.total ||
        reply.body_size != reply.last-reply.first+1) return Result::Changed;
    const auto state = inspectPartial(job,volume,fd);
    if (!job.committed) {
        if (state != PartialState::Empty) return Result::InvalidPartial;
        if (reply.status != 206 && !(reply.status == 200 && reply.body_size == reply.total))
            return Result::Changed;
    } else {
        if (state != PartialState::NeedsRevalidation ||
            checkResume(job,access,volume,job.committed,reply) != ResumeDecision::Append)
            return Result::InvalidPartial;
        if (verifyBytes(job,volume,fd,prefixDigest) != DigestResult::Match)
            return Result::IntegrityError;
    }
    const int flags = fcntl(fd,F_GETFL);
    if (flags < 0 || (flags & O_APPEND) || (flags & O_ACCMODE) != O_RDWR) return Result::FileError;
    if (checkSpace(space,reserved,reply.body_size,0) != WriteDecision::Allowed) return Result::NoSpace;

    uint8_t block[16384];
    Bytes offset = job.committed;
    while (offset <= reply.last) {
        const auto capacity = static_cast<int>(std::min<Bytes>(sizeof block,reply.last-offset+1));
        const int got = readBody(context,block,capacity);
        if (got <= 0 || got > capacity) return Result::Interrupted;
        for (int used = 0; used < got; ) {
            const auto written = pwrite(fd,block+used,got-used,static_cast<off_t>(offset));
            if (written < 0 && errno == EINTR) continue;
            if (written <= 0) return errno == ENOSPC ? Result::NoSpace : Result::FileError;
            used += static_cast<int>(written);
            offset += static_cast<Bytes>(written);
        }
    }
    if (fsync(fd) != 0) return Result::FileError;
    PartialFile next{job.key,volume,selected.etag,offset,selected.total};
    const bool full = next.committed == next.total;
    if (full) {
        if (verifyBytes(next,volume,fd,selected.full_sha256) != DigestResult::Match)
            return Result::IntegrityError;
    } else if (inspectPartial(next,volume,fd) != PartialState::NeedsRevalidation) {
        return Result::FileError;
    }
    if (!queue.checkpoint(next)) return Result::QueueError;
    return full ? Result::ReadyForFormatCheck : Result::Checkpointed;
}

} // namespace hn

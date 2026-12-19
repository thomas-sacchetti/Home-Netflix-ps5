#pragma once
#include "download_queue.hpp"

namespace hn {

// These facts must come from an authorized, trustworthy source. No provider
// implementation or URL is implied. A tag alone does not identify a variant.
struct DirectReference {
    MediaKey key;
    std::string variant;
    std::string etag;
    Bytes total;
    std::string full_sha256;
};

enum class TransferResult { ReadyForFormatCheck, Checkpointed, Denied, Changed,
                            InvalidPartial, Retry, NoSpace, Interrupted, FileError,
                            IntegrityError, QueueError };

// Read up to capacity bytes from the validated response body. Zero or negative
// means premature EOF or failure. The caller owns the stream and timeout.
using ReadBody = int (*)(void*, uint8_t*, int);

// Worker only, one exclusive writer, regular file opened without O_APPEND.
// Do not promote, truncate or remove data on error. Reconcile on next open.
// selected is the original pinned choice. current and the optional prefix
// digest must be independently revalidated for this exact representation.
TransferResult receiveRange(DownloadQueue& queue, const PartialFile& job,
    const DirectReference& selected, const DirectReference& current,
    const RemoteAccess& access, const RangeReply& reply, const std::string& volume,
    int fd, const std::string& prefixDigest, Space space, Bytes reserved,
    ReadBody readBody, void* context);

} // namespace hn

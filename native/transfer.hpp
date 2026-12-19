#pragma once

#include "media.hpp"

namespace hn {

using Bytes = std::uint64_t;

struct Space {
    std::optional<Bytes> available;
    bool read_only = false;
};

// Only call on a root already resolved by the platform. This probe cannot
// establish write permission, stable device identity or path containment.
Space probeSpace(const std::string& root);

enum class WriteDecision { Allowed, ReadOnly, UnknownSpace, Insufficient };
WriteDecision checkSpace(Space volume, Bytes other_reservations, Bytes next_write,
                         Bytes assembly_bytes);

// A persisted checkpoint for one direct file. Never store a signed URL.
// Segmented media require a segment inventory and a separate recovery path.
struct PartialFile {
    MediaKey key;
    std::string volume_id;
    std::string etag;
    Bytes committed = 0;
    Bytes total = 0;
};

// Inspect the already-open regular file on a volume verified by storage.
// The caller owns the descriptor and must exclude concurrent writers.
// This only checks length. It never grants access or marks the copy ready.
enum class PartialState {
    WrongVolume, Unreadable, Inconsistent, Empty, NeedsRevalidation, NeedsIntegrityCheck
};
PartialState inspectPartial(const PartialFile& file, const std::string& volume, int fd);

struct RangeReply {
    int status = 0;
    std::string etag;
    Bytes first = 0;
    Bytes last = 0; // Inclusive.
    Bytes total = 0;
    Bytes body_size = 0;
    bool identity_encoding = false;
};

bool strongValidator(const std::string& tag);

enum class ResumeDecision {
    AccessDenied, WrongVolume, ReviewPartial, RestartRequired, RetryLater, Append
};

ResumeDecision checkResume(const PartialFile& partial, const RemoteAccess& access,
                           const std::string& mounted_volume, Bytes on_disk,
                           const RangeReply& reply);

struct TransferMetrics {
    std::optional<int> percent;
    std::optional<double> bytes_per_second;
    std::optional<double> seconds_left;
};

// Until verification succeeds, the original transfer percentage stops at 99.
TransferMetrics measureTransfer(Bytes received, std::optional<Bytes> total,
                                Bytes interval_bytes, std::uint64_t interval_ms);

} // namespace hn

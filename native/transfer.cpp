#include "transfer.hpp"

namespace hn {

WriteDecision checkSpace(Space volume, Bytes other_reservations, Bytes next_write,
                         Bytes assembly_bytes) {
    if (volume.read_only) return WriteDecision::ReadOnly;
    if (!volume.available) return WriteDecision::UnknownSpace;
    // Subtract in stages so a sum near UINT64_MAX never wraps to a small size.
    auto left = *volume.available;
    for (auto needed : {other_reservations, next_write, assembly_bytes}) {
        if (needed > left) return WriteDecision::Insufficient;
        left -= needed;
    }
    return WriteDecision::Allowed;
}

static bool strongValidator(const std::string& tag) {
    if (tag.size() < 2 || tag.front() != '"' || tag.back() != '"') return false;
    for (std::size_t i = 1; i + 1 < tag.size(); ++i) {
        const unsigned char ch = tag[i];
        if (ch <= 32 || ch == '"' || ch == 127) return false;
    }
    return true;
}

ResumeDecision checkResume(const PartialFile& partial, const RemoteAccess& access,
                           const std::string& mounted_volume, Bytes on_disk,
                           const RangeReply& reply) {
    if (!partial.key.playable() || !(access.key == partial.key) ||
        !access.online || !access.session_valid || !access.download_allowed)
        return ResumeDecision::AccessDenied;
    if (mounted_volume.empty() || mounted_volume != partial.volume_id)
        return ResumeDecision::WrongVolume;
    if (!on_disk || on_disk != partial.committed || on_disk >= partial.total)
        return ResumeDecision::ReviewPartial;
    if (reply.status == 401 || reply.status == 403)
        return ResumeDecision::AccessDenied;
    if (reply.status == 416) return ResumeDecision::ReviewPartial;
    if (reply.status == 408 || reply.status == 429 || reply.status >= 500)
        return ResumeDecision::RetryLater;
    if (reply.status != 206 || !reply.identity_encoding ||
        !strongValidator(partial.etag) || reply.etag != partial.etag ||
        reply.total != partial.total || reply.first != on_disk ||
        reply.last < reply.first || reply.last >= reply.total ||
        reply.body_size != reply.last - reply.first + 1)
        return ResumeDecision::RestartRequired;
    return ResumeDecision::Append;
}

TransferMetrics measureTransfer(Bytes received, std::optional<Bytes> total,
                                Bytes interval_bytes, std::uint64_t interval_ms) {
    TransferMetrics result;
    if (interval_ms && interval_bytes && interval_bytes <= received)
        result.bytes_per_second = static_cast<double>(interval_bytes) * 1000 / interval_ms;
    if (!total || !*total || received > *total) return result;
    const auto pct = static_cast<int>(100.0L * received / *total);
    result.percent = pct > 99 ? 99 : pct;
    if (result.bytes_per_second && *total > received)
        result.seconds_left = (*total - received) / *result.bytes_per_second;
    return result;
}

} // namespace hn

#include "evo_playback.hpp"

namespace hn {

std::optional<evo::PlaybackSource> localSource(const MediaItem& item,
                                               const LocalCopy& copy) {
    if (!availability(item, &copy, nullptr).offline) return std::nullopt;
    evo::PlaybackSource source;
    source.url = copy.root + "/" + copy.relative_path;
    source.title = item.title;
    source.no_history = true; // Home Netflix owns the shared watch position.
    return source;
}

bool playLocal(evo::IPlaybackController& player, const MediaItem& item,
               const LocalCopy& copy, std::int64_t resume_ms) {
    const auto source = localSource(item, copy);
    return source && resume_ms >= 0 &&
           player.startPlaybackSource(*source, static_cast<double>(resume_ms) / 1000.0);
}

} // namespace hn

#pragma once

#include "media.hpp"
#include <evo/interfaces/IPlaybackController.hpp>

namespace hn {

// The caller rechecks the volume and the file immediately before opening.
// Remote playback stays gated on a separately verified session and transport.
std::optional<evo::PlaybackSource> localSource(const MediaItem& item,
                                               const LocalCopy& copy);
bool playLocal(evo::IPlaybackController& player, const MediaItem& item,
               const LocalCopy& copy, std::int64_t resume_ms);

} // namespace hn

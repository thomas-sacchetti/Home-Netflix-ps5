#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace hn {

// The original type and opaque ID (including composite episode IDs) survive
// changes of filename, volume, session and playback mode.
struct MediaKey {
    std::string type;
    std::string id;
    bool playable() const;
};

bool operator==(const MediaKey& a, const MediaKey& b);

struct MediaItem {
    MediaKey key;
    std::string title;
    std::string path;  // Original relative file name, never a stream URL.
    std::optional<std::string> cover;
    std::string status;
    int season_count = 0;
    int progress = 0;  // Transfer percentage, independent of watch time.
    std::optional<std::string> series_title;
    int season = 0;
    int episode_n = 0;
};

// Facts from the storage manager after probing a specific file. Only that
// service may supply the canonical root and confirm physical containment.
struct LocalCopy {
    MediaKey key;
    std::string root;
    std::string relative_path;
    bool present_on_verified_volume = false;
    bool complete = false;
    bool integrity_checked = false;
    bool compatible = false;
    bool offline_allowed = false;
};

// A snapshot from the original provider. No credentials or URLs enter the UI.
struct RemoteAccess {
    MediaKey key;
    bool online = false;
    bool session_valid = false;
    bool stream_allowed = false;
    bool download_allowed = false;
};

enum class Mode { Automatic, Offline, Streaming };
enum class Route { Unavailable, Local, RequestStream };

struct Availability {
    bool offline = false;
    bool streaming = false;
    bool download = false;
    Route choose(Mode mode) const;
};

Availability availability(const MediaItem& item, const LocalCopy* copy,
                          const RemoteAccess* access);

} // namespace hn

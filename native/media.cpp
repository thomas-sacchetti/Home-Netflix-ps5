#include "media.hpp"

namespace hn {

bool MediaKey::playable() const {
    return (type == "movie" || type == "episode") && !id.empty()
        && id.find('\0') == std::string::npos;
}

bool operator==(const MediaKey& a, const MediaKey& b) {
    return a.type == b.type && a.id == b.id;
}

static bool safePath(const std::string& path, bool absolute) {
    if (path.empty() || (path.front() == '/') != absolute ||
        path.find_first_of("\\:") != std::string::npos) return false;
    for (unsigned char ch : path)
        if (ch < 32 || ch == 127) return false;
    for (size_t start = absolute ? 1 : 0; ; ) {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == std::string::npos) return true;
        start = end + 1;
    }
}

Availability availability(const MediaItem& item, const LocalCopy* copy,
                          const RemoteAccess* access) {
    Availability result;
    if (!item.key.playable()) return result;
    result.offline = copy && copy->key == item.key &&
        copy->present_on_verified_volume && copy->offline_allowed &&
        copy->complete && copy->integrity_checked && copy->compatible &&
        copy->relative_path == item.path && safePath(copy->root, true) &&
        safePath(item.path, false) && copy->root.size() + 1 + item.path.size() < 4096;
    if (access && access->key == item.key && access->online && access->session_valid) {
        result.streaming = access->stream_allowed;
        result.download = access->download_allowed;
    }
    return result;
}

Route Availability::choose(Mode mode) const {
    switch (mode) {
    case Mode::Automatic:
        if (offline) return Route::Local;
        return streaming ? Route::RequestStream : Route::Unavailable;
    case Mode::Offline:
        return offline ? Route::Local : Route::Unavailable;
    case Mode::Streaming:
        return streaming ? Route::RequestStream : Route::Unavailable;
    }
    return Route::Unavailable;
}

} // namespace hn

#pragma once
#include "evo_playback.hpp"
#include "watch_store.hpp"

namespace hn {
class LocalPlayer;

// Invoke from an opening worker with its own DB handle, never from render().
bool resumeLocal(evo::IPlaybackController& player, WatchStore store,
                 const MediaItem& item, const LocalCopy& copy);

// Owned by the application thread. The platform owns the controller and must
// finish opening a source before attaching it and keep it alive until close.
class PlaybackSession {
public:
    bool openCheck(LocalPlayer& player, WatchStore diagnosticStore);
    bool attach(evo::IPlaybackController* player, const MediaItem& item, const LocalCopy& copy);
    void sample();
    bool close(WatchStore store);
private:
    bool matches() const;
    evo::IPlaybackController* player_ = nullptr;
    MediaKey key_;
    std::string path_;
    std::optional<WatchPoint> point_;
};
} // namespace hn

#include "app/session.hpp"
#include "app/local_player.hpp"
#include <cmath>

namespace hn {

bool resumeLocal(evo::IPlaybackController& player, WatchStore store,
                 const MediaItem& item, const LocalCopy& copy) {
    WatchPoint previous;
    const auto read = store.read(item.key, previous);
    if (read == ReadResult::Error) return false;
    const auto offset = read == ReadResult::Found && !previous.finished ? previous.position_ms : 0;
    return playLocal(player, item, copy, offset);
}

bool PlaybackSession::openCheck(LocalPlayer& player, WatchStore diagnosticStore) {
    if (player_) return false;
    const MediaKey key{"movie","hn-check-v1"};
    WatchPoint previous;
    const auto read = diagnosticStore.read(key, previous);
    if (read == ReadResult::Error) return false;
    const auto offset = read == ReadResult::Found && !previous.finished ? previous.position_ms : 0;
    if (!player.startCheck(offset/1000.)) return false;
    key_ = key;
    path_ = player.getCurrentFilePath();
    player_ = &player;
    return true;
}

bool PlaybackSession::matches() const {
    if (!player_) return false;
    const auto& source = player_->getSource();
    return source.no_history && !source.is_live && !source.isProvider() &&
           source.url == path_ && player_->getCurrentFilePath() == path_;
}

bool PlaybackSession::attach(evo::IPlaybackController* controller, const MediaItem& item,
                             const LocalCopy& copy) {
    if (player_ || !controller || !controller->isActive()) return false;
    const auto source = localSource(item, copy);
    if (!source) return false;
    player_ = controller;
    path_ = source->url;
    if (!matches()) {
        player_ = nullptr;
        path_.clear();
        return false;
    }
    key_ = item.key;
    return true;
}

void PlaybackSession::sample() {
    using State = evo::PlaybackState;
    if (!player_ || path_.empty() || (point_ && point_->finished)) return;
    if (!matches()) {
        // A replaced source must not update this ID, even if it later comes back.
        path_.clear();
        return;
    }
    const auto state = player_->getPlaybackState();
    const bool finished = state == State::Finished;
    if (!finished && (state != State::Playing && state != State::Paused)) return;
    // getPositionSeconds returns an unconfirmed target during scrubbing.
    if (!finished && (!player_->isActive() || player_->isScrubbing())) return;
    const auto seconds = player_->getPositionSeconds();
    const auto duration = player_->getDurationSeconds();
    if (!std::isfinite(seconds) || !std::isfinite(duration) || seconds < 0 ||
        duration < 0 || seconds >= 9e15 || duration >= 9e15) return;
    WatchPoint next{std::llround(seconds*1000), std::llround(duration*1000), finished};
    if (finished && next.duration_ms) next.position_ms = next.duration_ms;
    if (!next.valid() || (!point_ && !finished && next.position_ms == 0)) return;
    point_ = next;
}

bool PlaybackSession::close(WatchStore store) {
    if (!player_) return true;
    sample();
    if (!path_.empty() && matches()) player_->stopPlayback();
    player_ = nullptr;
    path_.clear();
    const bool ok = !point_ || store.save(key_, *point_);
    point_.reset();
    key_ = {};
    return ok;
}
} // namespace hn

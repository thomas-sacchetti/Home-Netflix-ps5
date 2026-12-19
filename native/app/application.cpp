#include "app/application.hpp"
#include <evo/screens/StatefulScreen.hpp>
#include <sqlite3.h>
#include <algorithm>
#include <cstdio>

namespace {
using namespace hn;
using namespace evo;
constexpr auto Downloads = static_cast<ScreenId>(100);
constexpr size_t MaxRows = 512;

class LibraryScreen final : public StatefulScreen {
public:
    LibraryScreen(HomeApplication& owner, ScreenId screen)
        : StatefulScreen("HomeNetflix"), owner_(owner), id_(screen) {}
    ScreenId getScreenId() const override { return id_; }
    void onEntered() override { owner_.invalidate(); }
    bool handleInput(uint32_t pressed, uint32_t, uint32_t) override {
        using namespace PadButtons;
        auto& router = *owner_.getScreenManager();
        if (id_ == ScreenId::MainMenu) {
            if (pressed & Square) {
                owner_.startCheck();
            } else if (pressed & Cross) {
                if (owner_.snapshot().storage != Storage::Error)
                    router.navigateTo(focus_ ? Downloads : ScreenId::RecentFiles);
            } else if (pressed & (Right | Left)) {
                const int next = (pressed & Right) ? 1 : 0;
                if (next != focus_) owner_.invalidate();
                focus_ = next;
            }
        } else if (id_ == ScreenId::Player) {
            auto* player = owner_.localPlayer();
            if (pressed & Circle) owner_.endCheck();
            else if (pressed & Cross) player->togglePause();
            else if (pressed & (Left | Right))
                player->seekTo(player->getPositionSeconds() + ((pressed & Right) ? 1 : -1));
            owner_.invalidate();
        } else if (pressed & Circle) {
            router.navigateBack();
        } else {
            const auto& data = owner_.snapshot();
            const auto count = id_ == Downloads ? data.downloads.size() : data.watching.size();
            const size_t old = row_;
            if ((pressed & Down) && row_ + 1 < count) ++row_;
            else if ((pressed & Up) && row_) --row_;
            if (old != row_) owner_.invalidate();
        }
        return true;
    }
    void render(uint32_t*, int, int) override {
        if (id_ == ScreenId::Player) {
            owner_.canvas().video(*owner_.localPlayer());
            return;
        }
        owner_.canvas().draw(owner_.snapshot(), id_ == Downloads ? 1 : focus_,
                             id_ == ScreenId::MainMenu, row_);
    }
private:
    HomeApplication& owner_;
    ScreenId id_;
    int focus_ = 0;
    size_t row_ = 0;
};

bool loadSnapshot(sqlite3* db, Snapshot& data) {
    // Limit memory even on a malformed DB. Reading the catalog is a startup
    // operation and the render and input handlers never execute SQL.
    sqlite3_stmt* raw = nullptr;
    if (sqlite3_prepare_v2(db,
        "SELECT type,id FROM hn_watch_v1 WHERE finished=0 AND position_ms>0 "
        "ORDER BY type,id LIMIT 513", -1, &raw, nullptr) != SQLITE_OK) return false;
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> stmt(raw, sqlite3_finalize);
    WatchStore store(db);
    int rc;
    while ((rc = sqlite3_step(raw)) == SQLITE_ROW) {
        if (data.watching.size() == MaxRows) { data.limited = true; break; }
        MediaKey key;
        int column = 0;
        for (auto* field : {&key.type, &key.id}) {
            if (sqlite3_column_type(raw, column) != SQLITE_TEXT) return false;
            auto str = sqlite3_column_text(raw, column);
            if (!str) return false;
            field->assign(reinterpret_cast<const char*>(str), sqlite3_column_bytes(raw, column));
            ++column;
        }
        WatchPoint point;
        if (store.read(key, point) != ReadResult::Found) return false;
        const auto secs = point.position_ms / 1000;
        char time[64];
        std::snprintf(time, sizeof time, "%lld:%02d:%02d", static_cast<long long>(secs/3600),
                      static_cast<int>(secs/60%60), static_cast<int>(secs%60));
        std::optional<int> pct;
        if (point.duration_ms) pct = static_cast<int>(100.0 * point.position_ms / point.duration_ms);
        data.watching.push_back({key, time, pct});
    }
    if (rc != SQLITE_DONE && !data.limited) return false;
    std::vector<PartialFile> jobs;
    if (!DownloadQueue(db).pending(jobs, MaxRows+1)) return false;
    for (const auto& job : jobs) {
        if (data.downloads.size() == MaxRows) { data.limited = true; break; }
        const auto metrics = measureTransfer(job.committed, job.total, 0, 0);
        const char* status = !job.committed ? "In coda" :
            (job.committed == job.total ? "Da verificare" : "Incompleto");
        data.downloads.push_back({job.key, status, metrics.percent});
    }
    return true;
}
} // namespace

namespace evo {

int HomeApplication::execute(hn::Platform& platform, const std::string& dbPath) {
    if (m_platform || m_shutdownDone) return 1;
    m_platform = &platform;
    m_dbPath = dbPath;
    if (!initialize(0, nullptr)) {
        shutdown();
        return 1;
    }
    return run();
}

bool HomeApplication::initHardware() {
    evo_input_reset(&m_input);
    return m_platform && m_platform->start() && m_canvas.open();
}

bool HomeApplication::initServices() {
    // No implicit migration of an existing DB. An unavailable or incompatible
    // database remains visible as an error, never as an empty collection.
    const bool temporary = m_dbPath.empty();
    const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_NOFOLLOW;
    if (sqlite3_open_v2(temporary ? ":memory:" : m_dbPath.c_str(), &m_db, flags, nullptr)
        != SQLITE_OK) return true;
    sqlite3_limit(m_db, SQLITE_LIMIT_LENGTH, 16384);
    sqlite3_db_config(m_db, SQLITE_DBCONFIG_TRUSTED_SCHEMA, 0, nullptr);
    sqlite3_db_config(m_db, SQLITE_DBCONFIG_DEFENSIVE, 1, nullptr);
    hn::Snapshot loaded;
    if (sqlite3_exec(m_db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK) return true;
    // Reject foreign objects before changing any schema in an existing file.
    int foreign = 1;
    const auto check = [](void* result, int, char** values, char**) {
        *static_cast<int*>(result) = values[0][0] != '0';
        return 0;
    };
    if (sqlite3_exec(m_db, "SELECT EXISTS(SELECT 1 FROM sqlite_schema WHERE "
            "name NOT IN ('hn_watch_v1','hn_pending_v1','sqlite_autoindex_hn_pending_v1_1'))",
            check, &foreign, nullptr) != SQLITE_OK || foreign ||
        !hn::WatchStore(m_db).initialize() || !hn::DownloadQueue(m_db).initialize() ||
        !loadSnapshot(m_db, loaded) ||
        sqlite3_exec(m_db, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK) {
        sqlite3_exec(m_db, "ROLLBACK", nullptr, nullptr, nullptr);
        return true;
    }
    loaded.storage = temporary ? hn::Storage::Temporary : hn::Storage::Local;
    // Keep diagnostic resume data entirely separate from real catalog IDs.
    if (localPlayer()) {
        const auto path = temporary ? std::string(":memory:") : m_dbPath + ".check";
        if (sqlite3_open_v2(path.c_str(), &m_diagnostics, flags, nullptr) == SQLITE_OK) {
            sqlite3_limit(m_diagnostics, SQLITE_LIMIT_LENGTH, 16384);
            sqlite3_db_config(m_diagnostics, SQLITE_DBCONFIG_TRUSTED_SCHEMA, 0, nullptr);
            sqlite3_db_config(m_diagnostics, SQLITE_DBCONFIG_DEFENSIVE, 1, nullptr);
            loaded.checkEnabled = hn::WatchStore(m_diagnostics).initialize();
        }
        loaded.checkError = !loaded.checkEnabled;
    }
    m_snapshot = std::move(loaded);
    return true;
}

bool HomeApplication::initScreens() {
    m_screenManager = std::make_unique<ScreenManager>();
    for (auto id : {ScreenId::MainMenu, ScreenId::RecentFiles, Downloads, ScreenId::Player})
        m_screenManager->registerScreen(std::make_unique<LibraryScreen>(*this, id));
    m_screenManager->navigateTo(ScreenId::MainMenu);
    return m_screenManager->getCurrentScreen() != nullptr;
}

bool HomeApplication::trackOpenedLocal(const hn::MediaItem& item, const hn::LocalCopy& copy) {
    return m_running && m_snapshot.storage != hn::Storage::Error &&
           m_session.attach(getPlaybackController(), item, copy);
}

void HomeApplication::startCheck() {
    if (!m_snapshot.checkEnabled || !localPlayer()) return;
    m_snapshot.checkError = !m_check.openCheck(*localPlayer(),hn::WatchStore(m_diagnostics));
    if (!m_snapshot.checkError) m_screenManager->navigateTo(ScreenId::Player);
    invalidate();
}

void HomeApplication::tickPlayer() {
    if (m_screenManager->getCurrentScreenId() != ScreenId::Player) return;
    auto& player = *localPlayer();
    m_check.sample();
    auto state = player.getPlaybackState();
    if (state == PlaybackState::Finished) endCheck();
    else if (player.frameReady() || state != m_lastState) invalidate();
    m_lastState = state;
}

void HomeApplication::endCheck() {
    m_snapshot.checkError = !m_check.close(hn::WatchStore(m_diagnostics));
    if (m_snapshot.checkError) m_saved = false;
    m_screenManager->navigateBack();
    invalidate();
}

void HomeApplication::releaseServices() {
    if (!m_check.close(hn::WatchStore(m_diagnostics))) m_saved = false;
    if (m_diagnostics) sqlite3_close_v2(m_diagnostics);
    m_diagnostics = nullptr;
    if (!m_session.close(hn::WatchStore(m_db))) m_saved = false;
    if (m_screenManager && m_screenManager->getCurrentScreen())
        m_screenManager->getCurrentScreen()->onExit();
    m_screenManager.reset();
    if (m_db) sqlite3_close_v2(m_db);
    m_db = nullptr;
    if (m_platform) m_platform->stop();
    m_canvas.close();
    m_platform = nullptr;
    if (getApplicationState() != ApplicationState::Running &&
        getApplicationState() != ApplicationState::Exiting)
        m_appFsm.setState(ApplicationState::Exiting);
}

uint32_t HomeApplication::buttons(const hn::Frame& frame) {
    using namespace PadButtons;
    auto mask = frame.buttons;
    if (frame.x < 64) mask |= Left;
    if (frame.x > 192) mask |= Right;
    if (frame.y < 64) mask |= Up;
    if (frame.y > 192) mask |= Down;
    evo_input_update(&m_input, mask, frame.now_ms);
    uint32_t result = m_input.edge;
    for (auto pair : {std::pair{EVO_ACT_UP, Up}, {EVO_ACT_DOWN, Down},
                      {EVO_ACT_LEFT, Left}, {EVO_ACT_RIGHT, Right}})
        if (evo_input_fired(&m_input, pair.first)) result |= pair.second;
    return result;
}
} // namespace evo

"""Select the application, input and navigation code of the audited EVO commit.

Runs in the build container, writing only to its temporary directory. Re-audit
the selected source ranges before changing revisions. No upstream startup
helpers, alternate providers, remote interfaces or package scripts are run.
"""
import hashlib
import re
from pathlib import Path

root = Path("/evo/core/src")
out = Path("/tmp/hn")
out.mkdir()
notice = """// Home Netflix development profile, modified for a local catalog.
// Derived from EVO Player (C) 2026 EVO Player contributors,
// ProsperoPlayer (C) 2025-2026 ProsperoPlayer contributors, GPL-3.0-or-later.
// See THIRD_PARTY_NOTICES.md and docs/DEPENDENCIES.md.
"""


def checked_text(path, expected):
    data = (root / path).read_bytes()
    blob = hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()
    if blob != expected:
        raise SystemExit(f"Unreviewed source for {path}")
    return data.decode()


def source(path, expected):
    lines = checked_text(path, expected).splitlines(keepends=True)
    return lambda start, end: "".join(lines[start - 1:end])


app = source("Application.cpp", "9cf0f97e805fbc1162014b0d8bc706fcf41dbd09")
router = source("screens/ScreenManager.cpp", "c0c6dbd43727ffd2f51eaa482ce2afc2af2f0591")
screen = source("screens/StatefulScreen.cpp", "a72b8665970d70045479c0df6fd1ff3647bf51c7")

# Preserve the original application FSM, boot order, loop and teardown guard.
# The port supplies the platform events and services at the selected seams.
lifecycle = (
    notice + '#include "app/application.hpp"\nnamespace evo {\n'
    + app(283, 316)
    + app(333, 336) + app(338, 338) + app(347, 355) + app(365, 370) + app(372, 373)
    + app(707, 712) + "    releaseServices();\n" + app(772, 772) + app(775, 775)
    + app(1362, 1362)
    + "    if (!m_running || !m_platform || !m_screenManager) return 1;\n"
    + "    int status = 0;\n"
    + app(1370, 1370).replace("int frame", "uint64_t frame").replace(
        "g_evo_term_requested", "m_platform->terminated()")
    + """        hn::Frame input{};
        if (!m_platform->next(input)) break;
        const auto pressed = buttons(input);
        const auto held = m_input.raw;
        const auto released = m_input.prev & ~held;
        const auto frameDeltaMs = input.delta_ms;
        if (pressed || held || released) {
"""
    + app(1903, 1903) + "        }\n"
    + "        if (!m_running) break;\n        m_session.sample();\n        tickPlayer();\n"
    + app(1944, 1944)
    + """        if (m_dirty || input.refresh || frame == 0) {
            m_dirty = false;
            auto* m_uiScratch = m_canvas.pixels();
            const int DisplayWidth = hn::Width, DisplayHeight = hn::Height;
"""
    + app(2352, 2352)
    + """            if (!m_platform->present(m_uiScratch)) { status = 1; break; }
        }
"""
    + app(2521, 2523) + "    return m_saved ? status : 1;\n}\n}\n")
# Keep the adapted class distinct from the original singleton, which the
# separate concrete player object references. Never alias incompatible layouts.
(out / "lifecycle.cpp").write_text(re.sub(r"\bApplication\b", "HomeApplication", lifecycle))

# Use EVO's registration, history and screen callbacks. The original rail
# routes to unregistered provider and browser screens, so this profile uses
# only the active screen's directional navigation and no global RmlUi state.
(out / "router.cpp").write_text(
    notice + router(2, 2) + router(12, 66)
    + router(214, 214) + "    if (!getScreen(screenId)) return;\n"
    + router(219, 220) + router(222, 231) + router(234, 234)
    + router(238, 241) + router(243, 255) + router(258, 258)
    + router(262, 265) + router(267, 268)
    + router(319, 319)
    + "    if (auto* current = getCurrentScreen()) current->handleInput(pressed, held, released);\n}\n"
    + router(367, 374) + router(376, 379) + "\n}\n")
(out / "screen.cpp").write_text(notice + screen(1, 1) + screen(3, 100))
(out / "pad.hpp").write_text(notice + 'extern "C" {\n' + app(100, 135) + "}\n" + app(158, 158))

# Isolated port of the service. No global Application singleton or alias to
# a different C++ object layout. All other media dependencies remain visible.
header = checked_text("../include/evo/services/PlaybackController.hpp",
                      "41db9a7d7319a605f23600393bc95c5f1dda2637")
service = checked_text("services/PlaybackController.cpp",
                       "568f2d4ce7efe0d102bf051edc0c1bbb21527a3d")
if service.count("Application::getInstance()") != 15:
    raise SystemExit("Unexpected EVO service lookups")
header = header.replace("    PlaybackController();",
                        "    explicit PlaybackController(IApplication& app);")
header = header.replace("private:", "private:\n    IApplication& m_application;", 1)
service = service.replace('#include "evo/services/PlaybackController.hpp"',
                          '#include "library_controller.hpp"')
service = service.replace('#include "evo/Application.hpp"',
                          '#include "evo/interfaces/ISettingsService.hpp"\n'
                          '#include "evo/interfaces/IFileSystemBrowser.hpp"')
service = service.replace("PlaybackController::PlaybackController()",
                          "PlaybackController::PlaybackController(IApplication& app)")
service = service.replace(": m_playbackFsm(PlaybackState::Stopped,",
                          ": m_application(app), m_playbackFsm(PlaybackState::Stopped,")
service = service.replace("Application::getInstance()", "m_application")
header = header.replace("EVO_PLAYBACK_CONTROLLER_HPP", "HN_LIBRARY_CONTROLLER_HPP")
for name, text in [("library_controller.hpp", '#include "evo/interfaces/IApplication.hpp"\n' + header),
                   ("library_controller.cpp", service)]:
    (out / name).write_text(notice + re.sub(r"\bPlaybackController\b", "LibraryPlaybackController", text))

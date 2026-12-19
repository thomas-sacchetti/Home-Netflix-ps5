# Home-Netflix-PS5

![Status](https://img.shields.io/badge/status-in%20development-orange)
![Platform](https://img.shields.io/badge/platform-PS5-003791)
![Language](https://img.shields.io/badge/default%20language-Italian-green)
![Firmware](https://img.shields.io/badge/firmware%2013.60-target%20not%20verified-lightgrey)

**A native, controller-first homebrew media experience for PlayStation 5.**

Home-Netflix-PS5 is an independent community project derived from [Home-Netflix](https://github.com/EneaMaroncelli27/Home-Netflix). Its goal is to bring the original project's media experience to PS5 through a standalone application, with a cinematic interface, direct streaming and offline playback.

> **Development preview:** No installable Home-Netflix-PS5 release is currently verified. Screens, features, compatibility and distribution formats described below are development goals unless explicitly marked otherwise.

## Project vision

Browse movies and TV shows, choose whether to stream or download supported content, and manage your personal media library directly from your console. The application is intended to operate without a mandatory PC, NAS or companion backend server.

The project aims to preserve the original Home-Netflix content-provider integration where authorized and technically supported, while adapting its architecture to the PS5 environment.

## Planned features

| Feature | Status |
| --- | --- |
| Native cinematic dark interface with red accents | Planned |
| DualSense navigation and on-screen focus | Planned |
| Home, Movies, TV Shows and Search | Planned |
| Movie details, seasons and episode browsing | Planned |
| Direct streaming from supported sources | Planned |
| Movie, episode and season downloads | Planned |
| Download queue, progress and cancellation | Planned |
| Pause and resume downloads where supported | Planned |
| Offline playback of authorized local media | Planned |
| Local media library and storage management | Planned |
| Favorites and Continue Watching | Planned |
| Persistent playback progress | Planned |
| Audio, subtitles and quality selection where supported | Planned |
| Internal and compatible USB storage | Feasibility pending |
| Italian interface by default | Planned |
| exFAT-based application distribution | Feasibility pending |
| FPKG distribution | Feasibility pending |

## Streaming or downloading — your choice

The intended experience offers two ways to enjoy supported content:

- **Stream:** start playback without waiting for a complete permanent download, subject to source capabilities and network conditions.
- **Download:** save authorized content locally for later offline viewing, where the source permits it.

When a valid local copy exists, the application should prefer local playback. A dedicated Downloads screen is planned to manage transfers, storage usage and downloaded media.

Application files and personal media data should be kept separate where the platform permits, so updates can preserve the user's library, favorites and viewing progress.

## Technical direction

The original Home-Netflix implementation uses a Python backend and web-based interface. This project explores a selective native port rather than assuming that the original desktop stack can run unchanged on PS5.

[EVO Player PS5](https://github.com/sainsaji/EVO-PLAYER-PS5) is the leading candidate for the native application foundation. Its unmodified upstream baseline has been built successfully in the development environment. Final adoption and integration remain subject to technical and licensing review.

The planned architecture separates the interface, media player, content provider, download manager, storage and persistent metadata. Other community projects may be used as technical references or incorporated selectively where licensing and compatibility permit.

## Development progress

| Milestone | Status |
| --- | --- |
| Original repository and architecture audit | Completed |
| Community project evaluation | Completed initial review |
| WSL2 / Docker development environment | Verified |
| Unmodified EVO baseline compilation | Completed |
| EVO baseline host tests | 300/300 passed |
| EVO baseline FFPFSC artifact generation | Completed |
| Home-Netflix-PS5 native integration | Pending verification |
| PS5 hardware validation | Pending |
| Firmware 13.60 compatibility | Unverified |
| Home-Netflix-PS5 release packaging | Pending |

The successful baseline build and host tests apply to upstream EVO, not to a finished Home-Netflix-PS5 application. No console compatibility or playback performance is claimed from those results.

## Roadmap

- [x] **Phase 0 — Project audit:** original architecture, requirements and dependencies.
- [x] **Phase 1 — Community research:** evaluate native player foundations and select EVO for baseline testing.
- [x] **Phase 2 — Build baseline:** reproducible toolchain, upstream compilation and host tests.
- [ ] **Phase 3 — Native integration:** validate the foundation, establish project identity and build the first customized application.
- [ ] **Phase 4 — Early feasibility checks:** investigate provider portability, streaming, downloads, storage, distribution formats and hardware validation requirements.
- [ ] **Phase 5 — Interface and navigation:** cinematic UI, DualSense controls, home screen, search, movie and series details.
- [ ] **Phase 6 — Library and persistence:** local media indexing, metadata, favorites and playback progress.
- [ ] **Phase 7 — Playback and provider integration:** authorized catalog access, episode browsing, direct streaming and media controls.
- [ ] **Phase 8 — Offline experience:** download management, local playback, storage selection and recovery of incomplete transfers where supported.
- [ ] **Phase 9 — Quality assurance:** regression tests, performance, stability and PS5 hardware compatibility.
- [ ] **Phase 10 — Alpha and distribution:** first verified release, targeting exFAT-based distribution first if feasible, followed by FPKG support.
- [ ] **Phase 11 — Beta and maintenance:** usability improvements, compatibility fixes and verified release updates.

This roadmap is iterative. Feasibility and hardware testing may change the implementation order. No release date is promised.

## Release formats

The project targets multiple distribution formats from a shared source code base:

| Format | Intended role |
| --- | --- |
| exFAT-based application image | Candidate for the first public release |
| FPKG | Additional public release format |
| FFPFSC | Development and packaging validation |
| ELF | Development and diagnostics |

The exact exFAT image format, interoperability with tools such as ShadowMount Plus, FPKG generation and firmware compatibility remain to be verified. An upstream FFPFSC artifact does not establish FPKG or exFAT compatibility.

## Compatibility

- **Target platform:** PlayStation 5 homebrew environments.
- **Initial firmware target:** 13.60 (not yet verified on hardware).
- **Input:** DualSense controller.
- **Development environment:** Windows, WSL2, Ubuntu and Docker.

A verified compatibility matrix and installation documentation will be published when supported by actual testing.

## Downloads

No verified public release is available yet. Follow the repository's [Releases](../../releases) section for future builds.

## Credits and open-source licensing

This project builds on the work of the open-source community:

- [Home-Netflix — EneaMaroncelli27](https://github.com/EneaMaroncelli27/Home-Netflix): original project and inspiration.
- [EVO Player PS5 — sainsaji](https://github.com/sainsaji/EVO-PLAYER-PS5): candidate native media foundation.
- [VLC PS5 — ZiZc3](https://github.com/ZiZc3/VLC): media-player research reference.
- [BFplayer — ItsBlurf](https://github.com/ItsBlurf/BFplayer): media-library research reference.
- [ps5-homebrew-ui](https://github.com/blackbearreloaded/ps5-homebrew-ui): native UI research.
- [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk): development toolchain.
- [FFmpeg](https://ffmpeg.org/): multimedia framework used by the evaluated baseline.

All original copyright notices and applicable third-party license obligations must be preserved. Consult the repository's license and third-party notices for applicable terms. Listing a project here does not imply that its code has already been integrated or that its authors endorse this project.

## Contributing

Technical feedback, reproducible bug reports, compatibility observations and suggestions are welcome through [GitHub Issues](../../issues). Please distinguish tested behavior from assumptions and avoid including credentials, private URLs or copyrighted media in reports.

## ⚖️ Third-Party Content & Legal Disclaimer

Home-Netflix-PS5 is an independent, open-source multimedia
application developed for compatible PlayStation 5 homebrew
environments.

### Content Hosting

- This project does not host, upload, mirror, redistribute
  or bundle movies, television series or other third-party
  audiovisual content.
- This repository distributes application source code,
  documentation and software releases only.
- Media streaming and downloads are designed to occur
  directly between external content providers and the
  user's device, without project-operated media servers.
- Downloaded media is intended to be stored locally on
  the user's device.

### Authorized Use

Home-Netflix-PS5 is intended exclusively for content that
users are legally authorized to access, reproduce and store.

Public availability of content does not imply authorization
to stream, download or redistribute it.

External content providers operate independently of this
project. Their availability, licensing and terms of service
may change over time.

This application does not grant content licences,
subscriptions or authorization to bypass access restrictions
or digital rights management (DRM).

Users are responsible for ensuring that their use of the
application complies with applicable laws and third-party
terms of service.

### Copyright & Trademarks

All third-party trademarks, logos and copyrighted materials
belong to their respective owners.

Home-Netflix-PS5 is an independent community project and
is not affiliated with, sponsored by or endorsed by Netflix,
Sony Interactive Entertainment or any third-party content
provider.

Rights holders may report copyright-related concerns
through the repository's GitHub Issues section.
---

**Home-Netflix-PS5 — Your media. Your choice. Your console.**
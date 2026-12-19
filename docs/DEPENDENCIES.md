# Registro sorgenti, revisioni e toolchain

## Checkout sorgente effettivamente analizzati

Le revisioni sono immutable SHA dei branch main a cui puntavano i remoti durante l'audit. I checkout sono temporanei, sotto %TEMP%/hnps5-community-source-audit; nessun codice è stato copiato nel repository Home-Netflix-PS5.

| Progetto | URL / revisione | Linguaggio e ruolo | Licenza osservata | Evidenza e integrazione proposta |
|---|---|---|---|---|
| EVO Player | https://github.com/sainsaji/EVO-PLAYER-PS5 — e94b9306f3a18f4aef6369e80f11644ea7f53992 (main; 2026-12-16) | C/C++ (app Makefile C11/C++17), UI/controller, FFmpeg e moduli PS5 media | GPL-3.0-or-later; root LICENSE/COPYRIGHT presenti | Checkout e submodule esatti; baseline app compilata/impacchettata e suite host 300/300. Nessun codice copiato nel progetto Home-Netflix-PS5. |
| VLC PS5 | https://github.com/ZiZc3/VLC — 7f104abb5a88dd675b60261769dc86d5dfb0a0d4 (main; 2026-11-10) | C/C++ app + libVLC 3.0.24, Vulkan/RADV, UI Dear ImGui, plugin statici | GPL-3.0 secondo README/LICENSE; VLC e terze parti hanno termini propri | Checkout sorgente completo; compare per player, UI, library e networking. Non scelto come prima base per costo/toolchain e app coupling. |
| BFplayer | https://github.com/ItsBlurf/BFplayer — ad3bdc9d7742606913701dac035f29e2ab49b080 (main; 2026-07-31) | C++20/C17, SDL2, FFmpeg 7.0.1, SQLite; app più target host bfplayer_core | GPL-3.0-or-later; THIRD_PARTY_NOTICES presente | Checkout sorgente completo; DB, scanner, UI/controller, build.ps1 e CMake/test layout analizzati. Candidato selettivo per modello library/DB, non player secondario. |

Verifiche remote: git ls-remote ha risposto per Home-Netflix (master 91bcb49f58eb4ef32e83cd236c52a3a14051b3a0), EVO, VLC e BFplayer. Le hash sopra sono state poi confermate nei checkout temporanei.

## Submodule UI EVO

La revisione EVO registra nel tree gitlink third_party/ps5-homebrew-ui al commit 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f; .gitmodules punta a https://github.com/sainsaji/ps5-homebrew-ui e il remote espone un branch evo-pin con questa hash. Il checkout temporaneo è stato completato sia in %TEMP% sia nella copia WSL usata per la build. README dichiara GPL-3.0-or-later, LICENSE contiene il testo GPL versione 3 e THIRD_PARTY_NOTICES è presente. Nessun submodule è stato aggiunto alla working tree principale.

Durante la sessione il clone standalone/submodule ha avuto errori o lentezza di rete; il gitlink è stato comunque recuperato dalla revisione già scaricata. Un successivo clone GitHub completo del repository è stato interrotto dopo circa 25 MB; la baseline WSL è stata derivata localmente dal checkout verificato, senza cambiare revisione.

L'URL originariamente elencato nel master prompt (blackbearreloaded/ps5-homebrew-ui) ha restituito Repository not found via git ls-remote in questa sessione. Non sostituirlo in silenzio: usare la submodule URL e il gitlink esatti di EVO, quindi registrarne provenienza e licenza. Un fork/preservation snapshot trovato tramite ricerca web non è stato clonato né approvato come dipendenza.

L'URL originariamente elencato nel master prompt (blackbearreloaded/ps5-homebrew-ui) ha restituito Repository not found via git ls-remote in questa sessione. Non è stato sostituito in silenzio: per EVO sono stati usati l'URL in .gitmodules e il gitlink esatto. Non inizializzare un submodule nella working tree principale prima della decisione di integrazione.

## Toolchain e dipendenze runtime

| Dipendenza | Revisione/uso osservato | Stato |
|---|---|---|
| ps5-payload-dev/sdk | EVO v0.42 release zip | Installato nell'immagine; setup-sdk.sh e sample hello_world superati |
| PacBrew repo | EVO v0.39; BFplayer README/build usa v0.37 | EVO v0.39 verificato nell'immagine; i port non sono intercambiabili senza build |
| Clang/LLVM/LLD | EVO build docs pin 18 | 18.1.3 verificato; build e packaging riusciti |
| CMake/Ninja | EVO docs 3.31.6/1.12.1 | Versioni verificate nell'immagine; root CMake EVO non è il build app canonico |
| FFmpeg | EVO 7.1.1 minimal; BFplayer 7.0.1; VLC costruisce la propria dipendenza con patch | FFmpeg EVO compilato e installato; ha sostituito il 7.0.1 del volume SDK. Configurazioni e ABI restano distinte |
| SDL2 | Linkata da EVO/BFplayer con port PS5 | PacBrew; verificare mapping/input nel target |
| RmlUi/Freetype/HarfBuzz/libass | Dipendenze indicate da EVO/PacBrew | Licenze e subset asset/font da rivedere |
| SQLite | BFplayer usa sqlite3 e include implementation/schema versionato; EVO e VLC persistono favorite/resume su file testo nel sorgente esaminato | Header e archivio PacBrew 3.46.1 usati per il modulo nativo e il link dell’ELF diagnostico. VFS su console da verificare |
| Vulkan/RADV/PS5_Vulkan | Build VLC usa albero PS5_Vulkan/RADV specifico | Dipendenze/pin da recuperare; motivo aggiuntivo per non usarlo come baseline iniziale |
| SDL_kitchensink | Player BFplayer con componenti vendorizzati/patchati | Licenze/avvisi specifici in THIRD_PARTY_NOTICES; da leggere prima del riuso |
| ps5-payload-websrv loader core | BFplayer notices attribuiscono alcuni moduli del launcher a questo progetto | Non richiesto per Home-Netflix; non includere automaticamente |

## Altri progetti esaminati senza checkout completo

| Progetto | Link | Valutazione |
|---|---|---|
| ProsperoPlayer | https://github.com/KINGDKAK/ProsperoPlayer | Riferimento C e SDK; non selezionato come base app. |
| MediaPlayerClassicPS5 | https://github.com/MisterTemaki/MediaPlayerClassicPS5 | Alternativa player basata su FFmpeg/VLC ps5vdec; README/struttura web consultati, sorgenti non clonati in questa milestone. |
| PS5 Payload SDK | https://github.com/ps5-payload-dev/sdk | SDK citato dalle basi; licenza/revisione dei file distribuiti da rivedere prima di includere. |
| PS5 SDL port | https://github.com/ps5-payload-dev/SDL | Compatibilità PS5 specifica da seguire tramite PacBrew usato dalla base; non dipendenza diretta aggiunta. |
| PS5Dev/PS5SDK | https://github.com/PS5Dev/PS5SDK | README WIP, principalmente payload/ELF; non scelto come build system app. |
| ps5link-sdk | https://github.com/Rufidj/ps5link-sdk | README riferisce test firmware 9.00; non stabilisce supporto a 13.60. |

## Licenze e condizioni di riuso

- EVO, VLC PS5 e BFplayer hanno licenze GPL dichiarate nei rispettivi repository; prima di combinare codice va verificato il testo della licenza, compatibilità, sorgenti offerti, modifiche, asset e static linking.
- VLC e FFmpeg possono avere configurazioni/parti con obblighi diversi in base ai flag e ai componenti collegati. Non dedurre la licenza del binario dal solo repository.
- BFplayer fornisce THIRD_PARTY_NOTICES e segnala sorgenti vendorizzati/patchati. Conservare attribuzioni e identificare con precisione qualsiasi file riusato.
- La UI kit di EVO è stata recuperata al commit esatto e la licenza principale GPL-3.0-or-later verificata. Font, icone, shader, immagini, suoni e notices transitive richiedono review per ogni riuso.
- Nessun sorgente, asset, binario o licenza community è stato aggiunto a questo progetto durante l'audit.

Questo registro è tecnico e preliminare, non parere legale. Nessuna dipendenza community è ancora approvata per packaging/distribuzione.

## Fattibilità successiva alla baseline

- [MkPFS](https://github.com/PSBrew/MkPFS) 1.0.0, revisione `6cb8313dfe0c988ac52617794553f343243d3a56` verificata in WSL e fissata da EVO. Strumento di build separato, non dipendenza runtime. [ShadowMount Plus](https://github.com/drakmor/ShadowMountPlus) è un riferimento per interoperabilità dichiarata. Nessun componente di quel progetto è integrato.
- Profilo FFmpeg minimal di EVO, `scripts/build-ffmpeg.sh` 321–351, 405, 425–469 e 542–555. Rete, OpenSSL, dav1d, MOV/Matroska, HLS, DASH/libxml2, file, HTTP(S), TCP, TLS e FTP sono richiesti nello script. Non attribuire a minimal i flag di baseline/full. La disponibilità di demuxer non dimostra l’assemblaggio di un MP4.
- Verificare separatamente scrittura e spazio per destinazione, persistenza SQLite e supporto della fonte autorizzata. Nessuna dipendenza obbligatoria da BrowserPS5 o da un host esterno.

### Esame della configurazione compilata

HOST TESTED sul volume Docker `evoplayer_ffmpeg_build`, in sola lettura. `/build/ffmpeg/7.1.1-minimal/config.h` riporta LGPL version 2.1 or later, CONFIG_GPL=0, CONFIG_NONFREE=0 e CONFIG_VERSION3=0. LIBDAV1D, OPENSSL, LIBXML2, BZLIB, ZLIB e LZMA attivi. LIBX264, LIBX265 e GNUTLS disattivati. In `config_components.h` sono attivi HLS e DASH in lettura, HTTP, HTTPS e FTP. MP4_MUXER, MOV_MUXER e MPEGTS_MUXER valgono 0. La riproduzione di una playlist e la possibilità di salvarla come file autonomo hanno requisiti diversi. Prima valutare un file completo consentito, poi eventuale remux autorizzato in una build isolata.

| Libreria | Versione rilevata nel sysroot | Evidenza di licenza da conservare |
|---|---|---|
| FFmpeg | 7.1.1 minimal | [LGPL-2.1-or-later](https://ffmpeg.org/legal.html) dichiarata dal build e LICENSE.md 4–5, 110–129, da verificare insieme al link statico |
| dav1d | 1.5.1 | [BSD-2-Clause](https://github.com/videolan/dav1d) |
| OpenSSL | 3.5.2 | [Apache-2.0](https://openssl-library.org/source/license/index.html) per la serie 3. Verificare compatibilità del prodotto combinato e relativi avvisi. |
| libxml2 | 2.13.5 | [MIT](https://gnome.pages.gitlab.gnome.org/libxml2/html/index.html) |
| zlib e libbz2 | 1.3.2 e 1.0.8 | [zlib](https://zlib.net/zlib_license.html) e [termini di tipo BSD di bzip2](https://sourceware.org/bzip2/) |
| liblzma | 5.4.6 | Il file share/doc/xz/COPYING del sysroot indica pubblico dominio per la libreria. |
| SQLite | 3.46.1 | [Pubblico dominio](https://www.sqlite.org/copyright.html). Header sqlite3.h e libsqlite3.a presenti in PacBrew. La presenza non prova il collegamento o il VFS su PS5. |

EVO `scripts/package-app.sh` 444–450 elenca inoltre gli archivi statici applicativi. Metadati .pc osservati per libsmb2 6.1.0, libass 0.17.3 e HarfBuzz 9.0.0. Non confondere gli archivi disponibili con gli oggetti effettivamente inclusi. Prima di distribuire verificare il link, le licenze esatte di ciascun port, le modifiche, gli asset e la possibilità di ricostruire il prodotto. MkPFS contiene LICENSE GPL v3 e rimane strumento host.

In Fase 3 `native/verify.sh` include dall’esterno gli header EVO core/include/evo/interfaces/IPlaybackController.hpp, IStatefulFeature.hpp e core/include/evo/Common.hpp. Non viene importata un’altra copia del player. Il test host usa l’header pubblico SQLite del volume SDK e la libreria Linux 3.45.1 del container. Il target usa l’archivio PacBrew 3.46.1.

La sonda spazio usa le API standard di sistema dichiarate dai rispettivi header. Nessun sorgente BFplayer copiato. Il criterio di ripresa conservativo si riferisce a [RFC 9110, If-Range](https://www.rfc-editor.org/rfc/rfc9110.html#section-13.1.5) e [Content-Range](https://www.rfc-editor.org/rfc/rfc9110.html#section-14.4). Nessun client HTTP aggiunto.

La coda dei lavori e le posizioni usano la stessa dipendenza SQLite. Il link parziale e il successivo ELF diagnostico includono entrambi gli oggetti. La prova con prospero-clang++ usa -lm, -lc++, -lc++abi e -lpthread, presenti in EVO scripts/build-evoplayer.sh righe 66–83. Il loader dovrà soddisfare le dipendenze dinamiche elencate in BUILD.md. La verifica di locking, sincronizzazione su disco e disponibilità del runtime resta necessaria.

D-018 riusa OpenSSL. In Docker `dpkg-query -W libssl3t64` restituisce 3.0.13-0ubuntu3.18 per Linux AMD64. I test usano libcrypto.so.3 del container con gli header pubblici dell’SDK e le sole chiamate EVP comuni. Nel target si collega libcrypto.a di OpenSSL 3.5.2 già presente in PacBrew. La differenza fra i runtime richiede una prova separata su console. Nessuna installazione aggiuntiva.

### D-019 — dipendenze del profilo applicativo

Revisioni EVO e UI vincolate come sopra. Il profilo usa i blob Application.cpp 9cf0f97e805fbc1162014b0d8bc706fcf41dbd09, ScreenManager.cpp c0c6dbd43727ffd2f51eaa482ce2afc2af2f0591 e StatefulScreen.cpp a72b8665970d70045479c0df6fd1ff3647bf51c7. Input EVO daf652d02d85f8506eabd5181fd76c01b7821b23, Inter-SemiBold.ttf 47f8ab1d68144fc004b310d65d95180d502b449b nel gitlink UI. Le licenze sono annotate in THIRD_PARTY_NOTICES.md.

Versioni da header SDK [SDL2 PS5](https://github.com/ps5-payload-dev/SDL) 2.30.12 e [FreeType](https://freetype.org/license.html) 2.13.2. I riferimenti di origine dei port non provano il commit dei pacchetti binari. Identificazione con sha256sum su PacBrew v0.39.

| Archivio | SHA-256 |
|---|---|
| SDL2 | d4d501c7bf27f5e799e55b4a20ae47bb050439e70e83b9523ef8cfd2e6e70723 |
| freetype | 49ce46bbf653c1edab34d7a905ade453b1e7029eb7af01482bfd8a8fe0b03167 |
| iconv | 4d32ede7bc29e5087b4bd22ee1728f040b5d14e45a220d77ddbdc6f04b8e0f14 |
| png16 | 394d54a83d5e8c0e0ddd8cf3cb19b3dfb1bd988c6d90fd587642946555f648a3 |
| harfbuzz | 75cddfab6b0cd73418be512178435422d4d98f432fd60b8a21a7f5fad55858c1 |
| sqlite3 | 38662df0bc8403007bf08f89ef3e5394df3d8c7cdcdcf5d3f0325f25ebb40373 |
| z | 6838f30dd02e47e3fb46ed64b83f38a6067378428616edef38dee76935868d69 |
| bz2 | f4565fea22b334b64332b5b506feb68e929d80d40e911fa0df2b8b30e3f89e04 |

### D-020 — controller multimediale

Stessa revisione EVO. Blob `core/include/evo/services/PlaybackController.hpp` 41db9a7d7319a605f23600393bc95c5f1dda2637 e `core/src/services/PlaybackController.cpp` 568f2d4ce7efe0d102bf051edc0c1bbb21527a3d. Verifiche di identità in native/app/profile.py. Il test di collegamento parziale usa gli archivi già disponibili avformat, avcodec, swresample, avutil, swscale e dav1d. Nessuna nuova installazione. Si applicano gli avvisi di EVO e delle librerie interessate.

## D-021 — Moduli multimediali

Stessi pin di D-019/020. Compilati direttamente da projects/evoplayer i file media/src/evo_vdec_ffmpeg.c, evo_vdec_native.c (ramo senza modulo applicativo), evo_dovi.c, evo_audio_resample.c e pp/src/pp_audio_clock.c. Si richiede esplicitamente il backend FFmpeg. La presenza dei sorgenti non attesta accelerazione o supporto Dolby Vision. Per il target si riusano librerie del volume SDK, compresi dav1d, OpenSSL, libxml2, iconv, zlib, bzip2, lzma e zstd. Il primo link ha richiesto libxml2 per DASH anche con input locale.

Per i test Linux, native/host-media.sh prepara una cache separata da ffmpeg-7.1.1.tar.xz già presente nel volume evoplayer_ffmpeg_build, SHA-256 `733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1`. Build ridotta senza rete. L’abilitazione del decoder HEVC ha risolto il riferimento interno al supporto film grain. Il generatore lavfi e gli encoder MPEG-4/AAC restano sul computer di sviluppo. Nessuna dipendenza da FFmpeg installato sull’host o da servizi sulla LAN.

## D-023 — Solo Linux

OpenSSL CLI e libssl.so.3/libcrypto.so.3 della stessa immagine di sviluppo, versione CLI 3.0.13. Nessun nuovo runtime target. Gli header OpenSSL sono quelli del volume SDK come nella prova SHA-256. Nessun certificato trasferito dalla baseline.

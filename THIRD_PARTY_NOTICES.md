# Third-party notices

## Stato
Nessun sorgente, asset, binario o submodule di terze parti è stato copiato nella working tree principale in questa milestone. La build baseline EVO è stata eseguita solo in checkout temporanei esterni; non è una release del fork.

## Candidati esaminati
- EVO Player — GPL-3.0-or-later; checkout revision e94b9306f3a18f4aef6369e80f11644ea7f53992. Revisione dei notices di dipendenze/font/asset/submodule richiesta prima di riuso.
- VLC PS5 — licenza GPL-3.0 dichiarata nel README/ LICENSE al commit 7f104abb5a88dd675b60261769dc86d5dfb0a0d4; libVLC, FFmpeg e moduli statici hanno condizioni transitive da verificare.
- BFplayer — GPL-3.0-or-later; commit ad3bdc9d7742606913701dac035f29e2ab49b080. THIRD_PARTY_NOTICES elenca dipendenze vendorizzate, patch e origini del launcher.
- EVO ps5-homebrew-ui submodule — gitlink/checkout 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f; README dichiara GPL-3.0-or-later e LICENSE include il testo GPL versione 3. THIRD_PARTY_NOTICES recuperato; i termini di font, artwork e dipendenze transitive vanno verificati in base ai file effettivamente riutilizzati.
- PS5 Payload SDK/PacBrew/SDL/FFmpeg, RmlUi, SDL_kitchensink, ImGui, RADV/Vulkan, font, shader e artwork — licenze specifiche dipendono da versione, configurazione e file effettivamente copiati.

## Condizioni prima di integrare/distribuire
Per ogni file o libreria riutilizzata: registrare URL, commit/tag, copyright, licenza completa, patch locali, submodule, notices, asset e font; documentare modifiche e corrispondenti sorgenti. Valutare le conseguenze della GPL sulla distribuzione del lavoro combinato e non confondere la licenza del progetto con quella di FFmpeg o asset.

La baseline host ha compilato FFmpeg 7.1.1 minimal e incluso asset/font EVO nel pacchetto temporaneo; nessuna dipendenza è stata aggiunta o approvata per il packaging del fork. Questo registro è tecnico preliminare, non parere legale.

## Ambito delle verifiche di distribuzione

Per immagine exFAT e pacchetto FPKG vale lo stesso inventario di sorgenti, modifiche, licenze e risorse della build comune. Elencare anche le differenze introdotte dai singoli generatori. I riferimenti a ShadowMount Plus descrivono interoperabilità dichiarata. MkPFS è uno strumento esterno della baseline, non codice applicativo importato. L’autorizzazione alla riproduzione di un contenuto non implica permesso di scaricarlo, conservarlo offline o distribuirlo.

### Provenienza del primo confine nativo

- [EVO Player di sainsaji](https://github.com/sainsaji/EVO-PLAYER-PS5/tree/e94b9306f3a18f4aef6369e80f11644ea7f53992), © 2026 EVO Player contributors, derivato da ProsperoPlayer © 2025–2026 ProsperoPlayer contributors. GPL-3.0-or-later secondo COPYRIGHT.md, LICENSE e projects/evoplayer/NOTICE. Conservare gli avvisi, distinguere le modifiche e predisporre licenza e sorgenti corrispondenti per l’eventuale distribuzione del lavoro combinato.
- [UI di BlackBearReloaded](https://github.com/sainsaji/ps5-homebrew-ui/tree/47f4b9868c33264716b2e92922b0d2c9d0f2ab0f), © 2026, GPL-3.0-or-later. Inter, Montserrat e Noto hanno avvisi OFL, DejaVu ha il proprio testo. Consultare anche docs/proprietary.md di EVO per pesi, shader, librerie, loghi e certificati.
- Inventario FFmpeg in docs/DEPENDENCIES.md. Nessuna licenza del risultato combinato è dedotta dal valore di FFMPEG_LICENSE. Il checkout Home-Netflix originale non espone una licenza alla radice. La verifica di ridistribuzione rimane aperta.

La verifica C++ include gli header EVO direttamente dal checkout fissato, in sola lettura. Usa SQLite del sistema Linux per i test e l’archivio del volume SDK per il collegamento parziale e il successivo ELF diagnostico. La verifica SHA-256 usa libcrypto di OpenSSL 3, con [licenza Apache-2.0](https://openssl-library.org/source/license/index.html). Conservare la licenza e gli avvisi applicabili nel caso di una futura distribuzione. Versioni e dettagli in docs/DEPENDENCIES.md. I file nativi del fork non incorporano una copia dei sorgenti upstream. Nessun binario è preparato per la pubblicazione.

## Build applicativa locale D-019

Il profilo deriva parti di Application.cpp, ScreenManager.cpp e StatefulScreen.cpp di EVO e compila evo_input.c. Gli avvisi dei file derivati identificano il profilo modificato, EVO Player e ProsperoPlayer. GPL-3.0-or-later. Conservare licenza, avvisi e sorgenti corrispondenti prima della distribuzione. Inter SemiBold, Copyright (c) 2016 The Inter Project Authors, è incorporato invariato e accompagnato da Inter-LICENSE.txt (SIL OFL 1.1). SDL2, Copyright (C) 1997–2025 Sam Lantinga, licenza zlib. Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved. Per la scelta FTL consultare [FreeType](https://freetype.org/license.html). La distribuzione richiede ancora la verifica delle dipendenze statiche e degli obblighi di libiconv.

D-020 genera anche una variante di PlaybackController.hpp e PlaybackController.cpp, mantenendo provenienza e avvisi EVO, con un nome distinto e un riferimento esplicito a IApplication. Il controllo di collegamento con FFmpeg e dav1d è separato dall’app. La distribuzione dell’oggetto derivato e dei binari non è stata effettuata.

## Profilo software locale D-021

Il binario di sviluppo collega anche moduli EVO e ProsperoPlayer originali e le librerie FFmpeg 7.1.1 del profilo SDK con dipendenze statiche. Vedere docs/DEPENDENCIES.md per moduli, configurazioni e vincoli. Il filmato di test è generato con testsrc2 e sine. La verifica di licenze, avvisi, corrispondenza dei sorgenti e obblighi di ricollegamento resta necessaria prima di qualsiasi distribuzione.

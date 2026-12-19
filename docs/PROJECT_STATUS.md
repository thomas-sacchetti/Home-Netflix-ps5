# Stato progetto

Ultimo aggiornamento: 2026-12-19

## Stato corrente

- Fase 0, audit iniziale e documentazione: COMPLETATA.
- Fase 1 completata per la scelta della baseline. EVO è la base tecnologica del porting. Idoneità delle singole integrazioni e compatibilità hardware restano da verificare.
- Fase 2, build di riferimento EVO: COMPLETATA — BUILD VERIFIED per il commit e94b9306f3a18f4aef6369e80f11644ea7f53992; suite host 300/300 superata.
- Fase 3 BUILD VERIFIED per il perimetro di integrazione nativa del master. Modello, selezione, posizione di visione, spazio, stima, coda, lunghezza e SHA-256 del file riaperto HOST TESTED su dati sintetici. Quattro prove del nucleo superate. ELF diagnostico BUILD VERIFIED con SQLite, OpenSSL e adattatore compilato contro gli header EVO. D-019 produce Home-Netflix-PS5.elf con il ciclo EVO adattato e le prime tre viste. Cinque prove host passate. Il profilo iniziale D-019 era privo di player. Il checkpoint 724ef75 introduce la prima app. D-020 aggiunge la sessione con IPlaybackController, testata su host, e la prova separata del controller concreto. D-021 integra i servizi software EVO. HOST TESTED sul filmato sintetico, BUILD VERIFIED per l’ELF. La qualifica del prodotto rimane aperta. Restano da verificare accesso alle sorgenti autorizzate, dipendenze in esecuzione e verifica su hardware.
- D-011 e D-012 approvate dopo il master. Streaming diretto, download offline, storage interno/USB e due formati ufficiali exFAT e FPKG sono requisiti cumulativi. Vedere REQUIREMENTS.md, COMPATIBILITY.md e TESTING.md. Nessuna funzionalità acquisita per effetto della sola approvazione.
- D-022 dopo il checkpoint `a8c4797`. Due build a parità di ambiente con ELF e MP4 identici. Due pack exFAT identici, otto file riletti e confrontati. Artefatti locali in `.local/native/exfat.RsfsoO77/`, SHA-256 in BUILD.md. Nessun push. Avvio non qualificato. Vedere TESTING.md per i prerequisiti e la sequenza hardware.
- Dopo il checkpoint `77250b5`, D-023 HOST TESTED per TLS in memoria e primo frame a 16 384 byte su 600 771. La prova indipendente lascia invariati ELF ed exFAT e non attiva la rete in app.
- Dopo `a28b214`, D-024 verifica su host il trasferimento sintetico su TLS in memoria, la riapertura SQLite e il confronto integrale di 600 771 byte. Oggetto target separato. Artefatti in `.local/native/stream.JtlUCk5W/`. D-021 resta l’ultima app compilata. Nessuna operazione su console o ulteriore push.
- Dopo `493a9be`, D-025 HOST TESTED su sei stati in due dimensioni, inclusi errore del player e ritorno al focus. La regressione completa ha confermato il medesimo ELF di D-021. Test dispositivo, audio fisico, rete reale e pacchetto avviabile restano aperti.
- Verifica hardware PS5/FW 13.60: HARDWARE TEST PENDING.

## Stato Git e autorizzazioni

- Branch attiva: codex/ps5-phase0-audit, confermata dall'utente e da git branch --show-current.
- Remote: origin → https://github.com/thomas-sacchetti/Home-Netflix-ps5.git.
- Il riferimento origin/master era `91bcb49f58eb4ef32e83cd236c52a3a14051b3a0` durante l’audit. Alla ripresa, `git ls-remote --heads origin refs/heads/codex/ps5-phase0-audit refs/heads/master` ha restituito solo master a `dda7eb6bfe8599f079fb821c5bbeb40f13d1c5ea`. Il branch locale parte dal primo commit. Nessun merge.
- Checkpoint Fasi 0–2 `d9a4d0599b1eed1d001f99f77130a2713ac8952d`. Archivio `.local/` su D escluso da Git. Primo nucleo nativo `2d04cd6`. Sonda di spazio e ripresa `acb6459`. Coda SQLite `8610c2d`. Primo ELF diagnostico `b109956`. Verifica SHA-256 `de0db3a`.
- Il branch è stato creato dall’utente. Il sandbox può richiedere autorizzazione per operazioni su .git nonostante i permessi ereditati. Valutare ogni sessione.
- Configurazione effettiva letta in config.toml: network_access=true, sandbox_mode=workspace-write e approval_policy=on-request. GitHub ha risposto ai probe remoti quando è stata approvata la richiesta di rete; il probe nel sandbox standard aveva dato errore DNS/thread.
- L'utente ha riferito di aver aperto VS Code direttamente nella cartella del progetto; non è stato necessario modificare impostazioni di editor.
- Il 19 dicembre 2026 l’utente ha autorizzato esclusivamente il push dei sei commit da `d9a4d05` a `de0db3a`. Verificati 106 oggetti di contenuto su 39 percorsi, inclusi gli stati intermedi, e i messaggi dei sei commit. I due riscontri della scansione sono le esclusioni *.session e *.session-journal. Nessun segreto, binario, temporaneo o log rilevato negli oggetti da inviare. `.local/` ignorata.
- Eseguito `git -c push.followTags=false push --porcelain --recurse-submodules=no origin de0db3a4f65f50cc36ca61586c94dbb2b07239cd:refs/heads/codex/ps5-phase0-audit`. Subito dopo, `git ls-remote --heads origin refs/heads/codex/ps5-phase0-audit refs/heads/master` e `git rev-parse HEAD` concordavano su `de0db3a4f65f50cc36ca61586c94dbb2b07239cd` per il branch di sviluppo. `git rev-list --left-right --count HEAD...origin/codex/ps5-phase0-audit` ha restituito 0 e 0.
- Il nuovo README dell’utente su master è preservato, blob `f351fd0cdc2e99c10df0423b4f05c7e9a0bfc664`. Prima e dopo il push master puntava a `dda7eb6bfe8599f079fb821c5bbeb40f13d1c5ea`. Il branch di sviluppo contiene la versione del README dei sei commit. Preservare il testo dell’utente in una futura riconciliazione. Nessuna modifica alla descrizione GitHub, nessun merge, force push, deploy o rilascio. Ulteriori commit solo locali fino a nuova autorizzazione.

## Repository originale

Il checkout Home-Netflix resta un riferimento funzionale: backend Python/FastAPI, SQLite, frontend HTML/CSS/JavaScript e client webOS. Le route e i significati originali sono raccolti in FEATURE_MATRIX.md. Il backend non è stato riscritto e non è il runtime nativo proposto.

La fonte di ricerca originale è trattata come vincolo. L'integrazione nativa deve mantenere la stessa configurazione e semantica, ma rimane subordinata a autorizzazione e fattibilità tecnica; non è stata implementata né sostituita.

## Sorgenti community analizzati

GitHub access verificato con richieste git ls-remote (sola lettura) per repository originale, EVO, VLC e BFplayer. I checkout sorgente riusciti sono esterni al repository, sotto %TEMP%/hnps5-community-source-audit:

- EVO Player e94b9306f3a18f4aef6369e80f11644ea7f53992 (main; 2026-12-16).
- VLC PS5 7f104abb5a88dd675b60261769dc86d5dfb0a0d4 (main; 2026-11-10).
- BFplayer ad3bdc9d7742606913701dac035f29e2ab49b080 (main; 2026-07-31).
- Gitlink EVO ps5-homebrew-ui: checkout completato e verificato al commit 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f. README dichiara GPL-3.0-or-later; LICENSE contiene il testo GPL versione 3.

EVO è la baseline primaria host. BFplayer contribuisce un riferimento verificabile per SQLite e moduli scanner; non si fonde il suo decoder con EVO. VLC rimane confronto player/UI. Nessun repository o submodule è stato aggiunto alla working tree principale.

## Ambiente e build

- Windows PowerShell 5.1; Git 2.51.0; Python 3.14.3; Node.js presenti. Git Bash è presente in C:\Program Files\Git\bin\bash.exe, ma non nel PATH.
- Windows AMD64, Git 2.51.0 e Docker Desktop 4.103.0 sono riferiti dall'utente; alla ripresa il comando docker è disponibile in PowerShell. Il client WSL, Docker Engine 29.10.2 e Compose v5.8.1 sono stati verificati.
- WSL2 con Ubuntu-24.04 / Ubuntu 24.04.5 LTS e l'integrazione Docker Linux AMD64 funzionano dalla sessione tramite accesso autorizzato. Il comando WSL standard nel sandbox restituisce E_ACCESSDENIED; non è un'assenza del runtime.
- Prima del packaging erano liberi 22,123,954,176 byte su C: e 537,917,603,840 byte su D:. Il daemon Docker vede circa 16.3 GB RAM e la distro WSL circa 954 GiB liberi.
- Docker conserva i dati nell'area indicata dall'utente D:\docker\DockerDesktopWSL; nel daemon DockerRootDir è /var/lib/docker.
- Revisione EVO build docs: Ubuntu 24.04 container, Docker Desktop con WSL2, Clang/LLVM/LLD 18, PS5 Payload SDK v0.42, PacBrew v0.39, CMake 3.31.6, Ninja 1.12.1, Python 3.12.3, FFmpeg 7.1.1 minimal.
- Immagine EVO, health check SDK, FFmpeg 7.1.1 minimal, packaging .ffpfsc e suite host 300/300 sono completati. Dettagli, comandi, limiti e SHA-256 sono in BUILD_BASELINE_EVO.md.
- Nessun deploy o test hardware è stato eseguito; FW 13.60 resta HARDWARE TEST PENDING.

## Risultati realmente ottenuti in questa milestone

- docs/MASTER_PROMPT.md creato con copia byte-per-byte dell'allegato originale. SHA-256 allegato e copia: 1E5213081456B7142CDAFCA089B643F9E02F0EF50ED688451BCC3EC05C5D3ED5; 27 sezioni numerate.
- docs/REQUIREMENTS.md creato con requisiti identificati e criteri di accettazione.
- AGENTS.md reso obbligatorio per la consultazione del master, requisiti, roadmap, stato, decisioni e dipendenze.
- ROADMAP, DESIGN_SYSTEM, FEATURE_MATRIX, TESTING, ARCHITECTURE, BUILD, DEPENDENCIES, COMPATIBILITY, DECISIONS, KNOWN_ISSUES e THIRD_PARTY_NOTICES aggiornati per riflettere la revisione dei sorgenti e i limiti verificati.
- Sorgenti community ispezionati senza integrazione. Alcuni claim hardware restano upstream claim.
- Baseline EVO compilata e impacchettata; suite host eseguita. In Fase 3 è stato compilato separatamente un primo modulo del fork. Il nuovo profilo applicativo è documentato in BUILD.md. Verificati su host i percorsi Home, Continua a guardare e Download. I commit successivi a de0db3a sono solo locali, consultabili con `git log --oneline de0db3a..HEAD`.

## Prossimi passi e blocchi

1. Archivio locale Fasi 0–2 in `.local/baseline-e94b9306/`, 190 file ricontrollati. Immagine EVO autonoma in `.local/exfat-e94b9306/`, 179 file e 12 directory coincidenti con lo staging. Dettagli e hash in BUILD.md. Docker 29.10.2 riavviato, VHD Ubuntu su C e Docker su D. Prima delle copie circa 501 GiB disponibili su D.
2. Valutazione iniziale conclusa in EVO_AUDIT.md. D-013 definisce il limite di riuso. Inventario FFmpeg in DEPENDENCIES.md. Il registro contiene 82 ID univoci e tutti i 26 requisiti aggiunti hanno riferimenti nella matrice e nei test.
3. Riprendere in WSL con `bash native/verify.sh "$HOME/hnps5-phase2-EVO-baseline-local"`. Ultimi artefatti e log in `.local/native/build.WCOGg4XE/` su D, hash in BUILD.md. Home-Netflix-PS5.elf include la sessione. LibraryPlaybackController.o resta separato. D-021 usa una sola superficie e un controller locale. D-022 verifica il contenitore di sviluppo e documenta la prova hardware. D-024 valida riferimenti forniti dal chiamante. Prima di scegliere uno schema persistente verificare il contratto autorizzato per identità, variante e integrità. Per la prova indipendente usare il comando D-023 di BUILD.md. Il confronto SHA-256 su host ha rilevato un byte alterato a dimensione invariata. Per le prove reali servono un percorso di accesso autorizzato e supportato dalla fonte e una verifica separata su console. Licenze di distribuzione ancora da chiudere.
4. Hardware 13.60, DualSense, rete, codec, storage persistente, prestazioni e formato installabile richiedono prove specifiche; nessuna verifica hardware è attualmente in corso.

## Registro storico della pausa del 19 dicembre 2026

- Verificati nuovamente branch `codex/ps5-phase0-audit`, remote `origin` e assenza di modifiche staged o tracciate. Restano file documentali non tracciati (`AGENTS.md`, `THIRD_PARTY_NOTICES.md`, `docs/`); non è stato creato un commit.
- Ricontrollate nei checkout le revisioni EVO `e94b9306f3a18f4aef6369e80f11644ea7f53992`, UI `47f4b9868c33264716b2e92922b0d2c9d0f2ab0f`, VLC `7f104abb5a88dd675b60261769dc86d5dfb0a0d4` e BFplayer `ad3bdc9d7742606913701dac035f29e2ab49b080`. È una verifica delle revisioni sorgente, non una nuova build.
- WSL2 Ubuntu 24.04 e Docker sono accessibili con esecuzione autorizzata; Docker Engine verificato 29.10.2. Spazio rilevato: circa 19,7 GiB liberi su C: e 501 GiB su D:. Il disco virtuale della distribuzione Ubuntu risulta sotto il profilo WSL su C:; il disco Docker configurato dall'utente resta su D:.
- Il controllo dei log ha trovato credenziali di test già mascherate (`***`); non sono stati rilevati valori di credenziali non mascherati nel controllo eseguito.
- In questa sessione non sono stati modificati sorgenti applicativi né avviate build/test. L'unico intervento è questo aggiornamento di continuità in `PROJECT_STATUS.md`, `ROADMAP.md` e `KNOWN_ISSUES.md`. Non è in corso alcun processo; la richiesta dell'utente ha sospeso la validazione e il codice community non è stato integrato.
- Alla pausa restavano da completare archivio, controllo documenti e commit. Per gli esiti successivi vedere la sezione precedente.

## Problemi aperti

- La baseline host EVO è BUILD VERIFIED, ma non è stata eseguita su PS5. La documentazione 13.60 resta UPSTREAM CLAIM; la health check SDK ha verificato la tabella 12.70, non 13.60.
- Le operazioni su bind mount Windows falliscono quando tar/cp -a devono preservare timestamp. Il percorso riuscito ha usato una copia del commit esatto su filesystem WSL ext4 e UID container 1000.
- Il volume Docker evoplayer_ps5_sdk ora contiene FFmpeg 7.1.1 minimal che ha sostituito il FFmpeg 7.0.1 preinstallato da PacBrew; i volumi non sono stati eliminati.
- La build omette BrowserPS5/Web perché assets/bps5 non è presente nel checkout; il log suggerisce uno strumento upstream per recuperarlo, non eseguito in questa milestone.
- FPKG non dimostrato: verificati su host .ffpfsc e immagine .exfat separata via MkPFS; l'opzione .pkg non è stata eseguita.
- EVO persiste recenti e preferiti in file testo. Il nuovo store SQLite è limitato a posizione, stato di fine e lavori pendenti. Resta da qualificare il runtime target.
- Compatibilità della fonte di catalogo, runtime per Playwright/Chromium/yt-dlp e autorizzazione dei flussi non stabiliti.
- Build originaria Docker Python non è la build PS5 nativa.
- Le licenze principali EVO e UI sono state verificate come GPL-3.0-or-later, ma la review transitive di librerie, font, asset e obblighi di distribuzione resta aperta.

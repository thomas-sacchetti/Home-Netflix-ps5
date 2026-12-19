# Stato di compatibilità

## Firmware e applicazione

- EVO Player e94b9306f3a18f4aef6369e80f11644ea7f53992: baseline host BUILD VERIFIED con SDK v0.42; il progetto documenta FW 13.60 e riporta una propria prova su PS5 Pro 13.60, entrambi UPSTREAM CLAIM.
- In questa sessione l'SDK smoke test ha individuato la tabella firmware 12.70 (0x12700000), mentre l'ispezione del signer mostra firmware version 0x0. Nessuno dei due risultati dimostra l'avvio di questa immagine su FW 13.60. La verifica resta HARDWARE TEST PENDING.
- VLC PS5 7f104abb5a88dd675b60261769dc86d5dfb0a0d4: non è stata trovata una matrice firmware 13.60 specifica nella documentazione esaminata.
- BFplayer ad3bdc9d7742606913701dac035f29e2ab49b080: la build/script target PS5 è presente, ma nessuna compatibilità 13.60 è stata stabilita in questa analisi.
- ps5link-sdk indica test firmware 9.00; questo non prova 13.60. PS5Dev/PS5SDK si descrive WIP e non è scelto come SDK per l'app.
- Firmware 13.60 e ambiente homebrew sono requisiti target dell'utente; la loro verifica sulla console è HARDWARE TEST PENDING.

## Formati video e prestazioni

- EVO documenta FFmpeg 7.1.1 minimal, moduli decoder nativi e percorsi FFmpeg; VLC README elenca numerosi codec e afferma decodifica hardware per specifici formati; BFplayer README dichiara FFmpeg 7.0.1/SDL e software decoding. Queste sono evidenze upstream o source-level, non garanzie per la build Home-Netflix.
- La build FFmpeg 7.1.1 minimal ha compilato 436 componenti, inclusi H.264, HEVC, VP9, AAC, AC-3, E-AC-3 e libdav1d. La configurazione è BUILD VERIFIED, ma nessun file è stato riprodotto.
- Testare per container, codec, profilo, profondità colore, risoluzione, tracce, subtitle, storage e seek. AV1, MP4, MKV e HDR e ogni prestazione reale restano da misurare sulla build e console target.
- La build EVO mette a disposizione anche librerie di rete/FFmpeg; questo non dimostra l'accessibilità diretta a tutte le fonti o le condizioni di sandbox/storage.
- Il backend originale salva file con estensione mp4; il codec/profilo effettivo non è stato misurato.

## UI, controller e memoria

- Codice di input è presente nei tree EVO/VLC/BFplayer (SOURCE VERIFIED), ma mapping, focus, haptics, latenza e tutte le schermate devono essere testati sulla build e console target.
- Nessuna misura di RAM, FPS, avvio o playback prolungato è stata fatta per Home-Netflix-PS5.
- File API, filesystem persistente e accesso a storage dipendono dalla base e dai permessi effettivi dell'app nell'ambiente utente; non sono assunti dal solo codice host.

## Build e packaging

- Percorso Windows di EVO usa WSL2 e Docker Desktop. In questa sessione sono stati verificati container, SDK, FFmpeg e build package al commit fissato; il record è in BUILD_BASELINE_EVO.md.
- Il build ha prodotto PPSA99039.ffpfsc tramite MkPFS e un'immagine interna .exfat. Non è stato prodotto FPKG; l'opzione .pkg non è stata eseguita e non è stata equiparata a FPKG.
- VLC genera directory titolo con eboot e risorse; BFplayer produce ELF standalone. Nessuno di questi formati viene equiparato a FPKG senza una prova specifica.
- La suite host EVO ha superato 300/300 test. L'installazione e il playback su hardware non sono stati eseguiti.

## Fattibilità anticipata di D-011

SOURCE VERIFIED su Home-Netflix `91bcb49f58eb4ef32e83cd236c52a3a14051b3a0` e su EVO `e94b9306f3a18f4aef6369e80f11644ea7f53992`. I numeri di riga si riferiscono a questi checkout.

| Percorso | Evidenza | Condizione per procedere |
|---|---|---|
| Catalogo e autorizzazioni | Originale `backend/scripts/urlgetter.py` 23–26, 70–93 e `search.py` 30–59. Telethon, configurazione, richieste e ID composto serie-episodio. `backend/main.py` 221–344 legge file locali per il telefono. | Nessun contratto remoto di streaming autorizzato deducibile dal QR. Confermare disponibilità di sessione, sorgente e permessi distinti senza cambiare catalogo. |
| Streaming diretto | EVO `projects/evoplayer/core/include/evo/interfaces/IPlaybackController.hpp` 56–93, 144–186 separa URL, titolo, provider e ID e prevede varianti e tracce. `media/src/evo_stream_io.c` 225–277, 482–596 sotto lo stesso progetto gestisce timeout, riconnessione, apertura e manifest. | Percorso tecnico plausibile. Provare buffer, seek, scadenza, tracce, perdita rete e ripresa su media autorizzati. Nessun test del catalogo reale. |
| Sicurezza della sessione | EVO `addons/src/evo_net.c` 476, 540–551, 1142–1157 prevede casi senza verifica della catena e omette il controllo temporale. `media/src/evo_stream_io.c` 232–238 usa intestazioni globali. | Non usare queste impostazioni per richieste autenticate. Verificare CA, host, date, isolamento fra richieste, redirect e segmenti anche nel percorso FFmpeg. Nessuna credenziale reale nei test preliminari. |
| Download e recupero | Originale `backend/main.py` 78–89 accoda anche stagioni. `backend/scripts/download.py` 71–109, 121–129 aggiorna percentuale fino a 99, poi 100 o rimuove il record in errore. `backend/db.py` 53–74 conserva stato e progresso. | La coda SQLite è HOST TESTED con chiusura e riapertura del database. Verificati lunghezza e SHA-256 su file sintetici riaperti in Linux. Nessun digest del provider accertato. Recupero completo e continuità tra formati UNVERIFIED. Playwright/Chromium, yt-dlp e Telethon restano senza prova target. FFmpeg minimal disabilita muxer ed encoder per impostazione iniziale (`scripts/build-ffmpeg.sh` 321–351). Verificare prima la disponibilità di un file completo consentito o il muxer necessario per tracce separate. |
| Interno e USB | EVO `src/evo_data_path.c` 33–56, 83–91 usa la propria directory dati. `core/src/services/FileSystemBrowser.cpp` 48–53, 140 indica unità USB. `FileTransferService.cpp` 253, 770–774 tenta rinomina. Lo shim WebKit `src/evo_webkit_shims.c` 348–354 restituisce ENOSYS per statvfs. | Esplorazione e scrittura sono capacità distinte. Identificare API reale per spazio libero e limiti dei file, misurare ogni destinazione su console. Lo shim non stabilisce un limite generale del sistema. |

## Formati e ShadowMount Plus

La [tabella dei formati di ShadowMount Plus](https://github.com/drakmor/ShadowMountPlus#readme) distingue immagine exFAT, contenitore compresso con immagine interna e immagine UFS2 denominata `.ffpkg`. Indica unità di allocazione di 64 KiB per exFAT e segnala il possibile costo della compressione. La preferenza generale upstream per UFS2 non determina l’ordine di rilascio del progetto. [MkPFS](https://github.com/PSBrew/MkPFS#readme) distingue la produzione exFAT autonoma da quella con involucro compresso. Riferimenti pubblici consultati il 19 dicembre 2026, soggetti a variazioni. Revisione locale e comandi in BUILD.md.

| Formato | UPSTREAM CLAIM | Generazione locale | Struttura | Prova PS5 | Specifica FW 13.60 |
|---|---|---|---|---|---|
| Immagine .exfat autonoma | ShadowMount Plus elenca exFAT. MkPFS documenta la creazione. | BUILD VERIFIED per il solo staging EVO | HOST TESTED con MkPFS e confronto di 179 file, vedere BUILD.md | UNVERIFIED | UNVERIFIED |
| Pacchetto FPKG | EVO descrive un percorso .pkg e una propria prova su PS5 Pro 13.60 con ShadowMount (`docs/build/packaging.md` 14–18). La tabella di ShadowMount Plus non equivale a una certificazione del pacchetto. | Nessun pacchetto generato | UNVERIFIED | UNVERIFIED | UNVERIFIED per le nostre build |
| FFPFSC di sviluppo | ShadowMount Plus elenca contenitori compressi. | BUILD VERIFIED per la sola baseline EVO | exFAT interna riportata da MkPFS | UNVERIFIED | UNVERIFIED |
| ELF di sviluppo | Intermedio della build EVO | BUILD VERIFIED per EVO | Dimensione e hash in BUILD_BASELINE_EVO.md | UNVERIFIED | UNVERIFIED |

Non dedurre il supporto di un pacchetto FPKG dall’estensione `.ffpkg`, dalla presenza di una `.pkg` o da un avvio di terzi. Registrare esatta versione di ShadowMount Plus e condizioni della prova quando disponibili. L’accesso condiviso ai dati e la persistenza dopo aggiornamento restano UNVERIFIED per entrambi i target.

La prova exFAT separata usa lo stesso staging verificato della baseline, senza modifiche a EVO. Il profilo compilato e i muxer esclusi sono registrati in DEPENDENCIES.md. Nessun risultato è trasferito automaticamente al futuro eseguibile Home Netflix.

### Spazio, ripresa e streaming

- SOURCE VERIFIED. BFplayer `ad3bdc9`, src/core/diagnostics.cpp 224–237 usa statvfs. Nel nostro SDK la dichiarazione di statvfs è presente ma il simbolo non è stato trovato nella libc.a controllata. L’alternativa statfs è dichiarata in target/include/sys/mount.h 70–78, 246 e 947 e definita in target/lib/libc.a. Il controllo diretto con llvm-nm del file intermedio libc-b.raw.elf della baseline non è stato conclusivo per errore sulla tabella delle sezioni. La lista pie-imports.txt non documenta statfs. Non dedurre disponibilità o impossibilità nell’app.
- BUILD VERIFIED per la sonda statfs, SQLite e OpenSSL nell’ELF diagnostico separato. HOST TESTED per il percorso Linux statvfs e la simulazione di recupero con risposte a intervalli. Nessuna prova su un’unità PS5, di scrittura prolungata, di download autenticato o di passaggio da una modalità di visione all’altra.
- Il registro della suite EVO test-suite.log 2878–2880 documenta casi HLS per composizione URL, varianti e bitrate. I casi non decodificano uno stream Home Netflix. La convalida anticipata del player si ferma al contratto e agli indicatori compilati finché manca una sorgente di prova utilizzabile in modo autorizzato nel runtime del player.

## Profilo applicativo D-019

BUILD VERIFIED per l’ELF del fork. SDL2 contiene SDL_ps5video.c.o. La prova host usa direttamente il canvas e non dimostra l’apertura della superficie SDL su console. Il link richiede dieci moduli dinamici, elencati in app-info.txt. I riferimenti a tastiera, IME, rete e audio non certificano la disponibilità delle funzioni. Compatibilità firmware 13.60, DualSense, 4K, riproduzione, installazione e formati del fork UNVERIFIED.

### D-020 — verifica di collegamento

L’oggetto del controller originale non può essere trattato come componente autonomo. La variante con dipendenza esplicita da IApplication elimina il riferimento all’istanza globale. Il link parziale non dimostra disponibilità dei moduli o dei servizi in esecuzione. Prima di combinare le superfici di SDL e del player verificare proprietario di VideoOut, sincronizzazione dei buffer, cambio di risoluzione e ordine di rilascio. Nessun supporto codec è dedotto dal solo collegamento di FFmpeg.

## D-021 — Riscontro nell’ELF

BUILD VERIFIED per ff_mov_demuxer, ff_mpeg4_decoder, ff_aac_decoder, SDL_QueueAudio e clock EVO. ff_https_protocol, ff_tls_protocol, ff_hls_demuxer, ff_dash_demuxer, SSL_CTX_set_verify e SSL_set1_host sono presenti. Nessun URL remoto passa al player di prova. Restano da verificare orologio, CA attendibili, hostname, catena, scadenze, timeout e redirect con fixture autorizzate prima di collegare la fonte. Nessuna conferma di mux MP4 per i download segmentati.

## D-022 — Confine di compatibilità

BUILD VERIFIED per il solo contenitore di sviluppo exFAT, completo rispetto allo staging D-022. UNVERIFIED per caricamento, mappatura su /app0, ShadowMount Plus, uscita audio/video, DualSense e firmware 13.60. Nessun FPKG generato. Da risolvere sul runtime i dieci import dell’ELF elencati in manifest.json, compresi libkernel_web e i moduli Sce per libc, input, video, audio, rete, tastiera, IME e servizi utente/sistema. La disponibilità degli stub al link non prova il caricamento.

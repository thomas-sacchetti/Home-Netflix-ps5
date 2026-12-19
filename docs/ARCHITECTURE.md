# Architettura proposta

## Stato e principio

Home-Netflix-PS5 deve diventare una singola applicazione nativa e autonoma per le funzioni locali. Il backend Python/FastAPI originale resta intatto come riferimento funzionale; non è il runtime PS5 e non viene riscritto durante la selezione della base.

La rete del catalogo è separata dai servizi locali: l'applicazione deve continuare a mostrare/riprodurre contenuti locali senza PC, NAS o server locale, mentre ricerca e acquisizione remota richiedono connettività e integrazione autorizzata. Non si introduce un backend remoto obbligatorio e non si cambia la fonte configurata.

## Base del porting

**EVO Player è la baseline primaria non modificata ed è BUILD VERIFIED in ambiente host.** La scelta è motivata da:

- App PS5 nativa C/C++ con UI e input controller già dentro il progetto.
- Percorso media già integrato: FFmpeg, librerie native e moduli di decoder PS5.
- Commit documentato come progetto target 13.60 e toolchain riproducibile descritta.
- Meno lavoro per stabilire se un player PS5 nativo può essere mantenuto come base unica.

EVO è la base tecnologica indicata dall’utente per il porting. Restano da verificare l’integrazione applicativa, le licenze transitive, la memoria e il funzionamento su console. La baseline è soltanto una prova di build.

## Confronto dai sorgenti esaminati

| Area | EVO Player | VLC PS5 | BFplayer | Impatto |
|---|---|---|---|---|
| Forma | App nativa multi-modulo C/C++; Makefile app C++17/C11, UI/controller e player nella stessa app | App nativa C/C++ custom attorno a libVLC 3.0.24; main, UI e platform shim | App nativa C++20/SDL2 e FFmpeg; un target di test separa bfplayer_core statico | EVO è la baseline più diretta; gli altri sono app complete, non librerie player drop-in |
| Renderer/UI | SDL2 e due percorsi UI nel sorgente, fra cui RmlUi e UI-kit PS5 tramite git submodule | Vulkan/RADV e Dear ImGui, UI custom controller-first | SDL2 con UI e schermate in main/src/ui; controlli via SDL | Nessun renderer va fuso automaticamente. Restare nella UI della base selezionata |
| Controller | scePadReadState passa al modulo evo_input.c, mappa D-pad/azioni e curva di repeat | platform_ps5.c legge input PS5 e platform.h dichiara mapping DualSense | SDL controller events mappati a menu e player | Codice già presente ma va testato con build console Home-Netflix |
| Player | FFmpeg più decoder/integrazioni PS5; codice specifico console e percorso fallback | libVLC 3.0.24, plugin statici e modulo PS5 per decoder; dipendenze/patch numerose | FFmpeg 7.0.1 + SDL_kitchensink/libass; README dichiara decoding software | Preferire EVO per baseline; VLC come confronto; BFplayer non è scelta decoder primaria senza prove |
| Libreria/storage | Browser locale, favorites/recent; file evo_recent.txt/evo_favorites.txt; SQLite non trovato nel player esaminato | Library, playlists, resume/favorites/bookmarks; persistenza .txt | Scanner e DB SQLite con schema versionato, resume/favorites/settings e test host | Se EVO è scelto, definire e aggiungere database locale; valutare il confine dati di BFplayer |
| Rete | Moduli/add-on e librerie di rete presenti, oltre alle fonti locali | libVLC e moduli per rete; README descrive SMB/DLNA/HTTP/HLS/DASH | DLNA e URI/protocolli documentati; SMB diretto non linkato nel README | Nessuno dimostra il supporto alla fonte originale Home-Netflix |
| Build | Windows + Docker Desktop/WSL2 documentati; Ubuntu 24.04 container, SDK e toolchain pin-nati | Build Linux con PS5_Vulkan/RADV, VLC/FFmpeg patchati; dipendenze da reperire e compilare | Script PowerShell build.ps1; SDK PS5 + PacBrew v0.37; C++20 e SDL/FFmpeg | EVO ha il percorso più riproducibile sulla macchina Windows, una volta predisposto Docker |
| Output | .ffpfsc; documentazione descrive anche output .pkg opzionale | Directory titolo PPSA85300 con eboot.bin e risorse | bfplayer-standalone.elf e bundle standalone | Nessuno dei nomi prova da solo compatibilità FPKG |
| Licenza | GPL-3.0-or-later; avvisi di dipendenze/asset da verificare | PS5 port GPL-3.0 secondo README; VLC e terze parti hanno termini propri | GPL-3.0-or-later + notices di componenti vendorizzati | Ogni riuso richiede notice, sorgenti e licenze transitive prima della distribuzione |

Dettagli di revisioni, source tree, toolchain e licenze: docs/DEPENDENCIES.md. Capacità upstream non verificate sulla console sono elencate in docs/COMPATIBILITY.md.

## Architettura target dopo la baseline

Schema logico:

UI nativa TV-first + focus DualSense
→ Application Core (schermate e stato)
→ Metadata Adapter / Media Library / Player
→ database locale, filesystem e cache.

CatalogProvider usa Network Manager per la fonte originale autorizzata, quindi restituisce risultati al Metadata Adapter. Transfer Manager gestisce operazioni di acquisizione separate. Logging/error recovery è condiviso e non deve bloccare il thread grafico.

Il diagramma è una separazione logica, non una dichiarazione che questi moduli esistano già nel fork. La struttura di directory e i thread devono seguire EVO dopo baseline, evitando livelli astratti non necessari.

### Confini dei moduli

1. **UI/Application Core:** temi, schermate, focus, stato loading/error/empty e routing.
2. **Input Manager:** riusare i mapping/controller loop della base; ogni schermata deve avere percorso DualSense completo.
3. **Metadata Adapter:** mantiene i campi originali id, title, type, path, cover, status, season_count, progress, series_title, season, episode_n; preserva ID episodici e ordinamento.
4. **CatalogProvider/Search:** mantiene fonte/configurazione originale; solo API e metodi autorizzati. UI e libreria non conoscono dettagli HTTP/scraping.
5. **Transfer/Acquisition:** stati, coda, progressi ed error handling separati. La portabilità di Playwright/Chromium, yt-dlp e FFmpeg originale non è assunta.
6. **Media Library/Storage:** file locali, scanner, artwork cache, spazio e path safety.
7. **Database Manager:** SQLite locale da valutare/integrare, con migrazioni esplicite; EVO attualmente usa file di stato testuali per recent/favorites, non il database originale.
8. **Playback Controller:** interfaccia sottile verso il player nativo già integrato; niente secondo decoder stack.
9. **Network, Settings, Logging, Error Handling:** servizi non bloccanti con timeout e log privi di segreti.
10. **Platform/Build:** API filesystem/input e package legati alla base e all'ambiente effettivamente verificati.

## Integrazione progressiva proposta

1. Baseline EVO host completata. Validare i confini di riuso e le dipendenze critiche prima delle schermate, predisporre una prova hardware separata.
2. Definire prototipo visuale utilizzando il renderer/focus già presente in EVO; non sostituire l'intero UI stack prima di averlo compilato.
3. Aggiungere schema SQLite locale conservando metadata originali. BFplayer library_database.cpp è riferimento concreto, non dipendenza scelta.
4. Integrare libreria e viste Home-Netflix con model adapter; mantenere file/player EVO.
5. Portare funzioni autorizzate del catalogo in provider isolato. Nessun fallback di fonte o extractor nuovo.
6. Aggiungere download/trasferimento solo dopo test di rete, diritti, librerie e persistenza.
7. Misurare player e memoria; confrontare un build VLC soltanto se EVO non supera gate di stabilità/codec/UI.

## Gate e decisioni aperte

- **Baseline:** esatto commit EVO, submodule e toolchain compili.
- **13.60:** evidenza di run sulla console target per la build Home-Netflix.
- **Database:** SQLite portabile/integrabile con le librerie PS5 della revisione scelta.
- **UI:** submodule EVO effettivamente disponibile; misurare percorso RmlUi/native e portabilità degli asset.
- **Catalogo:** autorizzazione e percorso tecnico compatibile con le istruzioni; non assumere un runtime Python/Chromium.
- **Package** — D-012 richiede percorsi indipendenti per immagine exFAT e FPKG da una build comune.
- **Licenze:** verificare full notices/asset/font e gli obblighi GPL del deliverable.

## Flussi obbligatori di D-011

Disegno di destinazione. Ogni riga definisce responsabilità interne e non introduce endpoint remoti.

| Componente | Dati e responsabilità |
|---|---|
| Provider catalogo | Conserva fonte, ricerca, ID, stagioni ed episodi originali. Dichiara capacità documentate per singola operazione. |
| Gestione sorgenti autorizzate | Risolve la scelta esplicita o automatica. Per la rete controlla permessi, scadenza, TLS e reindirizzamenti anche per segmenti e tracce. URL temporanei e intestazioni restano nella sessione. |
| Player EVO | Riceve la sorgente corrente e la posizione. Buffer limitato, eventi di attesa ed errore, seek, qualità, audio e sottotitoli secondo capacità. Nessun download integrale preliminare. |
| Gestore download | Espande stagioni nell’ordine originale e deduplica per tipo e ID. Gestisce coda, trasferimento asincrono, stime, comandi consentiti, verifica e recupero. Non dipende dalla vita del player. |
| Storage | Identifica il volume e un percorso relativo confinato. Verifica spazio, permessi, presenza e sostituzione del supporto. Tiene separati file parziali e copie valide. |
| SQLite e metadati | Preserva i campi di META-001. Memorizza a parte lavori, copia e volume, verifica, lista e posizione di visione per tipo e ID originale. Migrazioni versionate. |
| Libreria | Indicizza le copie convalidate, riconcilia volume e record, espone disponibilità, gestione, preferiti e cronologia senza rete. |
| UI e input | Ricevono azioni permesse e stati. Dettagli, Download, Libreria e player condividono la stessa decisione. Nessuna credenziale nella vista. |

1. **Riproduzione.** Per Riproduci o Continua a guardare interrogare prima la libreria. La copia deve essere presente, completa, integra, compatibile e utilizzabile offline. Avviarla senza consultare la rete. Se manca, proporre solo modalità consentite. Una scelta esplicita di streaming rimane possibile con copia presente. Un errore offline non avvia traffico.
2. **Continuità.** Usare lo stesso punto di ripresa per film o episodio attraverso cambi di modalità, percorso e pacchetto. Conservare posizione temporale, durata se nota e stato visto separati da `films.progress`. Verificare che la versione del contenuto e la timeline coincidano prima di un seek. Non usare URL o nome del file come chiave.
3. **Download.** Coda → scrittura temporanea → verifica → pubblicazione della copia → disponibile. Perdita rete, spazio insufficiente, supporto assente e pausa hanno stati recuperabili. Dopo un riavvio controllare il file effettivo, l’identità della risorsa e la validità della sessione. Accodare byte soltanto con intervallo e versione confermati. Per HLS verificare segmenti e tracce, servono un formato locale compatibile e le relative autorizzazioni.
4. **Persistenza.** Controllare spazio anche per eventuale assemblaggio e lavori concorrenti. Pubblicare sullo stesso volume solo dopo chiusura e verifica, con rinomina sicura ove disponibile. Riconciliare al riavvio anche l’interruzione tra rinomina e scrittura del DB. Eliminazione confermata limitata alla copia selezionata. Conservare le altre copie e i dati di visione.

## Confine di distribuzione di D-012

Sorgenti e risorse comuni → compilazione → albero applicativo con manifest e hash → generatori separati exFAT e FPKG. Registrare ELF e FFPFSC di diagnosi quando presenti. Nessun ramo funzionale per formato. Separare volume dei media, configurazione e database dall’albero sostituibile. Identità e accesso ai dati vanno provati per ciascun formato. Evitare scrittori concorrenti incompatibili. Prima di una migrazione preservare una copia recuperabile, rifiutare versioni più recenti non leggibili. Se gli spazi sono isolati, provare un trasferimento supportato e rendere esplicito il limite. Il filesystem dell’immagine non determina i permessi di scrittura dei media.

## Primo modulo nativo di Fase 3

`native/media.hpp` mantiene gli undici campi, con tipo e ID raggruppati in MediaKey. Il tipo originale `tv` richiede la selezione degli episodi. `availability` prende fatti locali e permessi forniti dal chiamante. Restituisce capacità senza indirizzi. RequestStream è una richiesta di risoluzione, non un accesso di rete. Una copia locale deve corrispondere a identità, nome e volume già verificati. Il controllo lessicale sul percorso non risolve symlink né verifica fisicamente il file.

`native/evo_playback.cpp` prepara evo::PlaybackSource solo per una copia accettata. playLocal converte da millisecondi a secondi e invoca IPlaybackController::startPlaybackSource. D-020 collega al ciclo la sessione tramite interfaccia. Resta aperto il collegamento al controller concreto. `native/watch_store.cpp` usa una connessione SQLite locale presa in prestito. La tabella hn_watch_v1 associa posizione, durata e stato di fine alla chiave (type,id). L’upsert consente anche il seek indietro. Nessun URL, token o dato di trasferimento nella tabella. Non apre né modifica il DB Python.

### Trasferimenti di file diretti

`native/transfer.cpp` calcola stime sull’intervallo misurato e riserva logica per altri lavori e assemblaggio. Prima di ogni scrittura va acquisita una nuova misura e va serializzato l’aggiornamento delle prenotazioni. Per una ripresa servono permesso corrente di download sullo stesso contenuto, stesso volume, lunghezza effettiva coincidente con il checkpoint, risposta parziale coerente, rappresentazione non ricodificata e validatore forte invariato. Un esito diverso da Append non consente di scrivere in coda al file. Servono ancora identificazione stabile della variante, verifica dei byte precedenti, autenticazione e parser HTTP nel chiamante. Il controllo non interpreta segmenti HLS.

`native/storage_posix.cpp` è una sonda indipendente. La build host usa statvfs, quella SDK statfs. Nessun volume viene abilitato dalla sola compilazione. Verificare in seguito le API effettivamente collegate dal runtime di EVO.

### Coda locale dei lavori

`native/download_queue.cpp` usa una connessione SQLite fornita dal chiamante. La tabella `hn_pending_v1` registra sequenza, tipo e ID originali, volume, ETag forte, byte confermati e dimensione totale. I valori iniziali sono zero e il validatore è vuoto. La chiave unica è (type,id). Gli episodi devono arrivare già ordinati e identificati dal provider. All’inserimento vengono verificati i permessi forniti e la richiesta è atomica. Non si persistono URL o credenziali.

Il gestore dello storage dovrà confermare i byte scritti durevolmente prima di registrare il checkpoint. Rileggere la coda in ordine all’avvio e verificare volume, file, variante e permessi correnti prima di usare le regole di ripresa. Un record malformato interrompe la lettura senza restituire un elenco parziale. Un checkpoint al 100% richiede ancora verifica di integrità e finalizzazione.

### Controllo del file dopo la riapertura

`inspectPartial` usa fstat su un descrittore già aperto dal gestore dello storage. Il chiamante deve confermare percorso confinato, identità del contenuto e del volume, accesso in lettura ed esclusione di scritture concorrenti. Il controllo segnala volume errato, descrittore inutilizzabile, file non regolare, dati incoerenti o file vuoto. Un parziale di lunghezza coerente richiede riconvalida della risorsa e dei byte, un file della dimensione attesa passa alla verifica di integrità. Nessuno di questi esiti abilita da solo riproduzione, scrittura o cancellazione.

`native/integrity.cpp` confronta i byte confermati con un riferimento SHA-256 fornito dal chiamante. Il controllo va eseguito fuori dal thread grafico con pread su blocchi di 32 KiB e descrittore stabile. L’operazione è sincrona, il collegamento al gestore dei lavori è futuro. Il riferimento deve corrispondere a contenuto, versione, variante, volume e numero di byte. Un digest del prefisso non vale per il file completo. Un riferimento locale può rilevare modifiche successive, senza certificare la provenienza del contenuto. Nessuna ipotesi che la fonte restituisca un digest. ETag e SHA-256 hanno ruoli diversi.

## Primo ciclo applicativo del fork (D-019)

La verifica di D-013 ha portato al profilo di sviluppo in native/app. Il checkout di EVO resta intatto. profile.py controlla i blob, poi genera sotto /tmp/hn le sole parti usate. I file derivati restano nel container. Application.cpp fornisce macchina a stati, avvio dei servizi, ciclo, invio input, update, render e guardia di arresto. ScreenManager.cpp fornisce registrazione, storia e ritorno. StatefulScreen.cpp governa entrata e uscita. La barra di navigazione originale dipende da servizi non registrati ed è esclusa da questo profilo. La selezione delle sezioni e la presentazione sono locali.

Il programma inizializza piattaforma e canvas, legge una transazione SQLite e registra MainMenu, RecentFiles e Download (ID interno 100). L’input EVO alimenta il router, il disegno avviene su richiesta e lo spegnimento rilascia schermi, DB, superficie e font. La piattaforma host inietta eventi deterministici. Su target ps5.cpp usa l’ABI pad dichiarata da EVO e presenta una superficie SDL2. Percorso di sviluppo per il DB solo se la directory applicativa è accessibile in scrittura, `/download0/home-netflix-v1.sqlite3`. In assenza della directory è indicata la memoria temporanea. Un archivio illeggibile mostra un errore. Storage persistente e isolamento tra installazioni restano da verificare.

Le liste sono foto dello stato all’avvio, massimo 512 elementi per elenco e cinque righe per pagina. La posizione di visione è distinta dai byte dei lavori. Mancano ancora ordinamento per ultimo accesso, metadati editoriali, aggiornamento durante i trasferimenti e scansione dei file. Il profilo compilato non avvia il controller multimediale, i provider o i servizi web di EVO. Il contratto IPlaybackController e il modulo evo_playback restano il punto d’integrazione per la riproduzione asincrona. Non dedurre la presenza del decoder dal collegamento di SDL2.

## Sessione e isolamento del controller (D-020)

La piattaforma mantiene il possesso dell’eventuale IPlaybackController. Un futuro worker potrà invocare hn::resumeLocal con connessione SQLite dedicata dopo la verifica della copia locale. La funzione legge la posizione per tipo e ID e la converte in secondi. Un errore del DB blocca l’avvio. Il worker deve completare l’apertura prima di passare il controllo al ciclo. Non viene creato alcun thread di apertura nel profilo corrente.

HomeApplication::trackOpenedLocal accetta una sola sessione alla volta dopo il riscontro di percorso, volume confermato dal chiamante, flag di integrità, compatibilità, permessi, tipo locale e no_history. Nessun URL remoto entra nel DB. Il ciclo raccoglie posizione e durata in memoria. Durante scrubbing il controller upstream può riferire la destinazione in anteprima, quindi non va salvata. Gli eventi di completamento devono essere espliciti. Un cambio di fonte interrompe il campionamento e impedisce di arrestare la nuova fonte. Alla chiusura ordinata salvare l’ultimo dato valido prima della chiusura SQLite e propagare gli errori.

Il backend PS5 corrente non fornisce un controller. L’oggetto adattato viene compilato a parte e studiato con un collegamento rilocabile. Per il servizio definitivo servono gestione di più sessioni consecutive, scritture periodiche fuori dal frame, riapertura asincrona, gestione del termine reale del video e accesso ai servizi media EVO.

## D-021 — Ciclo di una sorgente di prova

La piattaforma mantiene LocalPlayer finché HomeApplication non ha chiuso PlaybackSession. La Home abilita la prova solo con il servizio presente e lo store diagnostico inizializzato. Il percorso target previsto è `/app0/media/check.mp4`, ancora da verificare. La chiave diagnostica resta nel DB con suffisso `.check` o in memoria temporanea. La chiusura ordinata e Cerchio salvano il campione valido. Al termine naturale si registra la durata e si torna alla Home. Errori di apertura e decodifica hanno schermata dedicata. Se la prova non può partire o salvare, la Home segnala l’errore.

Un solo worker pthread possiede il ricampionatore globale EVO. Apre il file regolare con O_NOFOLLOW, confronta dimensione e SHA-256 incorporati e usa AVIO sul medesimo descrittore. Il demuxer MOV non può aprire risorse secondarie. Il decoder software EVO passa il frame a swscale per la conversione BGRA con bande. Due buffer di 1920 × 1080 richiedono circa 15,8 MiB aggiuntivi oltre a canvas, sfondo, decoder e SDL. Scambio protetto, presentazione sul thread UI. Audio AAC decodificato in PCM stereo S16 a 48 kHz. Il clock EVO sottrae i campioni in coda, con orologio monotono quando la coda è vuota. Seek al keyframe precedente, svuotamento codec e coda, scarto del preroll. Pausa e arresto interrompibili, join prima del rilascio SDL. La precisione hardware e i consumi reali restano da misurare.

## D-024 — Confine del trasferimento

`receiveRange` in native/transfer_guard.cpp combina DownloadQueue, inspectPartial, checkResume, checkSpace e verifica SHA-256. Un lettore iniettato consegna il corpo già delimitato. Per un file vuoto ammette 200 integrale o 206 dall’inizio. Per un parziale accetta solo 206 coerente con il checkpoint e digest del prefisso verificato. Scrive blocchi fino a 16 KiB con pwrite, sincronizza il descrittore e avanza SQLite solo dopo i controlli previsti. Un file completo è candidato alla verifica di formato. Non assegna diritti offline e non entra automaticamente in libreria.

La prova riapre coda e file, mantenendo in memoria la scelta originaria. In caso di errore fra scrittura e checkpoint non esegue cancellazione o troncamento automatico. Una lunghezza diversa richiede riconciliazione. Il futuro gestore dovrà garantire esclusività per lavoro, contenimento del percorso, disponibilità del volume, controllo delle scadenze durante la lettura e recupero dei riferimenti attendibili al riavvio. Nessuna modifica allo schema v1.

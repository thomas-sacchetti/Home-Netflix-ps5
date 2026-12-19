# Matrice delle funzioni originali e del prodotto

La colonna “equivalente/riuso” descrive una direzione basata su sorgenti esaminate; non dichiara che la funzione sia portata in Home-Netflix-PS5. Gli stati sono riferiti a questo fork.

| ID/requisito | Funzione/implementazione originale | Evidenza originale già raccolta | Riuso/adattamento PS5 | Stato |
|---|---|---|---|---|
| CAT-001/002 | Ricerca film/serie tramite route FastAPI e scraper Python `requests`/BeautifulSoup. La base URL è ricavata/configurata tramite Telethon con fallback URL opzionale. | SOURCE REVIEWED nella precedente analisi del repository; dettagli operativi sono conservati nella documentazione originale. | Isolare CatalogProvider; mantenere esattamente configurazione e sorgente. Portare solo le chiamate autorizzate e tecnicamente supportate; no sostituzione arbitraria. | NOT STARTED; autorizzazione/supporto da chiarire |
| CAT-002/META-001 | Metadati film, serie, stagioni/episodi e ID episodico composito. | SOURCE REVIEWED: route API e modello SQLite originali. | Adattare modello originale e casi d'uso; non inventare metadati mancanti. | Modello IN PROGRESS, catalogo NOT STARTED |
| ACQ-001/002 | Playwright con Chromium osserva richieste del player; yt-dlp gestisce download HLS; FFmpeg è nel container backend. Progress hook aggiorna SQLite e task background. | SOURCE REVIEWED nella precedente analisi. Formati/codec finali non ancora misurati. | Stessa semantica solo se autorizzata; Playwright/Chromium non è portabile per presunzione. Il porting di acquisizione richiede analisi distinta della rete, delle dipendenze e dei diritti. | NOT STARTED; blocco tecnico/legale da risolvere |
| LIB-001/002 | SQLite con Film e API `/api/films`; cartelle `Movies/` e `Covers/`; interfaccia desktop/webOS effettua render e polling. | SOURCE REVIEWED; backend resta riferimento funzionale. | Nuova libreria locale nativa; preservare campi e percorsi. | NOT STARTED |
| SCR-003/004/005/006 | Film, serie, stagioni ed episodi con campi `season_count`, `series_title`, `season`, `episode_n`, `progress`, `status`. | SOURCE REVIEWED. | Views TV-first e query locali basate solo su metadata esistente. | NOT STARTED |
| PAD/UI | Frontend HTML/CSS/JS desktop, frontend webOS separato con vincoli ES5; navigazione webOS non costituisce implementazione DualSense. | SOURCE REVIEWED. | UI nativa/controller-first; riusare i sistemi input/rendering della base selezionata. | NOT STARTED |
| MED-001/002/003 | HTML `<video>` desktop e player/controlli webOS. Download salva media `.mp4` secondo il backend, ma codec/profilo interno non dedotti dall'estensione. | SOURCE REVIEWED. | Player nativo di EVO (prima scelta baseline) o VLC da confronto; verificare codec reali e test autorizzati. | IN PROGRESS per il confine EVO, nessuna riproduzione |
| DB-001/002/003 | SQLite originale contiene metadata e stati. | SOURCE REVIEWED. | DB locale nativo; EVO usa file testo per recent/favorites, VLC file testo per resume/favorites, BFplayer ha `library_database.cpp` con SQLite/schema versionato. BFplayer è riferimento selettivo concreto. | IN PROGRESS per la posizione, schema completo ancora da integrare |
| LIB-003/SCR-009 | Backend gestisce filesystem, export/eliminazione e download background. | SOURCE REVIEWED. | Implementare operazioni native solo usando file API supportate; protezione path traversal e stati reali. | NOT STARTED |
| AUTO-001/SCR-008 | Libreria servita dal backend locale; per l'app finale il backend deve non essere obbligatorio esternamente. | Requisito prodotto. | Storage, database e player eseguiti nella stessa app console; rete catalogo resta opzionale/online. | NOT STARTED |
| QR originale | QR/trasferimento phone, trasferimento Range di file locali e sessioni sono funzioni opzionali backend. | SOURCE REVIEWED. | Non obbligatorio per autonomia locale; si valuta solo se supportato, utile e senza server esterno obbligatorio. | NON SELEZIONATO |
| SYS-001/SEC-001/002 | Offline landing, errori di rete, task, logging e Docker web backend. | SOURCE REVIEWED. | UI locale non bloccata dalla rete; errori, credenziali, storage pieno e path invalidi trattati esplicitamente. | NOT STARTED |

## Cosa mostrano i candidati community (sorgenti clonati, non integrati)

| Candidato | Componenti SOURCE VERIFIED nei checkout | Non dimostrato in questo fork |
|---|---|---|
| EVO Player | App nativa PS5 C/C++ (app Makefile C++17/C11), SDL2, RmlUi/UI, input `scePadReadState`, media FFmpeg/decoder PS5, file recent/favorites, browser/file ops. `evo_recent.txt`/`evo_favorites.txt`; non è stato trovato SQLite nel percorso del player. Baseline host compilata e impacchettata; suite host 300/300. | Build Home-Netflix, compatibilità hardware effettiva 13.60, integrazione del catalogo originale, schema DB richiesto e riproduzione dei media del progetto originale. |
| VLC PS5 | App PS5 in C/C++ con UI Dear ImGui/Vulkan, libVLC 3.0.24, wrapper PS5 decoder, library/favorites/resume e rete. Persistenza resume/favorites su `.txt`. | Compatibilità fw 13.60 specifica, build nell'ambiente disponibile, qualità di ogni codec/feature e adattabilità come libreria indipendente. |
| BFplayer | App SDL2/FFmpeg/SDL_kitchensink/libass; controller via SDL; scanner/library; database SQLite versionato; CMake `bfplayer_core` static library con test host. | Hardware decode (README lo definisce software); integrazione nell'app EVO; compatibilità e prestazioni della build Home-Netflix. |

Dettagli e limiti sono in `ARCHITECTURE.md`, `DEPENDENCIES.md` e `COMPATIBILITY.md`. Criteri di accettazione: `REQUIREMENTS.md`.

## Estensioni cumulative e fattibilità preliminare

| Requisiti | Riferimento e differenza da colmare | Stato nel fork |
|---|---|---|
| MODE-001, MODE-002, MODE-003, ARCH-001 | Fonte Home-Netflix, file e URL distinti in EVO. Unificare scelta e posizione per ID, mantenere la percentuale di download separata. | IN PROGRESS, regole e posizione HOST TESTED su fixture |
| STR-001, STR-002, STR-003, STR-004 | Il QR serve file locali. Serve una sorgente remota autorizzata per film/episodi, buffering, seek, varianti e tracce. EVO ha percorsi di apertura. | NOT STARTED, accesso reale BLOCKED |
| DL-001, DL-002, DL-003, DL-004 | Le route originali avviano lavori per film, episodi e stagione. Restano da collegare la fonte, il trasferimento, i comandi e il controllo dei file all’avvio. | IN PROGRESS, coda SQLite ordinata e riaperta, stime e regole di ripresa HOST TESTED su fixture |
| DL-005, DL-006 | Verifica di completezza e compatibilità, visione senza servizi remoti e rimozione selettiva. L’estensione MP4 non basta. | DL-005 IN PROGRESS, lunghezza e SHA-256 su host con riferimenti sintetici. DL-006 NOT STARTED |
| STO-001, STO-002, STO-003 | Da cartelle host a volumi interni/USB selezionabili dopo prove di spazio, permessi e persistenza. | STO-001/003 IN PROGRESS, sonda collegata in ELF e spazio su host. STO-002 NOT STARTED. HARDWARE TEST PENDING |
| SCR-012, SCR-013 | Dettagli a doppia modalità, lista, ripresa e Download con badge offline. | SCR-012 NOT STARTED, SCR-013 IN PROGRESS per consultazione della coda |
| DIST-002, DIST-003, DIST-004, DIST-005, BUILD-002 | Staging comune, immagine exFAT e pacchetto FPKG indipendenti. ELF e FFPFSC prodotti in Fase 2. Successiva exFAT autonoma EVO verificata su host. | NOT STARTED per la release Home Netflix |
| DATA-001, DATA-002 | Dati fuori dall’immagine, prove tra formati e aggiornamenti senza perdita. | NOT STARTED |

Le evidenze sui sorgenti e le condizioni sospese sono in [COMPATIBILITY.md](COMPATIBILITY.md).

### D-019 — integrazione nel ciclo

PLAT-001, AUTO-001 e BUILD-001 hanno un ELF applicativo locale BUILD VERIFIED. UI-001…004, PAD-001…003, SCR-002/008/009/013 e DB-001…003 sono parzialmente coperti dalle prove host. Si consultano posizioni e coda, con limiti espliciti in TESTING.md. MED-001 resta aperto. Nessun avvio video o comando di trasferimento nella prima build.

### D-020 — collegamento al contratto del player

MED-001, MED-004, DB-002 e MODE-003 IN PROGRESS. Sessione locale collegata al ciclo e provata con controller simulato. Il controller concreto è compilato come oggetto separato. Mancano ancora riproduzione reale, passaggio da streaming a locale e viceversa, avanzamento episodi e persistenza durante interruzioni improvvise.

### D-021 — Primo player concreto

MED-001, MED-004, DB-002 e MODE-003 restano parziali. HOST TESTED per il ciclo completo di un MP4 sintetico e PCM su dispositivo simulato. BUILD VERIFIED per il backend software EVO e la presentazione SDL dell’app. Nessun contenuto del catalogo viene esposto attraverso la prova. Mancano ancora selezione delle tracce, qualità, sottotitoli, continuità fra modalità e prove su console.

### D-022 — exFAT sperimentale

DIST-002, DIST-004, DIST-005 IN PROGRESS. Generazione ripetuta e rilettura identica degli otto file della build di sviluppo. DIST-001 resta bloccato. Nessuna prova di avvio o installazione. DIST-003 rimane indipendente.

### D-023 — Fattibilità streaming

SEC-001, STR-001 e STR-002 IN PROGRESS per la sola sonda host. TLS autenticato e frame progressivo verificati su input sintetico. Integrazione, diritti, endpoint e sessioni della fonte restano da accertare.

### D-024 — Download diretto sperimentale

DL-003…005 e STO-003 IN PROGRESS. Scrittura e ripresa HOST TESTED su trasporto TLS in memoria con modello di risposta sintetico e SQLite reale. Resta da qualificare la provenienza del riferimento per variante. Nessun comando di download o accesso in rete abilitato nell’app.

### D-025 — Verifica anticipata della UI

UI-002/003 e PAD-001…003 parziali. HOST TESTED per il recupero del focus in caso di file assente e la scala 2× di sei stati. Nessuna prova fisica di DualSense, 4K o distanza dal televisore.

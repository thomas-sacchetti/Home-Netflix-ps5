# Requisiti Home-Netflix-PS5

Questo registro traduce il master prompt in requisiti verificabili senza ridurne la portata. `docs/MASTER_PROMPT.md` rimane il testo normativo integrale. I criteri sono obiettivi di accettazione futuri, non dichiarazioni di funzionalità implementate.

## Stati

`NOT STARTED`, `IN PROGRESS`, `BLOCKED`, `IMPLEMENTED`, `BUILD VERIFIED`, `HOST TESTED`, `HARDWARE TEST PENDING`, `HARDWARE VERIFIED`.

## Prodotto, piattaforma e autonomia

| ID | Requisito | Criterio di accettazione | Stato |
|---|---|---|---|
| PLAT-001 | Consegnare un'applicazione multimediale nativa denominata Home-Netflix-PS5 per ambiente homebrew PS5 predisposto dall'utente. | La build usa un runtime/app nativo documentato dalla base selezionata e si avvia nel contesto target senza server locale obbligatorio. | IN PROGRESS |
| PLAT-002 | Firmware target 13.60. | La stessa build identificata per commit/toolchain è avviata e verificata su firmware 13.60; documentazione upstream da sola non basta. | HARDWARE TEST PENDING |
| PLAT-003 | Conservare FPKG come obiettivo finale se tecnicamente supportato, insieme all’immagine exFAT (D-012). | Verificare tipo, strumento, output e avvio per ciascuna build. Valutare indipendentemente i due percorsi senza imporre FPKG alla prima release. | BLOCKED |
| AUTO-001 | UI, navigazione, libreria, configurazioni, database, cache, cronologia, preferiti, progressi, file e riproduzione funzionano localmente. | Le funzioni locali continuano ad aprirsi e riprodurre file autorizzati senza PC/NAS/server locale. | IN PROGRESS |
| AUTO-002 | Rete/catalogo non sono confusi con offline. | Senza rete l'utente può usare i contenuti locali e vede uno stato esplicito per le funzioni remote. | NOT STARTED |
| SYS-001 | Prestazioni e robustezza sono misurate, non presunte. | Avvio, fluidità, latenza input, memoria e stabilità hanno misure e host/firmware/build registrati. | NOT STARTED |

## Fonte, ricerca, metadati e acquisizione

| ID | Requisito | Criterio di accettazione | Stato |
|---|---|---|---|
| CAT-001 | Conservare esattamente la fonte configurata dal progetto originale. | La configurazione e la destinazione effettiva coincidono con l'originale; ogni differenza richiede una decisione approvata. | NOT STARTED |
| CAT-002 | Preservare ricerca e individuazione di film, serie, stagioni ed episodi. | Una matrice di casi confronta query, risultati e identificatori originali con quelli della nuova app; non si inventano endpoint o dati. | NOT STARTED |
| CAT-003 | Isolare l'accesso remoto dalla UI tramite un adapter/provider. | La UI consuma risultati tipizzati; il provider dichiara timeout, errori, rete e fonte. Nessun fallback silenzioso verso un altro catalogo. | NOT STARTED |
| CAT-004 | Consentire integrazioni soltanto autorizzate e tecnicamente supportate. | La fonte e i metodi sono documentati e autorizzati; non si implementano bypass DRM o estrazione non autorizzata. | BLOCKED |
| ACQ-001 | Preservare il comportamento di download/acquisizione originale ove possibile e autorizzato. | Formati prodotti, stati, progressi, annullamento, ripresa e errori sono misurati rispetto all'originale; incompatibilità vengono motivate. | NOT STARTED |
| ACQ-002 | Gestire i trasferimenti senza bloccare il thread grafico. | Download/trasferimenti sono asincroni, cancellabili ove supportato e mostrano coda, progressi ed errori reali. | NOT STARTED |
| META-001 | Preservare i campi originali `id`, `title`, `type`, `path`, `cover`, `status`, `season_count`, `progress`, `series_title`, `season`, `episode_n`. | Mappatura e migrazioni preservano valori e semantica; gli ID episodici restano compatibili. | IN PROGRESS |
| META-002 | Aggiungere campi soltanto se necessari. | Ogni aggiunta è motivata e accompagnata da migrazione compatibile e percorso di rollback/recupero dati. | NOT STARTED |
| META-003 | Non presentare fixture come dati reali. | Fixture e cataloghi simulati sono etichettati in UI/log/test e non vengono confusi con risultati remoti. | NOT STARTED |

## Libreria, storage e database

| ID | Requisito | Criterio di accettazione | Stato |
|---|---|---|---|
| LIB-001 | La libreria mostra i contenuti locali acquisiti/importati autorizzati, distinti per film e serie. | File e metadati locali sono indicizzati, raggiungibili e aggiornabili; file mancanti/corrotti hanno stato chiaro. | NOT STARTED |
| LIB-002 | Supportare stagioni, episodi, copertine, preferiti, cronologia e Continua a guardare. | Ogni vista usa i dati disponibili; nessuna schermata dichiara valori non presenti. | NOT STARTED |
| LIB-003 | Supportare importazione, gestione file e spazio quando permessi dalla piattaforma. | Le operazioni validate impediscono path traversal, gestiscono spazio insufficiente e non cancellano contenuti senza conferma UI. | NOT STARTED |
| DB-001 | Usare database locale (valutare SQLite o storage già supportato). | La console mantiene dati dopo riavvio e l'implementazione documenta percorso, schema, query parametrizzate e backup/recupero supportati. | IN PROGRESS |
| DB-002 | Supportare preferiti, cronologia, posizione di ripresa, stato visto, impostazioni, cache e trasferimenti. | Operazioni DB e migrazioni hanno test ripetibili su host; persistenza hardware è verificata separatamente. | IN PROGRESS |
| DB-003 | Garantire scritture sicure e recupero dopo interruzioni. | Corruzione, arresto durante scrittura e upgrade schema sono testati; errori non causano perdita silenziosa dei dati. | IN PROGRESS |

## UI, schermate e identità grafica

| ID | Requisito | Criterio di accettazione | Stato |
|---|---|---|---|
| UI-001 | Costruire UI professionale, originale e cinematografica, non un sito desktop su TV. | Schermate verificabili a distanza TV, gerarchia e target leggibili; nessun asset/logo proprietario copiato. | IN PROGRESS |
| UI-002 | Palette scura nero/antracite con accenti rossi, alto contrasto, tipografia moderna, gradienti e focus evidente. | Token grafici condivisi e review visuale 1080p/4K documentata. | IN PROGRESS |
| UI-003 | Layout scalabile Full HD/4K senza presumere che tutto debba renderizzare nativamente in 4K. | Layout non taglia testo/controlli a 1920×1080 e 3840×2160; budget prestazioni è misurato. | IN PROGRESS |
| UI-004 | Lingua iniziale italiana e predisposizione inglese. | Tutte le stringhe visibili passano dal sistema di localizzazione; switch lingua verificato. | IN PROGRESS |
| SCR-001 | Splash con brand, animazione leggera, inizializzazione e gestione errori. | Avvio normale, errore DB/rete e ripetizione inizializzazione mostrano esiti espliciti. | NOT STARTED |
| SCR-002 | Home con hero, Continua a guardare, Film, Serie TV, aggiunti recentemente, preferiti e carousel. | Sezioni sono basate su dati reali, stati vuoti/errore espliciti e navigabili da controller. | IN PROGRESS |
| SCR-003 | Film: griglia poster, ordinamento, filtri disponibili, ricerca, stato e dettagli. | Filtri usano solo metadata disponibili e focus resta deterministico durante refresh/empty state. | NOT STARTED |
| SCR-004 | Serie: copertine, numero stagioni, progresso, stagioni ed episodi. | Mappatura serie-stagione-episodio segue i dati originali e i casi senza metadata. | NOT STARTED |
| SCR-005 | Dettaglio film con backdrop, poster, informazioni disponibili, riproduci/riprendi, preferiti, stato e gestione file locale. | Pulsanti sono abilitati solo quando azione e file/stato esistono. | NOT STARTED |
| SCR-006 | Dettaglio serie con stagioni, descrizioni disponibili, durata se nota, stato visto, ultimo/next episode. | Navigazione e ordine episodio rispettano metadata; durata/descrizione assente non viene inventata. | NOT STARTED |
| SCR-007 | Ricerca con tastiera virtuale DualSense, risultati dinamici, categorie, caricamento, empty/error e cronologia opzionale. | Input controller-only, richieste cancellabili o gestite, distinzione film/serie e fonte visibile. | NOT STARTED |
| SCR-008 | Libreria con contenuti locali, film/serie, preferiti, cronologia, Continua a guardare, import e spazio. | Vista locale funzionante senza rete; azioni non supportate non sono mostrate come operative. | IN PROGRESS |
| SCR-009 | Trasferimenti con coda, progresso, stato, errori, annullamento/ripresa ove supportati e spazio disponibile. | UI riflette stati reali del transfer manager e non inventa cancellazione/ripresa. | IN PROGRESS |
| SCR-010 | Player full-screen con controlli, seek/timeline, tracce, resume, next episode e gestione errori. | Ogni controllo riflette capacità del player, tracce reali e seek misurato; overlay si nasconde e riappare correttamente. | NOT STARTED |
| SCR-011 | Impostazioni: lingua, aspetto, playback, storage, cache, rete supportata, versione, diagnostica e licenze. | Ogni voce modificabile è persistita e riaperta; opzioni non implementate sono chiaramente disabilitate o assenti. | NOT STARTED |

## DualSense e playback

| ID | Requisito | Criterio di accettazione | Stato |
|---|---|---|---|
| PAD-001 | Ogni schermata è operabile senza mouse/tastiera fisica. | Matrice controller-only copre flussi primari e secondari, tastiera virtuale e player. | IN PROGRESS |
| PAD-002 | Gestire D-pad, stick, focus, conferma/indietro, scrolling, sezioni, player, feedback e memoria focus. | Nessun controllo è irraggiungibile; back path coerente; focus resta visibile dopo caricamenti, dialog e ritorno dal player. | IN PROGRESS |
| PAD-003 | Evitare focus perso, doppia attivazione, scroll incontrollato e blocchi. | Test di input tenuto, ripetizione, rapida pressione, schermata vuota/loading e dialog superati. | IN PROGRESS |
| MED-001 | Riutilizzare un player PS5 nativo disponibile, non creare decoder video da zero. | La base selezionata avvia media locale mediante player integrato nella stessa app senza server esterno. | IN PROGRESS |
| MED-002 | Valutare H.264, HEVC, VP9, AV1, AAC, AC3, EAC3, MP4, MKV e ulteriori formati sulla build concreta. | Matrice codec/container/profilo/risoluzione/audio con esito hardware, software o unsupported e log allegati. | IN PROGRESS |
| MED-003 | Verificare audio/video sync, seek, sottotitoli, tracce, memoria, durata, FHD/4K e HDR ove supportati. | Tutte le capacità hanno test per campione autorizzato e durata/firmware registrati; nessuna garanzia extrapolata. | IN PROGRESS |
| MED-004 | Supportare resume e episodio successivo se la base e i metadata lo permettono. | Ripresa persiste tra avvii e next episode segue ordinamento originale; in mancanza la UI comunica il limite. | IN PROGRESS |

## Prestazioni, sicurezza, build, test e licenze

| ID | Requisito | Criterio di accettazione | Stato |
|---|---|---|---|
| NFR-001 | Puntare a UI fluida (60 FPS obiettivo), avvio rapido, bassa latenza, immagini asincrone/lazy loading e cache texture. | Benchmark con target/scene/libreria dichiarati; niente claim senza misura. | NOT STARTED |
| NFR-002 | Limitare allocazioni, thread grafico bloccato, leak e risorse non rilasciate. | Profilo di memoria e sessioni prolungate registrano picchi, errori e recovery. | NOT STARTED |
| SEC-001 | Validare input, percorsi, path traversal, TLS, timeout, credenziali e dati. | Casi malformati e di rete interrotta rifiutati/gestiti; verifiche TLS restano attive. | IN PROGRESS |
| SEC-002 | Gestire file corrotti, spazio insufficiente, eccezioni e log senza segreti. | Errori sono visibili, non terminano l'intera app in modo non controllato e non esfiltrano credenziali nei log. | NOT STARTED |
| BUILD-001 | Usare build riproducibile e toolchain documentata dalla revisione base. | Comando, revisioni, dipendenze, OS/compiler e output registrati; build baseline prima di modifiche ampie. | BUILD VERIFIED (baseline, archivio nativo e profilo applicativo ELF, app completa in sospeso) |
| TEST-001 | Distinguere host, build e hardware. | Ogni risultato ha commit, toolchain, host/firmware e classificazione; nessuna inferenza tra livelli. | IN PROGRESS |
| LIC-001 | Prima di riuso, leggere licenze, copyright, notices, submodules, asset/font e obblighi transitivi. | Registro revisioni e licenze completo per ogni componente incluso; notices mantenuti. | IN PROGRESS |
| DOC-001 | Mantenere documentazione persistente e riprendibile tra sessioni. | Master, requisiti, roadmap, stato, decisioni, build, test e dipendenze aggiornati a ogni fase. | IN PROGRESS |
| DIST-001 | Distribuire soltanto tramite formato realmente supportato. | Artifact naming, manifest, integrità, licenze e percorso installazione verificati; nessuna release dichiarata stabile senza QA. | BLOCKED |

## Requisiti di progetto e comportamento dell'agente

| ID | Requisito | Criterio di accettazione | Stato |
|---|---|---|---|
| WORK-001 | Preservare il progetto originale come riferimento funzionale; non eliminarlo. | Cambiamenti isolati e documentati; nessuna riscrittura backend non motivata. | IN PROGRESS |
| WORK-002 | Riutilizzare prima di riscrivere, senza combinare indiscriminatamente player concorrenti. | Ogni riuso ha confine/API/licenza/commit e motivazione; una sola base app/player primaria. | IN PROGRESS |
| WORK-003 | Non fare push, pubblicazioni, release, installazioni globali o modifiche distruttive senza permesso. | Nessuna operazione di questo tipo eseguita senza esplicita autorizzazione. | IN PROGRESS |
| WORK-004 | Procedere per milestone e documentare il prossimo passo esatto quando bloccati. | Stato e roadmap aggiornati prima di fermarsi per un intervento utente. | IN PROGRESS |

## Estensioni permanenti successive al master

D-011 e D-012 integrano i requisiti precedenti. Lo stato riguarda la funzione completa in Home-Netflix-PS5. La fattibilità e le prove parziali sono registrate separatamente in FEATURE_MATRIX.md, TESTING.md e COMPATIBILITY.md.

| ID | Requisito | Criterio di accettazione | Stato |
|---|---|---|---|
| MODE-001 | Scegliere streaming o download per film ed episodi dalla stessa fonte originale. | Su entrambi i tipi si possono scegliere le due azioni quando consentite. Negare separatamente diritti mancanti, sessione scaduta o capacità assenti. Nessuna fonte alternativa. | IN PROGRESS |
| MODE-002 | Preferire la copia locale per Riproduci e Continua a guardare. | Con copia completa, verificata, presente, compatibile e consentita offline, l’avvio automatico resta locale. La scelta esplicita di streaming rimane disponibile. Nessun passaggio implicito alla rete su richiesta offline. | IN PROGRESS |
| MODE-003 | Condividere la ripresa tra le due modalità. | Film ed episodio riprendono nei due versi dopo riavvio allo stesso punto entro la precisione del seek. Distinguerli per tipo e ID originale. `progress` resta percentuale di download. | IN PROGRESS |
| STR-001 | Avviare film e singoli episodi in streaming diretto. | Primo fotogramma prima del trasferimento completo su campione autorizzato, buffer limitato, nessun file integrale permanente o voce di download obbligatoria. | IN PROGRESS |
| STR-002 | Gestire buffering, perdita di rete e sessioni. | Misurare attesa iniziale e ripresa. Timeout e tentativi limitati portano a retry o uscita con posizione salvata. Certificato non valido o sessione scaduta interrompono gli accessi senza esporre segreti. | IN PROGRESS |
| STR-003 | Offrire avanzamento, seek e qualità effettivamente disponibili. | Provare flusso ricercabile e lineare, variante singola e multipla. Esporre solo comandi funzionanti e conservare la posizione ai cambi consentiti. | NOT STARTED |
| STR-004 | Gestire tracce audio e sottotitoli nello streaming. | Enumerare, selezionare e cambiare tracce disponibili con DualSense. Verificare sincronismo, disattivazione sottotitoli e assenza di tracce aggiuntive. | NOT STARTED |
| DL-001 | Scaricare film, episodi e intere stagioni in una coda locale. | Confrontare la stagione con l’elenco originale ordinato. Un lavoro per ID, nessun duplicato al secondo invio, esito ed eventuale errore per episodio. | IN PROGRESS |
| DL-002 | Mostrare percentuale, velocità e tempo residuo stimato. | Con totale noto confrontare i valori con byte e tempi misurati. Con dati insufficienti mostrare valori indeterminati. Completamento solo dopo verifica. | IN PROGRESS |
| DL-003 | Consentire pausa, ripresa e annullamento ove supportati. | Provare con e senza capacità. I comandi disponibili funzionano senza intaccare altre copie. Rifiutare append con risorsa mutata o intervallo ignorato. | IN PROGRESS |
| DL-004 | Recuperare i download incompleti al riavvio. | Dopo arresto durante coda, scrittura o finalizzazione riconciliare stato e file. Riprendere da un punto valido con nuova autorizzazione o proporre riavvio esplicito senza duplicare. | IN PROGRESS |
| DL-005 | Verificare integrità e compatibilità prima di abilitare la copia. | Provare troncamento, segmento mancante, checksum errato se disponibile e formato incompatibile. Solo un file completo, coerente e leggibile può risultare pronto. | IN PROGRESS |
| DL-006 | Gestire e riprodurre offline i file abilitati. | Con rete assente e dopo riavvio aprire libreria, riprodurre e riprendere senza chiamate remote. Eliminare soltanto la copia scelta dopo conferma, aggiornare spazio e badge conservando preferiti e posizione. | NOT STARTED |
| STO-001 | Valutare memoria interna e unità USB compatibili separatamente. | Per ogni volume registrare visibilità, permessi, spazio, scrittura, rilettura, rinomina e persistenza su PS5. Nessuna destinazione abilitata in base al solo percorso. | IN PROGRESS |
| STO-002 | Configurare la destinazione e mantenere la libreria persistente. | La scelta sopravvive al riavvio e vale per nuovi lavori. Rimozione, sostituzione e ricollegamento USB rispettano l’identità del volume senza cancellare o spostare dati. | NOT STARTED |
| STO-003 | Gestire spazio ed errori di scrittura. | Controllare disponibilità e prenotazioni prima e durante i trasferimenti. Disco pieno, spazio ignoto, permessi negati o scritture corte non producono copie pronte né corrompono file esistenti. | IN PROGRESS |
| SCR-012 | Dettagli film ed episodio con azioni contestuali. | Verificare Riproduci in streaming, Scarica, Riproduci offline, Aggiungi alla mia lista e Continua a guardare con DualSense per ogni stato e permesso. | NOT STARTED |
| SCR-013 | Sezione Download e indicatori offline. | Da navigazione principale aprire coda, stagioni, errori, copie, spazio e controlli. Badge accessibili e coerenti tra poster, dettagli, libreria ed episodi anche dopo distacco USB. | IN PROGRESS |
| ARCH-001 | Isolare catalogo, risoluzione autorizzata, player, download, storage, dati, libreria e UI. | Testare i confini con fixture. Il player riceve una sorgente convalidata, la UI ignora URL e segreti, l’offline non richiede provider né server esterno. | IN PROGRESS |
| DIST-002 | Produrre un’immagine applicativa exFAT autonoma come obiettivo ufficiale. | Validare filesystem, radice, manifest e hash contro la build. Valutarla per prima release se più semplice da generare e verificare. Test di avvio separato. | IN PROGRESS |
| DIST-003 | Mantenere FPKG come obiettivo ufficiale finale indipendente. | Identificare strumento e formato effettivo, verificare integrità e avvio consentito separatamente. Il suo stato non blocca un’altra release qualificata. | NOT STARTED |
| DIST-004 | Conservare ELF e FFPFSC utili a sviluppo e diagnosi. | Registrare per ciascun output mantenuto revisione, ruolo, comando, dimensione e SHA-256. Distinguere contenitore, filesystem interno e pacchetto. | IN PROGRESS |
| DIST-005 | Classificare interoperabilità per formato e ambiente, incluso ShadowMount Plus. | Riportare fonte/versione delle dichiarazioni, generazione, verifica strutturale, esito hardware e prova specifica su 13.60 con hash distinti. | IN PROGRESS |
| BUILD-002 | Usare una sola base di codice con compilazione e packaging separati. | Preparare un unico albero applicativo identificato da manifest, generare i formati in uscite separate senza ricompilare la logica. Confrontare file e funzioni, motivare differenze indispensabili. | NOT STARTED |
| DATA-001 | Condividere i dati tra formati ove supportato. | Verificare in entrambi i versi configurazioni, libreria, database, preferiti, posizioni, coda e download sullo stesso profilo. Se isolati, documentare i limiti e provare una migrazione consentita prima di promettere continuità. | NOT STARTED |
| DATA-002 | Preservare i dati durante aggiornamenti e migrazioni. | Su copie di prova confrontare record e hash media prima e dopo aggiornamento e interruzione. Recuperare senza cancellazioni, rifiutare schema incompatibile senza sovrascriverlo. | NOT STARTED |

Le prime prove di Fase 3 riguardavano il modello, le regole di scelta e la persistenza. D-021 aggiunge apertura locale dal ciclo applicativo, pausa, seek, fine e ripresa HOST TESTED su filmato sintetico. D-023 verifica separatamente il trasporto TLS in memoria. Nessuna prova di rete o persistenza su console. Vedere TESTING.md.

Per DL-001…005 e STO-001/003 le prove riguardano calcolo, risposte simulate, verifica del volume e spazio su host, riapertura della coda SQLite e controlli della lunghezza e del digest SHA-256 con riferimenti sintetici. Un ELF diagnostico collega i moduli. Restano aperti la risoluzione delle stagioni dalla fonte, gli esiti per episodio, i trasferimenti reali, la provenienza del riferimento per variante e la verifica del formato, il riavvio dell’app e le prove dei volumi su console.

D-019 introduce il profilo applicativo parziale. Home, consultazione di visioni e download e navigazione sono HOST TESTED su fixture, vedere TESTING.md. La conferma apre un elenco. La riproduzione, la gestione dei lavori e la verifica su hardware restano aperte.

D-020 verifica la posizione attraverso il contratto EVO e una fixture. Per MED-004 restano da accertare la posizione reale dopo seek e la transizione fra episodi. MODE-003 richiede ancora entrambi i percorsi effettivi.

D-021 verifica la posizione reale del test dopo il seek. Episodio successivo, continuità fra modalità e verifica hardware rimangono aperti. D-022 riguarda l’integrità di un contenitore exFAT di sviluppo. D-023 non soddisfa da sola i criteri di streaming su PS5.

# Piano di test ed evidenze

## Livelli di evidenza

- **SOURCE VERIFIED:** elemento trovato nel sorgente, al commit indicato.
- **UPSTREAM CLAIM:** descrizione/documentazione pubblicata dall'autore, non riprodotta qui.
- **HOST TESTED:** test eseguito sull'host indicato.
- **BUILD VERIFIED:** build riuscita della specifica revisione e toolchain registrate.
- **HARDWARE VERIFIED:** prova eseguita sulla PS5 con firmware, ambiente e build identificati.
- **UNVERIFIED:** manca la prova necessaria.

Un clone o un esito CI upstream non equivale a BUILD VERIFIED o HARDWARE VERIFIED per Home-Netflix-PS5.

## Stato delle prove di questa milestone

- GitHub remoti Home-Netflix, EVO, VLC e BFplayer interrogati con `git ls-remote`: SOURCE ACCESS VERIFIED (operazione remota in sola lettura).
- Branch corrente `codex/ps5-phase0-audit` e remote locale verificati con `git status`/`git branch`.
- Checkout sorgente temporanei verificati: EVO `e94b9306f3a18f4aef6369e80f11644ea7f53992`; VLC `7f104abb5a88dd675b60261769dc86d5dfb0a0d4`; BFplayer `ad3bdc9d7742606913701dac035f29e2ab49b080`.
- Submodule UI EVO: checkout completato al gitlink 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f; LICENSE GPL v3 e dichiarazione GPL-3.0-or-later verificate.
- Baseline EVO e container: BUILD VERIFIED per il commit e94b9306f3a18f4aef6369e80f11644ea7f53992; output, comandi e SHA-256 in BUILD_BASELINE_EVO.md.
- Health check SDK: exit code 0; sample hello_world.elf prodotto e controllato. La tabella FW 12.70 individuata non verifica FW 13.60.
- Suite host EVO: exit code 0, 300/300 passati, 0 falliti; gcov summary generato. Sono presenti warning non bloccanti del compilatore e messaggi simulati dei provider.
- App Home-Netflix, prova PS5, DualSense su console, installazione, riproduzione media e compatibilità firmware 13.60: NON ESEGUITI.
- FPKG: NON VERIFICATO. L'artefatto host prodotto è PPSA99039.ffpfsc; nessun .pkg è stato generato.
- Nessun sorgente community è stato aggiunto alla working tree principale.

## Matrice di accettazione futura

| Area | Casi minimi | Evidenza da registrare | Requisiti |
|---|---|---|---|
| Build | Build baseline non modificata; build dopo ogni milestone; ripetibilità e artefatti | commit, submodule, Docker image/tag, output, log, exit code | BUILD-001, DIST-001 |
| Avvio | Avvio normale, primo avvio, configurazione mancante/corrotta, DB non disponibile | tempo avvio, messaggio, log e recovery | SCR-001, SEC-002 |
| UI | Home, film, serie, dettagli, ricerca, libreria, trasferimenti, player, settings | snapshot 1080p/4K, dati fixture identificati, focus iniziale | UI-001…004, SCR-001…011 |
| DualSense | Tutte le direzioni, stick, tenuta tasti, confirm/back, keyboard, dialog, ritorno da playback | percorso, mapping, latenza/duplicazioni e focus | PAD-001…003 |
| Catalogo | Ricerca film/serie, stagioni/episodi, empty, timeout, DNS, risposta invalida, cambio rete | URL configurata senza segreti, query, payload redatto, mapping | CAT-001…004, META-001…003 |
| Download | Avvio, progressi, rete interrotta, cancel/restart se supportati, spazio insufficiente, file incompleto | fonte autorizzata, formato reale, bytes, stato, file hash e log redatti | ACQ-001/002, SEC-001/002 |
| Libreria/DB | Import/scan, migrazione, preferiti, cronologia, progressi, riavvio, DB corrotto, file rimosso | schema, fixture, risultato query, tempi e recovery | LIB-001…003, DB-001…003 |
| Player | MP4/MKV per ciascun codec/profilo disponibile, seek/pause/resume, audio/subtitle switch, next episode | file hash/licenza, container, codec/profile, resolution, audio, decoder, firmware, esito | MED-001…004 |
| Robustezza | file malformati, path traversal, TLS error, timeout, disco pieno, interruzione durante write | comportamento e recupero; nessun segreto nei log | SEC-001/002, NFR-002 |
| Prestazioni | menu idle, scroll, immagini, libreria larga, playback 1080p/4K e sessione lunga | FPS/frame drops, input latency, RAM, avvio, termica se misurabile | SYS-001, NFR-001/002 |
| Licenze/distribuzione | notice, output manifest, origine codice, dipendenze/asset, formato package | commit/URL/licenza, file notice, hash, formato e ambiente | LIC-001, DIST-001 |

## Protocollo

1. Identificare caso, requisito e build sotto test.
2. Usare fixture etichettate e media posseduti/autorizzati; non esporre credenziali o token.
3. Eseguire test host/build quando l'ambiente esiste; eseguire hardware solo sulla console target, registrando firmware 13.60 e ambiente realmente disponibile.
4. Separare risultati positivi, non riproducibili, falliti e non eseguiti.
5. Aggiornare questa matrice, `PROJECT_STATUS.md` e `ROADMAP.md` dopo ogni milestone.

## Prove di accettazione aggiuntive

Casi pianificati per D-011 e D-012. Eseguire prima su fixture locali etichettate. L’accesso reale richiede un contratto autorizzato. Registrare risultati negativi e capacità assenti.

| Requisiti | Procedura ed esito atteso |
|---|---|
| MODE-001, MODE-002, MODE-003, ARCH-001 | Film ed episodio, anche con titoli uguali. Combinare copia valida/assente/parziale/incompatibile, rete e permessi indipendenti. Verificare scelta esplicita, preferenza locale e zero richieste per offline. Cambiare modalità nei due versi, riavviare, confrontare punto di visione e percentuale di download. |
| STR-001, STR-002 | Registrare byte al primo frame, picco buffer e spazio prima/dopo. Limitare rete, interrompere e ripristinare, simulare sessione scaduta, CA assente, data/host errati e redirect non consentito. Nessuna esposizione di credenziali. |
| STR-003, STR-004 | Testare qualità singola e multipla, seek supportato o negato, cambio audio e sottotitoli, continuità A/V e controlli col pad. |
| DL-001, DL-002 | Ripetere inserimento stagione con episodio già pronto e uno fallito. Controllare ordine, duplicati e conteggio. Confrontare percentuale, velocità e stima su totale noto, ignoto e velocità zero. |
| DL-003, DL-004 | Interrompere durante trasferimento, pausa, verifica e pubblicazione. Provare riavvio, annullamento, risposta completa anziché parziale, versione mutata e sessione scaduta. Nessuna append errata o perdita di copie valide. |
| DL-005, DL-006 | Troncare una fixture, alterarne l’hash, togliere un segmento. Escludere copie invalide. Scollegare la rete prima di avviare l’app, riprodurre entrambe le categorie abilitate e provare eliminazione confermata su dati di prova. |
| STO-001, STO-002, STO-003 | Matrice per interno e ogni USB. Provare lettura, spazio, file grande, scrittura corta, rinomina e riavvio. Simulare sola lettura, spazio insufficiente anche in concorrenza, distacco e sostituzione del volume. |
| SCR-012, SCR-013 | Con DualSense raggiungere tutte le azioni previste su dettagli e Download, incluso ritorno da errore. Verificare badge con USB assente e stagione parziale, focus a refresh e assenza di doppia conferma. |
| BUILD-002, DIST-002, DIST-003, DIST-004, DIST-005 | Una compilazione, manifest unico. Confrontare radice e hash dei file, identificare immagini e contenitori con strumenti adeguati. Registrare prova indipendente per formato, versione ShadowMount Plus se pertinente, console e firmware. |
| DATA-001, DATA-002 | Su profilo di prova, exFAT → FPKG e inverso, aggiornamento nello stesso formato e interruzione di migrazione. Confrontare DB, configurazione, libreria, preferiti, ripresa, code e hash download. Verificare recupero e rilevamento esplicito di eventuale isolamento. |

### Verifica anticipata della baseline su hardware

HARDWARE TEST PENDING con autorizzazione separata. Identificare prima hash, modello PS5, firmware, ambiente e versione del software di interoperabilità. Limitarsi all’uso applicativo supportato. Verificare avvio, uscita e riavvio, rendering e DualSense, poi un file autorizzato, audio, seek, persistenza e permessi per volume. Annotare passaggi, esito, tempi ed errori con log redatti. Non estendere il risultato ad altra build o formato.

### Risultati successivi alla pausa

HOST TESTED sul checkout EVO invariato. Archivio 190 file senza differenze SHA-256. Immagine exFAT separata BUILD VERIFIED e confronto completo di 179 file e 12 directory riuscito, dettagli in BUILD.md. Esame in sola lettura di config.h e config_components.h documentato in DEPENDENCIES.md. I 300 test EVO sono il dato storico della Fase 2. Nessuna prova del provider o su PS5.

## Fase 3 — modello e adattatore

- HOST TESTED tramite `native/verify.sh`, Clang 18.1.3, SQLite runtime Linux 3.45.1. Film ed episodio, selezione automatica ed esplicita, diritti indipendenti, supporto indisponibile, sessione scaduta, identità divergenti, percorsi malformati e sorgente EVO locale. SQLite su file temporaneo, campi distinti per tipo, chiavi con apici, seek indietro, riapertura, scritture rifiutate e stato precedente conservato.
- BUILD VERIFIED per i tre oggetti target e libhn_media.a. Il collegamento parziale con libsqlite3.a 3.46.1 risolve i riferimenti sqlite3_. Restano riferimenti al runtime come fcntl, pread, pwrite, ftruncate, dlopen e pthread. Nessuna dimostrazione di collegamento finale o locking sul filesystem della console.
- Il test verifica i dati inviabili a EVO. Non esegue il decoder, non usa servizi remoti e non prova l’interfaccia o l’integrazione end-to-end.

### Trasferimento e spazio in Fase 3

In `build.hvjRVrEa` entrambe le suite native sono passate. transfer_test ha interrogato il tmpfs Linux e verificato percorso mancante, sola lettura simulata, spazio sconosciuto o insufficiente, prenotazioni e overflow. Ha scritto quattro byte di prova, chiuso e riaperto il parziale, controllato la ripresa, aggiunto quattro byte, confrontato tutti gli otto byte e rinominato il risultato nel tmpfs effimero. Nessuna richiesta HTTP reale.

Le fixture di risposta includono 200, 206, 401, 403, 416 e 503, identità diversa, unità errata, ETag debole o cambiato, offset, totale e lunghezza incoerenti. Provati percentuale, stima, velocità e dati ignoti. Ripetuti anche test di selezione e riapertura SQLite. Questo non simula un riavvio dell’app con coda persistente. Le prove hardware restano da autorizzare.

### Coda persistente in Fase 3

HOST TESTED per DL-001 e DL-004 con `native/tests/queue_test.cpp`. Un film e due episodi sintetici sono stati ritrovati in ordine dopo chiusura e riapertura del DB, incluso un checkpoint di 4 byte su 8. Verificati annullamento atomico del lotto in assenza di un permesso, ripetizione senza duplicati, volume diverso, byte decrescenti, variazioni di ETag o totale, sessione scaduta, lunghezza incoerente e riga malformata. Le tre suite host sono passate. BUILD VERIFIED per gli oggetti target e i due collegamenti parziali documentati in BUILD.md. La chiusura ordinata di SQLite non dimostra recupero dopo arresto improvviso, trasferimento reale o disponibilità offline.

### Riapertura di un file temporaneo e link diagnostico

Quarta prova HOST TESTED su Linux, quattro eseguibili superati. Rieseguiti i test di selezione e trasferimento. La suite della coda crea in tmpfs un file esclusivo, registra 4 byte dopo fsync, chiude e riapre file e DB. Provati file vuoto, dimensioni maggiori e minori del checkpoint, volume errato, directory e descrittore invalido. A 8 byte su 8 si richiede ancora verifica di integrità. Nessuna prova di blackout o corruzione a parità di lunghezza. Il nuovo link_probe su host conserva separatamente 4 500 ms e 10 byte su 100 per lo stesso film in un unico DB in memoria.

BUILD VERIFIED per il solo ELF diagnostico con i moduli del fork. I dettagli dei simboli e dei riferimenti dinamici sono in BUILD.md. L’esecuzione della variante target e la verifica della baseline su hardware rimangono in attesa di autorizzazione separata.

### Verifica SHA-256 di DL-005

HOST TESTED nella quinta prova con quattro eseguibili superati. Riferimenti prodotti con hashlib.sha256 di Python su `abcd`, `abcdefgh` e 100 000 byte `a`. In queue_test verificati prefisso e file completo, alterazione di un byte senza cambio di dimensione, riferimento assente, caratteri non esadecimali, lunghezza errata, volume diverso e lettura su più blocchi con offset del descrittore invariato. BUILD VERIFIED per il nuovo ELF diagnostico, senza esecuzione target. Mancano ancora verifica del container e delle tracce, attestazione del riferimento per variante, casi segmentati e prove offline reali.

### Fase 3 — applicazione personalizzata

HOST TESTED in build.lpyMmNDU. Passati media_test, transfer_test, queue_test, link_probe e app_test. Quest’ultimo esegue il ciclo adattato di EVO con SQLite e disegno FreeType, salva due schermate PNG 1920×1080 con etichetta DATI DI PROVA. Ispezione visiva di Home e Download. Un film ha 50% di visione e 25% di trasferimento. L’episodio completato non appare tra le visioni da riprendere. Verificati stick simulato, croce direzionale, conferma tenuta, limiti dell’elenco, ritorno con focus conservato, schermata vuota, DB danneggiato invariato, directory assente, errore di avvio e presentazione, chiusura idempotente. Il test usa una piattaforma in memoria e non esercita SDL2 PS5, pad reale, playback o rete. Su console verificare separatamente primo frame, input a caldo, riaggancio, uscita, volume applicativo, audio e sincronizzazione video.

### D-020 — ripresa della sessione locale

HOST TESTED su cinque eseguibili. app_test usa PlayerFixture solo sul sistema Linux. Le chiamate non previste nella fixture interrompono il test. Apertura negata per integrità insufficiente, errore del controller, ripresa a 51 secondi, seek indietro confermato a 27,125 secondi, scarto di anteprima, NaN, posizione oltre la durata e seek pendente. Il DB riaperto restituisce 27 125 ms. Controllati anche doppio aggancio, cambio di sorgente senza arrestare la nuova riproduzione, stato Finished esplicito, ripartenza da zero e fallimento di scrittura su DB in sola lettura.

BUILD VERIFIED per sessione e adattatore nell’ELF. Oggetto del controller compilato e link parziale verificato separatamente. Nessun video decodificato, streaming reale, prova audio, sincronizzazione A/V o verifica su PS5.

## D-021 — Riproduzione di prova

HOST TESTED su Linux nel container isolato. Superati media_test, transfer_test, queue_test, link_probe e app_test. Quest’ultimo mantiene il controller fittizio di D-020 e aggiunge test con veri demux, decodifica e ricampionamento, input sintetico e coda audio simulata a tempo reale. Video testsrc2 MPEG-4 Part 2, 320 × 180 a 24 fps con AAC 440 Hz, sei secondi. Controllati pixel distinti nella superficie, segnale PCM non nullo, oltre 200 000 campioni per canale accodati, pausa stabile, ripresa, seek avanti e rilascio del dispositivo simulato.

Posizioni osservate nel DB riaperto in build.FBGImXdv dopo uscita durante la riproduzione, Cerchio e fine naturale rispettivamente 1292, 1417 e 6000 ms. Solo l’ultima è completata. Verificati ritorno alla Home, due ulteriori aperture nella stessa app, esclusione del secondo worker, arresto immediato ripetuto e rifiuto di URL, percorso diverso, offset negativo, file assente, digest errato, contenitore corrotto, file solo audio e uscita audio indisponibile. Il messaggio “moov atom not found” è atteso per il file corrotto. Revisione di player.png e correzione della visualizzazione del segno ±.

BUILD VERIFIED per lo stesso codice e l’adattatore SDL target. UNVERIFIED per dispositivi reali, sincronismo percepito, decodifica assistita, H.264/HEVC, flussi lunghi o discontinui, arresto forzato e fonti remote.

## D-022 — Prima verifica hardware progressiva

Stato HARDWARE TEST PENDING per tutti i punti. Su host superati i confronti D-022 in BUILD.md. L’immagine dati non è qualificata per l’avvio. Nessuna installazione o prova hardware autorizzata. Prima di procedere servono una modalità di avvio documentata e consentita, risoluzione dei moduli e dei percorsi dell'app, controllo dell’identità e autorizzazione separata dell’utente. Non modificare la console o i privilegi per risolvere un errore.

| Passo | Criterio di superamento | Evidenza da raccogliere |
| --- | --- | --- |
| 0. Provenienza | Hash e manifest corrispondenti, runtime e permessi noti | Commit, artefatto, ambiente, modello, firmware esatto, modalità video e audio |
| 1. Avvio | Home in italiano, nessun errore di import, splash rilasciato, chiusura pulita | Tempo al primo frame e codici di uscita |
| 2. UI | Canvas 1080p leggibile senza tagli, corretta scala su display Full HD e 4K | Foto senza dati personali e frame time |
| 3. DualSense | Croce e stick spostano il focus, X apre, Cerchio torna, niente doppia conferma, riconnessione recuperata | Sequenza Home, Continua, Download e ritorno |
| 4. Storage | Verificare solo directory consentite e isolate. Senza /download0 scrivibile compare modalità temporanea. Nessuna scrittura su USB implicita | Percorso logico, spazio, esito ed eventuali errori |
| 5. Video e audio | Volume iniziale basso. Quadrato apre il test da /app0/media/check.mp4, immagine in movimento e tono 440 Hz, nessuna doppia superficie | Avvio, latenze, pause, scatti, ritardo e interruzioni. Per misurare drift usare poi segnali sincronizzati dedicati |
| 6. Trasporto e SQLite | X sospende e riprende, sinistra/destra cercano ±1 s, Cerchio torna. Dopo uscita ordinata e riavvio ripresa dal punto salvato solo con DB persistente | Confrontare tempi, completamento a 6 s, ripartenza da zero e libreria invariata |
| 7. Errori | Con fixture dedicate mancanti o alterate la UI segnala il problema e consente il ritorno | Nessuna modifica ai dati reali, nessuna credenziale nei log |
| 8. Stabilità | Dieci cicli consecutivi e chiusura durante apertura, riproduzione e pausa. Nessun blocco, audio residuo o crescita continua di memoria/handle | Tempi, picco e andamento memoria, risultato per ogni caso |

Fermare la prova al primo rischio per dati, richiesta di privilegi o blocco ripetibile. Separare risultati per firmware. Allegare solo diagnostica priva di dati sensibili. Nessuna estensione automatica dell’esito al catalogo, a contenuti lunghi o ad altri formati.

## D-023 — Primo frame prima del trasferimento integrale

HOST TESTED. TLS in memoria con verifica peer e hostname, coppia BIO limitata a 32 KiB per direzione, alimentazione a blocchi di 4096 byte e AVIO non ricercabile da 32 KiB. Primo fotogramma decodificato dopo 16 384 byte di media inviati su 600 771 (2,73%, escluso overhead TLS). Il percorso nominale ha decodificato 144 frame. Seconda esecuzione con timeout iniettato al primo frame, verificati errore AVIO, trasferimento incompleto e mancato completamento della sequenza. Il messaggio “Packet corrupt” è atteso in questa prova. Handshake respinto con hostname diverso e certificato non attendibile. I buffer indicati non includono la memoria dei codec e del demuxer.

UNVERIFIED per rete fisica, HTTP, catene di fiducia e orologio della console, sessioni reali, adattamento di qualità, ripresa dopo interruzione, audio in streaming e presentazione del frame in app. Nessuna prova sulla fonte originale.

## D-024 — Download su TLS in memoria

HOST TESTED sul file di D-023. La sorgente di prova legge i byte da un MP4 temporaneo. Le intestazioni Range, la variante e i permessi sono simulati. Digest prodotti con sha256sum sul file originario prima del trasferimento. Primo intervallo di 32 768 byte, fsync, chiusura e riapertura di SQLite e file, nuova sessione TLS, controllo dei byte già presenti e ricezione fino a 600 771 byte. Verificati checkpoint finale, SHA-256 e cmp con il file originario.

Rifiutati sessione scaduta, cambio di variante a ETag invariato, cambio del digest integrale, 200 sulla ripresa, spazio insufficiente e prefisso alterato a dimensione invariata. Timeout prima dei dati seguito da nuovo tentativo. Timeout dopo 8192 byte su un altro lavoro con checkpoint fermo a zero, byte conservati e seconda scrittura rifiutata. Ripetuti anche i test D-023. BUILD VERIFIED per il solo oggetto transfer_guard.o. Non è stato eseguito un download HTTP, un riavvio della console o il recupero della scelta da DB.

## D-025 — Navigazione e superfici

HOST TESTED. In aggiunta al percorso normale, selezionare Download, aprire la prova con Quadrato su file mancante, attendere lo stato di errore, premere Cerchio e verificare sia il bordo rosso della scheda scelta sia la destinazione effettiva di X. La prova impone il ritorno alla Home e il successivo ingresso in Download. Il caso non scrive nella libreria.

Per home, continue, downloads, player, player-error e home-return vengono prodotte due catture ciascuna. Verificata per ogni pixel la corrispondenza con i quattro pixel di uscita dopo scaling software 2× con libswscale. Il test copre il ridimensionamento del canvas, senza riprodurre il driver video della PS5, l’overscan del televisore o una UI disegnata nativamente in 4K. L’esportazione dei PNG altera i tempi della prova. Non usare queste durate come benchmark.

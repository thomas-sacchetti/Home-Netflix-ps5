# Roadmap Home-Netflix-PS5

Stati: `NOT STARTED`, `IN PROGRESS`, `BLOCKED`, `IMPLEMENTED`, `BUILD VERIFIED`, `HOST TESTED`, `HARDWARE TEST PENDING`, `HARDWARE VERIFIED`.

## Fase 0 — Audit e protezione repository

**COMPLETATA** per l'inventario iniziale e la documentazione.

- Repository originale, tecnologie, backend, frontend, APIs, modello dati e dipendenze documentati.
- Stato Git, branch, remote e ambiente Windows ricontrollati. La branch attiva è `codex/ps5-phase0-audit`; è stata creata manualmente dall'utente.
- Documentazione persistente creata; master prompt originale conservato integralmente in `docs/MASTER_PROMPT.md` (27 sezioni, copia SHA-256 identica all'allegato).
- Criteri di accettazione identificati in `REQUIREMENTS.md`.
- La build non faceva parte della Fase 0. L'ambiente è stato predisposto dall'utente e poi verificato durante la Fase 2.

## Fase 1 — Selezione della base nativa

**COMPLETATA per il confronto e la scelta della baseline.** EVO è la base tecnologica del porting. Idoneità dei singoli componenti e hardware restano da verificare.

- EVO, VLC PS5 e BFplayer clonati in cartella temporanea e analizzati a livello di sorgente.
- Revisioni registrate in `DEPENDENCIES.md`; nessun codice community importato nel repository principale.
- **Baseline host selezionata e compilata:** EVO Player. La compatibilità 13.60 è un upstream claim; non è stata verificata sulla console.
- VLC rimane confronto player/UI; BFplayer rimane candidato di riuso selettivo soprattutto per SQLite e moduli scanner.
- Verificare confini UI/submodule, integrazione Home-Netflix, licenze e hardware prima della distribuzione.
- Licenze GPL e dipendenze transitive richiedono review completa prima di copiare/modificare o distribuire codice.

## Fase 2 — Build di riferimento

**BUILD VERIFIED — baseline host EVO completata; nessuna verifica hardware.**

- WSL2 Ubuntu 24.04 e Docker Desktop sono stati verificati; immagine linux/amd64 costruita con il Dockerfile EVO.
- Checkout e submodule sono stati verificati rispettivamente ai commit e94b9306f3a18f4aef6369e80f11644ea7f53992 e 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f.
- SDK v0.42, PacBrew v0.39 e FFmpeg 7.1.1 minimal sono stati verificati; health check SDK riuscita.
- App EVO compilata e impacchettata in .ffpfsc; formato FPKG non dimostrato. Suite host: 300/300.
- Errori dei bind mount Windows e percorso di build riuscito su WSL ext4, hash e formati sono registrati in BUILD_BASELINE_EVO.md.
- Dopo la pausa archiviati 190 file su D e verificata una exFAT autonoma dello staging EVO. D-013 delimita il riuso. La prova non include avvio né FPKG.
- Nessun sorgente community è stato integrato nel repository principale; nessun deploy o test console è stato fatto.

## Fase 3 — Integrazione Home-Netflix-PS5

**BUILD VERIFIED per l’integrazione nativa.** Struttura, modello, interfacce e profilo EVO integrati preservando il progetto originale. Nucleo C++17, adattatore del player, sonda di spazio e SQLite collegati in un ELF diagnostico. Regole di scelta, DB, stime, risposte simulate, coda, lunghezza e SHA-256 dei parziali riaperti testati su host. D-019 collega il nucleo al ciclo applicativo in un primo ELF personalizzato con viste native. D-020 collega la sessione e compila il controller separato. D-021 integra il percorso software locale EVO nel profilo e verifica il ciclo su host. Restano i riferimenti per variante e la conferma delle dipendenze in esecuzione. Verifica hardware anticipata preparata in TESTING.md.

## Fase 4 — Design system e navigazione

**IN PROGRESS.** Prime viste e focus anticipati in Fase 3. Implementare token dark/red, componenti TV, stati accessibili, focus e percorsi DualSense nella UI della base selezionata. Validare almeno una schermata reale con fixture marcate. D-025 verifica ritorno e focus dopo errore e scala 2× di sei stati su host. Restano leggibilità a distanza e prove su hardware.

## Fase 5 — Interfaccia completa

**IN PROGRESS per le sole viste anticipate.** Splash, Home, Film, Serie, dettagli film/serie, stagioni/episodi, ricerca, libreria, trasferimenti e impostazioni. Nessun placeholder deve essere presentato come funzione operativa; usare fixture identificate. Applicare SCR-012/013 a dettagli e sezione Download con indicatori offline e selettore del volume.

## Fase 6 — Database e libreria locale

**IN PROGRESS per posizione e coda, anticipate in Fase 3.** Modellare i campi originali, schema locale, preferiti, cronologia, progressi, copertine, file, migrazioni e recupero. Valutare concretamente SQLite e i moduli BFplayer senza integrare l'intero player. Separare progressi di visione e trasferimenti, persistere i lavori e le copie per volume. Applicare DATA-001/002 fin dallo schema iniziale.

## Fase 7 — Integrazione player

**IN PROGRESS.** Prova locale anticipata in D-021. Collegare la UI al player già presente nella base, testare media locali autorizzati, controlli, seek, audio, sottotitoli, resume, episodio successivo e prestazioni misurate. Verificare MODE-001…003 e STR-001…004 su fixture autorizzate. Preferenza locale, scelta esplicita e ripresa comune.

## Fase 8 — Catalogo e networking

**IN PROGRESS per la fattibilità, accesso alla fonte bloccato.** D-023 prova TLS in memoria e decodifica progressiva su host. Documentare sorgente/configurazione originale. Realizzare un provider isolato solo dopo aver verificato autorizzazione e percorsi API supportati. Gestire timeout, errori e perdita rete; non sostituire la fonte. Verificare separatamente diritti di streaming, download e fruizione offline, sessioni e TLS.

## Fase 9 — Gestione dei media

**IN PROGRESS.** D-024 verifica il trasferimento di un file diretto sintetico su TLS in memoria e il recupero della coda SQLite. Restano da qualificare riferimenti e permessi reali, persistenza della variante, cancellazione e recupero degli scarti. Applicare DL-001…006 e STO-001…003 a film, episodi e stagioni.

## Fase 10 — Ottimizzazione e QA

**NOT STARTED.** Test unitari, integrazione, navigazione, analisi memoria, prestazioni, sicurezza e licenze. Distinguere host, build e hardware.

## Fase 11 — Verifica hardware

**HARDWARE TEST PENDING.** Manuale su firmware 13.60 e ambiente indicato dall'utente: avvio, rendering, DualSense, rete, storage, persistenza, player, audio, stabilità e log. Verificare separatamente offline senza rete, interruzioni e destinazioni USB/interne.

## Fase 12 — Packaging e distribuzione

**IN PROGRESS per la sola fattibilità.** Release e prove hardware in sospeso. D-012, BUILD-002, DIST-002…005 e DATA-001/002 richiedono un’unica base, manifest, generatori separati e verifica dei dati negli aggiornamenti. Valutare prima exFAT se più semplice, mantenere FPKG come traguardo finale indipendente. Conservare ELF e FFPFSC diagnostici. Verificare licenze, integrità, parità, interoperabilità, icone, metadati e changelog prima del rilascio. Nessuna pubblicazione senza autorizzazione.

## Prossimo passo esatto

Per la fonte originale ottenere evidenza delle operazioni autorizzate e dei dati realmente disponibili per la scelta della variante e l’integrità. Per il target confermare un contratto di avvio autorizzato, import e percorsi prima di proporre la prova D-022. In parallelo proseguire il design TV e la navigazione su host, senza abilitare azioni di rete prive di supporto. Push e prove sulla console richiedono ciascuno autorizzazione esplicita.

# Problemi noti e blocchi

- WSL2 Ubuntu 24.04/Docker sono stati verificati dalla sessione e la baseline EVO è BUILD VERIFIED. Il sandbox standard nega l'avvio WSL con E_ACCESSDENIED; l'accesso è riuscito con richiesta autorizzata.
- La submodule ps5-homebrew-ui è stata recuperata al commit 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f; README, LICENSE e THIRD_PARTY_NOTICES sono stati consultati. La review completa degli asset e delle licenze transitive resta aperta.
- EVO documenta e dichiara compatibilità/test su firmware 13.60 (UPSTREAM CLAIM). La nostra build non è stata eseguita sulla console; il check SDK ha rilevato la tabella 12.70 e il signer riporta firmware version 0x0, che non prova 13.60.
- EVO conserva recenti e preferiti come testo. SQLite è ora compilato nel modulo di prova con link ELF diagnostico. Restano da verificare runtime, VFS, spazio libero e locking del target, migrazioni e dati condivisi tra formati.
- Il pipeline originale Playwright/Chromium, yt-dlp e FFmpeg non è portabile per presunzione. Il porting del catalogo e dell'acquisizione dipende da autorizzazione, API tecnicamente supportate e runtime locale.
- Nessun campione prodotto dal downloader è stato ispezionato per codec, profilo, container e audio; estensione .mp4 non è sufficiente. La suite EVO usa test host/fixture, non verifica i media originali Home-Netflix.
- Il build EVO ha prodotto .ffpfsc tramite MkPFS; FPKG non è dimostrato e l'opzione .pkg non è stata eseguita.
- Licenze GPL e notices di VLC, EVO, BFplayer e dipendenze/asset richiedono review completa prima di copiare o distribuire codice.
- L'accesso GitHub standard nel sandbox ha avuto un errore DNS; con richiesta di rete approvata, ls-remote e clone dei tre candidati sono riusciti. Le prove indicano accesso intermittente, non assenza permanente.
- Il branch codex/ps5-phase0-audit è stato creato dall'utente e risulta attivo. Non considerare .git permanentemente sola lettura; ACL e policy del sandbox vanno valutati al momento di una scrittura Git.
- I bind mount Windows hanno rifiutato il ripristino timestamp durante tar e cp -a. La build completa è riuscita su copia WSL ext4 esatta, eseguita come UID 1000 senza patch dei sorgenti.
- Il build package EVO ha escluso BrowserPS5/Web perché assets/bps5 non è presente; lo strumento fetch_browserps5 non è stato eseguito.
- Il volume Docker evoplayer_ps5_sdk contiene ora FFmpeg 7.1.1 minimal, che ha sostituito FFmpeg 7.0.1 di PacBrew. Volumi non rimossi.
- Suite host EVO: 300/300 passati; rimangono non verificati Home-Netflix, DualSense su console, riproduzione, rete, prestazioni, FW 13.60 e installazione.
- Nessun tool globale installato. Push dei sei commit fino a de0db3a completato con autorizzazione. Nessun deploy o test hardware.
- Risolto il rischio di perdere gli artefatti temporanei con archivio locale verificato su D. La copia è esclusa da Git. Vedere BUILD_BASELINE_EVO.md.
- D-011 richiede percorsi di rete con TLS verificato, sessioni isolate e autorizzazioni distinte. La modalità di rete di EVO non è sufficiente senza verifica, come documentato in COMPATIBILITY.md. Il profilo minimal privilegia la lettura, da verificare assemblaggio MP4 e recupero dei parziali.
- Sonda statfs e controllo fstat collegati nel solo ELF diagnostico. L’accesso e la scrittura su interno e USB restano UNVERIFIED. Coda e file si riaprono su host. Mancano il trasferimento autorizzato, l’identificazione stabile di percorso e variante, la disponibilità di riferimenti affidabili per il confronto SHA-256 e la verifica del formato e la riconciliazione automatica all’avvio.
- D-012 resta da provare tra formati e negli aggiornamenti. Una exFAT interna al contenitore non attesta un’immagine autonoma. La voce UFS2 `.ffpkg` di ShadowMount Plus è distinta dal pacchetto FPKG. La successiva prova separata su EVO ha convalidato i file dell’immagine autonoma sul solo host.

- Risolti i simboli mancanti del link SDL2 in D-019. La build applicativa è un profilo ridotto. La compatibilità fra presentazione SDL e video EVO, il renderer accelerato e la persistenza effettiva restano aperti. Il generatore usa intervalli di righe vincolati ai blob approvati. Nessun aggiornamento automatico della revisione.
- La vista legge al massimo 512 righe per elenco all’avvio. Il servizio di playback operativo e la provenienza delle varianti e dei relativi digest restano da integrare.

- D-020 ha rimosso la dipendenza diretta del controller adattato dal singleton EVO. Restano da collegare i servizi video, audio, metadati e sorgenti. Non avviare un secondo proprietario dell’uscita video. L’oggetto del controller non è incluso nell’ELF applicativo.
- La sessione copre una singola apertura validata e la chiusura ordinata. Restano da provare il salvataggio periodico, gli arresti improvvisi, la segnalazione della fine reale del media e più aperture senza riavvio.

## Dopo D-021

La prova locale risolve il primo collegamento audio/video, il riconoscimento del termine e le riaperture previste in D-020. Resta separato il controller monolitico EVO. Da misurare latenza, memoria, durata delle operazioni SQLite e del join, drift, cambio di formato e frame persi. Il profilo limita il video a 1920 × 1080 e non gestisce tutti i casi di timestamp o interleaving. Seek durante pausa rinviato alla ripartenza. Nessun salvataggio periodico garantito. Confermare disponibilità di /app0, /download0, audio SDL, statfs e moduli a runtime.

## D-022 — Qualifica del pacchetto

Mancano il contratto di avvio consentito, metadati applicativi validati e prova di risoluzione delle dipendenze e dei percorsi. L’immagine di sviluppo non costituisce un pacchetto installabile. Non proporre deployment finché queste condizioni restano aperte. Piano progressivo in TESTING.md.

## D-023 — Limiti del test TLS

L'indice MP4 iniziale è un prerequisito della fixture. Con indice finale, formati segmentati o necessità di range rivalutare separatamente il trasporto. La sonda rileva un timeout iniettato e non esegue recupero automatico o gestione di sessione. La fiducia temporanea è confinata al test.

## D-024 — Dipendenze della ripresa reale

Un ETag forte da solo non attesta la variante o i byte. Non è documentato che la fonte originale renda disponibili identificatori di rappresentazione stabili e digest per file o prefisso. Il test mantiene la scelta in memoria, senza migrare il DB. I byte oltre il checkpoint richiedono riconciliazione esplicita. Nessuna promozione a copia offline o prova su volumi PS5.

## D-025 — Verifica visiva residua

Lo scaling puntuale usato per il controllo dei pixel non predice la qualità di filtraggio di SDL sulla console. Restano da misurare leggibilità, area sicura, latenza del controller e frame time senza esportazione PNG.

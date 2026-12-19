# Preparazione Windows e build baseline

## Stato verificato al 19 dicembre 2026

- Windows AMD64, Git 2.51.0, Python, Node.js e launcher WSL sono disponibili secondo l'utente. Docker Desktop 4.103.0 è riferito dall'utente.
- Git Bash è installato in C:\Program Files\Git\bin\bash.exe; il comando bash.exe non è nel PATH corrente.
- WSL2 Ubuntu-24.04 / Ubuntu 24.04.5 LTS è stato verificato; l'integrazione Docker dentro WSL funziona.
- Docker Engine 29.10.2 Linux AMD64 e Docker Compose v5.8.1 sono stati verificati. Docker Desktop non è esposto nel PATH PowerShell e non serve per i comandi sotto, eseguiti da WSL.
- Prima del packaging erano liberi 22,123,954,176 byte su C: e 537,917,603,840 byte su D:. Il daemon Docker vede circa 16.3 GB RAM.
- Nessun compiler/toolchain globale è stato installato. Il percorso usa l'immagine Docker pin-nata della revisione EVO.

La revisione candidata per la baseline è EVO Player e94b9306f3a18f4aef6369e80f11644ea7f53992. Le istruzioni seguenti sono riferite ai file docs/build/building.md e docs/build/packaging.md di quel commit, non al Dockerfile Python di Home-Netflix.

## Prerequisiti richiesti dal percorso EVO documentato

| Componente | Necessità | Dettaglio |
|---|---|---|
| Windows 10 21H2 o Windows 11 | Necessario | L'autore documenta host Windows con WSL2 |
| WSL2 | Necessario per il percorso Windows documentato | Backend WSL2 di Docker Desktop |
| Ubuntu 24.04 LTS | Ambiente consigliato e versione del container di build | La toolchain/container EVO è Ubuntu 24.04; la distro utente WSL è utile per VS Code e diagnosi, mentre Docker esegue il proprio container |
| Docker Desktop for Windows | Necessario per il percorso riproducibile EVO su Windows | Selezionare il backend WSL2 e abilitarne l'integrazione |
| Git for Windows + Git Bash | Previsto dalle istruzioni host upstream | Git e Git Bash risultano installati; Git Bash non è nel PATH. I comandi docker compose riportati sotto possono essere eseguiti da PowerShell senza aggiungere una shell al PATH |
| Spazio disco libero | Necessario | Upstream indica circa 25 GB per immagine, SDK, FFmpeg e build tree |
| Risorse Docker | Necessario | Upstream suggerisce almeno 4 CPU e 8 GB RAM |
| PS5 durante la build | Non necessaria | Necessaria solo per verifiche hardware successive |

### Toolchain nel container; non installarli globalmente su Windows

| Componente | Pin della revisione | Ruolo |
|---|---:|---|
| Ubuntu | 24.04 LTS | Host del container |
| LLVM/Clang/LLD | 18 | Cross build e linker; upstream avvisa sul rischio ABI se si cambia versione |
| PS5 Payload SDK | v0.42 | Cross toolchain/headers |
| PacBrew repo | v0.39 | Librerie PS5 statiche, incluse SDL2, OpenSSL, libass, freetype, harfbuzz, fribidi, RmlUi |
| CMake / Ninja | 3.31.6 / 1.12.1 | CMake supporto/compile database e tool ausiliari |
| Python | 3.12.3 nel container | Script di build e packaging |
| zlib statica | 1.3.2 | Utility host del converter |
| FFmpeg | 7.1.1 | Build separata tramite script EVO; profilo minimale configurato dal progetto |

Gli script applicativi richiedono nel container clang/clang++, sha256sum, python3, make, llvm-nm, prospero-clang e prospero-clang++. Non installare CMake, Clang, FFmpeg o Python 3.12 nel Windows host per questo percorso: vengono pin-nati nel container o preparati nel sysroot.

## Istruzioni Windows di setup — completate dall'utente

L'utente ha riferito di aver completato i passaggi seguenti e i comandi sono stati verificati dalla sessione quando l'accesso WSL/Docker è stato autorizzato. Questa procedura resta come riferimento e non va ripetuta senza necessità.

1. Verificare Windows con Win+R → winver. Se il sistema è precedente a Windows 10 21H2, fermarsi e comunicare la versione.
2. Aprire PowerShell come amministratore e installare WSL2 con la distribuzione consigliata:

       wsl --install -d Ubuntu-24.04

   Riavviare Windows se richiesto. Al primo avvio di Ubuntu scegliere nome utente e password Linux. La password non viene mostrata mentre si digita. Non cambiare impostazioni BIOS/UEFI se la virtualizzazione risulta disabilitata: chiedere assistenza prima di intervenire.

3. Scaricare e installare Docker Desktop for Windows dal sito ufficiale Docker. Durante il setup selezionare il backend WSL2. Dopo l'avvio, in Docker Desktop verificare Settings → General → “Use the WSL 2 based engine”; in Settings → Resources → WSL Integration abilitare Ubuntu-24.04, se la voce è disponibile.
4. Verificare almeno 25 GB liberi sull'unità che ospita i dati Docker. In Docker Desktop assegnare almeno 4 CPU e 8 GB RAM, compatibilmente con le risorse reali del PC.
5. Chiudere e riaprire PowerShell, quindi verificare:

       wsl --status
       wsl --list --verbose
       docker version
       docker compose version
       git --version

   WSL deve indicare versione 2 per Ubuntu-24.04; Docker deve mostrare client e server raggiungibili. Inviare gli output testuali, oscurando eventuali dati personali.

Riferimenti ufficiali: Microsoft WSL install guide (https://learn.microsoft.com/windows/wsl/install) e Docker Desktop WSL 2 backend (https://docs.docker.com/desktop/features/wsl/). Seguire le schermate aggiornate del produttore: non installare pacchetti compiler separati nel sistema Windows.

## Baseline EVO dopo la preparazione

Il checkout audit è sotto %TEMP%/hnps5-community-source-audit/EVO-PLAYER-PS5, commit e94b9306f3a18f4aef6369e80f11644ea7f53992. La submodule third_party/ps5-homebrew-ui è presente al gitlink 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f. La baseline host è stata compilata da una copia temporanea su filesystem Linux WSL perché tar e cp -a non riescono a ripristinare i timestamp sui bind mount Windows. Nessun sorgente è stato copiato nella working tree principale.

Dopo che l'utente conferma i prerequisiti, il flusso documentato upstream è:

    Set-Location "$env:TEMP\hnps5-community-source-audit\EVO-PLAYER-PS5"
    docker compose build
    docker compose run --rm ps5-dev bash

Nel container:

    ./scripts/setup-sdk.sh
    ./scripts/build-ffmpeg.sh --profile minimal --install
    ./scripts/package-app.sh --ffpfsc

La Fase 2 è completata: immagine, SDK, FFmpeg, app .ffpfsc e suite host 300/300 sono documentati in BUILD_BASELINE_EVO.md, inclusi comandi, errori, workaround, toolchain e SHA-256. Il comando upstream di esempio aggiunge --usb-remote per il build di test; questa opzione è stata usata senza deploy. La compilazione non ha modificato i file sorgente tracciati del checkout EVO.

Il root CMake EVO dichiara che i Makefile per progetto sono canonici; il build del prodotto e il packaging sono orchestrati da script EVO. Non usare il root CMake come se producesse da solo l'app completa.

## Formati in uscita e due percorsi di release

La baseline ha prodotto PPSA99039.ffpfsc tramite MkPFS; i dettagli e SHA-256 sono in BUILD_BASELINE_EVO.md. Non è stato generato .pkg o FPKG, né verificata l'installazione sulla console. L'estensione .pkg descritta da upstream non prova da sola che il risultato sia FPKG.

## Prossimo passo

Per D-012 valutare prima l’immagine exFAT se più semplice da generare e verificare. FPKG resta un obiettivo finale autonomo. La priorità corrente rimane lo sviluppo delle funzionalità. Nessuna verifica su console è implicita nella produzione di un file.

### Compilazione comune e packaging indipendente

1. Compilare la stessa revisione con le stesse dipendenze e risorse. Conservare ELF, inventario, log e hash in area locale. Produrre una directory applicativa priva di dati utente con eseguibile, moduli, metadati e risorse alla radice prevista.
2. Congelare il manifest del contenuto. Produrre in directory distinte immagine exFAT e pacchetto FPKG solo con strumenti supportati. Rilevare modifiche al contenuto comune ed escludere differenze di funzionalità fra formati. Conservare FFPFSC quando utile.
3. Per ciascun output registrare formato interno ed esterno, strumento, opzioni, dimensione, SHA-256 e verifica contro il manifest. Qualificare ogni formato separatamente con QA e hardware. Non includere database, configurazione, download o sessioni nell’immagine.
4. Verificare aggiornamenti e passaggio tra formati secondo DATA-001/002. Mantenere separati dati di prova e reali.

SOURCE VERIFIED nella baseline EVO. `scripts/package-app.sh` 747–766 e 780–797 distingue due operazioni opzionali sullo stesso albero. `scripts/setup-pfs-tool.sh` 15–16 fissa MkPFS a `6cb8313dfe0c988ac52617794553f343243d3a56`. Il README di quel checkout WSL, righe 394–421, espone `mkpfs pack exfat <directory> <output.exfat>` per un’immagine autonoma. Il percorso `pack folder` usato in Fase 2 comprime l’immagine interna senza conservarla a parte. Prima prova eseguita sull’albero EVO già compilato, senza ripetere la cross-compilazione. Vedere COMPATIBILITY.md per i limiti.

### Prova exFAT successiva alla baseline

BUILD VERIFIED per il solo albero EVO esistente. HOST TESTED per il confronto dei file. Docker Desktop è stato riavviato con `docker desktop start` senza modifiche alla configurazione. Immagine Docker identica a BUILD_BASELINE_EVO.md. Dalla radice del checkout WSL della baseline, con la directory di output vuota già creata su D e montata su /out, i comandi applicativi nel container sono stati

```sh
/workspace/.deps/MkPFS/.venv-linux/bin/python -m mkpfs pack exfat --no-progress --cluster-size 65536 output/app/PPSA99039 /out/PPSA99039.exfat
/workspace/.deps/MkPFS/.venv-linux/bin/python -m mkpfs verify --format exfat --require-game-files --source-dir output/app/PPSA99039 /out/PPSA99039.exfat
```

Container isolato con `--network=none --user 1000:1000 --read-only`, checkout montato in /workspace in sola lettura. Uscita separata `.local/exfat-e94b9306/PPSA99039.exfat`, 77 529 088 byte, SHA-256 `1d1850048b7c76f6f7a1edc3b11cf3d524a854225f773d78b885187677bd14e5`. MkPFS verify ha restituito 0 senza rapporto testuale. Un controllo Python separato in lettura ha verificato firma EXFAT, lunghezza, cluster da 65 536 byte, corrispondenza delle due aree di avvio, percorso delle catene FAT o contigue, nomi e contenuto dei 179 file e delle 12 directory contro l’archivio. Nessun montaggio o avvio. Il percorso exFAT è il primo candidato operativo per semplicità di generazione e confronto. La qualifica di release resta aperta.

## Verifica ripetibile del primo modulo nativo

Dalla radice del progetto in Ubuntu WSL, con Docker attivo, checkout EVO della Fase 2 e volume SDK esistente

```sh
bash native/verify.sh "$HOME/hnps5-phase2-EVO-baseline-local"
```

Da PowerShell nella stessa root

```powershell
wsl -d Ubuntu-24.04 --cd ~ --exec bash /mnt/d/PS5_Projects/Home-Netflix-ps5/native/verify.sh hnps5-phase2-EVO-baseline-local
```

Lo script controlla HEAD e UI, usa l’ID dell’immagine di Fase 2, monta sorgenti e SDK in sola lettura e disabilita la rete nel container. Clang++ C++17 compila ed esegue le fixture. prospero-clang++ produce gli oggetti per il target, llvm-ar crea libhn_media.a. Il collegamento parziale con ld.lld risolve le chiamate SQLite e salva gli altri import in watch-imports.txt. Nessuna generazione automatica di immagini.

Prima verifica con collegamento parziale in `.local/native/build.73gI5PuM/`. SHA-256 libhn_media.a `cafbc40476086dfb71b2df87e2753ac9f14a2ab4b7deb9c3cc0f6ea06ed4b3c5`, identico al primo archivio. Il container non consentiva l’esecuzione da /tmp. Il test host è stato eseguito da /out con DB temporaneo separato, senza modifica delle impostazioni.

### Seconda verifica della Fase 3

Lo stesso comando esegue anche transfer_test e compila cinque oggetti. Esito di questa prova in `.local/native/build.hvjRVrEa/`. Quattro oggetti in libhn_media.a (24 574 byte, SHA-256 `8852937a33f7c3895119861c737b4a613d12accaec61c18810615d877c3a1154`). Sonda storage_posix.o separata (1 712 byte, SHA-256 `270e671f8b6d871aacf347bb7c1a153b3d5237d404774cc3f495db4587710807`). Log e altri hash in build.log. ld.lld -r con la libc dell’SDK ha risolto statfs. Gli import residui sono riportati da llvm-nm in storage-imports.txt e watch-imports.txt. Questa verifica non collega la libreria al runtime finale di EVO.

### Terza verifica della Fase 3

Stesso comando, aggiunta la suite queue_test. In `.local/native/build.HStmehb0/` sono disponibili build.log, elenchi degli import e sei oggetti. La sonda rimane separata. Il link parziale SQLite include watch_store.o e download_queue.o.

| Artefatto | Byte | SHA-256 |
|---|---:|---|
| libhn_media.a (cinque oggetti) | 38 130 | `b29b841e25becd7eb342ce7bcb9432485794f6287163e70286caaa57c5b4b78c` |
| download_queue.o | 12 600 | `8ebbba79b5a0bd6bfb729aaed5e3c0586ec4522c99b2780b7df2acf0778e81e7` |

### Quarta verifica della Fase 3

`bash native/verify.sh "$HOME/hnps5-phase2-EVO-baseline-local"` eseguito da WSL nella radice del progetto. Uscita 0. In `.local/native/build.BLLCHfLm/` si trovano build.log con gli hash, elf-info.txt, elf-imports.txt, le prove host, i sei oggetti e l’ELF diagnostico. Archivio invariato rispetto alla terza prova.

| Artefatto | Byte | SHA-256 |
|---|---:|---|
| storage_posix.o | 2 800 | `a13fe83706d6cc1a64d2b566638633e3797da4d4f8409df1752509926d45fd74` |
| link_probe.elf | 4 386 680 | `f5e623829b3b1bfb017a624d00d626deabe3e957f1c31118438a82c9293cf484` |

`prospero-clang++` collega tests/link_probe.cpp, l’intero libhn_media.a, la sonda separata, libsqlite3.a e le librerie del runtime. `llvm-readelf -h -d` identifica ELF64 x86-64 little endian, DYN con flag PIE e dipendenze libkernel_web.sprx, libSceLibcInternal.sprx e libSceNet.sprx. `llvm-nm --defined-only --demangle link_probe.elf` conferma main, sqlite3_open, statfs, hn::probeSpace, hn::inspectPartial, hn::playLocal, hn::WatchStore::save e hn::DownloadQueue::pending. SHA-256 ELF confermato con Get-FileHash. La prova non avvia il file, non include il ciclo applicativo di EVO e non genera un pacchetto.

### Quinta verifica della Fase 3

Stesso comando WSL della quarta prova eseguito dalla radice del progetto. Uscita 0. Log, import e hash in `.local/native/build.omeGlPKW/`. Sette oggetti, cinque in libhn_media.a invariato, storage_posix.o e integrity.o collegati separatamente. La verifica aggiunge libcrypto.a al link. `llvm-nm --defined-only --demangle link_probe.elf` conferma anche hn::verifyBytes ed EVP_DigestInit_ex. Stesso tipo ELF e stesse tre dipendenze dinamiche della quarta prova. Il peso del file di prova non stima l’incremento dell’app EVO, che utilizza già OpenSSL.

| Artefatto | Byte | SHA-256 |
|---|---:|---|
| integrity.o | 2 848 | `eeaa032f77264c42d5031846b88a85b57acef500c40a58b904a9630f6029a492` |
| link_probe.elf | 10 213 904 | `e6b3fdcfc7cf96f64001bbd58b6fa32a02ef6bb333aa53686ae0eb0efa13a84f` |

## Prima build applicativa Home-Netflix-PS5

Il 19 dicembre 2026 eseguito in WSL dalla radice del progetto con la stessa immagine e lo stesso SDK delle verifiche precedenti.

```bash
bash native/verify.sh "$HOME/hnps5-phase2-EVO-baseline-local"
```

Dopo le quattro prove del nucleo lo script esegue native/app/build.sh nel container senza rete. Python genera il profilo temporaneo, Clang compila l’app host e prospero-clang++ collega il programma target con il backend SDL2. Il tentativo build.XITpZP1f ha superato i test host, poi ha segnalato 11 riferimenti mancanti. Aggiunti al link libiconv, SceKeyboard e SceImeDialog già presenti nell’SDK ed elencati dal Makefile EVO. Nessun simbolo fittizio. Seconda esecuzione terminata con codice 0.

In `.local/native/build.lpyMmNDU/`, build.log, app-info.txt, app-symbols.txt, Inter-LICENSE.txt e gli artefatti rimangono esclusi da Git.

| Artefatto | SHA-256 |
|---|---|
| Home-Netflix-PS5.elf, 10 907 824 byte | `5d4a9d499579314f38002dfcfebffe5fd3f72e07ec4ab3334cb4296545eb3020` |
| home.png | `63fbf9ee7401519f59d48c85decd6a840351c58f578510542cc9625c758b8639` |
| downloads.png | `9e0d572f69018a8b54862de98240d012320387b382402f8cc57a0311031f2e10` |
| libhn_media.a | `aad1952cf1a570e992b1106a284f18ceaf285cd17632019fe3066e3a5ace233a` |
| link_probe.elf | `f0d0cd54c7603d6ea35e47286b2ef484fabf2b2313284420f931a7088080116b` |

BUILD VERIFIED per il nuovo ELF64 x86-64 PIE. Verifiche con llvm-readelf -h -d, llvm-nm --demangle --defined-only e Get-FileHash. L’ELF diagnostico resta distinto da quello applicativo. Nessuna conversione, installazione, immagine exFAT o FPKG del fork in questa prova.

## Profilo con sessione e prova del controller (D-020)

Stesso comando WSL di D-019. Primo risultato in `.local/native/build.deI8Dmae/` con il controller originale separato. PlaybackController.o, 135 872 byte, SHA-256 `85fa3ef476cdec7f1f75bd973a108976f51a47fac545de0b9a8010624ec49d44`. Il successivo adattamento del servizio è riproducibile con native/verify.sh e native/app/build.sh. Ultimo esito in `.local/native/build.daFFbj03/`, uscita 0.

| File | Byte | SHA-256 |
|---|---:|---|
| Home-Netflix-PS5.elf | 10 925 328 | `5a970912a310bbdbe09c26b61c41a19203b08130d764940b03ebe0366aa859d8` |
| LibraryPlaybackController.o | 136 064 | `c11e43d1a9e72e067997f2c11d51897f3566e9e02ee7a2992bb851b5884eceb4` |

Le due esecuzioni hanno prodotto lo stesso ELF applicativo. Get-FileHash conferma il digest dell’ultima. I due PNG e il link diagnostico hanno gli stessi hash di D-019. Nel binario principale llvm-nm conferma HomeApplication::run, PlaybackSession::sample, resumeLocal e playLocal. Non risultano il controller concreto o PlayerFixture. ld.lld esegue un link parziale con -r per il solo esperimento multimediale. Il risultato intermedio rimane temporaneo nel container. Si conservano controller-imports.txt, media-imports.txt e build.log. Il codice di uscita positivo non indica che tutti gli import siano risolti.

## D-021 — Primo ELF con decodifica locale

Da WSL, nella radice, eseguire `bash native/verify.sh "$HOME/hnps5-phase2-EVO-baseline-local"`. Lo script richiama automaticamente `bash native/host-media.sh`, riutilizza `~/hnps5-host-ffmpeg-7.1.1/prefix` e genera il filmato con filtri lavfi. Nessuna ricompilazione della baseline. Container e pin di D-019, Clang 18.1.3. Per la prova Linux l'aggiunta di storage_posix.cpp ha risolto inspectPartial richiesto da integrity.cpp. Il target collega entrambi gli oggetti. Verifiche simboli, applicazione, test e prova separata del controller documentate nel build.log.

Output locale su D in `.local/native/build.FBGImXdv/`. BUILD VERIFIED, ELF x86-64 DYN. SHA-256 della singola esecuzione.

| File | Byte se rilevati | SHA-256 |
| --- | ---: | --- |
| Home-Netflix-PS5.elf | 38 015 856 | `a50f6344c2ae4b13e0e02e5c4f83c09c462f786496c99b06d9dba0ce39e19d14` |
| check.mp4 | 600 735 | `ce65b6810ddc6b549050c0d5791fe6dcc7915485672dbbadc350da45d67944d3` |
| link_probe.elf | 10 214 136 | `7cd826609d9df24aa3fb74cf04437661708140dc2e76edff4cf6686897ecadfb` |
| player.png | — | `4f7d4e8b3ea74e92e667994e4ab54fe773cae2f34ddf80758f9fea89f3cd9777` |

application.sha256 registra ELF, MP4 e licenza Inter. app-info.txt contiene gli import dinamici, app-symbols.txt i simboli definiti, app-imports.txt quelli esterni. network-symbols.txt isola i sei controlli di disponibilità a link. Il fotogramma catturato dipende dal tempo di esecuzione. Gli artefatti rimangono esclusi da Git.

## D-022 — Immagine exFAT di sviluppo

Checkpoint applicativo `a8c4797`. Ripetuto il comando D-021 nella medesima cache. `build.JFhIEJ2u` ha superato la suite e restituito gli stessi SHA-256 per ELF, MP4 e licenza Inter di `build.FBGImXdv`. Riproducibilità circoscritta a questi input e a questo ambiente.

Dalla radice in WSL, con almeno 512 MiB liberi sul volume di destinazione (501 GiB rilevati su D), utilizzare il risultato verificato della build.

```bash
bash native/package-dev.sh "$HOME/hnps5-phase2-EVO-baseline-local" .local/native/build.FBGImXdv
```

MkPFS 1.0.0, commit `6cb8313dfe0c988ac52617794553f343243d3a56`, ambiente della baseline. Container in sola lettura senza rete, output dedicato. Il comando verifica application.sha256, crea manifest.json e normalizza le date nello staging temporaneo. Esegue due pack exfat, verify con --source-dir, unpack, diff ricorsivo, controllo firma e dimensione del filesystem e cmp delle due immagini. Nessun montaggio o verifica --require-game-files. La prova riguarda l’integrità dei dati.

- `.local/native/exfat.RsfsoO77/Home-Netflix-PS5.exfat`, 39 583 744 byte, cluster 65 536, SHA-256 `65a6116730c17f498b45b4f45af50c5ea1aa8d02e6db712c7fea3245039f290d` ricontrollato con Get-FileHash.
- manifest.json, SHA-256 `a65e94a8cac222d449a345f0e9ec1c97123d5652b55053a12a888499252dc2b0`. Identità Home-Netflix-PS5, profilo development-data-only, ELF, hash dei sette file e dieci dipendenze NEEDED. SHA256SUMS, package.log ed elf-info.txt restano accanto all’immagine.
- Otto file estratti, 38 667 584 byte, due directory. ELF con font incorporato, media/check.mp4, manifest e cinque avvisi in licenses. Nessun database, log, segreto o modulo di sistema incluso. Il gruppo di avvisi di sviluppo non chiude gli obblighi di distribuzione.

## D-023 — Prova incrementale TLS e decodifica progressiva

Dalla radice WSL, dopo D-021, eseguire `bash native/verify-stream.sh "$HOME/hnps5-phase2-EVO-baseline-local" .local/native/build.FBGImXdv`. Nessun nuovo link dell’ELF. Stesso container, rete disabilitata, OpenSSL 3.0.13 Linux, FFmpeg host e moduli video EVO. Certificato e chiave effimeri in tmpfs. Il remux faststart è eseguito solo dal generatore host, senza ricodifica.

Output `.local/native/stream.MCLjPV9z/`, test.log e stream_test, SHA-256 dell’eseguibile `f52885e3a720feffa9a3af84b4645a95681094177c73e36cf84a3c4bfabd2190`. Input temporaneo stream.mp4 SHA-256 `4d441759fc089dc815d2837b38afab4b43bb6f7a16d978046342f5a88771d62d`.

## D-024 — Prova incrementale di trasferimento

Stesso comando WSL di D-023. `.local/native/stream.JtlUCk5W/` contiene test.log, stream_test SHA-256 `74a5670e3baef1d8e365128f180856f03c46d67146b8e001d5c996a3204010c5` e transfer_guard.o SHA-256 `eb1f922069a736bff39af45fe253ca33f12f9182d2207c643020ab92a97c7520`. Oggetto target compilato separatamente, nessun link nell’ELF di D-021. D-022 resta invariata. Nessuna nuova dipendenza esterna. Il confronto cmp è eseguito nel container prima del rilascio del tmpfs.

## D-025 — Controlli grafici incrementali

Da WSL, eseguire `bash native/verify.sh "$HOME/hnps5-phase2-EVO-baseline-local" --app-host`. Output `.local/native/views.lzYKVVIV/`, app_test SHA-256 `ff60cff73cf578a7d26c79c8246a6446b44b9370fb49a938eec9fc5ac295d657`. Dodici PNG con hash nel build.log. home-return.png SHA-256 `16925a73b79c2874386176bbc711bdd19f6fe71b9f94896872354d9e21c7f763` e player.png invariata rispetto a D-021.

Regressione del comando completo senza --app-host in `.local/native/build.WCOGg4XE/`. Cinque eseguibili host superati. BUILD VERIFIED per il medesimo ELF di D-021, SHA-256 `a50f6344c2ae4b13e0e02e5c4f83c09c462f786496c99b06d9dba0ce39e19d14`. MP4 invariato. D-022 resta rappresentativa di questi due file. Le sonde D-023/024 si eseguono separatamente con verify-stream.sh.

# Fase 2 — Build baseline EVO Player

Ultimo aggiornamento: 2026-12-19

## Esito e classificazione delle prove

- BUILD VERIFIED: il commit EVO e94b9306f3a18f4aef6369e80f11644ea7f53992, con la submodule UI prevista, è stato compilato e impacchettato nel container documentato.
- HOST TESTED: la suite EVO ha riportato 300/300 test superati e exit code 0.
- HARDWARE VERIFIED: non eseguito. Nessun deploy, installazione o avvio sulla PS5.
- FPKG: non prodotto né verificato. Il file prodotto è PPSA99039.ffpfsc.
- Home-Netflix-PS5: nessun sorgente community è stato integrato nella working tree principale; nessuna funzionalità originale è stata portata in questa milestone.

La build verifica il percorso host/container di EVO, non la compatibilità hardware della build Home-Netflix-PS5 né le funzioni del backend originale.

## Sorgenti e revisioni

| Componente | Provenienza | Revisione/evidenza |
|---|---|---|
| EVO Player | https://github.com/sainsaji/EVO-PLAYER-PS5 | e94b9306f3a18f4aef6369e80f11644ea7f53992 |
| ps5-homebrew-ui | Submodule dichiarata in .gitmodules | 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f |
| Licenza EVO | README e LICENSE al commit fissato | GPL-3.0-or-later dichiarata nel README; testo GPL versione 3 presente |
| Licenza UI | README, LICENSE e THIRD_PARTY_NOTICES al gitlink fissato | GPL-3.0-or-later dichiarata; testo GPL versione 3 presente |

Il checkout audit è in %TEMP%/hnps5-community-source-audit/EVO-PLAYER-PS5. La compilazione completa è stata ripetuta da ~/hnps5-phase2-EVO-baseline-local in Ubuntu-24.04, su filesystem WSL ext4, usando gli stessi oggetti Git già verificati. HEAD e gitlink coincidono con le revisioni sopra; git diff --exit-code non ha rilevato modifiche ai file tracciati. È presente un .gitconfig non tracciato nella copia WSL, creato dal HOME usato da un comando container; non fa parte dei sorgenti upstream.

Un tentativo separato di clone GitHub nella directory ~/hnps5-phase2-EVO-baseline è stato interrotto dopo circa 25 MB e tre minuti, per la lentezza del trasferimento. La directory incompleta è stata lasciata intatta; il build usa la copia locale dei sorgenti già scaricati e verificati.

## Ambiente effettivamente usato

| Voce | Risultato |
|---|---|
| Host | Windows AMD64, configurazione riferita dall'utente |
| WSL | Ubuntu 24.04.5 LTS, WSL2; accesso e integrazione verificati da questa sessione con esecuzione autorizzata |
| Docker Desktop | versione 4.103.0 riferita dall'utente; il client WSL e il daemon sono stati verificati |
| Docker Engine | 29.10.2, Linux AMD64 |
| Docker Compose | v5.8.1 |
| Memoria visibile al daemon | 16,327,118,848 byte |
| Spazio prima del packaging | C: 22,123,954,176 byte liberi; D: 537,917,603,840 byte liberi; filesystem WSL: circa 954 GiB liberi |
| Collocazione dati Docker | D:\docker\DockerDesktopWSL riferita dall'utente; Docker espone internamente DockerRootDir /var/lib/docker |

Il sandbox standard ha negato l'accesso a WSL con E_ACCESSDENIED e non esponeva Docker nel PATH Windows. L'accesso è riuscito con la richiesta di esecuzione autorizzata, tramite l'integrazione Docker dentro Ubuntu-24.04. Non sono state modificate impostazioni di Windows o Docker e non sono stati installati strumenti globali.

Lo spazio è stato ricontrollato prima dei passaggi pesanti: prima dell'immagine erano disponibili circa 18.2 GiB su C: e 511.5 GiB su D:; prima di FFmpeg circa 502.2 GiB su D:; prima del packaging circa 20.6 GiB su C: e 501.0 GiB su D:. La distro WSL riportava 955 GiB liberi prima di FFmpeg e 954 GiB prima del packaging.

## Immagine e toolchain

Comando eseguito dalla directory EVO:

    docker compose build --progress plain

Esito: exit code 0; immagine linux/amd64 costruita.

| Elemento | Versione/identificatore verificato |
|---|---|
| Immagine | evo-player/ps5-dev:llvm18-sdk-v0.42 |
| Image ID | sha256:e8e3130a2d0a1d630c6e834f54e5569b43b721403fc52a4792ec582d9abf3f66 |
| Dimensione immagine | 5,284,713,935 byte |
| Ubuntu container | 24.04 |
| Clang / LLD / llvm-config | 18.1.3 |
| CMake / Ninja | 3.31.6 / 1.12.1 |
| Python | 3.12.3 |
| Make / Meson | 4.3 / 1.3.2 |
| PS5 Payload SDK | v0.42, installazione dal release zip |
| PacBrew | v0.39 |
| pyelftools | 0.30 |

La health check ufficiale è stata eseguita con:

    docker compose run --rm ps5-dev ./scripts/setup-sdk.sh

Esito: exit code 0. Il sample dell'SDK ha prodotto hello_world.elf, ELF PIE da 111,720 byte. Il controllo SDK ha trovato la tabella offset 12.70 (0x12700000). Questo controllo non verifica firmware 13.60.

PacBrew aveva inizialmente FFmpeg 7.0.1. In seguito è stato compilato e installato il profilo EVO FFmpeg 7.1.1 minimal nel volume persistente evoplayer_ps5_sdk; lo script avverte che questa operazione sostituisce le librerie FFmpeg 7.0.1 del sysroot. I volumi SDK, FFmpeg e ccache restano presenti nel daemon e non sono stati rimossi.

## FFmpeg

Primo comando, eseguito dal checkout su C: secondo le istruzioni EVO:

    docker compose run --rm ps5-dev ./scripts/build-ffmpeg.sh --profile minimal --install

Esito: fallito durante l'estrazione in /workspace/third_party/ffmpeg. tar ha restituito “Cannot utime: Operation not permitted” per i file sul bind mount Windows. L'archivio FFmpeg è stato scaricato; SHA-256 verificato dal progetto e confermato localmente:

    733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1

Per non patchare il sorgente, common.sh, build-ffmpeg.sh e l'archivio sono stati copiati nel volume Linux /build/ffmpeg/evo-baseline del container. Questi sono i comandi eseguiti dentro il container:

    mkdir -p /build/ffmpeg/evo-baseline/scripts /build/ffmpeg/evo-baseline/third_party/ffmpeg /build/ffmpeg/evo-baseline/output/logs
    cp /workspace/scripts/common.sh /build/ffmpeg/evo-baseline/scripts/common.sh
    cp /workspace/scripts/build-ffmpeg.sh /build/ffmpeg/evo-baseline/scripts/build-ffmpeg.sh
    cp /workspace/third_party/ffmpeg/ffmpeg-7.1.1.tar.xz /build/ffmpeg/evo-baseline/third_party/ffmpeg/ffmpeg-7.1.1.tar.xz
    cmp /workspace/scripts/common.sh /build/ffmpeg/evo-baseline/scripts/common.sh
    cmp /workspace/scripts/build-ffmpeg.sh /build/ffmpeg/evo-baseline/scripts/build-ffmpeg.sh
    sha256sum /build/ffmpeg/evo-baseline/scripts/common.sh /build/ffmpeg/evo-baseline/scripts/build-ffmpeg.sh /build/ffmpeg/evo-baseline/third_party/ffmpeg/ffmpeg-7.1.1.tar.xz
    /build/ffmpeg/evo-baseline/scripts/build-ffmpeg.sh --profile minimal --install

I comandi sono stati avviati con docker compose run --rm ps5-dev bash -lc, dalla root del checkout EVO. cmp ha verificato che le copie dei due script fossero identiche ai file EVO.

    common.sh:        ec80c5005c1c0b629922079cdee42d340929d880860b87d0313f5ec72bd28d9e
    build-ffmpeg.sh:  755dfc9d8d9fa42a4693adcdfdb95be49fc3c5588eca6eb2cdc144500af20429
    ffmpeg-7.1.1.tar.xz: 733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1

Il medesimo comando, invocato sullo script identico in quel volume Linux, è riuscito: FFmpeg 7.1.1, profilo minimal, 12 job; configurazione, compilazione, staging e installazione completati. L'inventario build riporta 436 componenti e include decoder H.264, HEVC, VP9, AAC, AC-3, E-AC-3 e libdav1d. La configurazione compilata non equivale a prova di riproduzione su hardware.

| Libreria installata nel sysroot | SHA-256 |
|---|---|
| libavcodec.a | 832ef1e1d4ba97b106280d19db79d962bc5df866a83ab2e2b8e5924c068194f8 |
| libavformat.a | c05c6927c1bf52ccf734cf8dfd736d4373f75a3f4192700f0dc096a8a354f387 |
| libavutil.a | 6773226e2236c9634b05278719458c7fa68d65f8bc6aa5296924ec7e884d0d3a |
| libswresample.a | 3ffca54dd810b897d54afb69d0aec91aa6a212f3f3a257af3e9714b90fc39941 |
| libswscale.a | 1bc542469bd816a1c5d87be968c7594c477cf87a50be99d626431dd95cc3e42f |
| Inventory ffmpeg-7.1.1-minimal-codecs.txt | 78b6f709d378f3edee1adb10798f99c11a7823835a4398d04b59b9e24d125e74 |

## Build e packaging dell'app EVO

Il comando documentato di packaging è stato eseguito dalla copia WSL. Per rispettare la proprietà UID del filesystem ext4 e i volumi preesistenti, il comando effettivo è stato:

    docker compose -p evo-player-ps5 run --rm --user 1000:1000 -e HOME=/workspace -e CCACHE_DIR=/workspace/output/ccache ps5-dev ./scripts/package-app.sh --ffpfsc --usb-remote

Il flag usb-remote è quello del build di test indicato dalla documentazione EVO, non un'abilitazione per una release. Non è stato eseguito alcun comando deploy.

Un primo packaging sul checkout Windows ha compilato, linkato e firmato, ma è fallito al passaggio cp -a delle risorse per un secondo errore di conservazione timestamp sul bind mount Windows. La copia WSL inizialmente è risultata non scrivibile dall'UID container 1001; il test non ha cambiato permessi né scritto output. La compilazione finale è stata quindi eseguita come UID 1000, proprietario del checkout WSL.

Esito finale: exit code 0. Il log riporta 276 oggetti compilati, 7 PRX import stubs, PIE intermedio linkato da 110,733,680 byte; il signer ha riportato integrity: valid. Mancando projects/evoplayer/assets/bps5, il log dichiara esclusa la funzione BrowserPS5/Web. Questo build baseline non copre quella risorsa.

| Artefatto nella copia WSL | Dimensione | SHA-256 |
|---|---:|---|
| output/app/PPSA99039.ffpfsc | 30,474,240 byte | e71ddc42385a78f9fb14cdeb0de30ef2d9353848af4a6d0311e859e91136defa |
| output/app/PPSA99039/eboot.bin | 52,438,708 byte | df6f1e500ed4f98e01749c7ebaff7d0fca416664456d719013bffc2aa8e33d3a |
| output/app/.build/eboot.elf | 53,758,732 byte | ca13d34438478e3d5fe976693be13c7d3b8280716a5f0368d3791f586d93622f |
| output/app/PPSA99039/sce_sys/param.json | 917 byte | bea9c620a0d479c249e7ee28b78920bad5db40e29c9e52541803d814a04f1e7b |
| output/app/PPSA99039/sce_module/libc.prx | 1,284,674 byte | e6ff45d16adf687855cc3b33b0c8a4132b6504360b221e0a34c7e99fb3ba0036 |

MkPFS ha riportato “Wrapping ... into an exFAT and compressing” e un'immagine interna PPSA99039.exfat da 73.94 MB. file ha classificato euristicamente il contenitore .ffpfsc come Apple DiskCopy 4.2; tale euristica non è stata usata per dichiararne il formato. Il log EVO riporta l'artefatto come output .ffpfsc del percorso MkPFS; non è stato eseguito un parser indipendente, un mount o un'installazione su console. Non è stato generato .pkg o FPKG.

L'ispezione del signer mostra authority 0x3100000000000002, 12 segmenti, integrity valida e firmware version 0x0. L'ultimo valore non dimostra compatibilità o avvio su FW 13.60.

## Suite host

Comando documentato:

    docker compose run --rm ps5-dev ./tests/run_tests.sh

Per il checkout WSL l'invocazione effettiva ha usato UID 1000 e /tmp del container mappato su output/tmp:

    docker compose -p evo-player-ps5 run --rm --user 1000:1000 -e HOME=/workspace/output/home -e CCACHE_DIR=/workspace/output/ccache --volume "$PWD/output/tmp:/tmp" ps5-dev ./tests/run_tests.sh

Le directory output/tests e output/coverage erano assenti prima dell'esecuzione; il cleanup dei file gcda previsto dallo script non ha rimosso dati preesistenti.

Esito: exit code 0, 300/300 test passati, 0 falliti; gcov summary generato in output/coverage. Sono comparsi warning del compilatore e messaggi WARN previsti da casi simulati di provider; non hanno causato errori di test. Non è stato usato media reale né un servizio di catalogo reale.

## Licenze, compatibilità e limiti

- EVO e la UI submodule dichiarano GPL-3.0-or-later; i testi GPL versione 3 sono presenti nei rispettivi checkout. I THIRD_PARTY_NOTICES della UI sono stati recuperati. La review completa delle dipendenze/asset compilati e degli obblighi di distribuzione non è conclusa.
- La documentazione EVO indica FW 13.60 e descrive test upstream su PS5 Pro FW 13.60 con ShadowMount; è un UPSTREAM CLAIM. La presente esecuzione non ha avuto accesso alla console.
- L'SDK smoke test verifica il riferimento firmware 12.70, mentre il report del signer riporta firmware version 0x0. Questi risultati non attestano FW 13.60.
- Il file generato è .ffpfsc, non FPKG. La via opzionale .pkg non è stata eseguita e non è stata equiparata a FPKG.
- Nessun video è stato riprodotto; formati, codec, prestazioni, DualSense, rete e permessi filesystem richiedono prove hardware.
- La suite riguarda EVO e i suoi moduli host, non il repository Home-Netflix; non convalida API, fonte originale, download o semantica dei dati.
- I sorgenti Python/FastAPI originali e la loro fonte configurata non sono stati modificati né sostituiti.

## Log e stato del repository principale

Log testuali conservati in %TEMP%/hnps5-phase2-logs: setup-sdk.log, build-ffmpeg.log (fallimento bind mount Windows), build-ffmpeg-retry.log (successo), package-app.log (fallimento bind mount Windows), package-app-wsl.log (successo), test-suite.log. L'output iniziale di docker compose build è stato osservato nella sessione ma non salvato separatamente come file.

Il branch principale resta codex/ps5-phase0-audit, remote origin invariato. La working tree principale contiene solo documentazione non tracciata; nessun sorgente, submodule, artefatto EVO o codice è stato aggiunto alla working tree principale. Nessun commit, push, pubblicazione, installazione o deploy è avvenuto.

## Chiusura storica della Fase 2

Fase 2 è completata per la baseline host EVO. Prima di portare codice nella working tree principale occorre una decisione sulla selezione applicativa dopo la baseline e una proposta dei confini di integrazione che preservi fonte, backend e semantica Home-Netflix. L'eventuale verifica hardware su FW 13.60 richiede una procedura e un'autorizzazione separate.

Il comando della suite usa la variabile della directory corrente dalla radice del checkout WSL per omettere il percorso personale. Le estensioni D-011 e D-012 sono successive a questa build. Il log MkPFS 1.0.0 indica un’immagine interna compressa senza file exFAT temporaneo. Per lo stato attuale consultare PROJECT_STATUS.md.

## Archivio locale successivo alla pausa

La directory `.local/baseline-e94b9306/` nella root del checkout su D è esclusa da Git e dal contesto Docker. Contiene 190 file verificati con SHA-256 tra origine e copia, più `SHA256SUMS` (SHA-256 `86c157611c7bdda9cfdf060c1e2b9a054748e0eb8507f62b917be2304e231b41`). Copiati albero applicativo, FFPFSC, eboot.elf, compile.log, link.log, gcov_summary.txt e sei log della Fase 2. Salvati con copia esclusiva e confronto Get-FileHash. I cinque hash della tabella originaria coincidono. I file originali restano nelle directory di provenienza. Il controllo dell’immagine separata è in BUILD.md.

# Istruzioni persistenti per Home-Netflix-PS5

## Lettura obbligatoria all'inizio di ogni sessione

Prima di pianificare o modificare il progetto, consultare in quest'ordine:

1. `docs/MASTER_PROMPT.md` — requisiti operativi originali, tutte le 27 sezioni.
2. `docs/REQUIREMENTS.md` — requisiti identificati e criteri di accettazione.
3. `docs/ROADMAP.md` — fasi e stato autorizzato.
4. `docs/PROJECT_STATUS.md` — stato effettivo, verifiche e blocchi correnti.
5. `docs/DECISIONS.md` — decisioni tecniche e relativa evidenza.
6. `docs/DEPENDENCIES.md`, `docs/ARCHITECTURE.md`, `docs/BUILD_BASELINE_EVO.md` e i documenti pertinenti alla modifica.

Non sostituire né riassumere il master prompt. Aggiornare la documentazione dopo ogni milestone significativa.

## Direzione del progetto

- Realizzare un'applicazione nativa Home-Netflix-PS5 per ambiente homebrew PS5, con firmware target 13.60.
- Mantenere autonomia locale per UI, DualSense, libreria, database, configurazione, cache, file e riproduzione. Autonomia non significa funzionamento offline: catalogo e rete richiedono connettività.
- EVO Player è la base tecnologica del porting. Rispettare i vincoli di licenza, validare ogni integrazione e distinguere la baseline dalla verifica su console. VLC PS5 e BFplayer restano riferimenti selettivi.
- Preferire riuso di codice community compatibile e legalmente riutilizzabile, senza aggiungere interi repository finché confini, revisioni, toolchain e licenze non sono stati verificati.
- Preservare la fonte del catalogo configurata nell'originale e i significati dei campi `id`, `title`, `type`, `path`, `cover`, `status`, `season_count`, `progress`, `series_title`, `season`, `episode_n`. Non sostituire fonti o inventare API.
- Le integrazioni di catalogo e acquisizione devono essere autorizzate e tecnicamente supportate. Non implementare estrazione non autorizzata di flussi, bypass DRM, exploit o aggiramento delle protezioni.
- Applicare cumulativamente D-011 e D-012 in `docs/DECISIONS.md` dopo il master invariato. Usare l’originale per catalogo, streaming diretto e download autorizzati. EVO fornisce tecnologia. Nessun provider sostitutivo, server esterno obbligatorio o accesso implicito.
- Separare sessioni e sorgenti, player, coda persistente per film/episodi/stagioni, storage interno/USB verificato, DB, libreria e UI. Offrire scelta esplicita, preferire una copia offline valida, sincronizzare la posizione per contenuto e tenere separato `progress`. Applicare MODE, STR, DL, STO e SCR-012/013 anche senza rete dove consentito.
- Immagine exFAT e pacchetto FPKG sono entrambi obiettivi ufficiali. Valutare prima exFAT se più semplice, senza bloccarla su FPKG. Una base, compilazione separata dai formati, dati preservati negli aggiornamenti e condivisi dove possibile. Conservare ELF/FFPFSC diagnostici. Verificare separatamente generazione, ShadowMount Plus, hardware e 13.60. Nessuna equivalenza implicita fra estensioni.
- UI cinematografica professionale dark/red, progettata per televisore Full HD/4K e completamente navigabile con DualSense. Lingua iniziale italiana, predisposizione inglese.
- Non ridurre il progetto a un player locale o a una demo grafica: le funzioni del master prompt restano obiettivi e vanno rappresentate con stato reale.

## Stato Git e protezione del lavoro

- La branch attiva confermata dall'utente è `codex/ps5-phase0-audit`.
- Verificare sempre `git status --short --branch`, branch attiva e remote prima di modificare file.
- Non considerare `.git` permanentemente in sola lettura: valutare i permessi effettivi della sessione e le autorizzazioni del runtime. Chiedere prima di operazioni Git che richiedono approvazione; non aggirare un blocco del sandbox o dell'auto-review.
- Non sovrascrivere il branch principale, non usare reset distruttivi, non cancellare lavoro dell'utente, non fare push o release senza autorizzazione esplicita.
- Modifiche locali reversibili alla documentazione e al codice sono autorizzate dalle istruzioni correnti, nei limiti del sandbox.

## Evidenza e verifica

Etichettare con precisione le affermazioni: `SOURCE VERIFIED`, `UPSTREAM CLAIM`, `HOST TESTED`, `BUILD VERIFIED`, `HARDWARE VERIFIED` o `UNVERIFIED`.

- Un checkout di sorgente non equivale a build, test o prova su console.
- Registrare URL, commit/tag immutabile, submodule, licenze e componenti transitive prima del riuso.
- Non eseguire test salvo richiesta o milestone autorizzata; la build baseline è autorizzata quando prerequisiti già disponibili lo consentono.
- Non installare strumenti a livello di sistema, non usare privilegi amministrativi, non pubblicare e non distribuire senza autorizzazione.
- Usare solo media posseduti o per cui esiste autorizzazione nei test.

## Build e compatibilità

- Seguire la documentazione del commit selezionato. Non presumere compatibilità di Python, Chromium, Playwright, Node, HTML, SDL o di un formato applicativo.
- Per la revisione EVO registrata in `docs/DEPENDENCIES.md`, il percorso documentato usa Windows + WSL2/Docker Desktop e un container Ubuntu 24.04 con toolchain PS5 pin-nata. Non installare compiler/toolchain host ridondanti.
- FPKG, firmware 13.60, codec, prestazioni e input devono avere evidenza specifica della build e della console usate.
- Prima di una migrazione strutturale, presentare decisione, prove, confini d'integrazione e licenze; proseguire nelle attività reversibili già autorizzate.

## Aggiornamenti documentali

Mantenere coerenti almeno `PROJECT_STATUS.md`, `ROADMAP.md`, `DECISIONS.md`, `DEPENDENCIES.md`, `TESTING.md` e `KNOWN_ISSUES.md`. Non eliminare le informazioni tecniche già raccolte. Documentare esattamente il prossimo passo bloccante e l'eventuale azione richiesta all'utente.

# Decisioni tecniche

## D-001 — Mantenere intatti backend e frontend originali durante la valutazione nativa
Stato: ACCETTATA. Il repository originale resta fonte di comportamento e dati; le modifiche native avvengono a fasi e senza riscrivere il backend prima della necessità tecnica documentata.

## D-002 — Non sviluppare un decoder da zero
Stato: ACCETTATA. Valutare il player integrato nella base PS5 scelta; non combinare stack decoder completi per default.

## D-003 — EVO Player è la baseline primaria per la prima build
Stato: BUILD VERIFIED COME BASELINE HOST; NON DEFINITIVA PER HOME-NETFLIX. Sorgente e94b9306f3a18f4aef6369e80f11644ea7f53992, app .ffpfsc e submodule UI esatti sono stati compilati; suite host 300/300. Restano da verificare integrazione Home-Netflix, licenze transitive, FW 13.60 e hardware.

## D-004 — Riutilizzare BFplayer in modo selettivo
Stato: PROVVISORIA. Sorgente ad3bdc9d7742606913701dac035f29e2ab49b080 contiene CMake bfplayer_core, moduli scanner/library e implementation SQLite versionata. L'app player è un progetto integrato SDL/FFmpeg; non importarla interamente in EVO. Misurare prima compatibilità C++20, ABI, licenza e test.

## D-005 — Non presumere FPKG
Stato: ACCETTATA. Distinguere .ffpfsc, .pkg, output directory e ELF. La preferenza FPKG resta subordinata a prova di build e installazione nell'ambiente target.

## D-006 — Isolare la fonte ed eseguire solo integrazioni autorizzate
Stato: ACCETTATA. Conservare fonte/configurazione e semantica originali; nessun fallback silenzioso, bypass o estrazione non autorizzata.

## D-007 — Non integrare repo community prima della baseline
Stato: ACCETTATA. I checkout EVO/VLC/BFplayer restano in cartella temporanea. Prima si compila la base, poi si decidono confini, file riusabili e licenze.

## D-008 — Usare la toolchain container documentata di EVO su Windows
Stato: BUILD VERIFIED. WSL2/Docker Desktop e l'immagine Ubuntu 24.04 sono stati verificati; Clang/LLVM/LLD18.1.3, SDK v0.42, PacBrew v0.39 e FFmpeg 7.1.1 minimal hanno completato il build. Nessun tool host globale è stato installato.

## D-009 — Submodule UI deve corrispondere al gitlink EVO
Stato: VERIFICATA. Commit richiesto e compilato 47f4b9868c33264716b2e92922b0d2c9d0f2ab0f; README e LICENSE confermano GPL-3.0-or-later / GPL versione 3. La review di asset e dipendenze transitive resta aperta.

## D-010 — Eseguire i build sensibili ai timestamp su filesystem Linux
Stato: ACCETTATA PER RIPRODUCIBILITÀ. Sul bind mount Windows i comandi upstream tar e cp -a sono falliti tentando di preservare timestamp. I sorgenti esatti sono stati compilati senza patch su una copia temporanea WSL ext4, come UID proprietario del checkout, riutilizzando i volumi SDK/FFmpeg esistenti. Dettagli e limiti in BUILD_BASELINE_EVO.md.

## D-011 — Streaming diretto e download offline

Approvata dall’utente dopo la Fase 2. Integra i §§ 7–17 e 22 del master senza modificarne il testo. MODE-001…003, STR-001…004, DL-001…006, STO-001…003, SCR-012/013 e ARCH-001 ampliano CAT, ACQ, LIB e MED. EVO è la base tecnologica. Ogni operazione remota richiede il supporto e l’autorizzazione della fonte originale. Streaming, download e fruizione offline hanno permessi distinti.

Una copia valida ha precedenza nella scelta automatica. La scelta esplicita resta vincolante. Posizione di visione per tipo e ID indipendente dalla percentuale di trasferimento. La libreria e la riproduzione offline consentita devono funzionare senza servizi remoti.

## D-012 — Due obiettivi di distribuzione indipendenti

Approvata dall’utente dopo la Fase 2. Integra D-005, PLAT-003 e i §§ 3, 15, 22 del master con DIST-002…005, BUILD-002 e DATA-001/002. Una base e un albero applicativo comune alimentano sia l’immagine exFAT sia il pacchetto FPKG. Valutare prima exFAT quando più semplice. FPKG resta un obiettivo finale e la sua disponibilità non condiziona l’altro formato. ELF e FFPFSC sono utili per sviluppo e verifica.

I dati utente vivono fuori dall’immagine sostituibile. Condivisione tra formati subordinata a identità, permessi e compatibilità dello schema. Proteggere gli aggiornamenti anche se la condivisione non è possibile. Le dichiarazioni di ShadowMount Plus richiedono riscontri distinti per formato, build e firmware.

## D-013 — Confine iniziale di EVO

Accettata per lo sviluppo locale sulla base di [EVO_AUDIT.md](EVO_AUDIT.md). Usare il contratto C++17 di EVO alla revisione fissata da checkout esterno, con dipendenze in sola lettura. Riutilizzare il router e il kit di EVO nelle fasi visuali. Evitare import integrali, doppi decoder e dipendenze Web. Prima di abilitare richieste reali risolvere TLS e autorizzazioni. Prima della distribuzione completare la verifica di licenze e asset. Questa decisione precisa D-003 e D-007 dopo la baseline.

## D-014 — Ripresa locale distinta dal trasferimento

Implementata nel primo nucleo di Fase 3 e testata su host. Conservare posizione in millisecondi e durata per tipo e ID in hn_watch_v1. La percentuale originale rimane intatta. Nessuna inferenza di disponibilità offline dal solo valore 100 o dallo stato completed. Prima di aprire il file il servizio di storage dovrà confermare volume e contenimento effettivo.

## D-015 — Separare sonda di spazio e decisione di ripresa

La sonda usa statfs per il target, verificato con collegamento parziale. Mantenerla separata finché il runtime dell’app non è verificato. In assenza di una misura attendibile sospendere la scrittura. Per i file diretti adottare il criterio conservativo di ARCHITECTURE.md. Nessun riavvio automatico da zero in caso di versione diversa. Mantenere separato il trattamento dei segmenti HLS.

## D-016 — Conservare la coda separatamente dalla posizione di visione

Un lavoro pendente per coppia (type,id). L’ordine deriva dalla prima richiesta. Un reinvio sul medesimo volume conserva i byte già registrati. Per evitare spostamenti impliciti, rifiutare i conflitti di volume. Inserire gli episodi di una richiesta in un’unica transazione e annullarla se uno dei permessi manca. La riapertura restituisce lavori da ricontrollare. Non autorizza l’uso della rete o del file. La politica per gli errori per episodio durante i trasferimenti resta da implementare.

## D-017 — Tenere separati controllo della dimensione e verifica del contenuto

Dopo un’interruzione, confrontare con il checkpoint la dimensione sul descrittore del file aperto. Conservare file e stato in caso di differenza, anche quando il file è più lungo del previsto. Riconvalidare l’identità della risorsa prima di chiedere altri byte. La lunghezza corretta non certifica integrità, formato, compatibilità, diritto di accesso o completamento.

## D-018 — Verificare i byte senza introdurre un’altra libreria

Usare EVP SHA-256 di OpenSSL già nel profilo EVO. Distinguere riferimento assente o malformato, errore di file, errore della libreria, differenza e corrispondenza. Nessun risultato abilita da solo una copia offline. Il controllo è disponibile come modulo. Il legame tra riferimento affidabile, variante e lavoro persistente resta da realizzare dopo la verifica delle informazioni autorizzate disponibili.

## D-019 — Primo profilo applicativo EVO, locale e separato dalla baseline

Il 19 dicembre 2026 la Fase 3 passa dal solo link diagnostico a una build applicativa. La sequenza standard EVO inizializza anche funzioni che cambiano privilegi e carica servizi estranei alla milestone. Per rispettare i vincoli del progetto usiamo solo il sottoinsieme verificato di ciclo, macchine a stati, router e input. Il generatore Python opera esclusivamente durante la build su un checkout esterno in sola lettura. Le revisioni e il contenuto dei tre sorgenti estratti sono controllati. Una modifica upstream richiede una nuova revisione dei punti di estrazione.

SDL2 e FreeType forniscono la prima uscita grafica. Rimangono da qualificare il percorso GPU HUI/RmlUi, le superfici video e l’integrazione del controller di riproduzione EVO. Il profilo ridotto non definisce l’architettura finale del renderer. Mantenere separati dati, disegno, piattaforma e player. Nessun decoder sostitutivo. Le schermate espongono solo azioni realmente collegate.

## D-020 — Separare la sessione dal controller concreto

Il primo profilo usava il nome evo::Application con un layout diverso dalla classe upstream. PlaybackController.cpp richiede esplicitamente l’istanza globale originale. Per evitare collisioni ABI, il profilo ora genera evo::HomeApplication e adatta il solo servizio multimediale in una classe distinta, evo::LibraryPlaybackController. Il costruttore riceve evo::IApplication&. Le 15 ricerche del singleton diventano chiamate all’interfaccia ricevuta. I sorgenti originali e la baseline restano intatti.

Il ciclo riceve un controller opzionale dalla piattaforma. Se assente, nessuna azione di riproduzione viene esposta. Validare il servizio separatamente prima del link finale. Evitare due gestori simultanei dell’uscita video e chiamate di rete senza autorizzazione. Le sessioni di test non raggiungono il target.

## D-021 — Player locale nel ciclo EVO

Il controller di D-020 richiama anche servizi globali di metadati, rendering e sorgenti. Rimane una sonda di link separata. Il profilo applicativo implementa IPlaybackController usando direttamente i moduli software EVO originali per video, ricampionamento e clock. Non importa gestori di privilegi, browser, provider alternativi o un secondo VideoOut. La singola finestra SDL presenta il canvas dell’interfaccia e il frame composto. La scelta vale per la prova locale. Conservare il percorso verso renderer accelerato, controllo tracce, qualità, sottotitoli e streaming autorizzato.

Una prova sintetica richiamabile con Quadrato usa un file ben definito e un database diagnostico separato. Nessun record fittizio in libreria, nessuna autorizzazione dedotta da un hash. Non accettare un indirizzo remoto in questa interfaccia. Per file acquisiti aggiungere prima provenienza, variante, permessi, volume e riferimento di integrità attendibile.

## D-022 — Separare il contenitore di prova dall’abilitazione all’avvio

Conservare il profilo ELF di D-021 e produrre, separatamente, una exFAT di dati verificabile senza console. La prova non include loader, identità EVO, file di sistema o metadati di installazione inventati. Non usare il nome di un altro prodotto, rinominare l’ELF come eboot.bin o dedurre l’avvio dal successo di MkPFS. Prima di dichiararla candidata hardware serve un contratto di avvio documentato per il software autorizzato, con percorsi e import disponibili. Restano entrambi gli obiettivi ufficiali exFAT e FPKG.

## D-023 — Verificare il trasporto senza aprire la rete dell’app

Prova separata e ripetibile su host. Usare TLS autenticato su BIO in memoria con un MP4 sintetico e un ingresso AVIO non ricercabile. Non esporre uno schema URL o un’opzione per disattivare la verifica. Non riutilizzare i certificati di test nell’app. Il risultato misura la fattibilità del primo frame con indice MP4 iniziale. La scelta del protocollo per la fonte rimane subordinata a modalità di accesso documentate e autorizzate.

## D-024 — Ricezione di un intervallo con vincolo di variante

Per la sonda di download su file diretto, confrontare scelta originaria e riferimento aggiornato per chiave, variante, ETag forte, lunghezza e SHA-256 integrale. Verificare anche i byte già presenti contro un riferimento indipendente per quell’esatto prefisso prima di aggiungerne altri. Il chiamante deve fornire autorizzazione aggiornata, file in scrittura esclusiva, spazio prenotato e risposta già delimitata. Nessun dato di sessione nel DB. Non dedurre disponibilità di digest o supporto Range dalla fonte. Senza riferimenti attendibili questo percorso resta disabilitato. La persistenza della scelta richiede una decisione sullo schema dopo aver verificato il contratto della fonte.

## D-025 — Regressione TV indipendente dal link del target

La modalità --app-host usa gli stessi input e gli stessi sorgenti applicativi, con piattaforma di test e catture PNG. Evita la ricompilazione del nucleo target e dell’oggetto monolitico per le iterazioni sulla navigazione. Non sostituisce la build completa per cambiamenti di ABI, dipendenze o codice della console.

# Design system e UX televisiva

## Direzione visiva vincolante

Il prodotto è una libreria cinematografica originale chiamata **Home Netflix**. L'interfaccia deve trasmettere una gerarchia da servizio TV curato, senza riprodurre pixel-per-pixel servizi commerciali e senza usare marchi o asset non autorizzati.

- Fondo nero/antracite; accento rosso; superfici e gradienti usati per profondità, non per decorazione fine.
- Contrasto elevato, tipografia moderna e leggibile a distanza, titoli brevi e metadati con gerarchia chiara.
- Poster verticali e backdrop orizzontali come contenuti dominanti; caricamento asincrono, lazy loading e cache texture.
- Focus del controller immediatamente riconoscibile tramite bordo/scala/contrasto, con animazioni leggere e coerenti.
- Motion breve e stabile; nessun effetto può ritardare input, scroll o playback.
- Iconografia coerente; suggerimenti DualSense contestuali, non permanenti se ridondanti.

## Layout e target TV

- Progettare per visione da divano e safe area TV, non come pagina web desktop ridotta.
- Griglie con target grandi e spaziatura che permettono focus e leggibilità; testi e controlli non devono sfiorare i bordi.
- Supportare 1920×1080 e 3840×2160 con layout scalabile. La risoluzione di output e quella di rendering/texture si decidono dopo benchmark sulla base scelta.
- Hero ad alto impatto ma limitato nel peso; poster e backdrop hanno fallback e stati di caricamento/assenza.
- Evitare liste enormi tutte residenti in memoria; virtualizzare/lazy-load se le misure lo richiedono.

## Navigazione e accessibilità da controller

- Ogni vista ha un focus iniziale deterministico e ricorda l'elemento selezionato al ritorno, quando ancora presente.
- D-pad e stick spostano il focus senza salti imprevedibili; cross conferma e circle torna indietro secondo la convenzione della base.
- Dialog, menu laterali, filtri, tastiera virtuale, player e impostazioni hanno un percorso di uscita chiaro.
- Stati focus, selezionato, disabilitato, loading, vuoto, offline ed errore sono distinti visivamente.
- Scrolling rapido è accelerato ma controllato; i tasti tenuti non duplicano azioni distruttive.
- La tastiera di ricerca è utilizzabile solo con DualSense. Non è richiesta tastiera/mouse fisici per completare un flusso.

## Schermate e componenti

Le schermate obbligatorie e i relativi criteri sono in `REQUIREMENTS.md` (SCR-001…SCR-013). Il kit componenti deve includere almeno:

- Poster card, card in focus, hero banner, carousel, griglia, badge di stato e progresso.
- Titolo/meta row, dettaglio, selettore stagioni, lista episodi, empty/loading/error state.
- Search field e tastiera virtuale, dialog di conferma, toast, barra di trasferimento.
- Player OSD con timeline e controlli, menu tracce e schermata di errore/ripresa.
- Componenti settings e diagnostica; licenze e versione.

Non mostrare pulsanti o stati di trasferimento, ripresa, selezione tracce, HDR o importazione come operativi finché l'azione corrispondente non esiste nel backend locale.

## Localizzazione

- Italiano è la lingua iniziale; predisporre l'inglese con chiavi di stringa e fallback esplicito.
- Non incorporare testo UI in immagini o codice che impedisca la localizzazione.
- Gestire stringhe lunghe, caratteri accentati e tastiera virtuale nella lingua impostata.

## Vincoli di implementazione

- Rispettare il renderer e il focus system della base scelta. Non introdurre WebView/Chromium o un secondo renderer senza evidenza e approvazione architetturale.
- EVO è la base tecnologica: il commit e la submodule UI esatti sono stati compilati nell'ambiente host. La scelta del percorso grafico finale richiede ancora una valutazione delle schermate, delle risorse e delle licenze; nessuna verifica visuale o DualSense è stata fatta sulla console.
- I mockup host sono fixture, non prova del rendering o delle prestazioni sulla PS5.

## Criteri di review visuale

Per ogni schermata salvare almeno snapshot 1080p e 4K quando il renderer host è disponibile, annotare revisione e dati fixture, e verificare: leggibilità da distanza, safe area, gerarchia, stati vuoti/errore, focus in ogni direzione, consistenza delle animazioni e rispetto dei budget di frame/memoria.

Requisiti correlati: UI-001…UI-004, SCR-001…SCR-013, PAD-001…PAD-003, NFR-001…NFR-002.

## Scelta della modalità e Download

Specifiche per SCR-012 e SCR-013. Nessuna delle azioni è dichiarata operativa nella build di riferimento.

| Contesto | Azioni e feedback previsti |
|---|---|
| Film e singolo episodio | Riproduci in streaming, Scarica, Riproduci offline, Aggiungi alla mia lista, Continua a guardare. Rendere esplicito il motivo di un’azione indisponibile. |
| Copia valida | Selezione iniziale locale per Riproduci o Continua a guardare, con tempo di ripresa. Lasciare lo streaming selezionabile se consentito. Icona con testo “Disponibile offline” su locandina, libreria e riga episodio. |
| Stagione | Scarica stagione e conteggio degli episodi pronti sul totale noto. Una stagione parziale non ha il badge di stagione completa. |
| Streaming | Attesa iniziale, buffering, rete interrotta o sessione scaduta con azioni Riprova e Indietro. Qualità, timeline e tracce secondo disponibilità effettiva. |
| Download | Sezione dedicata nella navigazione, collegata a Trasferimenti. Mostrare coda e completati, destinazione e spazio, percentuale, velocità e tempo residuo stimato. Usare “In calcolo” quando mancano dati. Separare visivamente visione e trasferimento. |
| Gestione | Pausa, Riprendi e Annulla secondo capacità. Distinguere verifica, file danneggiato, unità scollegata, spazio insufficiente e sola lettura. Confermare l’eliminazione indicando titolo, volume e copia. |

Da Impostazioni → Archiviazione selezionare solo destinazioni verificate. Al distacco USB togliere il badge e conservare la riga. Ripristinare il focus sulla stessa azione o sulla prima disponibile dello stesso elemento. Il cambio di stato non deve attivare un altro pulsante sotto il dito. Gestire la scelta di modalità e ogni finestra con DualSense anche senza rete.

## Prima verifica grafica anticipata in Fase 3

Home, Continua a guardare e Download condividono il disegno a 1920×1080, font Inter SemiBold, sfondo a pellicola originale e accento #FF4051. Il focus indica la selezione con contorno o marcatore e variazione di superficie. Le viste distinguono memoria temporanea, archivio illeggibile e lista vuota. I numeri provengono dal DB aperto. Le catture host sono etichettate. L’anteprima non abilita la riproduzione. Restano da realizzare hero editoriale, poster, localizzazione completa, animazione, indicazione con icone di controller, misure a distanza TV, scaling 4K e verifica delle superfici accelerate.

## D-025 — Revisione dell’interfaccia del player

Catture host in `.local/native/views.lzYKVVIV/`. Revisione visiva a 1080p di home-return.png e player.png. Il bordo rosso di Download e l’icona conservano il focus dopo l’errore. La riga delle azioni distingue selezione, apertura e prova con Quadrato. Nella prova video la barra scura raggruppa posizione e comandi senza coprire il centro del fotogramma. Corretta la rappresentazione di ± 1 s. Le catture 2160p sono simulazioni verificate per corrispondenza dei pixel. La Home resta la prima vista di raccolta locale, in attesa di contenuti autorizzati, hero e poster.

Comandi del profilo diagnostico in D-021. Quadrato apre il test dalla Home, X sospende o riprende, sinistra/destra richiedono un salto di un secondo e Cerchio chiude il test. Il comando è separato dalle azioni previste per i contenuti del catalogo. Non presentare la prova come streaming o come film in libreria.

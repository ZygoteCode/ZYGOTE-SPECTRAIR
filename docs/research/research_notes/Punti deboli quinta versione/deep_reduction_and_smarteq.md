# Riduzione profonda delle risonanze e apprendimento di smart:EQ 4 in un host offline (ricerca per ZYGOTE SPECTRAIR v0.5, stato al 2026-12-22)

Etichette: [OFFICIAL] manuale, help, pagina o testo legale del produttore, documentazione ufficiale di SDK o framework; [PAPER] articolo scientifico; [PATENT] brevetto o domanda di brevetto (stato preso da Google Patents, che lo dichiara presunto e non una conclusione legale); [FORUM] forum, blog, utente, recensione; [CODE] codice sorgente pubblico (JUCE) o codice di questo progetto (percorsi relativi alla radice `ZYGOTE-SPECTRAIR`); [INFERENCE] deduzione mia. "(nota precedente)" indica un fatto ripreso, con la sua fonte, da una nota già presente nel progetto (`Risonanze spettrali e aria armonica/oeksound_soothe.md` o `Gara concorrenti e quarta versione/competitor_usage.md`) e non riletto in questo passaggio. Nessun eseguibile è stato scaricato o avviato. Tre PDF pubblici (manuale di smart:EQ 4, manuale di Gullfoss, condizioni generali sonible) e l'articolo arXiv 1807.08636 sono stati letti estraendone il testo. Il resto del documento è parafrasi; le poche citazioni sono brevi.

## Q1. Come i concorrenti legano il controllo principale alla profondità del taglio, e se "100 %" vuol dire correzione piena dell'eccesso o un rapporto

### Takeaway
Nessun concorrente documenta il proprio "100 %" come correzione piena dell'eccesso. Le leggi pubbliche sono di tre tipi:
- un fattore di scala della correzione: Ozone Stabilizer (Amount), Gullfoss (Recover e Tame da 0 a 200 %);
- una spinta (drive) del rilevatore, separata da un tetto in dB: soothe2 depth "referenziale", soothe3 depth più Max Cut;
- un tetto di escursione in dB raggiunto con soglia e ginocchio: Pro-Q 4 Range da −30 a +30 dB con soglia automatica e ginocchio interno; smart:EQ 4 con Range, Threshold e Ratio sulle bande dinamiche; TDR Nova con un classico threshold più ratio.

In letteratura il fattore 1 corrisponde invece alla correzione piena verso la curva di riferimento (Grachten et al. 2019; brevetto Dolby DEQ). Nell'esperimento di Grachten et al. gli ingegneri hanno scelto in mediana un fattore di 0,19.

### Cited Findings
**oeksound soothe2 e soothe3**
- [OFFICIAL] soothe2: depth è la "sensibilità o spinta" del processo e va adattata al livello d'ingresso. È mostrata da −18 a +18 dB solo per comodità ed è "referenziale", cioè non è la riduzione assoluta. Al massimo produce intagli fino a 60 dB. Il manuale suggerisce di spingerla forte e di ridosare con il mix (nota precedente). — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [OFFICIAL] soothe2:
  - la soft mode, quella di default, è più trasparente e tende a evitare mosse molto drastiche;
  - la hard mode è più attiva e potente e serve per casi come "18 dB di medio in eccesso" su un violino;
  - depth 3 in soft non equivale a depth 3 in hard;
  - sharpness dà tagli "più profondi e più stretti";
  - selectivity a 10 tratta solo le risonanze più evidenti.

  (nota precedente) — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [OFFICIAL] soothe3: depth non è in dB assoluti e al massimo dà intagli fino a 40 dB. Detail regola la larghezza del taglio: valori alti danno tagli più profondi e più stretti. Max Cut è un tetto della riduzione separato, in dB reali, mostrato come area grigia sul grafico (nota precedente). — [soothe3 manual](https://oeksound.com/manuals/soothe3); [FORUM] [SOS, recensione soothe3](https://www.soundonsound.com/reviews/oeksound-soothe-3)

**iZotope Ozone 12 Stabilizer**
- [OFFICIAL] Le modalità:
  - Shape applica tagli ed esaltazioni verso il Target e cerca di restare neutra in loudness;
  - Cut applica solo tagli e doma le risonanze che superano i limiti superiori del Target.

  — [Ozone 12 help, Stabilizer](https://docs.izotope.com/ozone12/en/stabilizer.html)
- [OFFICIAL] I controlli:
  - Amount scala il guadagno delle correzioni adattive; a 100 l'esaltazione massima possibile è 9 dB, mentre per il taglio non è indicato nessun massimo;
  - Sensitivity a 0 lascia passare tutto tranne le risonanze più eccessive, a 100 sopprime qualunque scostamento dal Target;
  - Speed alta è più precisa nel tempo ma può creare artefatti;
  - Smoothing a 100 rende la correzione simile a 3–4 filtri;
  - Tame Transients corregge all'istante i transitori;
  - quantità separate per Low (sotto 100 Hz), Mid (100 Hz–5,6 kHz) e High (sopra 5,6 kHz).

  — [Ozone 12 help, Stabilizer](https://docs.izotope.com/ozone12/en/stabilizer.html)
- [FORUM] Un ingegnere consiglia in Cut un Amount intorno a 40–70 e una riduzione massima di 3–6 dB. È una preferenza personale. — [blog mastrng](https://mastrng.substack.com/p/ozone-stabilizer)

**FabFilter Pro-Q 4**
- [OFFICIAL] Il dynamic range di una banda va da −30 a +30 dB, eventualmente limitato dal massimo della scala di guadagno. I valori negativi comprimono e quelli positivi espandono. Con il cursore Threshold in cima la soglia è automatica. L'algoritmo usa internamente un ginocchio morbido, quindi l'intervento può cominciare poco sotto la soglia. — [Pro-Q 4 help, Dynamic EQ](https://www.fabfilter.com/help/pro-q/using/dynamic-eq)
- [OFFICIAL] In Auto attack e release sono automatici e la soglia si adatta di continuo al livello del segnale di trigger limitato alla banda. Attack, release e ginocchio dipendono dall'audio, dalla banda e dal range corrente. Non c'è un controllo di ratio e la pagina non dà la legge con cui il range viene applicato in funzione del livello sopra soglia. — [Pro-Q 4 help, Dynamic EQ](https://www.fabfilter.com/help/pro-q/using/dynamic-eq)
- [OFFICIAL] In Spectral la banda scatta solo sulle frequenze che superano la soglia, lasciando intatte le altre. Spectral Density regola quanto le zone attivate sono strette. Spectral Tilt inclina di 3 dB/ottava lo spettro usato per il trigger. Serve la fase lineare; la pagina non dice se il taglio raggiunga sempre il range pieno. — [Pro-Q 4 help, Spectral dynamics](https://www.fabfilter.com/help/pro-q/using/spectral-dynamics)

**Tokyo Dawn Labs Nova**
- [OFFICIAL] Ogni banda ha un proprio processore di dinamica con Threshold, Ratio, Attack e Release. Il ginocchio è implicito: molto morbido a ratio basse, si indurisce al crescere della ratio. Il Gain di banda (±12 dB) è applicato dopo la rilevazione. Non esiste un controllo "Range" separato per la dinamica: l'opzione Range del menu cambia solo la scala del grafico (±12 o ±24 dB). Il manuale non dà i valori numerici di soglia e ratio. — [TDR Nova manual](https://docs.tokyodawn.net/nova-manual/)

**Soundtheory Gullfoss**
- [OFFICIAL] Recover e Tame sono i parametri primari e vanno da 0 % a 200 %:
  - Recover tratta le componenti mascherate, Tame quelle dominanti;
  - l'EQ si aggiorna più di 300 volte al secondo;
  - tagli ed esaltazioni insieme preservano la dinamica e la loudness percepita.

  — [Gullfoss Operation Manual (PDF)](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- [OFFICIAL] Gli altri parametri:
  - Bias e Brighten vanno da −100 % a +100 % e agiscono solo se Recover o Tame sono diversi da zero;
  - Bias sposta il confine tra le zone da recuperare e quelle da domare;
  - Boost va da −50 a +50 dB.

  — [Gullfoss Operation Manual (PDF)](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- [OFFICIAL] Gullfoss deve conoscere 20 ms di segnale per decidere e introduce circa 21 ms di latenza. Gullfoss Live scende a circa 2 ms con compromessi sul suono. Gullfoss Master ha la stessa latenza di 21 ms e un modello percettivo più preciso sulle piccole correzioni. — [Gullfoss Operation Manual (PDF)](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)

**sonible smart:EQ 4**
- [OFFICIAL] L'intensità del smart:filter si regola con "Impact level", alzando o abbassando il cursore della curva di pesatura. Sono ammessi anche valori negativi, per aumentare l'eterogeneità spettrale. La curva di pesatura controlla il livello del smart:filter sottostante e si può dividere in due. — [manuale smart:EQ 4, pp. 8–9 (copia del manuale ufficiale)](https://r2.gear4music.com/media/102/1029854/download_1029854.pdf); originale: [sonible, manuale EN](https://www.sonible.com/wp-content/uploads/2025/01/manual-smEQ4_EN.pdf)
- [OFFICIAL] Le altre opzioni:
  - "Dynamic" maggiore di 0 adatta di continuo il smart:filter all'audio;
  - Smoothing ammorbidisce la curva calcolata, togliendo piccoli picchi in alto.

  Il manuale non dà valori numerici. — stesso manuale, p. 9
- [OFFICIAL] Le bande standard dinamiche hanno:
  - Range: lo scostamento massimo di guadagno in dB (per esempio gain 3 dB più range 3 dB arrivano al massimo a 6 dB);
  - Threshold;
  - Ratio, che stabilisce di quanto il segnale deve superare la soglia per raggiungere il Range pieno (1:10 lo raggiunge con poco eccesso, 1:1,5 solo con un eccesso grande);
  - Attack e Release.

  — stesso manuale, p. 14

**Letteratura**
- [PAPER] Grachten, Deruty e Tanguy (Sony CSL, ISMIR 2019) descrivono questo procedimento:
  - la risonanza è la parte positiva della differenza tra lo spettro pesato con le curve isofoniche (80 phon, 400 bande log) e la sua versione smussata;
  - il negativo di questa differenza è moltiplicato per un fattore di attenuazione scelto dall'utente e riportato sui bin DFT, quindi il fattore 1 appiattisce la risonanza sulla curva smussata;
  - 15 professionisti hanno scelto il fattore preferito su 150 brani, con 17 passi tra 0 e 1. La mediana generale è 0,188, le mediane dei singoli soggetti vanno da 0,062 a 0,469 e i massimi arrivano a 1,0.

  — [arXiv 1807.08636](https://arxiv.org/abs/1807.08636); [ISMIR 2019](http://archives.ismir.net/ismir2019/paper/000048.pdf)
- [PAPER] Uriostegui-Hernandez et al. (Applied Sciences 15(6):3038, 2025) usano un EQ dinamico a 30 filtri peak IIR, in terzi d'ottava o bande ERB:
  - la soglia di ogni banda vale circa 4 deviazioni standard delle ampiezze, in dB;
  - la banda sopra soglia riceve un taglio pari all'intero eccesso, senza ratio, mediato con il frame precedente.

  Su 20 file la loro riduzione RMS media è −2,32 dB, contro −1,27 di soothe2 e −1,10 di RESO con le impostazioni di default. Il testo contiene incoerenze tra le cifre e la tabella (vedi Gaps). — [MDPI](https://www.mdpi.com/2076-3417/15/6/3038)
- [PATENT] Il brevetto Dolby sulla equalizzazione dinamica (DEQ) usa un parametro α da 0 (nessuna elaborazione) a 1 (elaborazione piena) per il grado di DEQ. I guadagni sono il rapporto tra la forma target e lo spettro smussato del segnale (dalla descrizione; le rivendicazioni non sono state lette). — [US8976979B2](https://patents.google.com/patent/US8976979B2/en)

### Inferences
- [INFERENCE] I "100 %" dei concorrenti non sono confrontabili con il Depth 100 % di SPECTRAIR:
  - Stabilizer: 100 vuol dire fattore 1 della sua correzione verso il limite superiore del Target, non verso una linea locale fra picchi vicini;
  - Pro-Q 4: il "massimo" è un tetto in dB (Range) che la banda raggiunge appena l'eccesso supera la soglia automatica, con ginocchio morbido;
  - soothe: il massimo è una spinta che può produrre intagli di 40–60 dB, regolata a valle da Max Cut (soothe3).
- [INFERENCE] La classifica misurata (Pro-Q 4 2,7 dB, Stabilizer 2,1 dB, SPECTRAIR 1,1 dB) è coerente con le leggi:
  - "soglia relativa più tetto": una volta scattata, applica quasi tutto il tetto;
  - "fattore di scala": applica tutta la correzione stimata;
  - SPECTRAIR: (eccesso − soglia) × Depth × protezioni × peso × budget. Ogni fattore sotto 1 si moltiplica con gli altri, e la soglia viene sottratta dall'eccesso invece di fare solo da criterio di rilevazione.
- [INFERENCE] La mediana di 0,19 di Grachten et al. riguarda brani interi (pop, rock, colonne sonore) a gusto dell'ingegnere, non la rimozione di una risonanza aggiunta di +10 dB. Spiega però perché i produttori tengono gentile il centro del controllo. Per la "riparazione" serve invece un fattore vicino a 1.
- [INFERENCE] Il Ratio di smart:EQ 4 non è il rapporto di un compressore classico. Sembra la pendenza con cui l'eccesso viene portato al Range: è una legge "range normalizzato", vicina a quella che serve a SPECTRAIR.

### Gaps
- Nessun produttore pubblica la formula del guadagno: manca per Stabilizer (taglio massimo, legge di Amount in Cut), Pro-Q 4 (quanta parte del Range si applica in funzione dell'eccesso, larghezza del ginocchio), soothe2 e soothe3 (rapporto fra depth e dB), Gullfoss (significato di 100 % e 200 %) e smart:EQ 4 (range numerico di Impact level).
- TDR Nova: range numerici di Threshold e Ratio e possibilità di ratio sotto 1:1 non documentati nel manuale letto.
- Interviste ai produttori con dettagli sulla legge di guadagno non trovate.
- Articolo MDPI 2025: il testo parla di "−3,5 dB in più" a 8 kHz, ma la Tabella 3 mostra circa 1,1 dB in più di soothe2. Due equazioni dei filtri non hanno la forma standard. Il segno della sottrazione soglia−massimo è ambiguo.
- Il manuale di smart:EQ 4 è stato letto da una copia di un rivenditore, identica nel titolo e nella struttura (27 pagine). L'originale sul sito sonible ha risposto HTTP 403.

## Q2. Buona pratica per un controllo gentile a metà corsa e a correzione piena in cima, e come evitare che le protezioni taglino un'impostazione forte voluta

### Takeaway
Le pratiche documentate sono:
- un controllo di quantità con una curva di risposta non lineare (skew), così che metà corsa resti gentile;
- un tetto separato in dB (Max Cut di soothe3, Range di Pro-Q 4 e smart:EQ 4);
- una legge "a rapporto" in cui il fattore 1 equivale a un rapporto infinito, cioè alla correzione piena;
- quantità oltre il 100 % (Gullfoss fino al 200 %, sottrazione maggiorata con α > 1 nella riduzione del rumore);
- protezioni come scelta esplicita (soft mode di soothe2, Tame Transients di Stabilizer) e non come tetto nascosto.

Per SPECTRAIR la via a rischio di regressione più basso è lasciare identica la legge v0.4 fino a una soglia della manopola e, sopra quella, portare gradualmente verso 1 (o poco oltre) sia la frazione di eccesso rimossa sia il peso delle protezioni.

### Cited Findings
- [PAPER] Il tutorial di riferimento sui compressori digitali (Giannoulis, Massberg e Reiss, JAES 60(6), 2012) descrive un gain computer statico con soglia, ratio e larghezza del ginocchio, e confronta diversi modi di costruirlo. — [AES e-library](https://aes2.org/publications/elibrary-page/?id=16354)
- [CODE] In JUCE un parametro può avere una curva di risposta (skew):
  - con skew < 1 la parte bassa del range occupa più corsa del cursore, con skew > 1 si espande la parte alta;
  - `setSkewForCentre` sceglie lo skew in modo che metà corsa (0,5) restituisca un valore dato.

  — [JUCE, NormalisableRange](https://docs.juce.com/master/classNormalisableRange.html)
- [OFFICIAL] soothe3 separa la spinta (depth) dal tetto della riduzione (Max Cut in dB). soothe2 consiglia di spingere depth e ridosare con il mix (nota precedente). — [soothe3 manual](https://oeksound.com/manuals/soothe3); [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [OFFICIAL] La soft mode di soothe2 tende a evitare mosse molto drastiche; per gli eccessi forti il manuale indica la hard mode (nota precedente). È la protezione legata a una modalità che l'utente sceglie, non un tetto nascosto sotto la manopola. — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [OFFICIAL] Pro-Q 4 e smart:EQ 4 espongono il tetto come Range in dB: ±30 dB in Pro-Q 4; in smart:EQ 4 Range si combina con un Ratio che fissa quanto eccesso serve per arrivarci. — [Pro-Q 4 help](https://www.fabfilter.com/help/pro-q/using/dynamic-eq); [manuale smart:EQ 4, p. 14](https://r2.gear4music.com/media/102/1029854/download_1029854.pdf)
- [OFFICIAL] Stabilizer tratta i transitori con un interruttore esplicito (Tame Transients) e ha quantità separate per tre zone di frequenza. — [Ozone 12 help, Stabilizer](https://docs.izotope.com/ozone12/en/stabilizer.html)
- [OFFICIAL] Gullfoss porta Recover e Tame fino al 200 %, quindi il 100 % non è il fondo scala. — [Gullfoss Operation Manual (PDF)](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- [PAPER] Nella sottrazione spettrale di Berouti, Schwartz e Makhoul (ICASSP 1979) si sottrae α volte la stima del rumore, con α > 1 per compensare la sottostima e ridurre il residuo largo. Un pavimento β fra 0 e 1 maschera il residuo a banda stretta ("musical noise"). L'articolo originale non è stato letto: la descrizione viene dalle slide di un tutorial IEEE. — [IEEE SPS tutorial SIPA 2011, parte 1 (PDF)](https://signalprocessingsociety.org/sites/default/files/tutorial_sipa_2011_part1.pdf)
- [PAPER] Il fattore 1 di Grachten et al. appiattisce sulla curva smussata. Gli ingegneri hanno scelto in mediana 0,188, ma il massimo scelto da ogni soggetto sta fra 0,75 e 1,0, quindi tutti hanno voluto, su qualche brano, una correzione quasi piena. — [arXiv 1807.08636](https://arxiv.org/abs/1807.08636)

### Inferences
- [INFERENCE] **Legge di Depth "a frazione dell'eccesso".** Con E = eccesso misurato (dB), T = soglia, W = ginocchio, D = Depth in [0, 1] e C = Max Cut, conviene separare la decisione ("è una risonanza?") dalla quantità ("quanto ne tolgo?"):

  ```
  k(E)  = smoothstep(T - W/2, T + W/2, E)       // cancello morbido: 0 sotto, 1 sopra
  f(D)  = frazione dell'eccesso rimossa           // f(1) >= 1
  taglio = min(C, f(D) * k(E) * E)                // si toglie E, non (E - T)
  ```

  Con la forma attuale (E − T) × D, a D = 1 resta sempre almeno T dB di risonanza. Nel gergo del compressore, f corrisponde a un rapporto R = 1/(1 − f):

  | f | R |
  |---|---|
  | 0,19 | ≈ 1,23:1 |
  | 0,5 | 2:1 |
  | 0,8 | 5:1 |
  | 1 | ∞:1, correzione piena sulla linea di riferimento |
  | > 1 | sottrazione maggiorata, alla Berouti |
- [INFERENCE] **Curva della manopola.** Per avere metà corsa gentile e cima piena si usa f(D) = D^p con p = ln(0,19)/ln(0,5) ≈ 2,4: D = 50 % dà 0,19 (la mediana preferita da Grachten et al.) e D = 100 % dà 1. In JUCE è `setSkewForCentre(0.19)`, cioè skew ≈ 0,42, sul range della frazione.

  Per non cambiare il suono sotto la metà conviene però una curva a tratti:
  - fino a D0 (metà corsa, o il default se è più alto) si usa f_v04(D), la legge attuale;
  - sopra, si usa f_v04(D) + (λmax − f_v04(D)) · s((D − D0)/(1 − D0)), con s = smoothstep e λmax fra 1 e 1,3.
- [INFERENCE] **Protezioni che cedono a un'impostazione forte.** Con lo stesso s(D) di sopra:
  - protezione p (formanti, carattere): p_eff = p · (1 − s(D));
  - peso appreso w (0,425–1,275): w_eff = w + (max(1, w) − w) · s(D), così a D = 100 % nessuna banda pesa meno di 1;
  - budget B: va espresso in dB come Max Cut e allargato fino a C quando s → 1.

  Un'alternativa, forse migliore per la metrica netta, è legare il rilassamento alla forza dell'evidenza invece che a D: p_eff = p · (1 − c(E)), dove c cresce quando E supera di molto T. Così una risonanza evidente non viene protetta anche a Depth intermedi, mentre le formanti incerte sì.
- [INFERENCE] **Perché a Depth 100 % SPECTRAIR toglie solo circa 1,1 dB.** È probabile che l'eccesso misurato sottostimi i +10 dB aggiunti:
  - una risonanza Q12 è larga circa f/12 (circa 250 Hz a 3 kHz), quindi alza anche le armoniche vicine che definiscono la "linea fra i picchi vicini";
  - finestra e media persistente spalmano il picco.

  Due correttivi:
  - un riferimento robusto che escluda la zona candidata, per esempio un inviluppo inferiore o un inviluppo stimato con la zona candidata mascherata;
  - λmax > 1 limitato da C, come la sottrazione maggiorata.
- [INFERENCE] **Diagnosi prima di cambiare la legge.** Sui 22 file, nel bin centrale della risonanza, conviene registrare per ogni frame:
  - l'eccesso misurato E;
  - il taglio applicato;
  - il contributo di ogni fattore: soglia, Depth, formanti, carattere, peso appreso, budget, Max Cut.

  Il fattore che domina va corretto per primo. Per misurare la regressione, la stessa tabella va ricavata sulla voce pulita, perché la metrica netta penalizza i tagli sulla voce senza risonanza.
- [INFERENCE] **Compatibilità.** Va salvata nello stato una "versione della legge", in modo che le sessioni v0.4 suonino identiche, come in altri plug-in ZYGOTE con le sessioni vecchie sul motore precedente. I nuovi default si scelgono in modo che a Depth ≤ D0 l'uscita sia identica bit per bit alla v0.4.

### Gaps
- Non ho trovato fonti pubbliche (manuali, interviste, articoli) su come i produttori impediscono che le protezioni limitino un'impostazione forte. Le indicazioni sopra sono deduzioni da come sono esposti i controlli.
- Non ho trovato una validazione percettiva di p ≈ 2,4 o di λmax > 1 su voce: vanno provati con il banco a 22 voci e con un ascolto.
- L'articolo di Berouti et al. del 1979 non è stato letto direttamente, quindi i valori numerici tipici di α e β non sono riportati.

## Q3. Brevetti che rivendicano una legge di profondità o di guadagno per la soppressione dinamica delle risonanze

### Takeaway
Non ho trovato brevetti di oeksound, Soundtheory, sonible, FabFilter o Tokyo Dawn sulla legge di guadagno di un soppressore di risonanze. Gli unici vicini sono:
- il brevetto Dolby sulla DEQ (grado α da 0 a 1 verso una forma target), scaduto per mancato pagamento secondo Google Patents;
- il brevetto Sabine sulla soppressione del feedback (profondità del notch che cresce a passi di N dB), scaduto;
- un brevetto iZotope sul mascheramento, attivo fino a circa il 2038, che nella descrizione non contiene una legge di guadagno automatica.

Per quasi tutti ho letto descrizione e dati bibliografici, non il testo delle rivendicazioni.

### Cited Findings
- [PATENT] **US8976979B2**, "Audio signal dynamic equalization processing control":
  - titolare Dolby Laboratories Licensing Corp.; inventori Crockett, Seefeldt, Link e Couling; priorità 26/05/2009, concesso il 10/03/2015;
  - stato secondo Google Patents: "Expired – Fee Related"; la scadenza calcolata, se mantenuto, sarebbe il 08/06/2031;
  - descrizione: un parametro α da 0 a 1 indica il grado di elaborazione PDEQ (0 = nessuna); i guadagni sono il rapporto tra la forma desiderata normalizzata e lo spettro smussato; più preset si fondono per morphing.

  Le rivendicazioni non sono state lette, perché il testo della pagina è troncato prima. — [Google Patents US8976979B2](https://patents.google.com/patent/US8976979B2/en); domanda PCT [WO2010138309A1](https://patents.google.com/patent/WO2010138309A1/en) (stato "Ceased")
- [PATENT] **US8929567B2**, "Equalization profiles for dynamic equalization of audio data" (Dolby, stessi inventori): riguarda i profili spettrali predefiniti per la stessa tecnica. Stato e rivendicazioni non verificati, vista solo nei risultati di ricerca. — [Google Patents US8929567](https://patents.google.com/patent/US8929567)
- [PATENT] **US5245665A**, "Method and apparatus for adaptive audio resonant frequency filtering":
  - titolare Sabine Musical Manufacturing; priorità 13/06/1990, concesso il 14/09/1993;
  - stato secondo Google Patents: "Expired – Lifetime", scadenza presunta 14/09/2010;
  - rilevazione (dalla descrizione): FFT a 4096 punti; il picco massimo deve superare di almeno 33 dB (esempio) le armoniche e le sub-armoniche vicine, e una frequenza è confermata se è fra i 3 picchi maggiori in 3 spettri su 5;
  - legge (dalla descrizione): il notch nasce con profondità N, da 1 a 40 dB, di preferenza da 1 a 6 e quasi sempre 3 dB o meno, e si approfondisce di N ogni volta che la frequenza ricompare; fino a 12 filtri, larghezza di esempio 1/10 di ottava.

  Rivendicazioni non lette. — [Google Patents US5245665A](https://patents.google.com/patent/US5245665A/en)
- [PATENT] **US11469731B2**, "Systems and methods for identifying and remediating sound masking":
  - titolare originale iZotope, oggi Native Instruments USA; priorità 07/06/2017;
  - stato "Active", scadenza presunta 24/05/2038;
  - famiglia: US10396744, US10763812 e il PCT/US2018/034336;
  - descrizione: il mascheramento è misurato come "loudness loss", cioè loudness meno loudness parziale; gli eventi sono segnalati sopra il 99° percentile (in alternativa 95°, 90° o 80°) e con durate minime come 0,5, 1 o 3 s;
  - nessuna formula per il guadagno automatico: le correzioni sono descritte come mosse dell'utente sui controlli, oppure applicate automaticamente senza una legge specificata.

  Rivendicazioni non lette. — [Google Patents US11469731B2](https://patents.google.com/patent/US11469731B2/en); probabile membro della stessa famiglia, non verificato: [US10972065 (Justia)](https://patents.justia.com/patent/10972065)
- [PATENT] **EP2614586** (A2, concesso come B1 il 09/11/2016), "Dynamic compensation of audio signals for improved perceived spectral imbalances":
  - titolare DTS Inc.; priorità 10/09/2010; stato "Active", scadenza presunta 08/09/2031;
  - rivendicazioni 1, 14 e 20 (parafrasi): compensazione per sottobande ricavata dalla differenza fra le curve isofoniche al livello di mastering e al livello di ascolto, eventualmente con i dati sull'udito dell'ascoltatore;
  - descrizione: l'esaltazione per l'ascoltatore è limitata, con 12 dB come esempio.

  Non riguarda la soppressione delle risonanze: lo cito solo per escluderlo. — [Google Patents EP2614586A2](https://patents.google.com/patent/EP2614586A2/en)
- [PATENT] Visti solo nei risultati di ricerca, senza verificare stato e rivendicazioni:
  - [US20070104335A1](https://patents.google.com/patent/US20070104335A1/en): soppressione del feedback cercando nella FFT il picco massimo e confrontandolo con le armoniche;
  - [US20090110218A1](https://patents.google.com/patent/US20090110218A1/en): EQ dinamico per la correzione di ambiente e altoparlanti con segnali chirp, riportato come abbandonato dal motore di ricerca.

### Inferences
- [INFERENCE] Una legge "frazione α dell'eccesso, da 0 a 1, verso una curva di riferimento smussata" ha prior art pubblica e datata: Dolby DEQ (priorità 2009, scaduto per mancato pagamento) e Grachten et al. (arXiv 2018 e ISMIR 2019). La crescita a passi della profondità del notch ha prior art nel brevetto Sabine, scaduto. Il rischio che queste idee generiche siano coperte da diritti in vigore sembra basso. Per una conclusione legale serve comunque una ricerca professionale.
- [INFERENCE] Il brevetto iZotope sul mascheramento è attivo e riguarda il mascheramento tra tracce (loudness parziale). Le funzioni di SPECTRAIR tra istanze collegate (v0.4) andrebbero confrontate con le sue rivendicazioni prima di aggiungere logiche "anti-mascheramento" automatiche.

### Gaps
- Non ho letto le rivendicazioni di nessuno dei brevetti principali: le pagine di Google Patents erano troncate prima della sezione Claims.
- Non ho trovato brevetti a nome di oeksound, Soundtheory, sonible, FabFilter o Tokyo Dawn. Le ricerche erano generiche (Google Patents via motore di ricerca), non una ricerca per titolare su Espacenet o USPTO.
- Gli stati sono quelli presunti da Google Patents: non verificati sui registri USPTO o EPO, né sui pagamenti delle annualità.

## Q4. smart:EQ 4: come funziona l'apprendimento secondo sonible (durata, riproduzione, editor, profilo, gruppi, render offline, automazione di "Learn")

### Takeaway
Il manuale descrive l'apprendimento come un'azione dal vivo:
1. si sceglie un profilo (Universal va bene per cominciare);
2. si avvia la riproduzione e si preme il pulsante verde di registrazione;
3. dopo circa 6 s di segnale il risultato è calcolabile e viene applicato da solo alla fine del tempo minimo (il manuale parla di circa 10 s), a meno che nelle impostazioni sia fissato un tempo massimo più lungo e si usi "Get result".

Il manuale non dice nulla su render offline, editor chiuso, automazione dell'apprendimento o un parametro "Learn". Non ho trovato FAQ o forum che ne parlino.

### Cited Findings
- [OFFICIAL] I passi del manuale:
  - passo 1: un profilo calibra il smart:filter su una sorgente; si può sempre partire con Universal e cambiare profilo dopo;
  - passo 2: smart:EQ 4 ha bisogno di un segnale in ingresso per imparare; avviata la riproduzione, si clicca il pulsante verde di registrazione; un'icona pulsante, una barra di avanzamento nel menu dei profili e un'animazione circolare indicano che sta imparando;
  - passo 3: dopo circa 10 s il risultato è pronto e, senza un tempo più lungo nelle impostazioni, il smart:filter viene applicato in automatico alla fine del tempo minimo.

  — [manuale smart:EQ 4, p. 7 (copia del manuale ufficiale)](https://r2.gear4music.com/media/102/1029854/download_1029854.pdf)
- [OFFICIAL] Sul tempo di apprendimento:
  - il tempo minimo di ascolto per calcolare un smart:filter è circa 6 s, e per default il filtro si calcola alla fine di questo minimo;
  - nelle impostazioni si può scegliere un tempo massimo più lungo e poi prendere il risultato quando si vuole dopo il minimo ("Get result"), oppure aspettare la fine del massimo.

  — stesso manuale, p. 8. Il sito parla di almeno 6 s di "audio attivo" (nota precedente) — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- [OFFICIAL] Modalità del smart:filter: Track (l'unica disponibile fuori da un gruppo), Group e Track+Group (il default quando l'istanza entra in un gruppo). "Learn All" nella vista Group riapprende tutte le istanze usando sempre il tempo minimo. Tutte le istanze di un gruppo devono aver imparato perché la parte tra canali funzioni. — stesso manuale, pp. 8, 19–20
- [OFFICIAL] Il manuale cita l'automazione solo per l'ID dei filtri. Gli stati (fino a 8) e i preset salvano tutte le impostazioni. La fase lineare ha circa 70 ms di latenza, la fase minima è a latenza zero. — stesso manuale, pp. 6, 12, 16
- [FORUM] In Adobe Audition la funzione di gruppo, basata sulla comunicazione tra istanze (le FAQ sonible parlano di indirizzi IP), si comporta in modo erratico. Secondo sonible, preset o template creati nel DAW spesso non richiamano bene le impostazioni di comunicazione, e il consiglio è partire da uno stato pulito. Nessuna risposta conferma la soluzione. — [Adobe Community](https://community.adobe.com/questions-544/issue-with-sonible-smart-eq4-163599)
- [OFFICIAL] Un articolo di una rivista tedesca su smart:EQ 3, ospitato da sonible, dice che la funzione di gruppo richiede una connessione di rete attiva, perché usa la scheda di rete per il broadcast (solo frammento del motore di ricerca, non verificato). — [studiomagazin 04/21 (PDF sonible)](https://www.sonible.com/wp-content/uploads/2021/07/sonible-smartEQ3-studiomagazin_04-21.pdf)
- [CODE] Nel nostro banco smart:EQ 4 1.1.0 è stato provato così: parametro "Learn On/Off" a "On" come testo, 2 passaggi (il primo non registrato), warm-up di 0,5 s, blocchi da 512 campioni. — `Research/Experiments/v04_competitors.py` righe 103–104 e 405
- [OFFICIAL] L'ultima versione è la 1.2.0 (28/10/2026). Il changelog parla di attivazione iLok e stabilità, non di apprendimento (nota precedente). — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)

### Inferences
- [INFERENCE] Il percorso documentato è "riproduzione in tempo reale più pulsante nella GUI". Il parametro "Learn On/Off" esiste nell'elenco esposto all'host, ma nessuna fonte dice che avvii la stessa macchina a stati del pulsante, né che funzioni in un bounce offline.
- [INFERENCE] La formula "almeno 6 s di audio attivo" suggerisce che si contano solo i frame con segnale sopra una soglia interna. Nel nostro banco la parte attiva c'era, perché il primo passaggio usa la clip intera. Il problema quindi è quasi certamente nell'host (vedi Q5), non nella quantità d'audio.
- [INFERENCE] Per una sola istanza in modalità Track, gruppo e rete non dovrebbero entrare in gioco. Se una comunicazione tra istanze è comunque attiva, non dipende dall'host, quindi il nostro banco non dovrebbe comportarsi diversamente da un DAW.

### Gaps
- Non trovato: se l'apprendimento funziona in render offline o in AudioSuite; se il parametro "Learn On/Off" è automatizzabile in modo supportato; se l'editor deve essere aperto; se l'apprendimento conta il tempo in campioni o in tempo reale (orologio).
- L'help center sonible (sezione smart:EQ 4) ha risposto HTTP 403. La sua FAQ sui tempi di apprendimento è nota solo dal titolo nei risultati di ricerca.
- Non verificato se la 1.2.0 cambi il comportamento dell'apprendimento.

## Q5. Cosa deve fare un host perché un plug-in come smart:EQ 4 completi l'apprendimento, e cosa manca al nostro banco

### Takeaway
Il nostro banco fa tre cose che possono bloccare un apprendimento costruito come nei normali plug-in JUCE:
- elabora tutto l'audio sul thread dei messaggi, in un ciclo chiuso senza far girare la coda dei messaggi;
- dichiara `kOffline` al plug-in;
- va molto più veloce del tempo reale.

Il trasporto invece è corretto: l'AudioPlayHead dice "in riproduzione". La correzione è una fase di apprendimento separata:
1. modalità realtime;
2. blocchi cadenzati sull'orologio;
3. coda dei messaggi servita di continuo (meglio con l'audio su un altro thread);
4. AudioPlayHead completo e, se serve, editor aperto;
5. salvataggio dello stato appreso, da ricaricare poi per le misure veloci, con un null test di controllo.

### Cited Findings
- [OFFICIAL] JUCE `Timer`: i callback girano sempre sul thread dei messaggi. Qualunque cosa blocchi la coda dei messaggi impedisce ai timer di partire finché non riprende. La precisione è di 10–20 ms nel migliore dei casi. — [JUCE, Timer](https://docs.juce.com/master/classTimer.html)
- [OFFICIAL] JUCE `MessageManager`: `callAsync` esegue una funzione in modo asincrono sul thread dei messaggi. `runDispatchLoopUntil` distribuisce i messaggi in modo sincrono per un tempo dato. — [JUCE, MessageManager](https://docs.juce.com/master/classMessageManager.html)
- [CODE] `runDispatchLoopUntil` esiste solo se `JUCE_MODAL_LOOPS_PERMITTED` è attivo. — [juce_MessageManager.h, righe 174–181 (master)](https://github.com/juce-framework/JUCE/blob/master/modules/juce_events/messages/juce_MessageManager.h)
- [CODE] Comportamento dell'host VST3 di JUCE (master al 22/12/2026):
  - `processMode` è `kOffline` se l'istanza è non-realtime, `kRealtime` altrimenti, sia in `setupProcessing` (in `prepareToPlay`) sia in ogni `ProcessData`; solo la configurazione provvisoria all'istanziazione (`setupIO`) usa sempre `kRealtime`;
  - in questo file `setIoMode` non compare;
  - il `ProcessContext` è azzerato e riempito dall'AudioPlayHead: senza AudioPlayHead o senza posizione nessun flag è valido, quindi nemmeno `kPlaying`; `kSystemTimeValid` si accende solo se la posizione ha `hostTimeNs`.

  — [juce_VST3PluginFormatImpl.h (master)](https://github.com/juce-framework/JUCE/blob/master/modules/juce_audio_processors_headless/format_types/juce_VST3PluginFormatImpl.h), funzione `toProcessContext` (righe ~330–410) e righe ~2345 e ~2487
- [CODE] Parametri e notifiche nello stesso file:
  - un valore impostato dall'host raggiunge il processore al `process()` successivo, come cambio di parametro all'offset 0;
  - raggiunge l'edit controller subito se la chiamata parte dal thread dei messaggi, altrimenti tramite un Timer a 60 Hz (`EditControllerParameterDispatcher`), che quindi richiede la coda dei messaggi;
  - `restartComponent` deve arrivare dal thread UI ed è eseguito più tardi sul thread dei messaggi.

  — [juce_VST3PluginFormatImpl.h (master)](https://github.com/juce-framework/JUCE/blob/master/modules/juce_audio_processors_headless/format_types/juce_VST3PluginFormatImpl.h), righe ~130–167, ~2506–2516, ~3512–3531
- [OFFICIAL] FAQ VST 3:
  - in elaborazione offline il componente viene inizializzato con `setIoMode(kOfflineProcessing)`, che distingue export e Direct Offline Processing;
  - in contesto offline `getState` e `setState` possono essere chiamati sullo stesso thread del `process`;
  - nella funzione realtime vanno evitati file, rete, UI e allocazioni, e il lavoro pesante va delegato al thread UI o timer.

  — [VST 3 Developer Portal, FAQ Processing](https://steinbergmedia.github.io/vst3_dev_portal/pages/FAQ/Processing.html)
- [OFFICIAL] pedalboard (Spotify, host Python basato su JUCE) ha in `load_plugin` un `initialization_timeout` di default di 10 s, aggiunto nella v0.7.6, per i plug-in che finiscono di caricare risorse in background dopo l'avvio. È un precedente di host headless che deve concedere tempo ai lavori asincroni. — [pedalboard API](https://spotify.github.io/pedalboard/reference/pedalboard.html); [mirror della documentazione](https://da1sypetals.netlify.app/documents/pedalboard)
- [CODE] Il nostro banco:
  - inizializza JUCE in GUI sul thread principale (`ScopedJuceInitialiser_GUI`), quindi il thread principale è il thread dei messaggi;
  - chiama `setNonRealtime(true)`, cioè `kOffline`;
  - imposta i parametri con `setValueNotifyingHost` dal thread principale;
  - elabora warm-up e audio con `processBlock` sullo stesso thread, in un ciclo chiuso alla massima velocità;
  - fa girare la coda dei messaggi solo per 50 ms dopo il warm-up di silenzio (`pump(50)`) e mai durante o dopo l'audio;
  - riporta la posizione a 0 a ogni passaggio, con `isPlaying` sempre vero.

  `BenchPlayHead` fornisce tempo in campioni e secondi, 120 BPM, 4/4, posizione PPQ e `isPlaying = true`, ma non `hostTimeNs` né l'inizio della battuta. — `Tools/BenchHost/Main.cpp` righe 30–47, 96, 163–167, 193–234, 243–287, 320
- [OFFICIAL] sonible cerca sviluppatori sul forum JUCE, e un suo annuncio del 2022 per un front-end engineer cita come titolo preferenziale l'esperienza con gli SDK dei plug-in o con il framework JUCE. — [JUCE forum, "Sonible is hiring"](https://forum.juce.com/t/sonible-is-hiring/50345); [annuncio sonible 2022 (PDF)](https://www.sonible.com/wp-content/uploads/2022/10/Stellenanzeige_CUIFrontEndEngineer_2022_compressed.pdf)

### Inferences
- [INFERENCE] Le cause, in ordine di probabilità:
  1. **Coda dei messaggi mai servita durante l'audio.** In un plug-in costruito come i JUCE tipici, il thread audio accumula dati in una FIFO e un Timer o un `callAsync` sul thread dei messaggi fa avanzare apprendimento e progresso, calcola il filtro o lo installa. Nel banco i messaggi restano in coda per tutto il passaggio e la FIFO va probabilmente in overflow; dopo l'audio non c'è più alcun pump. Il secondo passaggio non aiuta, perché nemmeno lì la coda viene servita.
  2. **Velocità.** Anche servendo la coda, se il tempo di apprendimento si misura sull'orologio o se l'analisi in background scarta i dati che arrivano troppo in fretta, una clip elaborata decine di volte più veloce del tempo reale non accumula i "6 s di audio attivo".
  3. **`kOffline`.** Il plug-in può disattivare di proposito l'apprendimento nei bounce, per non riapprendere durante un export.
  4. **Editor chiuso.** Se la macchina a stati vive nell'editor (pulsante, animazione, barra), il parametro "Learn On/Off" da solo potrebbe non bastare.

  Il trasporto non è la causa: `kPlaying` è attivo. Mancano solo `kSystemTimeValid` e la posizione della battuta.
- [INFERENCE] **Protocollo consigliato** per i plug-in con apprendimento (smart:EQ 4, poi anche Stabilizer, Pro-Q 4 in Auto e simili):
  1. Si crea l'istanza con `setNonRealtime(false)`.
  2. L'audio gira su un thread di lavoro. Il thread principale resta in `runDispatchLoopUntil(10–20 ms)` per tutta la fase, oppure si alterna un blocco e un pump della durata del blocco.
  3. I blocchi si consegnano a cadenza reale: un blocco ogni `block/fs` secondi, con un timer ad alta risoluzione.
  4. L'AudioPlayHead ha `isPlaying = true`, tempo in campioni che cresce senza salti, `hostTimeNs` coerente con l'orologio e BPM e tempo validi.
  5. Prima di avviare l'apprendimento si apre l'editor in una finestra nascosta o fuori schermo (`createEditorIfNeeded`) e lo si tiene vivo.
  6. Si imposta "Learn On/Off" = On dal thread dei messaggi e si fanno passare almeno 12–15 s di voce attiva, cioè il doppio del minimo dichiarato.
  7. Il completamento si rileva confrontando ogni secondo lo stato salvato, o un parametro che torna a Off, o un'uscita che smette di essere identica all'ingresso. Si attende ancora 1–2 s di pump.
  8. Si salva lo stato e lo si ricarica per le misure veloci offline. Un null test confronta il render veloce con un render cadenzato in tempo reale dallo stesso stato.
- [INFERENCE] Se anche il protocollo fallisce, si impara in un DAW con GUI, si salva lo stato e lo si ricarica nel banco, come già previsto dalla nota della v0.4. Il null test è obbligatorio, perché un utente WaveLab segnala che smart:EQ 4 perde i dati dell'EQ al richiamo di un preset di sezione (nota precedente). Va annotato nel rapporto che il risultato dipende dal momento d'apprendimento e dal profilo (Universal o Vocal), da dichiarare insieme.

### Gaps
- Non ho trovato una fonte pubblica sul modello di thread di smart:EQ 4 (FIFO, timer, rete neurale in background) né sulla sua reazione a `kOffline`. L'ordine delle cause sopra è un'ipotesi, da confermare cambiando una variabile alla volta: realtime/offline, pump sì/no, cadenza sì/no, editor sì/no.
- Che sonible usi JUCE è solo probabile (annunci di lavoro), non confermato.
- Non verificato se l'host JUCE propaghi `setNonRealtime` a un'istanza già preparata senza un nuovo `prepareToPlay`. Nel dubbio conviene creare un'istanza nuova per ogni fase.

## Q6. Condizioni sonible rilevanti per misure tecniche automatizzate sulla propria macchina (benchmark, nessuna ridistribuzione)

### Takeaway
Le condizioni generali sonible (GTC, PDF caricato a novembre 2026) non contengono clausole su benchmark, test, confronti, pubblicazione dei risultati o IA. Vietano invece:
- modifiche al software;
- trasferimento a terzi;
- "connetterlo ad altri programmi";
- decompilazione;
- aggiramento delle protezioni;
- uso oltre gli scopi concordati.

Licenza singola su due computer, legge austriaca, foro della sede sonible. Una misura su un PC licenziato, in un host VST3 e senza ridistribuire il plug-in, rientra nell'uso normale di un plug-in. Il diritto UE di osservare e testare il funzionamento non è comprimibile per contratto.

### Cited Findings
- [OFFICIAL] § 7(1): licenza non esclusiva e non trasferibile; il software può contenere misure tecniche per verificare l'uso legittimo e il rispetto delle condizioni. — [sonible GTC (PDF)](https://www.sonible.com/app/uploads/2026/11/GTC_en_sonible_1223.pdf); [pagina EULA sonible](https://www.sonible.com/eula/)
- [OFFICIAL] § 7(2): la licenza demo vale solo per valutazione e scade dopo un certo numero di giorni; il suo uso commerciale è vietato. La Single License vale per due computer e calcola un System-ID al primo avvio. — [sonible GTC (PDF)](https://www.sonible.com/app/uploads/2026/11/GTC_en_sonible_1223.pdf)
- [OFFICIAL] § 7(4)–(5): il cliente non può elaborare, modificare o rimodellare il software, trasferirlo a terzi, connetterlo ad altri programmi o decompilarlo. Non può rimuovere o aggirare protezioni, DRM o contrassegni (marchi, avvisi di copyright). Non può usarlo oltre gli scopi concordati né farlo usare a terzi esterni alla propria attività. — [sonible GTC (PDF)](https://www.sonible.com/app/uploads/2026/11/GTC_en_sonible_1223.pdf)
- [OFFICIAL] § 7(7): la chiave di licenza è riservata e il software non può essere reso accessibile a terzi. § 14(1): si applica la legge austriaca, esclusa la Convenzione di Vienna, con foro competente nella sede di sonible (Graz). — [sonible GTC (PDF)](https://www.sonible.com/app/uploads/2026/11/GTC_en_sonible_1223.pdf)
- [OFFICIAL] Una ricerca per parole chiave nel testo estratto trova solo occorrenze estranee alle misure del cliente:
  - benchmark, server, artificial, machine learning, review: nessuna occorrenza;
  - test, compar*: il "performance test" del § 6, cioè il collaudo delle forniture con il confronto fra funzioni pattuite e reali, e il "test run" del § 10(6), sugli aggiornamenti;
  - publi*: solo il diritto di sonible di citare il cliente come referenza (§ 5(7));
  - automat*: solo la scadenza automatica della demo e la regola del § 2 per cui le condizioni d'acquisto del cliente non entrano automaticamente nel contratto.

  — [sonible GTC (PDF)](https://www.sonible.com/app/uploads/2026/11/GTC_en_sonible_1223.pdf)
- [OFFICIAL] Direttiva 2009/24/CE: l'art. 5(3) permette a chi ha diritto di usare il programma di osservarne, studiarne e testarne il funzionamento mentre lo esegue legittimamente; l'art. 8 rende nulle le clausole contrarie (nota precedente). — [art. 5](https://www.legislation.gov.uk/eudr/2009/24/article/5); [art. 8](https://www.legislation.gov.uk/eudr/2009/24/article/8)

### Inferences
- [INFERENCE] "Connetterlo ad altri programmi", nel contesto della frase (modificare, trasferire, decompilare), si riferisce probabilmente all'integrazione o al collegamento del codice. Non può ragionevolmente vietare di caricare un plug-in VST3 in un host VST3, che è il suo uso previsto. Un host di misura scritto da noi resta però un "altro programma": il rischio è basso ma non nullo.
- [INFERENCE] Pratiche prudenti:
  - usare una licenza acquistata, non una demo, se i risultati finiscono in un progetto pubblico;
  - eseguire le misure solo sui due computer licenziati;
  - non pubblicare il plug-in, i suoi stati o preset, né i file del manuale;
  - pubblicare solo misure e, eventualmente, audio d'uscita prodotto con materiale di cui si hanno i diritti;
  - non usare l'uscita di smart:EQ 4 per addestrare modelli. Le GTC non lo vietano, ma è il punto su cui altre EULA lette in passato sono più severe (FabFilter, Slate, nota precedente).

### Gaps
- Non ho trovato una EULA separata mostrata dall'installer di smart:EQ 4 diversa dalle GTC. La data di vigenza delle GTC non è indicata: si sa solo che il PDF è stato caricato a novembre 2026 e che il nome del file contiene "1223".
- Non verificato se una scelta di legge austriaca possa limitare le tutele inderogabili UE per un licenziatario italiano. Per pubblicare confronti nominativi serve un parere legale (nota precedente).

# Qualità DSP di SPECTRAIR per la quarta versione: tagli stretti nei bassi, risoluzione del Low Latency, CPU dello Zero Latency, aliasing dell'exciter, rumore musicale, brevetti

Ricerca del 2026-12-22. Scopo: tecniche, parametri, costi e rischi brevettuali per cinque debolezze misurate della v0.3.

**Etichette.** Ogni affermazione porta un tipo di fonte:
- [PAPER] articolo o preprint;
- [BOOK] libro o libro online;
- [CODE] codice: quello di SPECTRAIR, letto oggi, o codice di terzi;
- [PATENT] brevetto;
- [OFFICIAL] documentazione di un produttore;
- [FORUM] forum o blog;
- [INFERENCE] ragionamento o calcolo mio.

**Quanto ho letto.** Dopo l'etichetta indico il livello di lettura:
- *testo letto*: ho letto la fonte;
- *solo abstract*: ho letto solo il riassunto dell'autore;
- *via riassunto di ricerca*: la pagina non è stata aperta, quindi la fonte è più debole;
- *da nota v2/v3*: fatto già verificato nelle note precedenti del progetto, che citano la fonte originale; non l'ho riletto oggi.

**Brevetti.** Lo stato è quello mostrato da Google Patents, che lo dichiara una presunzione e non un parere legale.

**Percorsi.**
- `Source/...` è relativo alla radice del repository.
- "Nota v2" è `docs/research/research_notes/Tecniche DSP per SPECTRAIR seconda versione/`.
- "Nota v3" è `docs/research/research_notes/Riferimento e rilevazione rapida terza versione/`.

**Metodo.**
- Non ho scaricato nulla di proposito. Lo strumento web ha salvato da solo due PDF (AES 7503 e DAFx25 paper 30), che ho convertito in testo nello scratchpad per leggerli.
- Non ho misurato né eseguito nulla.
- I dati di partenza (61 Hz, 187 Hz, 5,1 % contro 3,6 %, ANMR −3 dB, kurtosis 0,39) vengono dal compito.

---

## 1. Tagli chirurgici nei bassi nei modi STFT (oggi il taglio più stretto in Balanced è largo circa 61 Hz)

### Takeaway
La strada con il miglior rapporto fra beneficio e rischio è un ibrido in serie, senza crossover:
- l'STFT lavora solo sopra circa 300 Hz;
- 2–4 bell SVF, le stesse del `DynamicBank` dello Zero Latency, stanno **dopo** la sintesi STFT e sono pilotate dall'analisi.

I vantaggi:
- La latenza non cambia.
- L'uscita è già in ritardo di N − 1 campioni, quindi l'analisi che guida le bell si può centrare sul campione in uscita fino a una finestra di 2N senza alcun ritardo di rilevazione. In Balanced sono 4096 punti, cioè 11,7 Hz di passo.
- La larghezza del taglio diventa una scelta di Q e non più di bin.

I prezzi:
- la fase minima: niente pre-ringing, ma ritardo di gruppo negativo al centro del taglio e una coda dopo;
- poche decine di operazioni per campione.

### Cited Findings
**Il limite di oggi**
- [INFERENCE] *da nota v2*. Il calcolo numerico su sqrt-Hann WOLA (N 2048, hop 512) dà questi risultati:
  - un guadagno di −12 dB su un solo bin produce −8,1 dB su una sinusoide centrata e −4,1 dB a mezzo bin;
  - il taglio a piena profondità più stretto è di circa 3 bin. A metà profondità è largo circa 61 Hz in Balanced a 48 kHz (Q ≈ 3,6 a 220 Hz) e circa 30 Hz in Ultra;
  - la risposta effettiva è la curva di guadagno lisciata su ±1,5–2 bin.

  Fonte: nota v2, `multiresolution_and_fft.md` §2.
- [CODE] La latenza STFT è `n − 1` campioni (`Source/DSP/Analysis/StftProcessor.h`, riga 50). La latenza dichiarata è `(1 << order) − 1` più la latenza dell'exciter (`Source/Engine/SpectrairEngine.cpp`, riga 45). Il ramo dry è ritardato della stessa quantità (riga 179).
- [CODE] Lo Zero Latency ha già un banco di bell (`Source/Engine/ZRCS/DynamicBank.h`, righe 8–37; `DynamicBank.cpp`, riga 12):
  - 12 bell SVF trapezoidali in serie, con Q fra `kMinQ = 0.4` e `kMaxQ = 20.0`;
  - le bell sono piazzate una volta per frame sui picchi della curva. Una bell nasce da 0,35 dB e resta fino a 0,1 dB;
  - `update()` restituisce in `realisedCutDb` quello che le bell fanno davvero ai bin.

**Fase e pre-ringing**
- [OFFICIAL] *testo letto* FabFilter Pro-Q 4, pagina "Processing Mode" ([fonte](https://www.fabfilter.com/help/pro-q/using/processingmode)):
  - in Linear Phase "Higher processing resolution (for better response in the low frequencies), results in longer latency";
  - la fase lineare può introdurre "'pre-ring' that can make transients (e.g. a kick drum) lose their edge";
  - le latenze a 44,1 kHz vanno da 3072 campioni (Low, circa 70 ms) a 5120, 9216, 17408 e 66560 campioni (Maximum, circa 1509 ms);
  - Natural Phase "closely matches the analog phase response" senza "noticable pre-ring or long latency". Il meccanismo non è descritto;
  - Zero Latency segue la risposta analogica tranne "a small deviation above 18 kHz".
- [FORUM] *via riassunto di ricerca; attribuzione esatta non verificata* Sul forum FabFilter un membro dello staff scrive che in zero latency non c'è pre-ringing. Altri utenti, nei forum, suggeriscono fase lineare sopra circa 200 Hz e fase minima nei bassi; è un consiglio d'utente, non ufficiale. — [FabFilter forum](https://prod.fabfilter.com/forum/add-comment/2264); [Steinberg forum](https://forums.steinberg.net/t/frequency-eq-pre-ringing-flabby-low-end/669796)
- [BOOK] *da nota v2* J. O. Smith, SASP: in WOLA la finestra di sintesi "helps to suppress artifacts caused by nonlinear spectral modifications", mentre gli effetti di tipo filtro appartengono al metodo filter-bank summation. — [JOS, Weighted Overlap-Add](https://ccrma.stanford.edu/~jos/sasp/Weighted_Overlap_Add.html)
- [PAPER] *da nota v2* sliCQ: "undesired phasing effects, mainly due to the contribution of a signal component to several adjacent filters". — [arXiv 1210.0084](https://arxiv.org/abs/1210.0084), DOI 10.1109/TASL.2012.2234114

**Analisi più lunga, multirisoluzione, constant-Q**
- [INFERENCE] *da nota v2* (`multiresolution_and_fft.md` §1):
  - una finestra causale lunga 4N è in ritardo di 1,5 N, cioè 64 ms in Balanced;
  - una finestra asimmetrica di sola analisi (R = 1,0 N) riduce il ritardo a 0,96 N (41 ms), ma il leakage sale a −28 dB a 4 bin lunghi, contro −42 dB della Hann simmetrica;
  - decimare di 16 (fs' = 3 kHz) e fare una FFT a 512 punti dà 5,86 Hz di passo, a circa 0,2× il costo di una FFT principale;
  - fra i due rilevatori serve una dissolvenza di circa un'ottava, mai una commutazione.
- [PAPER] *da nota v2* Holighaus, Dörfler, Velasco, Grill 2013 ([arXiv 1210.0084](https://arxiv.org/abs/1210.0084)):
  - la ricostruzione è perfetta, ma "blocking effects and time-aliasing may be observed if the coefficients are modified";
  - lo slicing impone "a trade-off between delay and finest possible frequency resolution";
  - le slice di prova vanno da 4096 a 65536 campioni.
- [PAPER] *da nota v2* Liuni et al., DAFx-11: con un taglio binario a 300 Hz l'errore di ricostruzione si concentra alla frequenza di taglio. Se le bande servono solo all'adattamento, la ricostruzione resta perfetta. — [ar5iv 1109.6651](https://ar5iv.labs.arxiv.org/html/1109.6651)
- [OFFICIAL] *da nota v2* Concorrenti:
  - soothe2: "Oversample calculates the reduction filter in higher frequency resolution". — [manuale soothe2](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
  - Pro-Q 4: le bande spettrali sono solo a fase lineare, e "Low/Medium are usually enough above 1000 Hz". — [Pro-Q 4, spectral dynamics](https://www.fabfilter.com/help/pro-q/using/spectral-dynamics)

**Filtri nel tempo pilotati da un'analisi in frequenza: precedenti**
- [PATENT] *pagina letta in parte* Sabine US5245665A, priorità 1990-06-13, scaduto ("Expired - Lifetime", 2010-09-14). Il metodo ([Google Patents](https://patents.google.com/patent/US5245665)):
  1. FFT del segnale;
  2. il picco più forte diventa candidato se supera le sue armoniche e subarmoniche;
  3. il candidato è confermato se ricompare in più spettri successivi (esempio: 3 su 5);
  4. poi si applicano notch stretti, digitali o analogici programmabili.
- [PATENT] *descrizione letta in parte* GN Hearing (Kates) US7277554B2, scaduto ("Expired - Lifetime", 2021-11-13). Il segnale passa in una catena di allpass; una FFT warped calcola i guadagni per banda; i guadagni diventano coefficienti di un FIR warped convoluto con le uscite della catena ("side branch"). — [Google Patents](https://patents.google.com/patent/US7277554B2/en)
- [PAPER] *solo abstract* Löllmann & Vary, "Uniform and Warped Low Delay Filter-Banks for Speech Enhancement", Speech Communication 49(7–8):574–587, 2007 ([IKS RWTH](https://www.iks.rwth-aachen.de/publikationen/publications-detail//loellmann07b/)):
  - i coefficienti si adattano in bande uniformi o non uniformi e si applicano con un filtro nel tempo;
  - il ritardo algoritmico è "significantly lower" di quello di un banco analisi-sintesi, a parità di qualità;
  - il filtro si può approssimare con un FIR o IIR di grado minore "with almost no loss".
- [PAPER] *da nota v3* Löllmann & Vary, IWAENC 2006: la variante autoregressiva è a fase minima e ha un ritardo di pochi campioni. — [IKS RWTH](https://www.iks.rwth-aachen.de/publikationen/publications-detail//loellmann06c/)

### Inferences
- [INFERENCE] **Proposta: bell nei bassi dopo la sintesi STFT.**
  - **Divisione dei compiti.** L'STFT porta il proprio guadagno a 0 dB sotto una frequenza f_x, con una dissolvenza a coseno rialzato larga circa un'ottava. Valori di partenza per f_x:

    | Modo | f_x |
    |---|---|
    | Balanced, High Quality | 250–350 Hz |
    | Ultra | 150–250 Hz |
    | Eco | 500–700 Hz |

    Nella dissolvenza l'STFT applica solo il resto che le bell non realizzano; il valore `realisedCutDb` esiste già.
  - **Posizione delle bell.** Servono 2–4 bell SVF in serie sull'uscita della sintesi STFT, cioè sul segnale già ritardato. Il punto esatto rispetto al ritardo di allineamento con l'exciter va scelto leggendo il flusso in `SpectrairEngine.cpp`, che non ho seguito per intero. Si riusa il codice del `DynamicBank`.
  - **Effetti.** La latenza resta N − 1 + exciter in ogni modo. Non si sommano bande, quindi non c'è problema di fase al crossover.
  - **Allineamento gratuito.** In uscita il segnale è in ritardo di N − 1 campioni, quindi una finestra simmetrica lunga fino a 2N − 1 si centra sul campione in uscita senza ritardo di rilevazione:
    - in Balanced: 4096 punti, 11,7 Hz di passo (la risoluzione di Ultra) e nessun ritardo;
    - con 4N (8192 punti) il ritardo diventa N, cioè 42,7 ms;
    - con una decimazione per 16, 256 punti coprono la stessa durata, come nella nota v2.
  - **Larghezza.** Per bell strette la distanza fra i punti a metà guadagno è circa f0/Q. A 100 Hz, Q 10 dà circa 10 Hz contro i 61 Hz di oggi. `kMaxQ = 20` basta per i bassi: 5 Hz a 100 Hz.
  - **Costo.** Secondo i conteggi di Zavalishin (da nota v2) una bell costa circa 4 moltiplicazioni e 6 somme per canale e per campione. Quattro bell stereo fanno circa 32 moltiplicazioni e 48 somme per campione: poco rispetto all'STFT.
- [INFERENCE] **Tempo e fase delle bell a fase minima.** Derivazione dai prototipi RBJ e Simper, `H = (s² + s·A/Q + 1)/(s² + s/(A·Q) + 1)`.
  - **Coda.** Una bell di larghezza B suona dopo l'attacco con costante di tempo di circa 1/(π·B). Non c'è pre-ringing; la fase lineare dividerebbe una durata simile fra prima e dopo l'attacco.

    | Larghezza B | Costante di tempo |
    |---|---|
    | 61 Hz | 5,2 ms |
    | 20 Hz | 16 ms |
    | 6 Hz | 53 ms |

  - **Ritardo di gruppo al centro.** Vale `τ0 = 2·Q·(A − 1/A)/ω0`, con `A = 10^(G/40)`, ed è negativo per un taglio. A −12 dB (A = 0,501):

    | Bell | τ0 |
    |---|---|
    | Q 3,6 a 220 Hz | −7,8 ms |
    | Q 10 a 100 Hz | −47,6 ms |

    Riguarda solo la componente già attenuata, ma va ascoltato su cassa e basso. Se dà fastidio, si limita il prodotto Q·|A − 1/A| sotto 80–100 Hz.
- [INFERENCE] **Alternativa scartata: crossover a due rami.** Se i bassi andassero in un ramo separato bisognerebbe ritardarli di N − 1 e usare una divisione complementare, per esempio "alto = x ritardato − basso" con il basso a fase lineare. Il risultato equivale alla serie ma è più complicato.
- [INFERENCE] **Analisi lunga solo sotto 300 Hz.** Con le bell dopo la sintesi la soluzione diventa naturale. La finestra lunga decide dove e quanto tagliare. Il gating della nota v2, che usa l'energia presente adesso nei bin principali, decide quando, così si evitano code dopo la fine di una nota di basso.
- [INFERENCE] **Constant-Q, NSGT, sliCQ.** Vanno usate solo per l'analisi, non per la sintesi, per via del blocking e del phasing citati sopra.
- [INFERENCE] **Brevetti** (dettagli in §6):
  - il meccanismo "FFT → filtri stretti nel tempo" è coperto da arte anteriore scaduta (Sabine 1990, GN/Kates 2001);
  - restano da evitare il fit ai minimi quadrati dei guadagni delle bell (Soundtheory, da nota v3) e la convoluzione dell'ingresso con risposte impulsive derivate dall'analisi (oeksound, già evitata).

### Gaps
- Non ho trovato misure pubblicate sull'udibilità del ritardo di gruppo negativo dei tagli a fase minima nei bassi, né test d'ascolto di soppressori ibridi STFT + IIR.
- Il meccanismo del Natural Phase di FabFilter non è pubblicato.
- In questa sessione non ho aperto una fonte sulla zoom FFT. La decimazione viene dalla nota v2 (Schörkhuber e Klapuri, ricampionamento per ottave).
- Tutte le cifre sono derivazioni. Vanno verificate con l'harness: risonanza +12 dB, Q 15, a 60, 120 e 250 Hz.

---

## 2. Risoluzione del Low Latency sopra 2,5 kHz (187,5 Hz di passo a 6 ms)

### Takeaway
I banchi a basso ritardo "classici" non cambiano l'ordine di grandezza del prodotto fra risoluzione e ritardo:
- l'LD-MDCT risparmia circa il 25 % di ritardo a parità di passo;
- il CLDFB ha 64 bande, cioè 375 Hz a 48 kHz;
- il warping verso le alte affina le alte solo allungando il ritardo proprio lì;
- LD-MDCT e CLDFB sono di Fraunhofer, con brevetti fino a circa il 2030.

Danno di più due altre strade:
- **(a) finestre asimmetriche**, con analisi lunga e sintesi corta. A latenza uguale portano la *rilevazione* alla risoluzione di una finestra 4× più lunga, ma non rendono altrettanto stretti i tagli applicati;
- **(b) un ibrido come lo Zero Latency**: un'analisi laterale più lunga più 2–4 bell SVF dopo la sintesi. Con gli stessi 292 campioni rileva a 93,75 Hz senza ritardo, o a 46,9 Hz con 5,3 ms di ritardo, e taglia con la Q scelta.

### Cited Findings
- [CODE] *da nota v2* Il Low Latency usa N 256 e overlap 4 (hop 64) con sqrt-Hann: 187,5 Hz di passo a 48 kHz. N raddoppia per ogni ottava di fs. — nota v2, `multiresolution_and_fft.md`, "Current SPECTRAIR geometry"
- [INFERENCE] Dato che la latenza STFT è `n − 1` ([CODE] `StftProcessor.h`), i 292 campioni del compito sono 255 di STFT più 37 di exciter.

**Finestre asimmetriche**
- [PAPER] *solo abstract, via riassunto di ricerca* Mauler & Martin, "A low delay, variable resolution, perfect reconstruction spectral analysis-synthesis system for speech enhancement", EUSIPCO 2007, Poznań ([IEEE Xplore](https://ieeexplore.ieee.org/document/7098797)):
  - usano "a variable length analysis window and a relatively short synthesis window";
  - la ricostruzione è perfetta;
  - le finestre si possono commutare in qualsiasi istante senza perderla;
  - per il parlato la rappresentazione spettrale migliora rispetto alle finestre standard.
- [PAPER] *testo letto* arXiv 2106.11794, "Deep neural network based low-latency speech separation with asymmetric analysis-synthesis window pair" ([testo](https://arxiv.org/html/2106.11794v1)):
  - **Finestre.** Analisi K = 32 ms (46 ms va quasi altrettanto bene). Sintesi 2M = 8 ms, completata di zeri fino a K.
  - **Latenza.** 8 ms, fissata dalla sintesi.
  - **Forma.** Prototipo Hann. I primi d campioni dell'analisi sono a zero, per ridurre l'aliasing. Nella parte finale vale `A(n)·S(n) = H_2M(n − K + 2M)`.
  - **Risultati (SDR, dB):**

    | Prova | Simmetrica 8/8 | Asimmetrica 32/8 | Simmetrica 32/32 |
    |---|---|---|---|
    | Deep clustering WSJ0, oracolo | 10,3 | 12,3 | 13,7 |
    | Deep clustering WSJ0, offline | 6,6 | 7,4 | 8,0 |
    | Deep clustering WSJ0, online | 5,7 | 7,1 | — |
    | Mask inference HINT, oracolo | 8,0 | 10,1 | 11,6 |
    | Mask inference HINT, online | 7,3 | 8,8 | 10,2 |

  - Lo schema viene da Mauler & Martin.
- [INFERENCE] *da nota v2* Una finestra asimmetrica di sola analisi riduce il ritardo di rilevazione al prezzo di 20–26 dB di leakage in più a 4–16 bin.

**Warping**
- [PATENT] *descrizione letta in parte* US7277554B2 ([Google Patents](https://patents.google.com/patent/US7277554B2/en)):
  - a 16 kHz il coefficiente ottimo è "α is 0.5756";
  - il ritardo di gruppo di una sezione allpass va da 3,71 campioni a 0 Hz a 0,27 a 8 kHz, e vale 1 campione a 2,44 kHz;
  - FIR warped a 31 tap: "115 samples at 0 Hz to 8.4 samples at 8 kHz". A 15 tap: da 26 a 1,9 campioni. I due esempi usano definizioni diverse: 115 = 31 × 3,71 (tutta la catena), 26 = 7 × 3,71 (metà di un FIR simmetrico). Il testo non chiarisce quale valga;
  - 17 bande (Warp-31) o 9 bande (Warp-15) spaziate in Bark;
  - il riferimento convenzionale è un compressore FFT a 128 punti con buffer di 56 campioni.
- [PAPER] *solo abstract, via riassunto di ricerca* Kates & Arehart, "Multichannel Dynamic-Range Compression Using Digital Frequency Warping", EURASIP JASP 2005:18, 3003–3014, DOI 10.1155/ASP.2005.3003 ([Springer](https://link.springer.com/article/10.1155/ASP.2005.3003)):
  - ritardo di gruppo "substantially reduced" rispetto a un progetto convenzionale di pari risoluzione;
  - più ritardo in basso che in alto;
  - 31 sezioni allpass offrono basso ritardo e buona risoluzione, con effetti di ritardo impercettibili nella maggior parte delle condizioni.
- [INFERENCE] *formula della nota v2, ora confermata* Un allpass del primo ordine ritarda (1+λ)/(1−λ) campioni a DC e (1−λ)/(1+λ) a Nyquist. Con λ = 0,5756 vengono 3,71 e 0,27 campioni, esattamente i valori del brevetto.

**Banchi a basso ritardo**
- [PAPER] *testo letto* Schnell et al., "MPEG-4 Enhanced Low Delay AAC - a new standard for high quality communication", AES 125th Convention, paper 7503 ([PDF Fraunhofer](https://www.iis.fraunhofer.de/content/dam/iis/de/doc/ame/conference/AES-125-Convention_AAC-ELD-NewStandardForHighQualityCommunication_AES7503.pdf)):
  - **LD-MDCT.** Finestra asimmetrica. La sovrapposizione verso il futuro cala di 120 campioni. Con M = 480 il ritardo del banco scende da 959 (2M − 1) a 719 campioni. La risposta impulsiva si allunga nel passato di 960 campioni (E = 2, finestra 4M). La finestra di analisi è quella di sintesi rovesciata. La risposta in frequenza è simile alla finestra sinusoidale di AAC-LD.
  - **CLDFB per l'SBR.** 64 bande, risposta impulsiva di 640 campioni (E = 8). Overlap delay di 64 campioni contro 288 del prototipo QMF dell'SBR. Esiste in versione complessa e reale.
  - **Origine.** Il metodo di progetto viene da Schuller.
- [PAPER] *solo abstract, via riassunto di ricerca* Schuller & Karp, "Modulated filter banks with arbitrary system delay: efficient implementations and the time-varying case", IEEE TSP 48(3):737–748, 2000 ([TTU](https://scholars.ttu.edu/en/publications/modulated-filter-banks-with-arbitrary-system-delay-efficient-impl)):
  - il ritardo si sceglie a passi di un campione, indipendentemente dalla lunghezza del filtro;
  - la ricostruzione è perfetta per struttura, anche con coefficienti variabili nel tempo.
- [PATENT] *descrizione letta in parte, rivendicazioni non lette* US8452605B2, Fraunhofer, il CLDFB ([Google Patents](https://patents.google.com/patent/US8452605B2/en)):
  - finestra asimmetrica di 640 coefficienti (N = 64, T = 10 blocchi);
  - il primo gruppo, 3/2·N = 96 coefficienti applicati ai campioni più recenti, porta circa il 71,6 % dell'energia;
  - modulazione complessa;
  - ritardo complessivo di 127 campioni.

**Filtri paralleli a poli fissi**
- [PAPER] *pagina dell'autore, letta* Bank ([pagina parallel filters](http://home.mit.bme.hu/~bank/parfilt/)):
  - sezioni del secondo ordine in parallelo, con poli fissi su griglia logaritmica che si incrociano a −3 dB;
  - pesi trovati ai minimi quadrati in forma chiusa;
  - ogni sezione costa "4 multiplications and 4 additions", contro "6 multiplications and 8 additions" del filtro di Kautz;
  - esempio a terzi d'ottava: 16 coppie di poli fra 20 Hz e 20 kHz;
  - la forma parallela consente di parallelizzare il codice.

### Inferences
- [INFERENCE] **Risoluzione contro latenza a 48 kHz.**

  | Soluzione | Latenza | Passo in alto | Nota |
  |---|---|---|---|
  | Oggi: STFT 256/64 sqrt-Hann | 292 campioni (6,1 ms) | 187,5 Hz; taglio pieno più stretto circa 2,6 bin (circa 490 Hz) a metà profondità | |
  | STFT simmetrica 512 | 548 (11,4 ms) | 93,75 Hz | latenza quasi doppia |
  | STFT simmetrica 1024 | 1060 (22,1 ms) | 46,9 Hz | |
  | Asimmetrica: analisi 1024, sintesi 2M = 256 | circa 256 + 37 | rilevazione 46,9 Hz; taglio applicato più largo (punto seguente) | nell'articolo: SDR fra il corto e il lungo |
  | Ibrido: analisi laterale + bell SVF dopo la sintesi | 292 (invariata) | rilevazione 93,75 Hz senza ritardo (512 centrata), 46,9 Hz con 5,3 ms (1024), 23,4 Hz con 16 ms (2048); taglio largo circa f0/Q | `kMaxQ` 20 → 150 Hz a 3 kHz, 250 Hz a 5 kHz |
  | Warping con λ = −0,5756 su 256 punti | in alto × 3,71 | in alto 3,71× più fine | equivale a una finestra più lunga, con risintesi più difficile |
  | LD-MDCT (stile ELD), M = 128 | circa 191 (1,5 M − 1, se la riduzione di M/2 scala) | 187,5 Hz | campionamento critico |
  | CLDFB a 64 bande | 127 (2,6 ms) | 375 Hz | più grossolano di oggi |

- [INFERENCE] **Perché le finestre asimmetriche non stringono il taglio applicato.**
  - In WOLA ogni campione in uscita vale `y(n) = w_s(n)·Σ_m g((n − m) mod N)·w_a(m)·x(m)`. La parte causale della risposta g è pesata dalla lunga coda di analisi, quindi la sua risoluzione segue K.
  - La parte non causale di un guadagno a fase zero invece usa solo i campioni dopo n dentro il frame, cioè al massimo circa M.
  - Un taglio stretto ha una risposta lunga circa 1/B su entrambi i lati: viene troncato e si ripiega (time-aliasing).
  - Quindi il guadagno vero è nella rilevazione: sapere *dove* e *quanto*. Il taglio stretto va affidato a un filtro nel tempo.
- [INFERENCE] **Raccomandazione: ibrido in Low Latency.**
  - L'STFT 256/64 resta com'è e fa i tagli larghi.
  - Un'analisi laterale a 1024 punti (anche asimmetrica, senza vincoli di sintesi) guida 2–4 bell SVF dopo la sintesi, solo per picchi stretti sopra circa 2 kHz.
  - Sopra 5 kHz conviene portare `kMaxQ` a 40–60. A 20 la bell più stretta è larga circa 250 Hz a 5 kHz, circa la metà del taglio pieno più stretto dell'STFT (circa 490 Hz).
  - Il costo, a parità di hop, è circa la metà del lavoro dell'analisi a 2048 punti dello Zero Latency (FFT: 1024·10 contro 2048·11; bin: 513 contro 1025), più le bell.
- [INFERENCE] **Warping verso le alte (λ < 0).** È il caso speculare del brevetto Kates. Con λ = −0,5756 una cornice di 256 punti risolve in alto come una di circa 950 punti, ma in alto ritarda 3,71 campioni per sezione invece di 0,27. È un modo diverso di avere una finestra lunga, non un guadagno netto, e complica la risintesi.
- [INFERENCE] **LD-MDCT e CLDFB.**
  - L'LD-MDCT è a campionamento critico: modificare i guadagni rompe la cancellazione dell'aliasing (TDAC). Non serve a un processore che cambia i guadagni a ogni frame.
  - Il CLDFB è complesso e adatto alle modifiche, ma 64 bande sono più grossolane di oggi.
  - Entrambi sono Fraunhofer (§6).

### Gaps
- Testo di Mauler & Martin non letto: mancano forme e lunghezze delle finestre e valori di d.
- Rivendicazioni di US8452605B2 e US8036903B2 non lette.
- Testo completo di Kates & Arehart non raggiunto (redirect Springer).
- Numeri di ritardo e complessità di Löllmann & Vary non raggiunti (403 su core.ac.uk).
- L'ibrido in Low Latency non è stato provato.

---

## 3. CPU dello Zero Latency (5,1 % di un core contro il 3,6 % della v0.2)

### Takeaway
Il codice mostra due fonti di costo, ma non dice quale pesi di più:
- **il banco**: per ogni campione e per ogni bell ricalcola due divisioni, in doppia precisione, con un vettore SIMD che porta i due canali. Lo shelf dell'aria aggiunge una radice e una divisione;
- **l'analisi**: 2048 punti con overlap 8, più un'analisi corta intercalata, probabilmente l'aggiunta della v0.3.

Senza un profilo non si può dire quale delle due domini.

Le leve:
1. togliere le divisioni per campione;
2. modulare solo il mix fuori dall'anello per le bande larghe e lente dell'aria;
3. alleggerire l'analisi corta e portare l'analisi lunga a overlap 4.

Il SIMD fra le bell di una cascata non si può fare senza aggiungere latenza. La forma parallela (Bank) vettorizza, ma per tagli stretti e sparsi costa più delle 12 bell.

### Cited Findings
- [CODE] `Source/Engine/ZRCS/DynamicBank.h`, righe 8–19:
  - 12 bell in serie, più una bell e un high shelf per l'aria;
  - A, g e 1/Q cambiano linearmente campione per campione nell'arco di un hop ("gain steps would be heard as sidebands");
  - formule: `k = 1/(Q A)`, `a1 = 1/(1 + g(g + k))`, `a2 = g a1`, `a3 = g a2`.
- [CODE] `DynamicBank.cpp`:
  - righe 288–292, per ogni campione: `inverse = one / a` e `a1 = one / (one + g * (g + iq * inverse))`. `Lanes` porta i due canali, `x0[i]` e `x1[i]`;
  - righe 322–324, lo shelf: `g = g0 * squareRoot (a)` più un'altra divisione;
  - `aim()` usa `std::tan` e `std::pow` una volta per bell e per frame;
  - `overBell()` valuta solo i bin dove la bell supera 0,02 dB, con `fastLog2`.
- [CODE] `Source/Engine/SpectrairEngine.cpp`:
  - riga 34: Zero Latency usa `fftOrder = 11; overlap = 8`, commento "the analysis; the audio is not buffered";
  - riga 61: `analysisStride = 2` per Eco e Zero Latency, commento "the short analysis runs in between".
- [BOOK] *da nota v2* Zavalishin, The Art of VA Filter Design, rev. 2.1.2 ([mirror](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf)):
  - una SVF solo passa-banda costa 3 moltiplicazioni e 5 somme; la multimodo 4 e 6;
  - un parametro fuori dall'anello di retroazione, come un guadagno di mix, non può destabilizzare il filtro;
  - nel band-shelving "ingenuo" 1 + K·H_BP1 la larghezza cambia con K.
- [PAPER] *da nota v2* Wishnick, DAFx-14 ([PDF](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf)):
  - la SVF trapezoidale è stabile BIBO tempo-variante per qualsiasi `0 < gmin < g < gmax` e `0 < Rmin < R < Rmax`;
  - interpolare i coefficienti della SVF dà forme intermedie sensate;
  - i salti di guadagno o di Q si sentono: nel MUSHRA, prova 4, SVF 43 contro TDF-II 95;
  - il riferimento senza artefatti usava una lisciatura di Hann di 10 ms.
- [PAPER] *pagina dell'autore, letta* Bank ([parfilt](http://home.mit.bme.hu/~bank/parfilt/)):
  - una sezione parallela costa "4 multiplications and 4 additions";
  - la forma parallela "allows code parallelization";
  - i pesi si trovano ai minimi quadrati in forma chiusa;
  - riferimenti: B. Bank, "Converting Infinite Impulse Response Filters to Parallel Form", IEEE Signal Processing Magazine 35(3):124–130, 2018; B. Bank, "Warped, Kautz, and Fixed-Pole Parallel Filters: A Review", JAES 70(6):414–434, 2022.
- [PAPER] *via riassunto di ricerca* Rämö, Välimäki, Bank, "High-Precision Parallel Graphic Equalizer", IEEE/ACM TASLP 22(12):1894–1904, 2014, DOI 10.1109/TASLP.2014.2354241. Con un numero di frequenze dei poli doppio rispetto ai punti di comando, l'errore massimo resta fra 0,00 e 0,75 dB. — [OpenAlex](https://api.openalex.org/works/doi:10.1109%2FTASLP.2014.2354241)

### Inferences
- [INFERENCE] **Dove va il tempo.** Le divisioni per campione non dipendono dall'audio, quindi la CPU può sovrapporle alla catena delle bell. Il percorso critico resta la catena seriale di 12 SVF per campione.
  - Ipotesi da verificare con un profilo per funzione: il salto da 3,6 % a 5,1 % (+42 %) viene dall'analisi corta aggiunta nella v0.3 più che dal banco.
  - Prova più semplice: misurare la CPU con l'analisi corta disattivata.
- [INFERENCE] **Costo di un'analisi corta.** Il lavoro FFT relativo vale `(N_s·log2 N_s / H_s) / (N_m·log2 N_m / H_m)`; il lavoro per bin segue `(N_s/2 + 1)/H_s` contro `(N_m/2 + 1)/H_m`.

  | Caso | FFT rispetto all'analisi principale | Lavoro per bin |
  |---|---|---|
  | Analisi principale 2048 ogni 512 campioni, corta 512 ogni 512 | circa 0,2× | circa 0,25× |
  | Analisi principale 2048 ogni 512 campioni, corta 256 ogni 64 | circa 0,7× | circa 1,0× |

  Il secondo caso basta a spiegare tutto l'aumento.
- [INFERENCE] **Leve sul banco.**

  | Leva | Risparmio | Rischio |
  |---|---|---|
  | A. Coefficienti esatti ogni 8–16 campioni, con a1, a2, a3 interpolati linearmente fra un aggiornamento e l'altro | elimina 2 divisioni per bell su 7/8–15/16 dei campioni | la terna interpolata soddisfa ā1·ā3 ≥ ā2² e non è più esattamente una SVF: lo scarto è piccolo su rampe brevi; verificare stabilità e bande laterali |
  | B. Reciproco approssimato in float (rcp più un passo di Newton) al posto delle divisioni | la divisione diventa 3–4 operazioni | precisione da float: tenere in double gli stati e le bell sotto circa 200 Hz (nota v2) |
  | C. Aria (bell 5 kHz, Q 0,83; shelf a 10,6 kHz) con g e k fissi e solo il mix in rampa | elimina radice e divisioni per campione su due filtri | la larghezza, o il punto di metà guadagno dello shelf, si sposta un po' con il guadagno; sono curve larghe e lente |
  | D. Saltare il ricalcolo quando la rampa è finita, con i coefficienti in cache | tutto il costo dei coefficienti fuori dalle rampe | nessuno (non ho verificato se il codice lo fa già) |
  | E. Analisi principale a overlap 4 e analisi corta solo sopra circa 1 kHz o su meno bin | fino a metà del lavoro di analisi | prontezza: da misurare con i test di attacco esistenti |

- [INFERENCE] **SIMD fra filtri.**
  - In cascata la bell n + 1 ha bisogno dell'uscita della bell n allo stesso campione. Una pipeline fra bell ritarderebbe l'uscita fino a 11 campioni, e il modo non sarebbe più a latenza zero.
  - La forma parallela `y = x + Σ c_i·BP_i(x)` vettorizza fra le bande, e le BP a coefficienti fissi sono tempo-invarianti. Però:
    - per coprire 20 Hz–20 kHz a 1/6 d'ottava servono circa 60 punti di comando, quindi circa 120 sezioni con la regola "2×" di Rämö, contro 12 bell;
    - la precisione chirurgica dipende dalla griglia dei poli.
  - Convertire ogni hop le 12 bell in forma parallela (Bank 2018) costa poco, perché i poli sono noti. Ma con pesi in rampa lo stato della forma parallela non coincide con quello della cascata e si rischiano transitori.
  - Conclusione: non conviene per lo Zero Latency.
- [INFERENCE] **Ordine di lavoro.**
  1. Profilo per funzione: banco, analisi lunga, analisi corta, fit.
  2. Leva D, poi E, poi A o B.
  3. Test di non regressione: risposta in frequenza delle bell entro 0,05 dB, bande laterali durante le rampe, attacco e rilascio come oggi.

### Gaps
- Nessun profilo eseguito: la ripartizione del 5,1 % è ignota.
- Non ho letto `runBell()` per intero, né le dimensioni e l'hop dell'analisi corta.
- Non ho cercato tabelle ufficiali Intel o AMD sui tempi di `divpd`, `divps` e `rcpps`: il guadagno della leva B non è quantificato.

---

## 4. Aliasing dell'exciter alle alte frequenze (ANMR −3 dB con 14,1 kHz a 44,1 kHz e drive massima)

### Takeaway
A 44,1 kHz una sinusoide a 14,1 kHz non può generare nessuna armonica udibile: la seconda cade a 28,2 kHz e la toglie la decimazione. Quello che l'exciter produce da quell'ingresso nella banda udibile è solo aliasing, più intermodulazione quando ci sono più toni.

La correzione più economica e più radicale è limitare l'ingresso del waveshaper a circa 10 kHz, oppure far scendere lì la drive. Non si perde nulla che possa diventare "aria" udibile, e il limite vale a qualsiasi fs.

Poi, in ordine:
- ADAA del secondo ordine: gli alias vicini ai multipli della frequenza interna (4·fs) scendono di circa 55 dB invece di circa 27;
- un waveshaper polinomiale di ordine al massimo (L − ½)·fs/f_max, che con ingresso fino a 10 kHz a 4× è privo di alias in banda per costruzione;
- l'8× solo sulla banda alta serve meno e raddoppia il costo dell'exciter in quella banda.

### Cited Findings
- [CODE] `Source/Engine/ZHRE/HarmonicExciter.h`, righe 12–46, e `.cpp`, righe 13–81:
  - **Ingresso.** `x_hp = HP2(x, f_src)`, con banda sorgente di default 3 kHz, calcolata a 2×.
  - **Drive.** `u = g x_hp` a 4×. `drive = 1 + 9·drive01`, cioè da 1 a 10, "about 0..20 dB of drive into the shaper".
  - **Non linearità.** `y_nl = ADAA1[f](u) − f'(0)·r`, con `r = (u_n + u_{n−1})/2`.
  - **Oversampling.** È 4× dalla v0.2 perché a 2× "loud high tones (5-15 kHz, amplitude 0.5) aliased into the audible band".
  - **Filtri.** Stadio esterno FIR di 127 tap, o 63 nella versione corta. Uscita: passa-alto a 1,6× la sorgente e passa-basso a `min(0.42 fs, 20 kHz)`.
  - Nelle righe lette non risulta un passa-basso sull'ingresso del waveshaper. Da confermare leggendo il file intero.
- [PAPER] *da nota v2* Kahles, Esqueda, Välimäki, "Oversampling for Nonlinear Waveshaping: Choosing the Right Filters", JAES 67(6):440–449, 2019, DOI 10.17743/jaes.2019.0012 ([PDF Aalto](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)):
  - **Soglia.** ANMR sotto −10 dB = aliasing inudibile.
  - **Prove.** Solo toni fra 27,5 e 4186 Hz: clipping duro a 0,1, 44,1 kHz, M = 8. Filtri entro ±1 dB fino a 16 kHz e almeno 40 dB da 28,1 kHz.
  - **Costo a M = 8.** IFIR 177 operazioni, ellittico 104, CIC 113.
  - **Risultati.** Solo interpolazione lineare più CIC resta sotto −10 dB su tutta la gamma. IFIR ed ellittico arrivano a circa −5…−10 dB a 3–4 kHz.
  - Non linearità più dolci potrebbero bastare con M = 2 o 4.
- [PAPER] *da nota v2* Lehtonen, Pekonen, Välimäki, JASA 132(4):2721–2733, 2012, DOI 10.1121/1.4748964:
  - perché l'aliasing non si senta, le componenti sopra f0 vanno attenuate da 0 a 41 dB secondo f0 (415–3951 Hz);
  - quelle sotto f0 bastano da 0 a 12 dB: il mascheramento è più forte sopra la fondamentale.
- [PAPER] *solo abstract, via riassunto di ricerca* Bilbao, Esqueda, Parker, Välimäki, "Antiderivative Antialiasing for Memoryless Nonlinearities", IEEE SPL 24(7):1049–1053, 2017, DOI 10.1109/LSP.2017.2675541:
  - gli ordini superiori offrono "considerable improvement over the first antiderivative method" in SNR;
  - il primo ordine coincide con il metodo di Parker et al. — [dblp](https://dblp.org/rec/journals/spl/BilbaoEPV17)
- [CODE] *testo letto* Notebook ADAA di J. Chowdhury, CCRMA ([notebook](https://ccrma.stanford.edu/~jatin/Notebooks/adaa.html)):
  - ADAA1: `y[n] = (F1(x[n]) − F1(x[n−1]))/(x[n] − x[n−1])`. Se |Δx| ≤ TOL si usa `f((x[n]+x[n−1])/2)`.
  - ADAA2: `y[n] = 2/(x[n] − x[n−2]) · [ (F2(x[n]) − F2(x[n−1]))/(x[n] − x[n−1]) − (F2(x[n−1]) − F2(x[n−2]))/(x[n−1] − x[n−2]) ]`. Servono "several fallback computations".
  - Consiglio: "first-order ADAA in tandem with a modest amount of oversampling, maybe 2x".
  - L'oversampling moltiplica il tempo di calcolo per il suo fattore.
- [CODE] *testo letto* Crate Rust math-dsp, `adaa.rs` ([docs.rs](https://docs.rs/math-dsp/0.5.13/src/math_audio_dsp/adaa.rs.html)):
  - per l'ADAA2 un commento dice "at the cost of one additional sample of latency" e "slight HF rolloff", un altro dice "Introduces 0.5 sample latency": le due frasi si contraddicono;
  - fallback con EPSILON 1e-5.
- [PAPER] *testo letto, tramite conversione locale* Gabrielli & Squartini, "Simplifying Antiderivative Antialiasing with Lookup Table Integration", DAFx25 ([PDF](https://dafx25.dii.univpm.it/wp-content/uploads/2025/09/DAFx25_paper_30.pdf)):
  - le antiderivate si ottengono integrando numericamente una tabella di 8192 punti, con interpolazione lineare o spline cubica a 5 punti; il metodo arriva fino al terzo ordine;
  - rispetto all'oversampling, l'ADAA ha "lower phase delay filters" e "better performance for the same computational cost";
  - benchmark su 44.100 campioni, double, i7-1360P: ADAA analitica 495 µs contro ADAA-LUT 162 µs a -O3 (571 contro 227 µs a -O0);
  - il rumore di quantizzazione della tabella resta sotto −100 dB.
  - Bibliografia dello stesso articolo:
    - Parker, Zavalishin, Le Bivic, "Reducing the aliasing of nonlinear waveshaping using continuous-time convolution", DAFx-16, pp. 137–144;
    - La Pastina, D'Angelo, Gabrielli, "Arbitrary-order IIR antiderivative antialiasing", DAFx 2021, pp. 9–16.
- [PAPER] *da nota v2* Esqueda, Bilbao, Välimäki 2016, clipping duro di una sinusoide, media 400–3100 Hz, SNR armoniche/aliasing: OS×2 9,2 dB; OS×4 11,9 dB; polyBLAMP a 2 punti 11,8 dB; a 4 punti 19,5 dB. — [PDF](https://www.pure.ed.ac.uk/ws/files/26997332/07499828.pdf)
- [OFFICIAL] *testo letto* HIIR v1.50 di Laurent de Soras ([pagina](https://ldesoras.fr/prod.html)):
  - ricampionamento per 2 e trasformata di Hilbert con "a two-path polyphase IIR filter";
  - versioni FPU, 3DNow!, SSE, SSE2, AVX, AVX-512 e NEON;
  - licenza: la sezione dice "free of use, unless something different is specified in the files", il sito CC0/WTFPL salvo indicazione contraria;
  - la pagina non dà cifre di attenuazione o di CPU.
- [OFFICIAL] *via riassunto di ricerca* MathWorks: i semibanda IIR polifase ellittici usano meno coefficienti ma hanno fase non lineare; quelli quasi a fase lineare ne usano di più. — [MathWorks](https://www.mathworks.com/help/dsp/ref/iirhalfbandinterpolator.html)
- [BOOK] *via riassunto di ricerca; pagina non aperta, certificato rifiutato* Puckette, *Theory and Techniques of Electronic Music*: `T_k(cos ωn) = cos(kωn)`; un polinomio di grado N produce su una sinusoide al massimo l'armonica N. — [msp.ucsd.edu](https://msp.ucsd.edu/techniques/latest/book-html/node84.html)
- [CODE] *via riassunto di ricerca* Nota di musicdsp sul waveshaper di Chebyshev: sovracampionare per l'ordine usato, oppure limitare la banda prima del waveshaper. — [musicdsp](https://musicdsp.readthedocs.io/en/latest/Synthesis/187-chebyshev-waveshaper-using-their-recursive-definition.html)

### Inferences
- [INFERENCE] **Mappa degli alias per 14,1 kHz a 44,1 kHz.**
  - La frequenza interna a 4× è 176,4 kHz.
  - L'armonica k di frequenza k·f si ripiega a |k·f − m·176,4| kHz. Finisce nella banda udibile se il risultato è sotto 22,05 kHz.
  - Il sinc indica l'attenuazione del nucleo ADAA1 (rettangolare, 1 campione a 4×); sinc² quella dell'ADAA2 (triangolare, 2 campioni).

  | k | k·14,1 kHz | Alias a 4× | ADAA1 (sinc) | ADAA2 (sinc²) |
  |---|---|---|---|---|
  | 11 | 155,1 | 21,3 kHz | −17,4 dB | −34,8 dB |
  | 12 | 169,2 | 7,2 kHz | −27,4 dB | −54,8 dB |
  | 13 | 183,3 | 6,9 kHz | −28,5 dB | −57,0 dB |
  | 14 | 197,4 | 21,0 kHz | −19,6 dB | −39,2 dB |

  - Gli alias a 6,9–7,2 kHz sono quelli che pesano. Stanno circa 3 Bark sotto il mascheratore (circa 20,5 contro 23,7 Bark con la formula di Zwicker), dove la diffusione verso il basso (−27 dB/Bark, da nota v2) non li copre, e in piena pesatura A.
  - A 8× (352,8 kHz) i primi alias in banda vengono da k = 24, 25 e 26 (14,4, 0,3 e 13,8 kHz): armoniche molto più deboli.
  - Il modello a nucleo ignora l'errore dell'interpolazione lineare dell'ADAA: è una stima da verificare.
- [INFERENCE] **1. Limite alto all'ingresso del waveshaper.** È la prima mossa da fare.
  - **Perché.** Un'armonica k ha senso solo se k·f ≤ 20 kHz: la seconda solo per ingressi fino a 10 kHz, la terza fino a 6,7 kHz. Sopra fs/4 (11 kHz a 44,1 kHz, 12 kHz a 48 kHz) l'exciter genera solo alias e intermodulazione (per esempio 12 + 15 kHz danno 3 kHz).
  - **Cosa fare.** Un passa-basso di secondo o quarto ordine a circa 10 kHz dopo `HP2(x, f_src)`, oppure una drive che scende fra 8 e 11 kHz.
  - **Costo.** Una biquad o due per canale a 2×: trascurabile.
  - **Effetto atteso.** Un Butterworth del 4° ordine a 10 kHz attenua 14,1 kHz di circa 12 dB. In regime debolmente non lineare l'armonica k scala come A^k, quindi le armoniche 12–13 scendono di oltre 100 dB. A drive massima il guadagno è minore, ma comunque grande.
  - **Cosa cambia nel suono.** Spariscono l'intermodulazione fra componenti sopra 10 kHz e la compressione che queste inducono sulla generazione 3–10 kHz. Va confermato all'ascolto.
- [INFERENCE] **2. ADAA del secondo ordine.**
  - **Effetto.** Circa 27 dB in più sugli alias vicini ai multipli di 176,4 kHz (tabella sopra).
  - **Perdita in banda.** A 14,1 kHz, a 4×, circa −0,09 dB con ADAA1 e −0,18 dB con ADAA2.
  - **Ritardo.** 0,5 campioni per ordine a 4×, cioè 0,125 e 0,25 campioni a 44,1 kHz. Va compensato come oggi: l'exciter restituisce solo le armoniche, ma il ramo dry va allineato.
  - **Costo.** Una seconda antiderivata (F2) e più casi di riserva per i rapporti mal condizionati. Con la tabella (ADAA-LUT) costa circa un terzo della forma analitica, secondo il benchmark DAFx25.
- [INFERENCE] **3. Ordine massimo senza alias.** Un polinomio di ordine P non produce alias in banda se `P ≤ (L − ½)·fs/f_max`.

  | Oversampling, fs | f_max 10 kHz | 14,1 kHz | 20 kHz |
  |---|---|---|---|
  | 4×, 44,1 kHz | 15 | 10 | 7 |
  | 8×, 44,1 kHz | 33 | 23 | 16 |
  | 4×, 48 kHz | 16 | 11 | 8 |

  - Con il limite d'ingresso a 10 kHz, un waveshaper polinomiale fino al 15° ordine (per esempio somme pesate di Chebyshev `T_2…T_7` per pari e dispari) è privo di alias in banda già a 4×.
  - Vincolo: |x| ≤ 1. Serve una normalizzazione lenta dell'inviluppo, non un clip, che rimetterebbe ordine infinito.
  - Il peso delle armoniche di Chebyshev è esatto solo per una sinusoide a piena scala: con segnali reali cambia il colore. Va valutato all'ascolto contro l'attuale tanh con bias.
- [INFERENCE] **4. 8× solo per la banda alta.**
  - Costo: uno stadio 2× in più, in salita e in discesa, più il doppio delle valutazioni della non linearità per quella banda. Con semibanda IIR polifase (HIIR) lo stadio in più costa poco, ma in quella banda l'exciter costa circa il doppio.
  - Con la mossa 1 non serve.
- [INFERENCE] **Fase dei semibanda IIR.** Un semibanda ellittico ha fase non lineare. L'exciter però restituisce solo armoniche nuove: secondo il commento in `HarmonicExciter.h` sommarle al dry "cannot comb-filter it". La fase non lineare non crea quindi cancellazioni; sposta solo un po' nel tempo le armoniche rispetto alle loro fondamentali, una frazione di millisecondo da misurare. Un IIR negli stadi interni, al posto dei FIR, è accettabile se serve CPU; lo stadio esterno FIR resta il riferimento.
- [INFERENCE] **Drive che cala vicino a Nyquist.** Va legata a una frequenza fissa o a fs, come nella mossa 1, e non a un taglio di banda rilevato sul materiale: un trattamento proporzionale a una frequenza di brick-wall rilevata ricorda Harman EP3092640B1 (§6).
- [INFERENCE] **Misure da rifare.**
  - ANMR a 44,1 e 48 kHz con toni da 3 a 20 kHz, a drive massima e a metà;
  - due toni 13 + 14 kHz e 7 + 8 kHz per l'intermodulazione;
  - quattro varianti: attuale, + passa-basso a 10 kHz, + ADAA2, + entrambi;
  - criterio: ANMR ≤ −10 dB in ogni punto.

### Gaps
- Testo di Bilbao et al. 2017 non letto (403 e blocco anti-bot). Mancano le formule di riserva ufficiali e il ritardo dell'ADAA2; le fonti di codice si contraddicono (0,5 o 1 campione).
- Tabelle di attenuazione e coefficienti di HIIR non lette (file non scaricato).
- Non ho trovato ANMR pubblicati sopra 4,2 kHz: Kahles copre solo la gamma del pianoforte.
- Senza la curva esatta (tanh con bias 0,15) e il livello di prova, l'ANMR dopo le modifiche non si può prevedere: va misurato.
- Nessuna fonte specifica sulle "per-order band limits" delle Chebyshev: la regola è una derivazione.

---

## 5. Rumore musicale in Ultra con impostazioni forti (ln(kurt_out/kurt_in) = 0,39, obiettivo 0,2)

### Takeaway
In Ultra due cose favoriscono i picchi casuali isolati:
- l'hop è di 10,7 ms e l'attacco di 8 ms, quindi un picco casuale passa per circa il 74 % in un solo frame;
- il minimo della lisciatura in frequenza (σ ≥ 0,8 bin = 9,4 Hz) è la metà di quello di Balanced in Hz, quindi lascia passare picchi larghi un bin.

Le leve documentate, dalla più economica:
1. un minimo di lisciatura in Hz (circa 19–23 Hz) e un attacco di 45–60 ms, solo per l'evidenza debole o non tonale: è il principio di Cappé, lisciare l'evidenza debole e lasciare passare quella forte;
2. la lisciatura cepstrale del guadagno di Breithaupt et al., applicata solo alla parte istantanea: β ≈ 0,79 per hop, quefrenze sotto 0,5 ms libere;
3. una soglia adattiva stile minimum statistics;
4. un limite di velocità solo per l'evidenza debole.

Il costo in riduzione:
- sulle risonanze stabili, solo circa 50 ms di ritardo;
- sulle risonanze che durano 50–100 ms, dal 10 al 35 % della profondità;
- sui tagli larghi un bin con evidenza debole, una parte della profondità.

### Cited Findings
- [CODE] *da nota v2*, letto il 2026-12-21 (`musical_noise_measures.md` Q4):
  - Ultra usa FFT 4096 e hop 512 a 48 kHz;
  - lisciatura in frequenza: gaussiana con σ = 0,125 ERB, mai sotto 0,8 bin;
  - lisciatura nel tempo: attacco 8 ms e rilascio 120 ms a 1 kHz, scalati per (1000/f)^0,35 entro 0,5–2;
  - limite di velocità: 400 dB/s per il taglio;
  - il rilevatore mescola evidenza istantanea pesata dalla tonalità ed evidenza lisciata su 0,15–1,2 s secondo Selectivity.
- [PAPER] *da nota v2, testo letto allora* Breithaupt, Gerkmann, Martin, IEEE SPL 14(12):1036–1039, 2007, DOI 10.1109/LSP.2007.906208 ([PDF](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)):
  - **Metodo.** Cepstro del logaritmo del guadagno; lisciatura ricorsiva con β = 0,8; nessuna lisciatura per k' < k'_low = 4; bin della quefrenza di pitch (70–500 Hz) con β = 0,4; α = 0,94 nel decision-directed; guadagno finale ≤ 1.
  - **Impostazione.** 8 kHz, M = 256, hop di 16 ms.
  - **Effetti collaterali.** Con β = 0,8 il rumore suona un po' riverberante a fine parola; con β = 0,7 no.
  - **Ascolto, rumore babble.** Sfondo preferito 68 % contro 5 %; complessivo 75 % contro 7 %.
- [PATENT] *pagina letta* US8271271B2, "Method for bias compensation for cepstro-temporal smoothing of spectral filter gains" ([Google Patents](https://patents.google.com/patent/US8271271B2/en)):
  - inventori Breithaupt, Gerkmann, Martin; titolare Siemens Medical Instruments, oggi Sivantos;
  - priorità 2008-07-21;
  - stato "Expired - Fee Related", decaduto il 2016-09-18 per mancato pagamento;
  - EP2151820B1 risulta "Not-in-force".
- [PAPER] *da nota v2* Cappé, IEEE TSAP 2(2):345–349, 1994 ([PDF](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)):
  - il decision-directed liscia molto l'evidenza vicina a 0 dB e segue con un frame di ritardo quella forte;
  - una componente nuova ottiene subito guadagno vicino a 1 solo se il suo SNR supera 1/(1 − α);
  - con α = 0,98 basta un pavimento di circa −15 dB.
- [PAPER] *da nota v2* Kanehara et al., APSIPA 2012, stimatore di Ephraim e Malah ([PDF](https://naist.repo.nii.ac.jp/record/4898/files/APSIPA2012_171.pdf)):

  | α | Log kurtosis ratio |
  |---|---|
  | 0,80–0,90 | circa 1,4 |
  | 0,96 | 1,1 |
  | 0,98 | 0,6 |
  | 0,99 | 0,1 |

  La riduzione del rumore sale da circa 7 a 14 dB. Intervallo utile: 0,97–0,99.
- [PAPER] *da nota v2* Esch & Vary, ICASSP 2009 ([PDF](https://www.iks.rwth-aachen.de/fileadmin/publications/esch09.pdf)):
  - media mobile in frequenza fino a 21 bin quando il rapporto di potenza del frame ζ è sotto 0,4;
  - preferito dal 71,6 % degli ascoltatori.
- [PAPER] *da nota v2* Takahashi et al., ICASSP 2009 ([PDF](https://naist.repo.nii.ac.jp/record/4644/files/ICASSP_2009_229.pdf)):
  - con pavimenti d'ampiezza 0,1, 0,2, 0,4 e 0,8, l'aumento di kurtosis cala da 12,5 a 9, 6, 2 e 0,3;
  - cala però anche la riduzione.
- [PAPER] *da nota v2* Lukin & Todd, AES 123, 2007: limitare la velocità del guadagno riduce il rumore musicale, ma sopprime i transitori e lascia code. — [PDF](https://imaging.cs.msu.ru/pub/MusicalNoise07.pdf)
- [CODE] *da nota v2* Audacity ([doxygen](https://doxy.audacityteam.org/_noise_reduction_base_8cpp_source.html)):
  - media dei logaritmi su ±6 bin;
  - attacco 20 ms e rilascio 100 ms;
  - una banda è segnale solo se almeno 2 delle 5 finestre superano la soglia.
- [PAPER] *bibliografia e abstract, via riassunto di ricerca* Martin, "Noise power spectral density estimation based on optimal smoothing and minimum statistics", IEEE TSAP 9(5):504–512, 2001, DOI 10.1109/89.928915: minimo di un periodogramma lisciato in modo ottimo, senza VAD, adatto al tempo reale. — [dblp](https://dblp.org/rec/journals/taslp/Martin01)
- [INFERENCE] *da nota v2* La nota v2 proponeva come limiti di partenza +0,2 alle impostazioni di default e +0,45 a quelle più aggressive, dalla regressione di Uemura et al. L'obiettivo di 0,2 anche con impostazioni forti è più severo.

### Inferences
- [INFERENCE] **Ultra in numeri (48 kHz).**
  - Hop 10,67 ms. Con un attacco di 8 ms, un frame porta il 74 % di un salto.
  - Il pavimento di 0,8 bin vale 9,4 Hz in Ultra contro 18,75 Hz in Balanced, ed è attivo sotto circa 470 Hz.
  - Il taglio più stretto a piena profondità è di circa 30 Hz (da nota v2).
- [INFERENCE] **Proposte con parametri.** Ogni leva va applicata solo all'evidenza debole: eccesso vicino alla soglia, bassa tonalità o picco che non persiste. L'evidenza forte resta com'è.

  | Leva | Oggi | Proposta | Costo in riduzione |
  |---|---|---|---|
  | Lisciatura minima in frequenza | 0,8 bin (9,4 Hz) | 1,6–2 bin (19–23 Hz), cioè lo stesso minimo in Hz di Balanced | un taglio di un bin, già solo −8,1 dB su −12, diventa più largo e meno profondo quando l'evidenza è debole |
  | Attacco | 8 ms | 45–60 ms; 8 ms quando l'eccesso supera la soglia di almeno 6 dB, con interpolazione logaritmica | con τ = 45 ms, una risonanza lunga 100 ms riceve l'89 % della profondità, una di 50 ms il 67 %; nulla su quelle stabili |
  | Lisciatura cepstrale | assente | log-guadagno → cepstro; β ≈ 0,79 per hop (τ = 45 ms); quefrenze sotto 0,5 ms (24 bin a 48 kHz, forme più larghe di circa 2 kHz) senza lisciatura; dove la tonalità è alta β ≈ 0,4, come la protezione del pitch di Breithaupt | come sopra, ma solo sulla struttura fine; CPU: una coppia di FFT 4096 in più per frame e canale (circa il doppio delle FFT di Ultra), meno se la curva si calcola su una griglia ridotta, per esempio 1024 punti |
  | Velocità massima | 400 dB/s | 100–200 dB/s | 12 dB in 120 ms a 100 dB/s |
  | Soglia adattiva | fissa più tonalità | minimo lisciato dell'eccesso per bin, stile Martin 2001, più un margine | meno tagli su fluttuazioni casuali; nulla sulle risonanze stabili |
  | Taglio massimo su bin rumorosi | Max Cut (12 dB) | al massimo 6 dB finché l'evidenza non persiste | meno profondità sui picchi brevi rumorosi |

- [INFERENCE] **Costo in riduzione, la formula.** Una lisciatura a un polo con costante τ raggiunge al tempo t la frazione `1 − e^(−t/τ)` della profondità in dB. Con τ = 45 ms:

  | Durata della risonanza | Frazione raggiunta |
  |---|---|
  | 20 ms | 36 % |
  | 50 ms | 67 % |
  | 100 ms | 89 % |
  | 200 ms | 98,8 % |

  Le note tenute del canto superano quasi sempre 200 ms; sillabe brevi e consonanti no.
- [INFERENCE] **Ordine.**
  1. Lisciatura minima in Hz e attacco condizionato: costano quasi nulla.
  2. Rimisurare la kurtosis.
  3. Se resta sopra 0,2, aggiungere la lisciatura cepstrale sulla sola parte istantanea.
  4. Ripetere in ogni modo e riportare kurtosis, taglio medio e attacco su una risonanza sintetica (+12 dB, Q 15) come guardia di non regressione, secondo la nota v2.

### Gaps
- Non ho trovato studi sul rumore musicale nei soppressori di risonanze o negli EQ dinamici: tutti i parametri vengono dal miglioramento del parlato.
- Non ho letto i parametri di Martin 2001 (finestra del minimo, correzione del bias).
- Non ho misurato nulla: le percentuali di costo descrivono il solo smoother, non il motore intero con media di 40 ms e persistenza.

---

## 6. Brevetti per ciascuna opzione

### Takeaway
Le opzioni raccomandate poggiano su arte anteriore scaduta o pubblicata:
- bell dopo la sintesi STFT;
- analisi laterale con bell nel Low Latency;
- ADAA2 e limite d'ingresso dell'exciter;
- lisciatura cepstrale e decision-directed.

Le fonti: Sabine 1990, GN/Kates 2001, Breithaupt 2007 (brevetto collegato decaduto), Parker 2016, Bilbao 2017, Cappé 1994.

I rischi attivi riguardano:
- i banchi a basso ritardo Fraunhofer: finestre asimmetriche con energia sui campioni recenti, LD-MDCT, CLDFB, fino a circa il 2030;
- la famiglia oeksound del 2023: convoluzione con una risposta derivata dall'analisi;
- Soundtheory: risposta vincolata da funzioni base e fit;
- Dolby: guadagni di banda da statistiche di livello;
- Harman: trattamento proporzionale a una frequenza di brick-wall rilevata;
- per l'exciter, i brevetti di "band widening" con oversampling e generatore d'armoniche (US8145478, US8346542), di titolare e stato ignoti.

### Cited Findings

| Opzione | Brevetto | Titolare | Date | Stato (Google) | Cosa rivendica o descrive, in parole semplici |
|---|---|---|---|---|---|
| Bell pilotate da FFT (§1–3) | US5245665A | Sabine Musical Mfg | priorità 1990-06-13; concesso 1993-09-14 | Expired - Lifetime (2010-09-14) | FFT, candidato confermato su più spettri (esempio 3 su 5), notch stretti. Rivendicazioni lette solo via riassunto di ricerca: presenza in almeno tre di cinque spettri successivi. — [Google Patents](https://patents.google.com/patent/US5245665) |
| Guadagni in frequenza applicati da un filtro nel tempo (§1–2) | US7277554B2; famiglia US8014549B2, US6980665B2, US7343022B2, EP1433359B1, EP2369858B1 | GN Hearing (Kates) | priorità 2001-08-08 | US: Expired - Lifetime (2021-11-13); famiglia non verificata | Allpass, FFT warped, guadagni per banda, FIR warped convoluto con le uscite. Rivendicazione 1 non letta. — [Google Patents](https://patents.google.com/patent/US7277554B2/en) |
| Finestra asimmetrica e banco complesso a basso ritardo (§2) | US8452605B2; reissue RE50015, RE50054, RE50144, RE50157 | Fraunhofer | priorità 2006-10-25; concesso 2013-05-28 | Active, scadenza adattata 2030-09-24; reissue non verificate | Rivendicazioni non lette. Descrizione: 640 coefficienti; primo gruppo di 96 sui campioni recenti con circa il 71,6 % dell'energia; modulazione complessa; 127 campioni di ritardo. — [Google Patents](https://patents.google.com/patent/US8452605B2/en) |
| LD-MDCT (§2) | US8036903B2; RE45294E1, RE45339E1; EP2074615B1, EP2113910B1, EP2113911B1, EP2884490B1, EP2378516B1 | Fraunhofer (Grill, Schnell, Geiger, Schuller) | priorità 2006-10-18; concesso 2011-10-11 | originale "Ceased"; scadenza adattata 2030-02-03; reissue ed EP non verificati | Rivendicazioni non lette: banchi di analisi e sintesi a basso ritardo per codifica e conferenza. — [Google Patents](https://patents.google.com/patent/US8036903B2/en) |
| Lisciatura cepstrale del guadagno (§5) | US8271271B2; EP2151820B1 | Siemens Medical Instruments, oggi Sivantos | priorità 2008-07-21; concesso 2012-09-18 | US: Expired - Fee Related (2016-09-18); EP: Not-in-force; DK2151820T3 indicato "active" (incoerente) | Rivendicazioni 1, 8 e 12: un apparecchio acustico moltiplica il guadagno lisciato per exp(correzione di bias), una correzione che dipende solo dal limite inferiore del guadagno. — [Google Patents](https://patents.google.com/patent/US8271271B2/en) |
| Lisciatura con fattore che dipende dall'SNR (§5) | US6088668A | non riportato | depositato 1998 | scaduto 2018 (da nota v2) | Fattore di oblio alto a SNR basso, basso a SNR alto. — [Google Patents](https://patents.google.com/patent/US6088668A/en) |
| Convoluzione con una risposta derivata dall'analisi | FI131506B1; EP4513895A2; US20260057866A1 | oeksound | 2023-08-24 | FI concesso 2025; EP e US pendenti (da nota v3) | Risposta che dipende dalla forma (lisciare, pesare, sottrarre una curva adattata, invertire) e dal livello; ingresso convoluto con il risultato. — [FI131506B1](https://patents.google.com/patent/FI131506B1/en) |
| Risposta vincolata (fase minima) da funzioni base | US11158341B2; EP3704690B1 | Soundtheory | 2017-12-22 | attivo fino al 2038-12-12 (da nota v3) | Target logaritmico = pesi × funzioni base; risposta vincolata da altre funzioni base secondo un criterio di adattamento; poi filtro. — [US11158341B2](https://patents.google.com/patent/US11158341B2/en) |
| Guadagni di banda ricalcolati per frame | US11430463B2; EP3821430B1 | Dolby | — | (da nota v3) | Guadagni di banda per frame da statistiche di livello (quantili o momenti); divisione fra guadagno statico e dinamico. — [EP3821430](https://data.epo.org/publication-server/rest/v1.2/patents/EP3821430NWB1/document.html) |
| Exciter: oversampling più generatore d'armoniche (§4) | US8145478, US8346542 | non verificato | — | non verificato (Google Patents ha risposto 503) | Via riassunto di ricerca: filtro passa-basso di sovracampionamento (banda passante fino a 0,45 fs, almeno 60 dB sopra fs) contro il "return noise", generatore non lineare dal carattere "valvolare", passa-banda digitale. — [USPTO 8145478](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8145478) |
| Exciter: armoniche per modulazione | US7916876 | non verificato | — | non verificato | Via riassunto di ricerca: sovracampionamento, modulazione dello spettro con una portante fissa, filtraggio. — [USPTO 7916876](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/7916876) |
| Exciter analogico | US4150253 | Aphex (Knoppel) | priorità 1976 | scaduto (da nota v1) | Passa-alto, armoniche di basso ordine, somma al segnale. — [Google Patents](https://patents.google.com/patent/US4150253A) |
| Trattamento legato a un brick-wall rilevato | EP3092640B1 | Harman | 2014-01-07 | attivo fino a circa 2035-01-06 (da nota v2) | Indicazione di trattamento proporzionale alla frequenza di brick-wall rilevata. — [Google Patents](https://patents.google.com/patent/EP3092640B1/en) |
| ADAA, ADAA2, ADAA-LUT, waveshaper polinomiale | nessuno trovato | — | — | — | Due ricerche su brevetti di antialiasing di non linearità non hanno trovato nulla di pertinente. |

- [PAPER] Arte anteriore pubblicata, utile come difesa:
  - Breithaupt et al. 2007 (lisciatura cepstrale);
  - Cappé 1994 (decision-directed);
  - Parker et al., DAFx-16, e Bilbao et al. 2017 (ADAA);
  - Löllmann & Vary 2006–2007 (filtro nel tempo da guadagni in frequenza);
  - Kates & Arehart 2005 (warping);
  - Mauler & Martin 2007 (finestre asimmetriche; successivo alla priorità Fraunhofer del 2006-10-25, quindi non vale come anteriorità contro quel brevetto).

  Fonti nelle sezioni 1–5.

### Inferences
- [INFERENCE] **Bell dopo la sintesi e ibrido Low Latency.** Sono lo stesso meccanismo dello Zero Latency già distribuito, con analisi FFT e bell SVF in serie, e Sabine (1990) e GN (2001), entrambi scaduti, descrivono analisi in frequenza più filtri nel tempo. Le condizioni già note dalla nota v3 restano:
  - niente convoluzione dell'ingresso con una risposta impulsiva calcolata dall'analisi (oeksound);
  - niente risposta a fase minima costruita da un profilo con Hilbert o cepstro (Soundtheory);
  - i guadagni delle bell letti dalla curva al loro centro, con correzione iterativa delle sovrapposizioni come oggi, invece di risolverli ai minimi quadrati (Soundtheory).
- [INFERENCE] **Finestre asimmetriche.** Il rischio va verificato sulle rivendicazioni di US8452605B2. Nella descrizione Fraunhofer l'energia è concentrata nei coefficienti applicati ai campioni recenti (circa il 71,6 % in 96 coefficienti su 640). Una finestra alla Mauler-Martin ha invece una lunga salita sul passato che porta la maggior parte dell'energia, e una breve discesa sui campioni recenti. Le due forme sembrano diverse, ma senza le rivendicazioni non si può concludere.
  - Alternativa a rischio minore: usare la finestra lunga solo per l'analisi laterale che guida le bell, senza modulazione complessa nel percorso del segnale.
- [INFERENCE] **LD-MDCT e CLDFB.** Sono sconsigliati per ragioni tecniche (§2), quindi il loro rischio non pesa.
- [INFERENCE] **Exciter.**
  - Limite d'ingresso, ADAA2 e polinomi sono tecniche pubbliche, senza brevetti trovati.
  - La catena "sovracampionamento → non linearità → passa-banda" ricorda US8145478 e US8346542, di stato e titolare ignoti. L'exciter di SPECTRAIR ha già questa struttura dalla v0.2, quindi il controllo serve a prescindere dalle modifiche.
  - Una drive che cala a frequenza fissa non coincide con il trattamento proporzionale a un brick-wall rilevato di Harman.

### Gaps
- Non ho letto il testo delle rivendicazioni di US8452605B2, US8036903B2, US7277554B2, US5245665A, US8145478 e US8346542. Per gli ultimi due mancano anche titolare e stato: Google Patents ha risposto 503 due volte.
- Non ho verificato lo stato delle reissue (RE45294E1, RE45339E1, RE50015, RE50054, RE50144, RE50157) né delle validazioni nazionali EP.
- Non ho trovato brevetti su ADAA o su waveshaper polinomiali limitati in banda. L'assenza di risultati non prova che non esistano.
- Lo stato di Google Patents è una presunzione. Prima di una distribuzione commerciale serve una revisione professionale; il progetto è AGPL e pubblico, il che non esenta dai brevetti.

# Separazione attacco / nota / rumore (A) e rilevatore addestrato di risonanze (B) per ZYGOTE SPECTRAIR

Ricerca del 22/12/2026. **Etichette di fonte:** [PAPER] articolo o libro · [CODE] codice o README · [PATENT] pagina Google Patents o EPO (stato e scadenza sono **presunti** da Google, non sono un parere legale) · [OFFICIAL] pagina o manuale del produttore · [FORUM] recensioni, forum · [INFERENCE] ragionamento o calcolo mio, non un fatto. **Livello di lettura:** (testo) testo completo letto come testo grezzo (solo due PDF, Fitzgerald 2010 e Driedger et al. 2014, salvati in automatico dallo strumento di fetch ed estratti in locale con pypdf) · (pagina, HTML completo) articolo intero in HTML (ar5iv o arXiv) letto con lo strumento di fetch, che ne restituisce un'estrazione mirata · (pagina) pagina letta con lo strumento di fetch, che ne restituisce una sintesi · (snippet) solo la sintesi del motore di ricerca · (nota v0.3) riga già letta in `../Riferimento e rilevazione rapida terza versione/fast_detection_and_search.md` o in `docs/decisions/patents.md`, non riletta qui. Esempi numerici a 48 kHz con frame N = 2048 (passo dei bin 23,44 Hz) e hop H = 512 (10,67 ms) o 1024 (21,33 ms). Nessun parere legale: ogni regola sui brevetti va fatta verificare da un professionista prima di una distribuzione commerciale.

## A1. HPSS a filtri mediani, tensore di struttura e modelli seni+transienti+rumore: parametri, latenza, CPU, artefatti, maschere

### Takeaway
Il metodo più semplice ed economico è il filtraggio mediano di Fitzgerald (2010) con l'estensione a tre classi di Driedger, Müller e Disch (2014): mediana lungo la frequenza nello stesso frame per l'attacco (nessuna latenza), mediana lungo il tempo per bin per la nota (serve contesto temporale), maschera morbida di tipo Wiener con p = 2 e fattore di separazione β ≈ 2, residuo = ciò che non è chiaramente né nota né attacco (rumore, consonanti, fiato). Il punto debole noto è l'altezza non stazionaria (vibrato, glissati); il tensore di struttura lo risolve ma è brevettato da Fraunhofer fino al 2037 circa (vedi A3); i modelli parametrici STN sono eccessivi per un semplice peso per bin.

### Cited Findings
- **Principio (Fitzgerald).** Le note stabili sono linee orizzontali dello spettrogramma, gli attacchi linee verticali. P si ottiene con una mediana lungo la frequenza dentro ciascun frame, H con una mediana lungo il tempo per ciascun bin; da H e P si ricavano maschere binarie (M_H = 1 se H > P) oppure morbide di tipo Wiener, `M_H = H^p / (H^p + P^p)`, `M_P = P^p / (H^p + P^p)`, con p di solito 1 o 2; le maschere moltiplicano lo spettrogramma complesso, che poi si antitrasforma. — [PAPER] (testo) [Fitzgerald, DAFx-10](https://www.audiolabs-erlangen.com/resources/aps-w23/papers/2010_FitzGerald_HarmonicPercussiveSep_DAFx.pdf); [scheda DAFx](https://dafx.de/paper-archive/details/DsmIVcydPX66AuaqEmKyTQ)
- **Parametri di Fitzgerald.** FFT 4096, hop 1024, 44,1 kHz; mediane lunghe 17 sia per H sia per P; fra 15 e 30 la qualità non cambia molto; FFT più lunghe separano meglio; p = 2 separa molto meglio di p = 1; le maschere morbide danno meno artefatti al prezzo di un po' più di interferenza fra le due parti; negli esempi, abbassare di 6 dB l'una o l'altra parte non dà artefatti udibili. — [PAPER] (testo) [Fitzgerald 2010](https://www.audiolabs-erlangen.com/resources/aps-w23/papers/2010_FitzGerald_HarmonicPercussiveSep_DAFx.pdf)
- **Limiti dichiarati da Fitzgerald.** Gli attacchi di chitarra e pianoforte finiscono nella parte percussiva, e così le parti di chitarra con altezza che cambia di continuo: l'algoritmo presume strumenti intonati stazionari in altezza; succede anche negli altri metodi. — [PAPER] (testo) [Fitzgerald 2010](https://www.audiolabs-erlangen.com/resources/aps-w23/papers/2010_FitzGerald_HarmonicPercussiveSep_DAFx.pdf)
- **Costo e tempo reale.** Il metodo iterativo di Ono et al. richiede di solito 30–50 iterazioni; le mediane bastano con due passate e risultano circa due volte più veloci di Ono con 30 iterazioni. Ono et al. avevano già un'implementazione in tempo reale con analisi a blocco scorrevole. — [PAPER] (testo) [Fitzgerald 2010](https://www.audiolabs-erlangen.com/resources/aps-w23/papers/2010_FitzGerald_HarmonicPercussiveSep_DAFx.pdf). L'equalizzatore in tempo reale di Ono, Miyamoto, Kameoka e Sagayama (ISMIR 2008) applica le regole di aggiornamento in un blocco scorrevole, senza addestramento. — [PAPER] (snippet) [Ono et al. 2008](https://typeset.io/pdf/a-real-time-equalizer-of-harmonic-and-percussive-components-2olyz4hay4.pdf)
- **Fattore di separazione e residuo (Driedger, Müller, Disch).** Maschere binarie `M_h = (Ỹh/(Ỹp+ε)) > β`, `M_p = (Ỹp/(Ỹh+ε)) ≥ β` con β ≥ 1; il residuo è tutto il resto e le tre parti sommano sempre all'originale. STFT con finestra seno e H = N/4. Negli esperimenti le mediane valgono sempre 200 ms nel tempo e 500 Hz in frequenza; la loro lunghezza conta poco se non è estrema. N sposta l'energia: frame lunghi spingono verso la parte armonica, frame corti verso la percussiva; con β crescente cresce il residuo. Procedura iterativa robusta, quasi indipendente dal segnale: Nh = 4096, Np = 256, βh = βp = 2; ottimizzata a mano βh = 3, βp = 2,5. I partecipanti descrivono il residuo come una tessitura sonora; segnali di prova a 22 050 Hz. — [PAPER] (testo) [Driedger et al., ISMIR 2014](https://audiolabs-erlangen.com/resources/2014-ISMIR-ExtHPSep/2014_DriedgerMuellerDisch_ExtensionsHPSeparation_ISMIR.pdf), DOI [10.5281/zenodo.1415226](https://zenodo.org/record/1415226)
- **Valori di default in librosa.** `hpss(S, *, kernel_size=31, power=2.0, mask=False, margin=1.0)`; con margin > 1 la scomposizione diventa S = H + P + R; la maschera armonica è `softmask(harm, perc * margin_harm, power)`, quella percussiva è il complemento quando entrambi i margini valgono 1; le mediane usano `median_filter(..., mode="reflect")` lungo il tempo per H e lungo la frequenza per P. — [CODE] (pagina) [librosa/decompose.py](https://github.com/librosa/librosa/blob/main/librosa/decompose.py)
- **Implementazioni in tempo reale.** Real-Time-HPSS unisce i cicli STFT e ISTFT in una STFT scorrevole; la versione MATLAB funziona, quella Python ha un overlap-add sbagliato. — [CODE] (pagina) [sevagh/Real-Time-HPSS](https://github.com/sevagh/Real-Time-HPSS). Zen (CUDA, licenza MIT) è pensato per un flusso causale con STFT scorrevole; per default maschera binaria con β di Driedger, in opzione maschera morbida con β come esponente; circa 160 µs per un buffer di 10 ms, media di 173,99 µs per hop di 256 campioni (5,8 ms). — [CODE] (pagina) [sevagh/Zen](https://github.com/sevagh/Zen). Secondo una sintesi di ricerca, la mediana causale è lunga la metà di quella centrata e vede solo metà del contenuto armonico, con qualità armonica minore. Nelle pagine lette non l'ho trovato. — [CODE] (snippet) [sevagh/Music-Separation-TF](https://www.github.com/sevagh/Music-Separation-TF)
- **Tensore di struttura (Füg, Niedermeier, Driedger, Disch, Müller, ICASSP 2016, pp. 445–449).** — [PAPER] (snippet) [FAU CRIS](https://cris.fau.de/publications/224389876), [dblp](https://dblp.org/rec/conf/icassp/FugNDDM16.html). Parametri dalla descrizione del brevetto: fs 22 050 Hz, N = 1024, H = 256, finestra seno; derivate con l'operatore di Scharr; lisciatura gaussiana 9×9 con σ = 1,4 (circa 16 ms e 30 Hz); soglia sulla somma degli autovalori e = 20, anisotropia c = 0,2; soglie di variazione di frequenza rh = rp = 10 000 Hz/s; armonico se |R| ≤ rh e C > c, percussivo se |R| > rp e C > c, residuo il resto (Mr = 1 − Mh − Mp); maschere 0/1; pesi per gruppo di esempio wh = 1,3, wp = 0,7, wr = 0,2; N fra 256 e 2048, H fra 0,25N e 0,75N; nessuna menzione di tempo reale. — [PATENT] (pagina) [US10770051B2](https://patents.google.com/patent/US10770051B2/en)
- **A che cosa serve il residuo nel tensore di struttura.** Raccoglie ciò che non è né orizzontale né verticale: rumore isotropo, ma anche suoni tonali senza struttura orizzontale netta. Uso dichiarato: upmix a cinque canali con pesi percussivi diversi. — [PATENT] (snippet) [EP3430612B1](https://data.epo.org/gpi/EP3430612B1), [US10770051](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10770051)
- **Modelli seni + transienti + rumore.** Nel modello di Levine (presentato da J. O. Smith) l'energia di ogni banda Bark dà il guadagno del rumore di quella banda in quel frame, con inviluppi lineari a tratti; sopra 5 kHz il passo è di circa 3 ms. — [PAPER] (pagina) [JOS, SASP: Sines+Noise+Transients](https://ccrma.stanford.edu/~jos/sasp/Sines_Noise_Transients_Noise_Model.html). I transienti vanno trattati a parte per non servire troppe sinusoidi; nel passaggio da e verso un frame di transiente servono allineamento di fase o dissolvenza incrociata. — [PAPER] (snippet) [JOS, Transient Models](https://ccrma.stanford.edu/~jos/sasp/Transient_Models.html). Verma e Meng (2000) modellano i transienti come sinusoidi nel dominio DCT. — [PAPER] (snippet) [Simionato e Fasciani 2024, che li cita](https://arxiv.org/pdf/2409.06513)
- **Un'altra tecnica, dalla descrizione del brevetto Eventide.** STFT con finestra di 0,2 s e sovrapposizione di 0,1 s, FFT almeno doppia della finestra; parte tonale dai picchi spettrali verificati con coerenza di fase e temporale; maschera morbida logistica `1/(1+exp(tss_threshold − complex_diff))`; transiente = ingresso meno la parte tonale ritardata; in alternativa analisi per componenti morfologiche con dizionario di Gabor da 2048 punti per la nota e da 128 punti (o wavelet Haar o Coiflet) per l'attacco, circa 5 iterazioni. — [PATENT] (pagina) [US10430154B2](https://patents.google.com/patent/US10430154B2/en)

### Inferences
- [INFERENCE] **Latenza della mediana temporale.** Con una mediana di L frame centrata servono (L−1)/2 hop futuri. A 48 kHz e H = 512: i 200 ms di Driedger sono circa 19 frame, cioè 9 hop = 4608 campioni = 96 ms di latenza in più; con L = 9 sono 4 hop = 42,7 ms, con L = 5 sono 2 hop = 21,3 ms. A H = 1024 e L = 9: 85,3 ms. Una mediana **causale** sugli ultimi L frame (corrente compreso) non aggiunge latenza, ma riconosce una parziale appena nata solo quando occupa (L+1)/2 frame della finestra, cioè circa (L−1)/2 hop dopo l'attacco: lo stesso ritardo, spostato dall'uscita alla decisione. Con L = 7–9 a H = 512 sono 32–43 ms.
- [INFERENCE] **La mediana in frequenza è istantanea.** P si calcola dentro il frame corrente, senza latenza. I 500 Hz di Driedger valgono circa 21 bin a 23,44 Hz; la lunghezza va scalata con fs. Per questo la versione causale protegge **subito** colpi e consonanti (alzano P nel frame stesso), mentre le note nuove entrano nel taglio con un ritardo di 30–45 ms. Questo ritardo si somma a quello del rilevatore attuale (problema 10 della lista: taglio pieno fino a 1 s dopo), ma pesa poco rispetto a quello.
- [INFERENCE] **Vibrato.** A 1 kHz un vibrato di ±50 cent vale circa ±29 Hz, più di un bin (23,44 Hz). L'energia salta fra bin, la mediana temporale per bin si abbassa e la parziale finisce in parte nel residuo, quindi riceve meno taglio: proprio sulle note tenute dei cantanti. Rimedi che **non** stimano una variazione di frequenza (vedi A3):
  - prendere il massimo su ±1–2 bin prima della mediana temporale;
  - calcolare H e P sulla griglia ERB e interpolare il peso ai bin. ERB(1 kHz) = 24,7·(4,37·1 + 1) ≈ 133 Hz (formula di Glasberg e Moore), quindi la parziale resta dentro una banda.
- [INFERENCE] **CPU.** Per frame e per canale:
  - mediana temporale con un buffer ordinato per bin, O(L);
  - mediana in frequenza a finestra scorrevole, O(Lf).

  In tutto circa 1025·(9 + 21) ≈ 3·10⁴ operazioni elementari, lo stesso ordine di una FFT reale da 2048 punti (≈ 5,6·10⁴ flop). Memoria: L·1025 float, circa 37 KB per canale con L = 9. Da misurare nel motore.
- [INFERENCE] Per **pesare un guadagno**, e non per ascoltare le parti separate, la maschera morbida va preferita: `m_t = H^2/(H^2 + (β·P)^2)` con β ≈ 2 è la forma di librosa con margin. Una maschera binaria accende e spegne il taglio bin per bin, cioè rumore musicale.
- [INFERENCE] I modelli STN parametrici (inseguimento delle parziali, transienti in DCT, rumore in bande Bark) richiedono risintesi e giunzioni fra modelli. A SPECTRAIR serve solo un peso per bin, quindi non servono.

### Gaps
- Numeri esatti del blocco scorrevole di Ono (lunghezza del blocco, latenza, costo): il PDF non era leggibile.
- Nessuna misura pubblicata della qualità (SDR, SIR, SAR) della HPSS causale rispetto a quella centrata. Nessun tempo di calcolo su CPU per la mediana causale: Zen gira su CUDA.
- I risultati numerici di Füg et al. non sono stati letti, solo i parametri nella descrizione del brevetto.
- La tesi di Levine (rilevazione dei transienti, cambio di finestre MDCT) non è stata letta.

## A2. Applicare il taglio solo alla parte che suona, e come lo descrivono i concorrenti

### Takeaway
In un motore a maschera reale, "tagliare solo la nota" è un solo guadagno per bin, `g_eff = 1 − m_t·(1 − g)`. Equivale esattamente a dividere X in m_t·X e (1 − m_t)·X, tagliare la prima e risommare, con ricostruzione esatta quando g = 1. Non servono FFT aggiuntive e la fase non cambia. I concorrenti fanno cose vicine: spiff agisce solo dove ci sono transienti (il complemento di ciò che vogliamo); Eventide SplitEQ divide in flussi Transient e Tonal ed è brevettato; il Transient Shaper di Neutron è un processore attacco/sustain a tre bande, senza peso tonale per bin.

### Cited Findings
- Le maschere di Fitzgerald moltiplicano lo spettrogramma complesso. Gli esempi di remix (−6 dB alla parte percussiva o a quella armonica) non mostrano artefatti udibili: è già un guadagno pesato da una maschera. — [PAPER] (testo) [Fitzgerald 2010](https://www.audiolabs-erlangen.com/resources/aps-w23/papers/2010_FitzGerald_HarmonicPercussiveSep_DAFx.pdf). Ono et al. presentano il metodo come un *equalizzatore* in tempo reale delle due parti. — [PAPER] (snippet) [Ono et al. 2008](https://typeset.io/pdf/a-real-time-equalizer-of-harmonic-and-percussive-components-2olyz4hay4.pdf)
- La scomposizione di Driedger somma sempre all'originale. — [PAPER] (testo) [Driedger et al. 2014](https://audiolabs-erlangen.com/resources/2014-ISMIR-ExtHPSep/2014_DriedgerMuellerDisch_ExtensionsHPSeparation_ISMIR.pdf). Nel brevetto Fraunhofer il generatore applica pesi per gruppo ai moduli (esempio wh = 1,3, wp = 0,7, wr = 0,2). — [PATENT] (pagina) [US10770051B2](https://patents.google.com/patent/US10770051B2/en)
- **oeksound spiff.** Il manuale lo definisce un processore adattivo di transienti che "cuts or boosts only the frequencies that make up the transient material". Il resto del segnale resta intatto, e il taglio o l'aumento avviene solo nelle zone di frequenza dove c'è un transiente. Controlli:
  - Sensitivity, per la rilevazione;
  - curva di sensibilità a cinque bande, che il manuale dice essere un peso dell'elaborazione e non un EQ;
  - Resolution, cioè la risoluzione temporale degli aggiornamenti;
  - finestra short, medium o long, che scambia risoluzione nel tempo e in frequenza;
  - Phase mode: lineare, che può dare pre-ring soprattutto in basso, oppure minima, senza pre-ring ma meno precisa e più pesante;
  - Oversample, cioè un filtro di riduzione calcolato a risoluzione maggiore.

  Il manuale non dà cifre di latenza e non cita brevetti. — [OFFICIAL] (pagina) [manuale di spiff](https://oeksound.com/manuals/spiff)
- **Eventide SplitEQ.** La tecnologia Structural Split analizza l'ingresso e lo divide in un flusso Transient (rumore, schiocchi, plosive, sibilanti, attacchi) e uno Tonal (note tenute, armoniche, timbro, ambiente). Le due parti si equalizzano separatamente su 8 bande, ciascuna con pan L/R o M/S, e si possono ascoltare in solo. Il produttore la dichiara brevettata, coperta dal brevetto USA 10,430,154. — [OFFICIAL] (pagina) [Eventide SplitEQ](https://www.eventideaudio.com/plug-ins/spliteq/). Secondo le recensioni, per ogni banda si sceglie solo Transient, solo Tonal o entrambi, con guadagno e Q separati per componente; ci sono algoritmi di rilevazione dei transienti selezionabili. — [FORUM] (snippet) [Sound On Sound](https://www.soundonsound.com/reviews/eventide-spliteq), [MusicRadar](https://musicradar.com/reviews/eventide-spliteq)
- **iZotope Neutron, Transient Shaper.** Processore di dinamica su Attack (il colpo iniziale) e Sustain (tutto il resto), fino a tre bande indipendenti, Contour per banda (Sharp, Medium, Smooth) e modi d'inviluppo globali (Balanced, Loose). — [OFFICIAL] (snippet) [documentazione di Neutron 4](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/transient-shaper/index.html), [Neutron 2](https://s3.amazonaws.com/izotopedownloads/docs/neutron2/transient-shaper/index.html)
- **Fraunhofer.** L'uso dichiarato della separazione HPR con tensore di struttura è l'upmix, non un prodotto per l'utente finale. — [PATENT] (snippet) [EP3430612B1](https://data.epo.org/gpi/EP3430612B1)

### Inferences
- [INFERENCE] **Equivalenza.** `Y = g·(m_t·X) + 1·((1 − m_t)·X) = (1 − m_t·(1 − g))·X`. Il guadagno resta reale e non negativo, quindi a fase zero nel frame, coerente con la regola 1 di `docs/decisions/patents.md` (maschera reale e WOLA). Non si formano flussi separati né c'è un passo di ricombinazione: conta per A3.
- [INFERENCE] **Interpolare in ampiezza lineare, non in dB.** Valori calcolati:

  | Taglio g | m_t = 0,75 | m_t = 0,5 | m_t = 0,25 |
  |---|---|---|---|
  | −6 dB | −4,07 dB | −2,49 dB | −1,16 dB |
  | −12 dB | −7,16 dB | −4,07 dB | −1,80 dB |

  Solo la forma lineare equivale davvero a "taglio sulla sola parte tonale"; la forma `m_t·g_dB` è più dura sui bin misti.
- [INFERENCE] **Per bin, non per banda larga.** Un colpo di rullante libera il taglio solo nei bin dove supera β volte la stima armonica. Le parziali della voce più forti del colpo restano tagliate: è la stessa logica "solo dove c'è il transiente" di spiff, ma rovesciata.
- [INFERENCE] **Code e pre-eco.** Il guadagno cambia per frame. A H = 512 la sintesi WOLA sovrappone 4 frame, quindi i passaggi si smussano su circa 43 ms. Per non ridare taglio alla consonante che segue una nota (la mediana causale resta alta per circa (L−1)/2 hop dopo la fine della nota):
  - limitare `H' = min(H, |X|)`;
  - lisciare m_t con discesa rapida (≤ 1 hop) e salita più lenta (20–50 ms).

  Valori da tarare all'ascolto.
- [INFERENCE] **Rumore musicale.** Con il peso m_t i tagli escono quasi del tutto dai bin rumorosi, dove le oscillazioni del guadagno producono rumore musicale. Questo dovrebbe ridurre il problema 13 (Ultra con impostazioni forti); va verificato con la misura di rumore musicale del progetto.
- [INFERENCE] **Controllo per l'utente.** Una manopola "Protect" α ∈ [0, 1] con `m = 1 − α·(1 − m_t)`: con α = 0 il comportamento è identico a quello di oggi, utile per la regola "nessuna regressione".
- [INFERENCE] **Zero Latency.** Le campane IIR non hanno una maschera per bin. Si può scalare la profondità di ogni campana con la media di m_t nella sua banda, presa dall'analisi laterale, ma con almeno 1 hop di ritardo: gli attacchi verrebbero tagliati in parte. La funzione va prima nei modi STFT.

### Gaps
- Nessuna fonte ufficiale spiega come spiff o SplitEQ rilevano i transienti in dettaglio. SplitEQ e spiff non dichiarano la latenza; la documentazione di Neutron 5 non è stata letta.
- Non ho trovato misure pubblicate di artefatti per un soppressore di risonanze con guadagno pesato da una maschera tonale.

## A3. Brevetti su separazione transiente / tonale / rumore e su elaborazione per componente

### Takeaway
Contano due famiglie concesse:
- **Fraunhofer, tensore di struttura**: US10770051B2 più EP3430612B1 e controparti in CA, CN, JP, KR, MX, RU, ES; scadenza USA presunta 16/03/2037. La rivendicazione indipendente è amplissima: classificare ogni bin in base a una **variazione di frequenza** stimata dallo spettrogramma di modulo.
- **Eventide**: US10430154B2, scadenza presunta 22/09/2037; EP ritirato, WO cessato. Le rivendicazioni indipendenti richiedono insieme due segnali da sorgenti distinte, la divisione in flussi tonale e transiente tramite **stabilità dei picchi spettrali sopra una soglia**, e la combinazione selettiva di flussi dei due segnali.

La HPSS mediana (2010, 2014) non risulta brevettata ed è arte nota pubblicata. Due brevetti possibilmente vicini (US9230557, US12175988) non sono stati letti.

### Cited Findings
- **US10770051B2** — Fraunhofer-Gesellschaft.
  - Inventori Niedermeier, Füg, Disch, Müller, Driedger.
  - Priorità 18/03/2016, deposito 12/09/2018, concessione 08/09/2020. Attivo, scadenza presunta 16/03/2037; tassa del 4º anno pagata il 22/02/2024.
  - Rivendicazioni indipendenti 1 (apparato), 16 (metodo) e 17 (supporto con programma). In parole semplici: (i) per ogni bin dello spettrogramma di modulo si determina una variazione di frequenza, in funzione dello spettrogramma di modulo; (ii) ogni bin si assegna a uno di due o più gruppi di componenti in base a quella variazione.
  - Famiglia: EP3220386A1 (ritirato), EP3430612B1 (concesso il 25/03/2020), WO2017158102A1, BR (abbandonato), CA3017558C, CN109247030B, ES2788682T3, JP6800995B2, KR102250624B1, MX383429B, RU2712652C1.

  — [PATENT] (pagina) [US10770051B2](https://patents.google.com/patent/US10770051B2/en), [EP3430612B1](https://data.epo.org/gpi/EP3430612B1)
- Stessa scuola: "Encoding by reconstructing phase information using a structure tensor on audio spectrograms", US10607630. — [PATENT] (snippet) [US10607630](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10607630)
- **US10430154B2** — "Tonal/transient structural separation for audio effects", Eventide Inc.
  - Inventori Gillespie, Wedelich, Agnello, Kereliuk, Lerman.
  - Priorità 23/09/2016, deposito 22/09/2017, concessione 01/10/2019. Attivo, scadenza presunta 22/09/2037; piccola entità, tassa del 4º anno pagata il 21/03/2023. WO2018055455A1 cessato, EP3516534A1 ritirato.
  - Rivendicazioni indipendenti 1 (metodo) e 11 (sistema). In parole semplici:
    - si ricevono un primo e un secondo segnale da sorgenti sonore distinte;
    - ciascuno si divide in un flusso tonale e uno transiente: si isolano i picchi spettrali, se ne determina la stabilità e le porzioni legate a picchi con stabilità sopra una soglia vanno nel flusso tonale;
    - si combina selettivamente un flusso, tonale o transiente, del primo segnale con uno del secondo.
  - Gli effetti (EQ, compressione e altri) compaiono solo nelle dipendenti 2 e 12; la definizione del flusso transiente nelle dipendenti 3, 5, 13 e 15; la maschera morbida della descrizione non è rivendicata.
  - Citato da Dolby (WO2021252795A3, US12382234B2), Dish Network, brevetti di design Toontrack ed Eventide US12689866B2.

  — [PATENT] (pagina) [US10430154B2](https://patents.google.com/patent/US10430154B2/en). Usato da SplitEQ. — [OFFICIAL] (pagina) [Eventide SplitEQ](https://www.eventideaudio.com/plug-ins/spliteq/)
- **oeksound** (già nelle regole del progetto):
  - US10587238B2, scadenza presunta 26/10/2037: profilo per passa-alto lungo la frequenza, trasformata di Hilbert a fase minima, convoluzione;
  - FI131506B1 / EP4513895A2 / US20260057866A1: risposta di forma (lisciatura, pesatura, curva adattata sottratta, inversione) combinata con una di livello.

  — [PATENT] (nota v0.3) [US10587238B2](https://patents.google.com/patent/US10587238B2/en), [FI131506B1](https://patents.google.com/patent/FI131506B1/en). Per spiff la ricerca non ha trovato brevetti e il manuale non ne cita. — [OFFICIAL] (pagina) [manuale di spiff](https://oeksound.com/manuals/spiff)
- **Fitzgerald 2010.** Una ricerca generale non ha trovato brevetti sulla HPSS a mediane (l'assenza non è provata); il metodo è pubblicato al DAFx 2010. — [PAPER] [scheda DAFx](https://dafx.de/paper-archive/details/DsmIVcydPX66AuaqEmKyTQ)
- **Non letti** (Google Patents ha risposto 503 e Justia 403 durante la ricerca):
  - US9230557, di stampo Fraunhofer: manipolazione di un segnale che contiene un evento transiente, con il transiente trattato a parte;
  - US12175988: un separatore sopprime i transienti per ottenere una prima porzione, poi la sottrae all'originale per ottenere la seconda.

  — [PATENT] (snippet) [US9230557](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/9230557), [US12175988](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/12175988)

### Inferences
Regole di progetto proposte per la funzione A, da aggiungere a `docs/decisions/patents.md`. Non sono un parere legale.
- [INFERENCE] **Fraunhofer.** Mai assegnare i bin a classi in base a una variazione di frequenza, un'orientazione o una pendenza locale stimata per bin: niente tensore di struttura, angolo del gradiente, chirp rate, derivata della frequenza istantanea. La rivendicazione è ampia. La HPSS a mediane confronta una mediana orizzontale con una verticale e non stima nessuna variazione di frequenza. Anche i rimedi per il vibrato di A1 (massimo su ±1–2 bin, griglia ERB) non la stimano e devono restare così; è un punto da far esaminare.
- [INFERENCE] **Eventide.**
  - Ingresso unico: se SPECTRAIR ha o avrà un sidechain, mai dividere il segnale chiave in flussi tonale e transiente da combinare con quelli del segnale principale.
  - La parte tonale non si definisce con "picchi isolati più stabilità sopra soglia". Il rilevatore attuale usa la persistenza dei picchi per decidere **dove** c'è una risonanza, non per segmentare un flusso tonale: i due ruoli vanno tenuti separati nel codice e nella documentazione. Il peso tonale va preso dalle mediane, non dalla stabilità dei picchi.
  - Un solo guadagno reale per bin: niente flussi espliciti da ricombinare.

  La lettura di "segmentare in flussi" rispetto a un guadagno pesato è una questione legale da far esaminare.
- [INFERENCE] **Arte nota.** Fitzgerald 2010, Ono et al. 2008 e Driedger et al. 2014 sono pubblicati prima delle priorità del 2016. Conviene implementarli come descritti e annotarli come arte nota.
- [INFERENCE] Leggere le rivendicazioni di US9230557 e US12175988 **prima** di implementare. Il secondo descrive una sottrazione "originale meno porzione senza transienti", che somiglia a X − m_t·X. Il nostro progetto non forma mai le due porzioni; resta comunque da esaminare.

### Gaps
- Le rivendicazioni di EP3430612B1 non sono state confrontate con quelle statunitensi; nessuna verifica nei registri nazionali.
- Il contenuto dei brevetti Dolby che citano Eventide (US12382234B2) è ignoto, e così lo stato della tassa dell'8º anno di Eventide.
- Nessuna ricerca su Espacenet o J-PlatPat; nessuna analisi di libertà di attuazione.

## B1. Lavori pubblicati su rilevazione appresa di risonanze ed EQ automatico

### Takeaway
Un solo lavoro pubblicato tratta proprio la soppressione di risonanze con una rete: Grachten, Deruty e Tanguy (Sony CSL, ISMIR 2019).
- La rete predice **un solo fattore di attenuazione ogni 0,5 s** per un attenuatore fatto a mano.
- Dati: 150 brani giudicati da 15 professionisti.
- Una rete su descrittori e una rete dilatata sull'audio grezzo si equivalgono e battono il riferimento.

Gli altri lavori neurali sull'EQ predicono impostazioni di EQ parametrici o fanno matching (Native Instruments 2024, Nercessian 2020, Steinmetz 2022, Martínez Ramírez e Reiss 2018). Ne escono tre lezioni:
- una perdita sulla risposta in frequenza funziona meglio di una sui parametri;
- conviene pre-addestrare con EQ casuali sintetici e poi rifinire su dati reali;
- le parti neurali peggiorano se cambia la frequenza di campionamento.

### Cited Findings
- **Grachten, Deruty, Tanguy (ISMIR 2019, pp. 405–411; arXiv luglio 2018).**
  - *Attenuatore:* finestre sovrapposte di 0,5 s. Spettro pesato con le curve isofoniche a 80 phon, 400 bande logaritmiche. Si sottrae la versione lisciata e i valori negativi si azzerano. La risonanza, negata e scalata dal fattore, dà guadagni per bin fra 0 e 1. Il fattore è l'unico parametro, fra 0 e 1 in 17 passi.
  - *Reti:* una FFN su 679 descrittori per finestra (MFCC, GFCC, bande Bark, contrasto spettrale, ampiezza stereo e altri, ciascuno riassunto con 7 statistiche), con blocchi 500/250/250 e uscita scalare. Una DRN su 0,5 s di PCM stereo a 22 050 Hz (11 025 campioni per canale), 10 blocchi residui, pooling 300, uscita scalare. Il numero di parametri non è dichiarato.
  - *Dati:* 150 estratti pop, rock e colonne sonore, in media 46 s, non masterizzati e normalizzati in loudness. 15 professionisti (9 di studio, 3 live, 3 compositori o produttori) all'ascolto su monitor a 80 dBC.
  - *Protocollo:* divisione 130/10/10 per gli iperparametri, poi convalida incrociata a 5 parti ripetuta 5 volte. Perdita MSBE con tolleranza fra il 35º e il 65º percentile dei giudizi.
  - *Risultati (MSBE medio):* riferimento 0,23713, FFN 0,15907, DRN 0,15444. ANOVA F(2,72) = 6,55, p = 0,002. d di Cohen 0,88 (DRN) e 0,82 (FFN); la differenza DRN–FFN non è significativa.
  - *Limiti:* il progetto è causale, ma gli autori giudicano troppo corti i 4096 campioni di latenza massima che osservano nei plug-in, da cui la finestra di 0,5 s. Il tempo reale è lavoro futuro. Pochi dati e giudizi discordi spiegano secondo gli autori perché la DRN non supera la FFN.

  — [PAPER] (pagina, HTML completo) [arXiv 1807.08636](https://arxiv.org/abs/1807.08636), [ar5iv](https://ar5iv.labs.arxiv.org/html/1807.08636)
- Sony CSL ha mostrato Profile EQ e Resonance EQ, due processori in tempo reale, all'Open House 2018. In Resonance EQ una rete reagisce al segnale e imposta il plug-in. Autori indicati: Deruty e Demoucron, con Grachten come consulente per il machine learning. — [OFFICIAL] (snippet) [Sony CSL](https://csl.sony.fr/?p=4251)
- **Mockenhaupt, Rieber, Nercessian (Native Instruments, DAFx 2024).**
  - *Compito:* EQ automatico per singola traccia. Un classificatore ResNet (circa 2M parametri, 35 classi, 79 % di accuratezza) sceglie uno spettro ideale per strumento; una rete predice 10 parametri di un EQ a 4 bande (low shelf, due campane con Q 0,1–3, high shelf con Q 0,75).
  - *Ingresso:* curva differenza su 256 bin logaritmici da 20 Hz a 22 kHz (Hann 2048, 50 %), lisciata con σ = 3 e limitata a ±12 dB.
  - *Reti:* una CNN a tre strati 1-D con 16/32/32 canali e kernel 5, e un MLP di riferimento 3×256.
  - *Dati sintetici:* 156 730 curve con frequenze log-uniformi, guadagni uniformi al cubo fino a ±12 dB con segno casuale, Q uniforme 0,1–3 e rumore aggiunto.
  - *Perdite:* L1 sui parametri, poi L1 sulla risposta in dB tramite biquad differenziabili, con penalità di intervallo λ = 1.
  - *Risultati:* MAE 1,02 dB per la CNN rifinita su dati reali contro 1,35 dB dell'MLP rifinito su dati sintetici. La perdita spettrale migliora di 0,68 dB (MLP) e 0,75 dB (CNN), la rifinitura reale di altri 0,18–0,19 dB. In ascolto, 26 partecipanti interni preferiscono il processato quasi 2:1. Nessuna prova su strumenti mai visti, nessuna misura di tempo reale.

  — [PAPER] (pagina) [arXiv 2407.16691](https://arxiv.org/abs/2407.16691)
- **Nercessian (iZotope, DAFx 2020).** La rete per il matching di EQ parametrico si ottimizza in frequenza attraverso biquad differenziabili, perché la perdita sui parametri segue male l'uscita reale; batte un riferimento a rilassamento convesso. — [PAPER] (snippet) [scheda DAFx](https://dafx.de/paper-archive/details/lpNI_8szg2jo_eJO1RnKxw)
- **Steinmetz, Bryan, Reiss (DeepAFx-ST, 2022).**
  - *Addestramento auto-supervisionato:* catene di effetti con configurazioni casuali su LibriTTS (360 h, 24 kHz) e MTG-Jamendo (oltre 55 000 brani); ingresso e riferimento presi da metà opposte della stessa registrazione; divisione 90/5/5.
  - *Effetti:* PEQ a 6 bande come cascata di biquad, approssimata in frequenza con un FIR.
  - *Encoder:* EfficientNet-B2 su STFT 4096/2048 con |X|^0.3.
  - *Perdita:* STFT a più risoluzioni (finestre da 32 a 32 768) più 100 volte l'errore assoluto medio nel tempo.
  - *Generalizzazione:* PESQ 4,310 su LibriTTS, 4,222 su DAPS e 4,218 su VCTK, contro 3,765 dell'ingresso. A 44,1 kHz i metodi neurali peggiorano (cTCN da 3,402 a 3,168), mentre quelli DSP tengono. Su MUSDB18, fuori distribuzione, 3,396 contro 2,900.

  — [PAPER] (pagina, HTML completo) [arXiv 2207.08759](https://ar5iv.labs.arxiv.org/html/2207.08759)
- **Martínez Ramírez e Reiss.**
  - DAFx-18: una CNN impara l'equalizzazione come trasformazione basata sul contenuto, senza stimare una funzione di trasferimento. Esempi passa-alto, campana e shelving; codice in DL-AFx. — [PAPER] (snippet) [scheda DAFx](https://dafx.de/paper-archive/details/nBQy7u-y-TRD67IzjekyOA), [pagina del progetto](https://mchijmma.github.io/end-to-end-equalization)
  - Lavoro successivo sugli effetti non lineari: circa 600 000 parametri, frame da 1024 con hop 64, GPU, tempo reale come lavoro futuro. La variante con dropout generalizza meglio su altri strumenti ma è meno precisa su quello di addestramento. — [PAPER] (pagina, HTML completo) [arXiv 1810.06603](https://ar5iv.labs.arxiv.org/html/1810.06603)
- **Altri riferimenti.**
  - Un articolo AES del 2025 sulle risonanze basse in stanze piccole usa un modello basato su soglie psicoacustiche, addestrato su burst di rumore bianco modulati in ampiezza. — [PAPER] (snippet) [AES e-library](https://aes2.org/publications/elibrary-page/?id=23015)
  - Sonible: in pure:EQ le reti neurali generano una curva di filtro adatta alla traccia. — [OFFICIAL] (snippet) [Sonible](https://www.sonible.com/?p=449851)
  - In smart:EQ 4 lo smart:filter usa l'intelligenza artificiale con profili preimpostati. — [OFFICIAL, testo del produttore su pagina di rivenditore] (snippet) [Guitar Center](https://www.guitarcenter.com/SONIBLE/smartEQ4-1500000433945.gc)

### Inferences
- [INFERENCE] Non risulta pubblicato un rilevatore di risonanze **per banda** addestrato con verità nota: (B) sarebbe nuovo. Grachten usa una supervisione debole, una preferenza scalare. L'iniezione sintetica dà etichette dense, ma il divario con le risonanze vere va chiuso con prove su registrazioni reali (B3).
- [INFERENCE] Con pochi dati, descrittori più rete piccola valgono quanto l'end-to-end (Grachten). Il primo gradino di (B) è quindi una **pesatura appresa dei descrittori che il motore già calcola**: eccesso contro la regressione dei vicini escluso sé stesso, persistenza, profilo del brano.
- [INFERENCE] La perdita va calcolata sul **risultato** (eccesso o taglio in dB per banda), non su parametri intermedi: Native Instruments e Nercessian lo mostrano.
- [INFERENCE] Va provata la robustezza a 44,1, 48 e 96 kHz, con descrittori espressi in Hz o ERB e non in bin (DeepAFx-ST).
- [INFERENCE] Il rilevatore di Grachten (spettro meno spettro lisciato) è del tipo che `docs/decisions/patents.md` tiene fuori dal motore, per la somiglianza con la rivendicazione oeksound: non va ripreso come descrittore.

### Gaps
- I PDF di Nercessian 2020 e di Martínez Ramírez e Reiss 2018 non sono stati letti (server DAFx in timeout).
- Disponibilità e stato attuale di Sony Resonance EQ: sconosciuti.
- L'articolo AES 2025 non è stato letto.
- Non ho trovato lavori peer-reviewed su rilevatori di risonanze per banda addestrati e valutati su cantanti esclusi.

## B2. Modelli abbastanza piccoli per l'inferenza in tempo reale in C++ puro

### Takeaway
RNNoise è il precedente più vicino. Unisce descrittori DSP fatti a mano e una rete piccola che predice 22 guadagni di banda: 87 503 pesi, 17,5 MFLOPS per la rete, circa 1,3 % di un core Haswell per tutto l'algoritmo. GTCRN lavora in dominio ERB con 23,7k–48,2k parametri. Un MLP sotto i 30k pesi sui descrittori per banda ERB costerebbe circa 1–11 milioni di MAC al secondo, una quantità trascurabile. Il determinismo si ottiene con pesi statici, cicli a ordine fisso e nessuna allocazione.

### Cited Findings
- **RNNoise (Valin).**
  - *Segnale:* frame di 20 ms con hop di 10 ms a 48 kHz, finestra Vorbis; 22 bande tipo Bark, triangolari; guadagno di bin `r(k) = Σ_b w_b(k)·g_b`.
  - *Ingresso, 42 descrittori:* 22 BFCC; derivate prime e seconde dei primi 6; 6 coefficienti DCT della correlazione di pitch per banda; periodo di pitch; misura di non stazionarietà.
  - *Rete:* 4 strati nascosti, 215 unità in tutto (il più grande da 96), GRU, **87 503 pesi**. Uscita: 22 guadagni in [0, 1] più un rilevatore di voce.
  - *Perdita:* `(g^γ − ĝ^γ)²` con γ = 1/2; le bande con verità indefinita sono escluse.
  - *Dati:* circa 6 h di parlato e 4 h di rumore, mescolati in 140 h. Aumento dei dati: filtro del 2º ordine casuale con coefficienti uniformi in [−3/8, 3/8] su parlato e rumore, livelli variati, ricampionamento a 40–54 kHz.
  - *Lisciatura del guadagno:* λ = 0,6.
  - *Costi:* rete 175 000 FLOP per frame (17,5 MFLOPS), in tutto circa 40 MFLOPS. Circa 1,3 % di un core i7-4800MQ in C non vettorizzato, 14 % su Cortex-A53. I pesi a 8 bit non perdono qualità. Codice BSD.

  — [PAPER] (pagina, HTML completo) [arXiv 1709.08243](https://ar5iv.labs.arxiv.org/html/1709.08243)
- **GTCRN (ICASSP 2024).** 23,7k parametri e 39,6 MMAC/s secondo l'articolo; 48,2k parametri e 33,0 MMAC/s secondo il repository, che conta anche il banco ERB (non addestrabile). Banco ERB per ridurre la ridondanza, convoluzioni e RNN a gruppi. — [CODE] (snippet) [repository GTCRN](https://github.com/sherryyu33/gtcrn)
- La CNN di Native Instruments ha tre strati 1-D da 16/32/32 canali con kernel 5 su 256 bin logaritmici. — [PAPER] (pagina) [arXiv 2407.16691](https://arxiv.org/abs/2407.16691). La FFN di Grachten ha strati 500/250/250. — [PAPER] (pagina, HTML completo) [ar5iv 1807.08636](https://ar5iv.labs.arxiv.org/html/1807.08636)

### Inferences
- [INFERENCE] **Due candidati, con costi calcolati.**

  | Candidato | Struttura | Pesi | MAC per frame | MAC/s (H = 512 / H = 1024) |
  |---|---|---|---|---|
  | (a) MLP condiviso per banda | convoluzione 1-D lungo le bande ERB: 5 bande × 8 descrittori = 40 ingressi → 32 → 16 → 1 | 1 857 | 115 712 su 64 bande | 10,8 M / 5,4 M |
  | (b) MLP globale | 64 bande × 6 descrittori = 384 → 64 → 64 uscite | 28 800 | circa 28 800 | 2,7 M / 1,3 M |

  La rete di RNNoise costa 17,5 MFLOPS, circa 8,75 M MAC/s, e l'intero algoritmo stava nell'1,3 % di un core. Mi aspetto ben meno dell'1 % di un core, da misurare. Latenza aggiunta: nessuna, se si usano solo il frame corrente e quelli passati.
- [INFERENCE] **(a) prima di (b).** I pesi condivisi fra le bande trattano allo stesso modo una risonanza a qualunque frequenza (invarianza per traslazione sulla scala ERB). Questo riduce il rischio che la rete impari a memoria le frequenze delle risonanze di addestramento. La posizione di banda va aggiunta come ingresso solo se serve davvero.
- [INFERENCE] Uno strato ricorrente come quello di RNNoise supererebbe i 50k pesi e porterebbe stato da azzerare a ogni salto del transport. Il contesto passato si dà come ingresso: 3–5 frame di descrittori o medie lente già calcolate.
- [INFERENCE] **Determinismo e sicurezza in tempo reale.**
  - pesi in array `static constexpr float` generati dallo script Python di esportazione, con checksum;
  - buffer di lavoro di dimensione fissa allocati in preparazione, nessuna allocazione nel callback audio;
  - un solo thread, ordine di somma fisso, flush-to-zero e denormal-are-zero attivi;
  - funzioni di attivazione identiche in numpy e in C++ (ReLU o hard-sigmoid, senza trascendenti);
  - vettori di prova esportati da numpy con tolleranza ≤ 1e-5;
  - niente ottimizzazioni fast-math nell'unità di traduzione dell'inferenza.

  Non serve quantizzare: RNNoise regge gli 8 bit, e in float32 50k pesi occupano 200 KB.
- [INFERENCE] **Addestramento con soli numpy e scipy:** retropropagazione e Adam scritti a mano (MLP sotto 50k pesi), oppure L-BFGS di `scipy.optimize.minimize`. Il primo gradino è una regressione logistica o lineare sui descrittori: si interpreta bene e si può riscrivere come pesi delle regole attuali.

### Gaps
- Nessuna misura di CPU di un modello simile dentro SPECTRAIR.
- L'articolo GTCRN non è stato letto: le cifre vengono dal repository, via sintesi di ricerca.
- Non ho trovato fonti sul determinismo bit a bit fra compilatori diversi.

## B3. Addestrare con verità sintetica e valutare su cantanti esclusi

### Takeaway
Il metodo:
- si iniettano risonanze note in voci e strumenti puliti, con parametri casuali continui e con disturbi etichettati a zero (EQ larghi, livello, frequenza di campionamento);
- si etichetta per banda ERB solo l'eccesso iniettato, si divide per cantante, si addestra con una perdita sull'eccesso in dB che penalizza di più i falsi tagli.

Il modello si tiene solo se sui cantanti esclusi riduce l'eccesso residuo senza peggiorare il cambio collaterale, i falsi allarmi e la "trappola della tonica" rispetto alle regole, con intervalli di confidenza calcolati per cantante.

### Cited Findings
- **Generatore di Native Instruments:** frequenze log-uniformi, guadagni uniformi al cubo fino a ±12 dB, Q uniforme 0,1–3, rumore aggiunto, 156 730 curve. Perdita prima sui parametri, poi sulla risposta in dB con biquad differenziabili. Adam 1e-4, batch 128, 3 epoche per fase con learning rate ridotto di 10 volte a ogni epoca. Rifinitura su dati reali; test su 8 000 esempi reali tenuti fuori. — [PAPER] (pagina) [arXiv 2407.16691](https://arxiv.org/abs/2407.16691)
- **RNNoise:** filtri casuali del 2º ordine sia sul segnale sia sul rumore, livelli variati, ricampionamento a 40–54 kHz, bande senza verità escluse dalla perdita, esponente percettivo γ = 1/2. — [PAPER] (pagina, HTML completo) [ar5iv 1709.08243](https://ar5iv.labs.arxiv.org/html/1709.08243)
- **DeepAFx-ST:** metà diverse della stessa registrazione per ingresso e riferimento; segmenti con energia media ≤ 0,001 scartati; divisione 90/5/5; prove su altri dataset e a un'altra frequenza di campionamento, che penalizza le parti neurali. — [PAPER] (pagina, HTML completo) [ar5iv 2207.08759](https://ar5iv.labs.arxiv.org/html/2207.08759)
- **Grachten:** tolleranza della perdita fra i percentili 35 e 65; convalida incrociata a 5 parti ripetuta con 5 semi; ANOVA a misure ripetute con test di Tukey; d di Cohen. — [PAPER] (pagina, HTML completo) [ar5iv 1807.08636](https://ar5iv.labs.arxiv.org/html/1807.08636)
- **VocalSet:** 20 cantanti, circa 10,1 h di audio monofonico, tecniche standard ed estese su 5 vocali, licenza CC BY 4.0 secondo l'articolo ISMIR 2018. La ripartizione per genere è riportata in modo diverso: 9 uomini e 11 donne su Zenodo, 11 uomini e 9 donne nell'articolo. — [PAPER] (snippet) [articolo ISMIR 2018](https://ismir2018.ismir.net/doc/pdfs/114_Paper.pdf); [OFFICIAL] (snippet) [Zenodo](https://zenodo.org/records/1193957)
- **Martínez Ramírez e Reiss:** il dropout migliora la generalizzazione fra strumenti e riduce la precisione sullo strumento visto. — [PAPER] (pagina, HTML completo) [ar5iv 1810.06603](https://ar5iv.labs.arxiv.org/html/1810.06603)

### Inferences
- [INFERENCE] **Generatore proposto**, con parametri fissati nell'incarico e da verificare.
  - Numero di risonanze per estratto: da 0 a 3, con circa il 30 % di estratti senza risonanze come negativi.
  - Filtri: campane RBJ, più qualche risonatore a 2 poli e forme leggermente asimmetriche, per non insegnare una sola forma.
  - Frequenza centrale log-uniforme fra 80 Hz e 12 kHz, continua e non allineata alla griglia ERB. Q log-uniforme fra 4 e 20; guadagno fra +3 e +12 dB, uniforme in dB oppure al cubo per favorire quelli piccoli.
  - Comportamento nel tempo: 50 % statiche, 30 % in lenta deriva (±2–10 % in 1–4 s), 20 % legate alla nota, cioè attive solo quando un'armonica di f0 cade nella banda del filtro (problema 10).
  - Disturbi etichettati a zero: inclinazioni e shelving larghi (Q 0,3–1, ±6 dB, come in RNNoise), livello ±12 dB, frequenza di campionamento 44,1, 48 o 96 kHz.
- [INFERENCE] **Etichette.** Per banda e frame, l'eccesso iniettato è `20·log10|H_inj(f)|` nella banda. Le bande senza energia del segnale restano indefinite ed escluse dalla perdita, come in RNNoise. Le registrazioni "pulite" contengono già risonanze naturali (stanza, microfono, tratto vocale). Il bersaglio deve quindi essere **solo l'eccesso iniettato**: la rete impara anche a non segnalare formanti e parziali naturali, che è il comportamento voluto.
- [INFERENCE] **Negativi mirati ai difetti noti.**
  - Melodie con una nota che torna spesso: il caso peggiore attuale è −1,97 dB.
  - Note tenute: oggi la banda peggiore si sposta di circa 2 dB.
  - Abbastanza risonanze fra 100 e 700 Hz. A 300 Hz con Q = 16 la larghezza è di circa 19 Hz, meno di un bin a 23,44 Hz: lì servono i descrittori dell'analisi lunga da 8192 punti già usata in basso.
- [INFERENCE] **Perdita.** Huber o quadratica sull'eccesso compresso (γ = 1/2), con peso 2–3 volte maggiore sui falsi positivi, cioè sul cambio collaterale. In alternativa una tolleranza di ±0,5 dB tipo MSBE.
- [INFERENCE] **Divisione.** Per cantante (VocalSet: 5 parti da 4 cantanti), per esecutore o registrazione negli strumenti, per brano nei mix. L'arresto anticipato si decide su cantanti di addestramento; i cantanti di prova restano intoccati fino alla fine. L'ultima verifica si fa su voci reali nuove, fuori da VocalSet.
- [INFERENCE] **Scorciatoie da bloccare:**
  - una sola forma di filtro;
  - bordi netti della distribuzione di Q;
  - centri allineati alla griglia;
  - iniezione dopo la normalizzazione del livello, che diventa un indizio;
  - una sola frequenza di campionamento;
  - silenzi senza parziali etichettati come negativi;
  - identità del cantante, cioè le sue formanti: la divisione per cantante serve proprio a questo.
- [INFERENCE] **Metriche**, ciascuna con intervallo di confidenza al 95 % per bootstrap sui cantanti:
  - RE, eccesso residuo dopo l'elaborazione nelle bande iniettate (media e 95º percentile, dB);
  - CC, cambio collaterale fuori dalle bande iniettate (|ΔdB| medio);
  - FA, falsi tagli oltre 1 dB al minuto su audio pulito di cantanti esclusi;
  - TT, trappola della tonica: taglio peggiore sulla nota ricorrente;
  - T90, tempo al 90 % del taglio per le risonanze legate alla nota;
  - CPU e determinismo.

  **Regola d'adozione:** non peggiore su tutte le metriche, con un margine per esempio di 0,2 dB, e migliore su RE o TT. Altrimenti si scarta, come previsto.
- [INFERENCE] **Confronto equo.** Regole e modello si tarano sugli stessi cantanti di addestramento; le soglie delle regole si congelano prima della prova.

### Gaps
- Nessuna letteratura trovata sull'apprendimento per scorciatoie specifico per la rilevazione di risonanze.
- Non ho verificato le licenze di PTDB-TUG, NUS-48E e NSynth. Il campo licenza di Zenodo per VocalSet non compariva nei risultati.
- Nessuno studio trovato sul rumore d'etichetta dovuto alle risonanze naturali nelle registrazioni "pulite".

## B4. Brevetti su soppressione di risonanze appresa ed EQ automatico

### Takeaway
Non ho trovato brevetti che rivendichino la rilevazione o la soppressione neurale delle risonanze. Il più vicino è Sony US11069369B2: una rete dà i parametri di un profilo spettrale bersaglio e i guadagni sono bersaglio meno spettro di potenza (scadenza presunta 27/09/2038). Seguono diversi brevetti "modello addestrato → parametri del processore" (Yamaha, Acer, Adobe, Waves, iZotope) già elencati nella nota v0.3; restano valide anche le rivendicazioni oeksound sulla catena rilevazione-filtro.

Per restarne lontani, (B) deve essere solo uno **stimatore di evidenza per banda** che alimenta la legge di guadagno scritta a mano. Esclusi: spettro bersaglio, raccomandazione di impostazioni, classificatore del contenuto, addestramento su coppie prima/dopo di fonici.

### Cited Findings
- **US11069369B2** — "Method and electronic device", Sony Europa BV.
  - Inventore Emmanuel Deruty. Priorità 28/09/2017, deposito 27/09/2018, concessione 20/07/2021. Attivo, scadenza presunta 27/09/2038.
  - Una rete determina, dai valori dei descrittori di una finestra audio, i parametri di un modello. Il modello ha 4 parametri: due pendenze e due frequenze di taglio di un profilo a tre segmenti in log-log.
  - I guadagni sono `G = T − X_power`, poi `M = 10^(G/20)`. Finestra di 1 s con hop di 0,5 s, circa 20 bande; l'ambito è la "profile equalization", la parola "resonance" non compare.
  - Le rivendicazioni indipendenti non sono state lette per intero: la pagina mostrava solo frammenti.

  — [PATENT] (pagina) [US11069369B2](https://patents.google.com/patent/US11069369B2/en)
- **Già letti nella nota v0.3 e nelle decisioni**:
  - Waves [US11687314B2](https://patents.google.com/patent/US11687314B2/en): macchina addestrata su tracce prima e dopo un fonico, raccomandazione da un database;
  - Adobe [US11900902B2](https://patents.google.com/patent/US11900902B2/en): encoder profondo da audio a parametri di plug-in;
  - Yamaha [US12682874B2](https://patents.google.com/patent/US12682874B2/en) e Acer [US12413925B2](https://patents.google.com/patent/US12413925B2/en): modelli addestrati dai descrittori ai parametri del processore o del compressore;
  - iZotope [US10635389B2](https://patents.google.com/patent/US10635389B2/en): identificare la sorgente e derivarne le impostazioni;
  - iZotope [US9031243B2](https://patents.google.com/patent/US9031243B2/en): etichette che guidano eventi di controllo;
  - Dolby [US9621124B2](https://patents.google.com/patent/US9621124B2/en): un classificatore del tipo di audio guida l'equalizzatore;
  - Widex [US9992586B2](https://patents.google.com/patent/US9992586B2/en): modello delle preferenze dell'utente;
  - Soundtheory [US11158341B2](https://patents.google.com/patent/US11158341B2/en): filtro da funzioni di base con criterio di corrispondenza;
  - oeksound [US10587238B2](https://patents.google.com/patent/US10587238B2/en) e [FI131506B1](https://patents.google.com/patent/FI131506B1/en).

  — [PATENT] (nota v0.3)
- La ricerca di brevetti Sonible ha restituito solo prodotti. — (snippet) [Sound On Sound su pure:EQ](https://www.soundonsound.com/news/pureeq-plug-sonible). Una ricerca su "resonance suppression" più rete neurale ha restituito solo brevetti di soppressione del rumore o dell'eco, per esempio [US9640194B1](https://patents.google.com/patent/US9640194) (soppressione del rumore con maschera stimata da machine learning). — [PATENT] (snippet). In entrambi i casi l'assenza non è provata.

### Inferences
Regole proposte per (B), non un parere legale:
- [INFERENCE] **L'uscita di (B) è un'evidenza per banda.** Probabilità o eccesso in dB, letta dalla legge attuale (soglia, ginocchio, Max Reduction, protezioni). Mai uno spettro bersaglio (Sony), mai una curva da invertire o convolvere (oeksound), mai parametri visibili all'utente (Adobe, Yamaha, Acer, Waves).
- [INFERENCE] LEARN non deve usare (B) per proporre impostazioni senza un nuovo esame dei brevetti: Adobe, Waves, Yamaha, Acer e Shure (US12671941B2, nelle decisioni).
- [INFERENCE] **Nessun classificatore di contenuto** (voce, batteria) che cambi il comportamento dell'EQ: Dolby US9621124B2, iZotope US10635389B2 e US9031243B2.
- [INFERENCE] **Dati.** Iniezioni sintetiche su registrazioni pulite, non coppie prima/dopo di fonici (Waves) né preferenze dell'utente (Widex).
- [INFERENCE] **oeksound.** Una convoluzione appresa lungo le bande è, tecnicamente, un filtro lungo la frequenza. Va presentata e costruita come classificatore su descrittori "escluso sé stesso" (regola 2 delle decisioni), non come profilo da passa-alto da regolare e trasformare in filtro. La catena resta senza Hilbert, cepstro e convoluzione.
- [INFERENCE] **Arte nota utile:** Grachten et al. (arXiv luglio 2018, ISMIR 2019) e la demo Sony CSL del 2018, cioè "una rete decide quanto attenuare le risonanze". Da annotare in `docs/decisions/patents.md`.
- [INFERENCE] Da leggere per primi e per intero: Yamaha US12682874B2 e Acer US12413925B2, i più vicini come struttura a "pesatura appresa dei descrittori → parametro".

### Gaps
- Rivendicazioni complete di Yamaha, Acer e Adobe non rilette qui. Lo stato della famiglia europea di Sony (priorità EP 17193913.5) è ignoto.
- Nessuna ricerca su Espacenet o J-PlatPat. Brevetti di Sonible, Soundtheory o iZotope sugli "assistant" basati su machine learning: non trovati con un motore generale.
- Nessuna analisi di libertà di attuazione.

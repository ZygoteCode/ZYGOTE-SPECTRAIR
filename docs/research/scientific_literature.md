# ZYGOTE SPECTRAIR — Letteratura scientifica

> Documento M1 · 2026-12-20 · Sintesi ragionata di tre note di ricerca del progetto. **Non aggiunge fatti esterni**:
> ogni affermazione viene da una delle note e ne conserva l'etichetta di evidenza e il link (DOI/URL).
> Marcatori usati in questo documento:
> **[CALCOLATO]** = aritmetica fatta a partire da formule citate (nelle note o qui, sempre dichiarato);
> **[INFERENZA]** = ragionamento di progetto, non risultato pubblicato;
> **[STIMA]** = conto a tavolino di latenza o CPU, non una misura.

## 1. Nota di metodo

### 1.1 Fonti e perimetro
| Sigla | File (cartella `research_notes/Risonanze spettrali e aria armonica/`) | Contenuto usato |
|---|---|---|
| N1 | [scientific_spectral_processing.md](<research_notes/Risonanze spettrali e aria armonica/scientific_spectral_processing.md>) | opere W1–W24, esperimenti E1–E10 (circa 40 ricerche) |
| N2 | [psychoacoustics.md](<research_notes/Risonanze spettrali e aria armonica/psychoacoustics.md>) | Q1–Q6, raccomandazioni R1–R14 (circa 35 ricerche) |
| N3 | [air_exciters.md](<research_notes/Risonanze spettrali e aria armonica/air_exciters.md>) | **solo la sezione Q5** (BWE, aliasing, ADAA, percezione della distorsione, aria nella voce) |

Identificativi: le opere di N1 mantengono gli ID **W1–W24**; a quelle di N2 e N3 questo documento assegna **P1–P25**
(psicoacustica) e **X1–X10** (elaborazione non lineare e aria). Gli esperimenti **E1–E10** sono quelli di N1 (non
coincidono con gli esperimenti "E01–E02" citati in [docs/decisions/patents.md](../decisions/patents.md)); i test
**R1–R14** sono quelli di N2; **NL1–NL4** sono proposte di questo documento ricavate dalle inferenze di N3-Q5.

### 1.2 Etichette di evidenza e livello di lettura
Le etichette sono quelle delle note: [PEER-REVIEWED], [CONFERENCE], [PREPRINT], [THESIS], [BOOK], [STANDARD],
[SECONDARY] (N2), [PAPER] e [REVIEW] (N3), [FORUM], [PATENT] (fonte non scientifica, solo per consapevolezza IP).
Il livello di lettura è indicato con: **TC** testo completo letto · **AB** solo abstract o record · **SR** solo
sintesi o estratto di un motore di ricerca (confidenza minima) · **CIT** solo citazione in una bibliografia altrui.

Il livello di lettura di ogni opera è indicato nell'intestazione della sua scheda (§2) e nella bibliografia (§5). In sintesi:
- **TC:** W2, W3, W5, W7, W8, W11 (Torcoli), W13 (pagina OLA), W16 (RNNoise), W22 (parte sliCQ); P1, P3 (alcune equazioni
  non estraibili), P4, P5, P18, P21; X9.
- **AB:** W1, W4, W15, P2, P9; **AB tramite SR:** W9, W14, W17, W20, W21, W23.
- **SR o solo citazione:** W6 (tramite Cappé), W10, W12, W18 (solo programma del convegno), W19, W24; P7, P8, P10,
  P11 (solo tramite articoli che lo citano), P12, P13, P15, P16, P17, P19, P20, P22–P25; X7, X8, X10.
- **Altro:** X6 (PDF open access, di cui N3 riporta setup e risultati) e X2, X4 (pagina d'archivio o PDF citati):
  livello non dichiarato in N3; X3 solo record (testo HTTP 403);
  X1 metadati e indice; X5 tutorial (livello non dichiarato); P6 pagina Wikipedia (SECONDARY); P14 pagina
  MathWorks letta.

### 1.3 Elementi non verificati (da non usare come fatti finché non controllati)
1. **Allen & Rabiner (1977)** e **Crochiere (1980)** su analisi-sintesi STFT e weighted overlap-add: **non trovati**
   (una ricerca, nessun risultato). Nota di coerenza: [docs/decisions/patents.md](../decisions/patents.md) cita
   "WOLA, Allen & Rabiner 1977"; la citazione va verificata prima di restare nel documento.
2. **Lukin & Todd (2007)**: forma della patch, misura di somiglianza, pesi, causalità e CPU del filtro 2-D sono
   **ignoti** (testo a pagamento).
3. **Haulick et al. (1997)**: modello di mascheramento e soglie di banda/durata non consultati.
4. **Grachten et al. (2019)**: tipo e larghezza del kernel di smussatura, dimensione della DFT e dominio della
   differenza (lineare o dB) non dichiarati nell'articolo.
5. Originali di **Ephraim & Malah** e di **Uemura et al. (2008)** non letti; DOI dei lavori 1984/1985 non verificati.
6. Testi completi di **Bitzer & LeBoeuf (2009)** e **Dewey & Wakefield (2015)** non accessibili.
7. **Röbel & Rodet (2005)**: iterazione esatta del true envelope, soglia di arresto e regola dell'ordine cepstrale
   non verificate.
8. **Toole & Olive (1988)**: soglie di udibilità in funzione di Q, frequenza e programma **non lette**. L'affermazione
   ricorrente "risonanze larghe più udibili con segnali stazionari, strette con transitori e riverbero" è
   **non verificata**. Non lette neppure le soglie numeriche di Bücklein (1981) né la fonte primaria di Olive et al. (1997).
9. Funzione di spreading di **Schroeder et al. (1979)** (quale pendenza su quale lato), correzioni di **Traunmüller**,
   attribuzione della formula arctan a **Zwicker & Terhardt (1980)**, struttura della pesatura di **Aures (1985)**.
10. Studio di base dei criteri 8 dB / 9 dB di ECMA-418-1 (Reference [12]); testi ANSI/ASA S1.13 ed ECMA-74 Annex D;
    ISO 7029:2017; i manuali di Fastl & Zwicker e di Moore.
11. Unità dei "≈ 40 Mflops" di RNNoise (per frame o per secondo) e sede di pubblicazione di RNNoise.
12. **Cappé (1994)** scrive ≈ 15 dB come soglia di reazione per α = 0,98; il calcolo diretto dà ≈ 17 dB (vedi §2.2).
13. **Bilbao et al. (2017)**: ritardo di mezzo campione e attenuazione dell'ADAA sono **derivati** in N3, non citati.
14. Capitolo HF di **Larsen & Aarts**; attribuzione dei singoli risultati ai seguiti di **Monson**; soglie
    Gm < 1 / Gm < 3 di **Geddes** (da un caricamento non verificato).
15. Latenza in ms di sliCQ (l'articolo dice solo "bounded delay"); autori di DAFx25 paper 81 e arXiv:2407.16691.
16. Stato legale di tutti i brevetti citati (§4).

Lacune strutturali dichiarate dalle note: nessuno studio quantifica il musical noise nei resonance suppressor o nei
dynamic EQ; nessun benchmark accademico né protocollo d'ascolto per processori tipo soothe; nessuna metrica
validata di "harshness" per musica o voce; nessuna misura di udibilità delle risonanze in mix completi.

## 2. Opere per tema

Schema di ogni scheda: **Problema** · **Modello** (equazioni solo dove le note le riportano) · **Limiti** ·
**Tempo reale** (latenza e costo come stimati nelle note, a 48 kHz per canale salvo indicazione) · **Esperimento**.

### 2.1 Ricostruzione STFT e time aliasing

**[W13] J. O. Smith, *Spectral Audio Signal Processing*, CCRMA** — [BOOK], pagina OLA letta — [link](https://ccrma.stanford.edu/~jos/sasp/Overlap_Add_OLA_STFT_Processing.html)
- *Problema:* condizioni perché la modifica dello spettro frame per frame dia un filtraggio corretto.
- *Modello:* la finestra deve sommare a una costante al passo $R$ (COLA): $\sum_m w(n-mR)=\text{cost.}$; allora la STFT
  inversa è la somma dei frame antitrasformati. Moltiplicare lo spettro di ogni frame per $H_m$ dà un filtro tempo-variante:
  ogni frame d'uscita è $x_m$ convoluto con $h_m$ e l'uscita è la somma dei frame filtrati. "I frame devono sovrapporsi",
  e la densità di campionamento spettrale va aumentata (zero-padding) quando si modifica lo spettro.
- *Limiti:* condizione necessaria, non sufficiente contro gli artefatti di guadagni con molto dettaglio spettrale.
- *Tempo reale:* base di ogni modo STFT del motore.
- *Esperimento:* E2 (sotto).

**Evidenza sul time aliasing da convoluzione circolare** — [PATENT] (SR) + conferme peer-reviewed — [US6175602](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6175602), [US6459914](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6459914), [US7359838](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/7359838), [US8045719](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8045719)
- *Problema:* la moltiplicazione bin per bin equivale a una convoluzione circolare,
  $Y_m(k)=H_m(k)X_m(k)\;\Leftrightarrow\;y_m = x_m \circledast_N h_m$; un guadagno a fase zero stimato su un blocco
  intero ha una risposta impulsiva non causale lunga quanto il blocco, che si ripiega nel frame (time aliasing).
- *Rimedi (solo letteratura brevettuale, SR):* limitare il supporto temporale del guadagno (il che lo smussa),
  interpolare un guadagno di lunghezza $N$ da uno più corto $M<N$, overlap del 75 %, finestre ben rastremate
  ("aliasing … usually inaudible" con finestre sufficientemente rastremate). Nessun confronto peer-reviewed trovato.
- *Conferme peer-reviewed che il problema esiste:* Gustafsson et al. 2001 impongono un filtraggio "truly linear"
  ([W9]); Holighaus et al. 2013 avvertono che "blocking effects and time-aliasing may appear when coefficients are
  modified" ([W22]); Yu et al. 2008 documentano il pre-echo dei blocchi lunghi ([W2]); Cappé 1994 nota che un overlap
  maggiore accorcia il ritardo della smussatura ricorsiva ([W7]).
- *Tempo reale [INFERENZA di N1]:* un guadagno il cui log-modulo contiene solo i primi $Q$ coefficienti cepstrali ha
  una risposta impulsiva corrispondentemente corta; guadagni interpolati da bande, liftering cepstrale e larghezza
  minima dei notch la limitano. Regola da verificare: zero-padding almeno pari alla lunghezza della risposta del
  guadagno, oppure dettaglio del guadagno limitato perché la risposta stia nel padding.
- *Esperimento E2 (N1):* notch gaussiani statici e tempo-varianti larghi da 1 bin a 1/3 d'ottava, profondi 6/12/18 dB,
  con $N=2048$, hop $N/4$, con e senza zero-padding 2×, su impulsi e treni di click. Metriche: energia prima
  dell'impulso (pre-echo, dB rispetto al picco) e dopo la coda attesa del filtro. Esito: larghezza minima del notch /
  padding che dà pre-echo < −60 dB.

**[W9] Gustafsson, Nordholm & Claesson 2001** — [PEER-REVIEWED] (AB tramite SR) — [record](https://bvbvf1.bib-bvb.de/vufind/PrimoRecord/cdi_proquest_miscellaneous_28621409)
- *Problema / modello (verbale):* filtro di guadagno reso causale, con convoluzione dell'FFT che produce un filtraggio
  realmente lineare; media adattiva del guadagno guidata da una misura di discrepanza spettrale (rumore medio contro
  spettro corrente), che ne riduce la varianza; ≈ 10 dB di riduzione del rumore per SNR d'ingresso da −6 a 16 dB.
- *Limiti:* riduzione del rumore vocale; dettagli solo dall'abstract. Brevetti collegati in §4.
- *Tempo reale [INFERENZA di N1]:* problema ingegneristico risolto; il costo è una FFT più lunga (zero-padding) o un
  vincolo sulla risposta impulsiva del guadagno.
- *Esperimento:* E2.

**[W14] Griffin & Lim 1984** — [PEER-REVIEWED] (AB tramite SR) — [DOI 10.1109/TASSP.1984.1164317](https://ieeexplore.ieee.org/abstract/document/1164317)
- *Problema / modello (verbale):* stima ai minimi quadrati di un segnale la cui STFT approssima meglio una STFT
  modificata (anche non valida); la versione iterativa sul solo modulo riduce a ogni iterazione l'errore quadratico
  sul modulo; costo dominato dalle DFT; "appears to be real-time implementable". Variante più veloce: Perraudin,
  Balazs & Søndergaard (2013).
- *Tempo reale [INFERENZA di N1]:* non serve nel percorso principale (si conserva la fase d'ingresso); utile solo se un
  percorso di "air reconstruction" sintetizzasse componenti nuove dal solo modulo.

### 2.2 Musical noise e smussatura del guadagno

Sintesi di N1: il musical noise è l'effetto udibile di valori anomali del guadagno isolati, brevi e a banda stretta
nella mappa tempo-frequenza. Quattro rimedi provati, tutti senza latenza aggiunta: smussatura ricorsiva non lineare
(decision-directed), floor del guadagno, smussatura in un dominio che separa inviluppo e struttura fine (cepstrale o a
bande interpolate), medie di vicinato o a blocchi.

**[W6] Ephraim & Malah 1984/1985 e [W7] Cappé 1994** — [PEER-REVIEWED]; Cappé TC, Ephraim-Malah tramite Cappé — [Cappé, PDF auto-archiviato](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf), DOI 10.1109/89.279283
- *Problema:* nelle regioni di solo rumore i moduli del periodogramma fluttuano; dopo l'attenuazione i massimi
  superstiti diventano "randomly spaced spectral peaks", sinusoidi di frequenza casuale che compaiono e spariscono.
- *Modello (guadagno come riscritto da Cappé):*
  $$G=\frac{\sqrt{\pi}}{2}\sqrt{\frac{1}{1+R_{post}}\cdot\frac{R_{prio}}{1+R_{prio}}}\;M\!\left[(1+R_{post})\frac{R_{prio}}{1+R_{prio}}\right],\qquad M[\theta]=e^{-\theta/2}\left[(1+\theta)I_0(\tfrac{\theta}{2})+\theta I_1(\tfrac{\theta}{2})\right]$$
  con $R_{post}=|X|^2/v-1$ (definizione di Cappé, leggermente diversa dall'originale) e stima decision-directed
  $$R_{prio}(p)=(1-\alpha)\,P[R_{post}(p)]+\alpha\,\frac{|G(p-1)X(p-1)|^2}{v},\qquad P[x]=\max(x,0),\ \alpha\approx0{,}98.$$
- *Meccanismi:* con $R_{post}$ vicino o sotto 0 dB, $R_{prio}$ è "a highly smoothed version" di $R_{post}$; con
  $R_{post}\gg0$ dB lo segue con un frame di ritardo (protegge i segnali non stazionari). Con $R_{prio}$ basso, i valori
  alti di $R_{post}$ ricevono più attenuazione ("protection from local overtaking"). Funziona con guadagno EMSR o
  Wiener nel loop, non con la power subtraction (attenuazione troppo piccola, circa −3 dB, vicino a 0 dB di SNR).
- *Compromesso su α:* una componente che appare di colpo riceve guadagno quasi unitario subito solo se il suo SNR supera
  $1/(1-\alpha)$; Cappé indica ≈ 15 dB per α = 0,98, mentre $1/(1-0{,}98)=50$ dà ≈ 17 dB **[CALCOLATO in N1]**.
  α = 0,998 abbassa la media di $R_{prio}$ da ≈ −15 a ≈ −25 dB ma modifica udibilmente i transitori; overlap ≥ 2/3
  talvolta preferiti al 50 % per accorciare il ritardo. Floor $R_{prio}\ge R_{min}$: con α = 0,98 basta
  $R_{min}\approx-15$ dB; $1/R_{min}$ approssima la riduzione media della potenza del rumore.
- *Limiti:* richiede la varianza del rumore $v$; con α molto alto (0,998) i transitori cambiano udibilmente; una
  componente nuova con SNR sotto ≈ $1/(1-\alpha)$ non riceve subito guadagno unitario.
- *Tempo reale [INFERENZA di N1]:* il dispositivo anti-flicker provato più economico (una moltiplicazione-somma per bin,
  latenza nulla). In SPECTRAIR: rapporto di eccesso per bin $E=|X|^2/R_{ref}$ ($R_{ref}$ = inviluppo di riferimento
  liscio) al posto di $R_{post}$, con un $E_{prio}$ decision-directed che guida il guadagno. Soglia di cattura entro un
  hop: α = 0,9 → 10 dB, 0,95 → 13 dB, 0,98 → 17 dB **[CALCOLATO in N1]**. α probabilmente dipendente da livello/eccesso
  (tipo attack/release), da verificare.
- *Esperimenti:* E1 e E3 (sotto).

**[W3] Lu & Loizou 2008 (parte di stima)** — vedi la scheda completa in §2.3. Risultato trasferibile secondo N1: la
variante senza smussatura ("GAi") è la peggiore, "suggesting that the smoothing of γ and ξ is necessary".

**[W8] Breithaupt, Gerkmann & Martin 2007** — [PEER-REVIEWED] (TC) — [PDF](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf), DOI 10.1109/LSP.2007.906208
- *Problema:* i picchi di guadagno che causano musical noise sono "spectrally narrow" e molto più brevi delle strutture
  salienti del parlato; nel cepstrum del guadagno inviluppo (basse quefrency), pitch (uno o due coefficienti) e outlier
  (resto delle alte quefrency) sono separati.
- *Modello:*
  $$G^{cep}(k',l)=\mathrm{IDFT}\{\log G(k,l)\},\qquad G^{cep}_{s}(k',l)=\beta\,G^{cep}_{s}(k',l-1)+(1-\beta)\,G^{cep}(k',l)\quad k'\in\{k'_{low},\dots,D-1\}\setminus K'$$
  $$G_{s}(k,l)=\exp\big(\mathrm{DFT}\{G^{cep}_{s}(k',l)\}\big),\qquad G_s\le1$$
  con β = 0,8; β_pitch = 0,4 su $K'$ (quefrency del pitch ± 1 bin, ricerca 70–500 Hz, cioè k′ = 16…114 a 8 kHz, solo
  con VAD attivo); nessuna smussatura per $k'<k'_{low}=4$. Il logaritmo "non è essenziale" ma riduce molto il noise shaping.
- *Risultati:* fs = 8 kHz, DFT 256, overlap 50 %, Hann periodica; decision-directed α = 0,94 (contro 0,97 del
  riferimento), ξ_min = 0,2. Molti meno outlier ("Even for α = 0.92, no musical noise is perceivable in Gaussian
  noise"). Test con 12 non esperti: babble, fondo 68 % contro 5 % e giudizio globale 75 % contro 7 %; rumore rosa,
  globale 50 % contro 22 %; 7 esperti "clearly favored". Effetto collaterale: con β = 0,8 lieve noise shaping (finali
  di parola "slightly reverberant") in rumore bianco/rosa, assente con β = 0,7.
- *Limiti:* parlato a 8 kHz, protezione del pitch legata a un VAD; brevetto sulla compensazione del bias (§4).
- *Tempo reale [STIMA di N1]:* una coppia di FFT reali in più per frame (circa il doppio del carico FFT, comunque
  ≪ 1 % di un core a 48 kHz), latenza nulla. È lo strumento più trasferibile per smussare in frequenza senza
  cancellare strutture strette e persistenti; un analogo della protezione del pitch potrebbe proteggere i pettini armonici.
  **[INFERENZA]** Per coerenza con la regola 1 di [patents.md](../decisions/patents.md), la versione SPECTRAIR deve
  restare una maschera reale a fase zero (nessuna costruzione a fase minima dal cepstrum).
- *Esperimento E1 (N1), confronto delle smussature:* guadagno grezzo per bin, decision-directed (α = 0,9/0,95/0,98),
  cepstrale (β = 0,7/0,8; k′_low = 2/4/8), interpolazione da bande (24/48/96 bande ERB), NLM 2-D causale. Stimoli:
  rumore rosa con picco risonante +12 dB in lento glissando; stem di voce, chitarra e mix. Metriche: Δkurt^PI
  ingresso→uscita, varianza del guadagno tra frame, tasso di flicker (% di bin con |ΔG| > 3 dB per hop), riduzione al
  picco vero (dB), CPU per blocco. Criterio: riduzione obiettivo raggiunta con flicker e Δkurt^PI minimi.

**[W10] Altri rimedi classici** — CIT — [lista di Breithaupt et al.](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf); [lista di Yu et al.](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Goh, Tan & Tan 1998 (ricerca e rimozione dei picchi spettrali); Linhard & Haulick 1999 (curve di guadagno ricorsive
  parametriche); Malah, Cox & Accardi 1999 (incertezza di presenza del parlato); Cohen 2004 (stimatore a priori non
  causale); Matz & Hlawatsch 2000 e Matz, Hlawatsch & Raidl 2001 (smussatura TF rettangolare, finestra adattiva);
  Wolfe & Godsill 2001 (alternative semplici alla regola Ephraim-Malah). Contenuti non letti.
- *Tempo reale [INFERENZA di N1]:* la stima non causale di Cohen non è utilizzabile nel percorso in tempo reale.

**[W11] Misure di musical noise basate sulla kurtosis** — [CONFERENCE]; Torcoli TC (HTML), Uemura et al. SR — [Torcoli, arXiv:2105.13079](https://arxiv.org/html/2105.13079v1); [Uemura et al., IWAENC 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf)
- *Problema:* una misura oggettiva economica del musical noise.
- *Modello:* baseline $\Delta\psi=\ln(\Psi_{N_{out}}/\Psi_{N_{in}})$ con $\Psi=\mu_4/\mu_2^2$ (Uemura, basata su modello) e
  $\Delta\mathrm{kurt}=\ln(\mathrm{kurt}_{N_{out}}/\mathrm{kurt}_{N_{in}})$ (kurtosis per frame lungo i bin, media sui
  frame). Proposta $\Delta\mathrm{kurt}^{PI}$: potenza in dBA limitata e traslata con soglia $P_{dBA}-20$ dB, tre bande
  (50–750 Hz, 0,75–6 kHz, 6–16 kHz), |ln rapporto| per banda e frame limitato a 0,5, scelta della banda con la massima
  somma pesata per energia, pooling temporale pesato per energia.
- *Risultati:* |r| = 0,95 e |τ| = 0,81 su un test d'ascolto di audio coding (≈ APS, r = 0,95); |r| = 0,71 su un test
  di separazione; baseline con correlazione "low to no". Costo ≈ 0,1 s contro ≈ 20 s (APS/PEASS) per 5 s di audio in MATLAB.
- *Limiti:* validata su coding e separazione, non sulla soppressione di risonanze.
- *Tempo reale [INFERENZA di N1]:* metrica offline, abbastanza economica da girare a ogni build in CI come regressione
  per artefatti "acquosi"; la sua validità per SPECTRAIR va a sua volta verificata (E1, E6).

### 2.3 Metodi di denoising: block thresholding, sottrazione spettrale geometrica, soppressione psicoacustica del residuo

**[W2] Yu, Mallat & Bacry 2008, "Audio Denoising by Time-Frequency Block Thresholding"** — [PEER-REVIEWED] (TC) — [PDF](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf), DOI 10.1109/TSP.2007.912893
- *Problema:* gli stimatori "diagonali" (guadagno di ogni coefficiente calcolato solo da quel coefficiente) lasciano
  coefficienti isolati con guadagno vicino a 1, uditi come musical noise; i non diagonali dipendono da parametri fissati empiricamente.
- *Modello:* STFT come tight frame (sqrt-Hann, hop $K/2$, ridondanza $A=2$), $\hat f[n]=\frac1A\sum_{l,k}a[l,k]\,Y[l,k]\,g_{l,k}[n]$;
  oracolo $a=1-\frac{1}{\xi+1}$ con $\xi=|F|^2/\sigma^2$; un guadagno per blocco TF $B_i$:
  $$a_i=\Big(1-\frac{\lambda}{\hat\xi_i+1}\Big)_+,\qquad \hat\xi_i=\frac{\overline{|Y|^2}_{B_i}}{\overline{\sigma^2}_{B_i}}-1 .$$
  λ è scelto perché la probabilità di conservare rumore puro sia δ = 0,1 % ("musical noise is hardly perceptible");
  blocchi di 4, 8, 16, 32, 64, 128 coefficienti → λ = 4,7; 3,5; 2,5; 2,0; 1,8; 1,5. Adattività: 15 forme L×W
  (L ∈ {8, 4, 2} frame, W ∈ {16, 8, 4, 2, 1} bin) in macroblocchi 8×16, scelte minimizzando SURE; secondo passaggio
  Wiener $\tilde a=|\hat F|^2/(|\hat F|^2+\sigma^2)$ (≈ +0,2 dB) con floor $\tilde a_M=\max(\tilde a,a_0)$.
- *Risultati:* finestre 50 ms (musica, 11 kHz) e 20 ms (parlato, 16 kHz); +0,9/+0,8 dB di SNR su MMSE-LSA; 200
  ascoltatori preferiscono il block thresholding per la musica; la power subtraction ottiene < 4 % dei primi posti.
  Blocchi lunghi fissi danno pre-echo e attacchi smorzati; quelli adattivi si accorciano sugli onset e diventano
  stretti-orizzontali sulle armoniche (8×1 frequente sull'oboe, 2×16 sul parlato).
- *Limiti:* varianza del rumore nota; SURE presuppone rumore gaussiano; blocchi fino a 8 frame (non causali).
- *Tempo reale [STIMA di N1]:* blocchi solo in frequenza (L = 1) senza latenza, O(1) per bin con somme correnti; blocchi
  estesi nel tempo richiedono (L−1) hop di look-ahead (L = 8, hop 512 → ≈ 75 ms), accettabili solo in un modo "HQ
  render". SURE e la tabella di λ non si trasferiscono alla soppressione di risonanze; il principio "un guadagno per
  blocco TF adattivo scelto da un criterio di rischio" sì.
- *Esperimento E9 (N1):* guadagni a blocchi causali W ∈ {1, 2, 4, 8} bin × L ∈ {1, 2, 4} frame passati; metriche di E1
  più l'appiattimento spettrale dell'uscita (variazione di flatness e del bilancio tonale/rumore) per verificare che
  il carattere sia preservato.

**[W3] Lu & Loizou 2008, "A geometric approach to spectral subtraction"** — [PEER-REVIEWED] (TC) — [PDF](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf), DOI 10.1016/j.specom.2008.01.003
- *Problema:* la power subtraction produce musical noise e assume nullo il termine incrociato, falso su frame di 20–30 ms.
- *Modello:* $|Y|^2=|X|^2+|D|^2+2|X||D|\cos(\theta_X-\theta_D)$; errore relativo
  $\varepsilon=\big|\frac{2\sqrt{\xi}\,c_{XD}}{1+\xi+2\sqrt{\xi}\,c_{XD}}\big|$, massimo vicino a ξ = 1 (0 dB); guadagno esatto
  $$H_{GA}(\xi,\gamma)=\sqrt{\frac{1-(\gamma+1-\xi)^2/(4\gamma)}{1-(\gamma-1-\xi)^2/(4\xi)}} .$$
  Stima (la parte che toglie il musical noise):
  $\hat\xi(\lambda,k)=\alpha\big(\hat a_X(\lambda-1,k)/\hat a_D(\lambda-1,k)\big)^2+(1-\alpha)\big(\sqrt{\hat\gamma(\lambda,k)}-1\big)^2$, α = 0,98;
  $\hat\gamma_{GA}(\lambda,k)=\beta\,\hat\gamma_{GA}(\lambda-1,k)+(1-\beta)\min(\hat\gamma_I(\lambda,k),20)$, β = 0,6; ξ̂ ≥ −26 dB; guadagno ≤ 1;
  Hamming 20 ms, overlap 50 %, minimum statistics.
- *Risultati:* GA meglio della sottrazione spettrale in PESQ in tutte le condizioni (p < 0,05); MMSE-STSA meglio di GA
  nella maggior parte delle condizioni; la variante non smussata la peggiore; all'ascolto informale nessun musical
  noise udibile. Costo: "only a few multiply and add operations".
- *Limiti:* parlato a 8 kHz (NOIZEUS), metriche vocali (PESQ, LLR), serve una stima della PSD del rumore.
- *Tempo reale [INFERENZA di N1]:* guadagno in forma chiusa, pochi FLOP per bin. Il risultato trasferibile non è la
  regola geometrica ma l'evidenza che grandezze a posteriori non smussate causano musical noise: in SPECTRAIR
  l'"eccesso sull'inviluppo di riferimento" fa la parte di γ e va smussato alla maniera decision-directed.
- *Esperimento:* braccio "eccesso grezzo contro eccesso smussato" di E1.

**[W4] Haulick, Linhard & Schrogmeier 1997, "Residual noise suppression using psychoacoustic criteria"** — [CONFERENCE] (AB) — [ISCA](https://www.isca-archive.org/eurospeech_1997/haulick97_eurospeech.html), DOI 10.21437/Eurospeech.1997-389
- *Problema / modello (verbale):* post-processore della sottrazione spettrale; la soglia di mascheramento si calcola
  prima e dopo la sottrazione; le componenti udibili in uscita ma non in ingresso sono candidate al musical noise e
  vengono trattate in base a banda e durata. Dichiarato: musical noise inudibile e distorsione del parlato non
  avvertita intorno a 0 dB di SNR. Nessuna equazione disponibile.
- *Correlati:* Tsoukalas, Mourjopoulos & Kokkinakis 1997 (soppressione dello spettro di rumore udibile; intelligibilità
  fino a +40 % con parametri noti; AB tramite SR, [DOI 10.1109/89.641296](https://search.isc.ac/inventory/49/1398694.htm));
  Virag 1999 e Hu & Loizou 2004 (CIT); Nsabimana et al. EUSIPCO 2009, JAES 2017 con mascheramento temporale, tesi di
  Thiemann 2001, Gustafsson et al. 1998 (SR).
- *Tempo reale [INFERENZA di N1]:* una soglia di mascheramento per frame su decine di bande Bark/ERB costa poco; il test
  "udibile solo dopo l'elaborazione" può fare da guardia agli artefatti e da metrica diagnostica offline.
- *Esperimento E6 (N1):* soglie di mascheramento di ingresso e uscita per frame; conteggio delle componenti udibili solo
  dopo l'elaborazione per ciascuna smussatura di E1; correlazione con i giudizi d'ascolto sugli artefatti.

**[W1] Lukin & Todd 2007 e [W12] NLM su spettrogrammi** — [CONFERENCE] (AB) / SR — [AES 14226](https://www.aes.org/e-lib/browse.cfm?elib=14226); [UCLA CAM 08-56](https://ww3.math.ucla.edu/camreport/cam08-56.pdf); [Galiano & Velasco](https://arxiv.org/pdf/1311.3269)
- *Problema / modello (verbale):* filtro 2-D tempo×frequenza adattato dal Non-Local Means per immagini, che riduce il
  musical noise senza gli "eco di rumore" della smussatura temporale. Il laboratorio MSU descrive il musical noise come
  "a series of random energy bursts on a time-frequency plane". Dettagli del filtro ignoti (§1.3).
- *Limiti:* nessuna valutazione pubblicata dell'NLM su patch di spettrogramma musicale (N1); Galiano & Velasco
  testano segnali sintetici e biomedici; FFmpeg `anlmdn` lavora nel dominio del tempo.
- *Tempo reale [STIMA di N1]:* costo O(bin × finestra di ricerca × patch) per frame; versione causale (solo frame passati)
  senza latenza: ≈ 50 M op/s per canale a piena risoluzione (1025 bin, hop 512, patch 3×3, ricerca 4×15), 6–8 volte
  meno su una mappa di guadagno a 128 bande. Uso: smussare la *mappa dei guadagni*, non lo spettro audio.
- *Esperimento:* braccio "NLM 2-D causale" di E1 (lavoro originale per SPECTRAIR).

### 2.4 Rilevazione delle risonanze

**[W5] Grachten, Deruty & Tanguy 2019, "Auto-adaptive Resonance Equalization using Dilated Residual Networks"** — [CONFERENCE] + [PREPRINT] (TC) — [arXiv:1807.08636](https://arxiv.org/pdf/1807.08636); [ISMIR](http://archives.ismir.net/ismir2019/paper/000048.pdf)
- *Problema:* attenuare in automatico le frequenze "substantially louder than their neighbors"; la parte difficile è la
  quantità: troppa attenuazione "may unmask noise" o appiattisce lo spettro fino a "garbling the original audio".
- *Modello (verbale; notazione nostra):* spettro di potenza DFT → pesatura con curva isofonica ISO 226:2003 a 80 phon
  → 400 bande logaritmiche → smussatura → risonanza = differenza positiva elemento per elemento
  $r(b)=\max\big(0,\,S_w(b)-\bar S_w(b)\big)$ (dominio lineare o dB non dichiarato) → negata e scalata da un fattore
  utente in [0, 1] → riportata in scala lineare e interpolata sui bin → fattori per bin in [0, 1] moltiplicati sullo
  spettro di potenza → DFT inversa. Finestre di 0,5 s sovrapposte.
- *Risultati:* 15 ingegneri professionisti, 150 estratti non masterizzati (media 46 s), allineati EBU R128, ascolto a
  80 dBC, fattore 0–1 in 17 passi: mediana delle mediane per soggetto 0,188, correlazioni tra soggetti da deboli a
  moderate. Predizione: rete su 679 statistiche Essentia (FFN) contro rete residua dilatata su audio grezzo (DRN); MSBE
  medio baseline 0,237, FFN 0,159, DRN 0,154 (ANOVA F(2,72) = 6,55, p = 0,002; d di Cohen 0,88 e 0,82; DRN contro FFN
  non significativo). Gli autori: progetto causale necessario; "maximum observed audio latency in real-time commercial
  plug-ins is 4096 samples"; il fattore all'istante t è predetto dalla finestra di 0,5 s precedente; scala ≥ 3 s.
- *Limiti:* kernel, dimensione DFT e dominio non dichiarati; una sola manopola; dataset piccolo.
- *Tempo reale [INFERENZA di N1]:* rilevatore economico, ma la finestra di 0,5 s implicherebbe ≈ 0,5 s di latenza se
  applicata come descritta: usare lo stesso rilevatore su frame corti (1024–4096 campioni) per il guadagno veloce e
  finestre lunghe solo per decisioni lente predette dal passato. La mediana ≈ 0,19 è un'ancora di calibrazione della
  profondità di default, non una costante trasferibile. **[INFERENZA, cautela IP]** "Spettro meno sua versione
  smussata" equivale a un filtraggio passa-alto lungo la frequenza, vicino al "profilo" descritto in
  [patents.md](../decisions/patents.md) (regola 2): usarlo come rilevatore di riferimento negli esperimenti, non nel
  prodotto, salvo esito della revisione IP.
- *Esperimenti:* **E4 (N1)** accuratezza dei rilevatori (stile Grachten, mediana corrente in frequenza, inviluppo
  cepstrale con lifter di Hamming, true envelope, massimo per bin stile Dewey & Wakefield) su stem sintetici con
  risonanze note (f, Q, guadagno) e su frequenze marcate da ingegneri; precision/recall/F con tolleranza 1/3 e 1/6
  d'ottava; stabilità temporale. **E5 (N1)** replica della calibrazione: ≥ 10 ingegneri, ≥ 30 estratti allineati in
  loudness, profondità 0–1 in 17 passi con opzione "nessuna accettabile"; mediane, correlazione tra valutatori,
  MSBE(35, 65) della profondità automatica contro la baseline a media.

**[W17] Bitzer, LeBoeuf & Simmer 2008** — [CONFERENCE] (AB tramite snippet) — [AES 14592](https://www.aes.org/e-lib/browse.cfm?elib=14592)
- 22 ingegneri di mix scorrono un EQ ad alto Q e alto guadagno su 16 tracce: concordano su un'ampia regione, ma pochi
  concordano con tolleranza ≤ 1/3 d'ottava. *Conseguenza [INFERENZA di N1]:* valutare la rilevazione con tolleranza
  1/3 d'ottava (e riportare 1/6), mai a singolo bin (E4).

**[W18] Bitzer & LeBoeuf 2009** — [CONFERENCE], solo programma — [AES 126, sessione P9](https://www.aes.org/events/126/papers/session.cfm?code=P9). Metodo non verificato.

**[W19] Dewey & Wakefield 2015** — [CONFERENCE] (SR) — [Huddersfield](https://pure.hud.ac.uk/en/publications/evaluation-of-an-algorithm-for-the-automatic-detection-of-salient/)
- Massimo di ogni bin su una regione, picchi dei massimi, i primi cinque come più salienti: funziona sulle chitarre
  elettriche, fatica su altri strumenti e sulle frequenze secondarie. Ruolo: baseline in E4.

**[W20] Röbel & Rodet 2005** — [CONFERENCE] (AB tramite SR) — [DAFx](https://dafx.de/paper-archive/details/EDSTSaO17Gd_0LV03iwDfw); [HAL](https://hal.archives-ouvertes.fr/hal-01161347)
- Scelto lo stimatore "cepstrum based iterative true envelope"; contro il ringing del filtro cepstrale rettangolare
  propongono una finestra di Hamming; un seguito riduce il tempo di calcolo di 2–9 volte, "such that real time
  processing becomes feasible". *Tempo reale [STIMA di N1]:* ≈ 10–20 FFT in più per frame con 5–10 iterazioni
  (≈ 100–200 Mflop/s per canale), l'opzione più costosa; utile per la protezione del "carattere" (le formanti non
  devono contare come risonanze). L'iterazione va verificata sull'articolo (§1.3).

**[W21] FitzGerald 2010, separazione armonico/percussiva con filtri mediani** — [CONFERENCE] (AB tramite SR) — [PDF](https://www.audiolabs-erlangen.com/resources/aps-w23/papers/2010_FitzGerald_HarmonicPercussiveSep_DAFx.pdf)
- Mediana lungo i frame → componenti armoniche; mediana lungo i bin → eventi percussivi; maschere dai due spettrogrammi.
  *Tempo reale [STIMA/INFERENZA di N1]:* mediana corrente su 31 bin ≈ 1025·log₂31 confronti per frame, trascurabile, utile
  come inviluppo di riferimento robusto ai picchi; la mediana temporale separa il ringing sostenuto dai transitori,
  ma centrata richiede (k−1)/2 hop di look-ahead (causale: nessuno, ma in ritardo).

### 2.5 Multirisoluzione e constant-Q

**[W22] Holighaus, Dörfler, Velasco & Grill 2013, "A framework for invertible, real-time constant-Q transforms"** — [PEER-REVIEWED] (TC per sliCQ) — [arXiv:1210.0084](https://arxiv.org/abs/1210.0084)
- *Modello:* CQT invertibile da nonstationary Gabor frames, ricostruzione perfetta "up to numerical precision"; sliCQ:
  segmenti di lunghezza 2N con finestra di Tukey (lunghezza essenziale N, transizione M ≪ N), metà sovrapposizione,
  partizione dell'unità; "bounded delay", costo O(L) contro O(L log L); prove a 48 bin/ottava, 50 Hz–22 kHz a 44,1 kHz.
- *Limiti:* la segmentazione limita la risoluzione più fine; "blocking effects and time-aliasing may appear when
  coefficients are modified"; phasing perché una componente cade su più filtri adiacenti.
- *Tempo reale [STIMA di N1]:* latenza ≥ lunghezza del segmento; con risoluzione LF pari a una STFT da 4096–8192 punti,
  ≈ 0,1–0,2 s o più → solo modo offline. Ibrido pratico: analisi constant-Q o multi-FFT (4096 sotto ~300 Hz, 2048 in
  mezzo, 512–1024 sopra ~4 kHz; ≈ 2–3 volte una STFT) che pilota guadagni applicati in un unico percorso STFT.
  N2 aggiunge **[CALCOLATO]**: una risoluzione di 0,25 ERB a 100 Hz richiede ≈ 5400 punti a 48 kHz (≈ 113 ms).
- *Esperimento E8 (N1):* STFT singola 2048 contro analisi a tre risoluzioni contro sliCQ offline; accuratezza sotto
  300 Hz, smearing dei transitori HF, CPU, latenza.

### 2.6 STFT a bassa latenza

**[W15] Wang, Wichern, Watanabe & Le Roux** — [PEER-REVIEWED]/[PREPRINT] (AB) — [arXiv:2204.09911](https://arxiv.org/abs/2204.09911)
- Una finestra tipica di 32 ms implica 32 ms di latenza algoritmica in overlap-add online; finestra doppia (analisi
  regolare, finestra d'uscita più corta) più predizione dei frame futuri: prestazioni forti fino a "as low as 2 ms".
  Coppie asimmetriche (Wang et al. 2021, [arXiv:2106.11794](https://arxiv.org/abs/2106.11794), SR): analisi K e sintesi
  2M (K > 2M) con l'ultimo segmento di lunghezza M pari alla radice del prototipo Hann; idea fatta risalire a Mauler &
  Martin; Wu & Braun 2024 ([arXiv:2409.10358](https://arxiv.org/html/2409.10358v1), SR) citano requisiti < 5 ms per
  gli apparecchi acustici.
- *Tempo reale [STIMA di N1]:* finestre simmetriche, latenza ≈ N: 1024 → 21 ms, 2048 → 43 ms, 4096 → 85 ms; coppia
  asimmetrica 2048/256 → ≈ 5 ms più il buffering, con più time aliasing lato sintesi.
- *Esperimento E7 (N1):* simmetriche 1024/2048/4096 contro coppie asimmetriche (analisi 2048/4096, sintesi
  128/256/512): latenza dichiarata, pre-echo di E2, F di E4, CPU; preset "low-latency" e "HQ" dal fronte di Pareto.

**[W16] Valin, RNNoise (2017) e PercepNet (2020)** — [PREPRINT]; RNNoise TC (HTML), PercepNet SR — [RNNoise](https://ar5iv.labs.arxiv.org/html/1709.08243); [PercepNet](https://arxiv.org/abs/2008.04259v2)
- *Modello RNNoise:* finestre Vorbis di 20 ms (Princen-Bradley), hop 10 ms, 22 bande triangolari tipo Bark con pesi
  $w_b(k)$ a somma 1: $E(b)=\sum_k w_b(k)|X(k)|^2$, $g_b=\sqrt{E_s(b)/E_x(b)}$, guadagno per bin
  $r(k)=\sum_b w_b(k)\,\hat g_b$; rilascio limitato $\tilde g_b=\max(\lambda\,\tilde g_b^{prev},\,\hat g_b)$, λ = 0,6
  (≈ 135 ms, evita un'uscita troppo secca). ≈ 1,3 % di un core x86 a 48 kHz (C non vettorizzato); PercepNet: frame
  10 ms, look-ahead 40 ms, 4,1 % di un core.
- *Limiti [INFERENZA di N1]:* risoluzione a bande troppo grossolana per risonanze di 1/6–1/3 d'ottava o più strette:
  serve un ibrido (rilevazione fine, guadagno smussato in dominio cepstrale o a bande fino a una larghezza minima).
- *Esperimento:* braccio "24/48/96 bande ERB" di E1.

### 2.7 EQ, mix intelligente e "harshness"

- **[W23] Välimäki & Reiss 2016** — [PEER-REVIEWED] (AB tramite SR) — [DOI 10.3390/app6050129](https://mdpi.com/2076-3417/6/5/129):
  rassegna sul progetto dei filtri di equalizzazione; copertura del dynamic EQ ignota. Riferimento per i filtri
  parametrici, nessun ruolo diretto nel rilevamento.
- **Letteratura di mix intelligente** (Ma, Reiss & Black 2013; Hafezi & Reiss 2015; De Man & Reiss 2013; Cartwright &
  Pardo 2013; Reed 2000; Reiss & Brandtsegg 2018) — CIT dalla [bibliografia di Grachten et al.](https://arxiv.org/pdf/1807.08636).
- **[W24] Lavori 2024–2026** (SR): processore multibanda guidato da rete neurale ([DAFx25 paper 81](https://dafx25.dii.univpm.it/wp-content/uploads/2025/07/DAFx25_paper_81.pdf)),
  EQ automatico con CNN ([arXiv:2407.16691](https://arxiv.org/html/2407.16691v1)), equalizzazione di stanza DDSP
  ([DAFx26 paper 48](https://www.dafx.de/paper-archive/2026/papers/DAFx26_paper_48.pdf)); nessun lavoro che unisca
  differenziabile, dinamico, neurale e risonanze. *[INFERENZA di N1]:* l'EQ differenziabile è una via per apprendere
  offline i parametri di rilevatore e guadagno, mantenendo in tempo reale un motore DSP in forma chiusa.
- **Harshness** (SR): Reymore et al. 2022 modellano tre dimensioni timbriche legate al rumore (shrill/harsh/noisy,
  raspy/grainy, airy/breathy) con Random Forest migliore di PLS ([DOI 10.3389/fpsyg.2022.796422](https://pmc.ncbi.nlm.nih.gov/articles/PMC9010607));
  nessuno studio modella la harshness per la produzione musicale. *Esperimento E10 (N1):* 40+ estratti valutati prima
  e dopo; correlazione con sharpness (acum), roughness, energia di eccesso 2–8 kHz da E4, modello alla Reymore; esito:
  proxy da usare nei benchmark con la sua correlazione misurata, oppure "nessun proxy affidabile" documentato.

### 2.8 Psicoacustica (N2)
N2 avverte: ogni numero tradotto in progetto è un'**ipotesi** con un test misurabile, non una verità per musica e voce.

**Scale di frequenza: ERB, Bark, Mel**
- **[P1] Moore 2014** — [PEER-REVIEWED] (TC) — [DOI 10.1177/2331216514550620](https://doi.org/10.1177/2331216514550620):
  $\mathrm{ERB}_N=24{,}7\,(0{,}00437f+1)$ Hz, $\text{Cam}=21{,}4\log_{10}(0{,}00437f+1)$; ERB_N(1 kHz) ≈ 132 Hz; un Cam ≈ 0,89 mm
  di membrana basilare; filtri valutati a passi di 0,25 Cam; i lati bassi dei filtri si allargano col livello.
  **[P2] Glasberg & Moore 1990** — [PEER-REVIEWED] (AB) — [DOI 10.1016/0378-5955(90)90170-T](https://doi.org/10.1016/0378-5955(90)90170-T): nuove formule di variazione del filtro con frequenza e livello.
- **[P3] Painter & Spanias 2000** — [PEER-REVIEWED] (TC) — [PDF](https://www.ee.columbia.edu/~dpwe/e6820/papers/PaintS00-pcpcod.pdf), DOI 10.1109/5.842156:
  banda critica classica ≈ 100 Hz fino a 500 Hz, poi ≈ 20 % della frequenza; l'ERB invece decresce sotto 500 Hz.
- **[P4] ECMA-418-1:2024** — [STANDARD] (TC) — [PDF](https://ecma-international.org/wp-content/uploads/ECMA-418-1_3rd_edition_december_2024.pdf):
  $\Delta f_c=25{,}0+75{,}0\,[1{,}0+1{,}4\,(f_0/1000)^2]^{0{,}69}$ Hz (banda rettangolare ideale). **[P5] ECMA-418-2:2024** — [STANDARD] (TC) — [PDF](https://ecma-international.org/wp-content/uploads/ECMA-418-2_3rd_edition_december_2024.pdf):
  $F(z)=\frac{\Delta f_0}{c}\sinh(cz)$, $\Delta f(z)=\sqrt{\Delta f_0^2+(cF(z))^2}$, Δf₀ = 81,9289 Hz, c = 0,1618, 53 bande da z = 0,5 a 26,5; conformità a 48 kHz.
- **[P6] Formule Bark** — [SECONDARY] ([Wikipedia](https://en.wikipedia.org/wiki/Bark_scale)): Traunmüller $z=\frac{26{,}81f}{1960+f}-0{,}53$; arctan
  $z=13\arctan(0{,}00076f)+3{,}5\arctan((f/7500)^2)$ (attribuzione non verificata); $z=6\,\mathrm{asinh}(f/600)$.
  **[P7] Mel** — [SECONDARY] (SR) ([Wikipedia](https://en.wikipedia.org/wiki/Mel_scale)): $m=2595\log_{10}(1+f/700)$, nessuna formula unica, dati contestati.
- **[CALCOLATO in N2]** ERB_N contro banda critica ECMA: 100 Hz 35,5/100,7 Hz; 1 kHz 132,6/162,2; 5 kHz 564/914;
  16 kHz 1752/4374. 20 Hz–20 kHz ≈ 40,9 Cam (164 punti a 0,25 Cam, 82 a 0,5) contro ≈ 24 Bark. Q di un filtro largo
  un ERB: 2,8 a 100 Hz, 7,5 a 1 kHz, 9,1 a 10 kHz; ipotesi: una risonanza molto più stretta pesa per l'energia entro ~1 ERB.
- *Tempo reale e test (R1, N2):* rilevazione a 0,25 Cam e guadagno su griglia a 0,5 Cam; niente griglia Bark sotto
  500 Hz; Bark solo per riprodurre metriche standard; Mel mai per decisioni DSP. Test: risonanze iniettate (+3…+12 dB,
  Q 2–30, 60 Hz–16 kHz) in rumore rosa e stem; errore di centro ≤ 0,25 ERB_N, larghezza a −3 dB del taglio entro ±25 %.

**Mascheramento**
- **[P3]** — noise-masking-tone: SMR minima fra −5 e 5 dB; tone-masking-noise: 21–28 dB (tono 1 kHz a 80 dB SPL maschera
  rumore di 1 Bark a 56 dB); asimmetria ≈ 20 dB; spreading triangolare "25 and 10 dB per Bark" (lato non indicato);
  tonalità con SFM (media geometrica/aritmetica) o "chaos measure" (predicibilità tra frame), spesso migliore;
  pre-masking ≈ 1–2 ms, post-masking 50–300 ms. **[P4]**: un tono è appena udibile ≈ 4 dB (2–6) **sotto** il rumore
  della banda critica. **[P1]**: soglia mascherata = piccola loudness parziale fissa. **[P23]** brevetto Johnston
  ([US5040217A](https://patents.google.com/patent/US5040217A/en), SR): offset di 14,5 + n dB per il tono che maschera rumore e 5,5 dB per il rumore che maschera un tono.
- *Tempo reale e test (R5, R7):* classificare i candidati come tonali o rumorosi con soglie diverse (flatness/crest per
  ERB, chaos measure, tonalità ECMA-418-2); accuratezza ≥ 90 % a SNR ≥ 0 dB su miscele sintetiche. Rilascio ≥ ~50 ms
  parzialmente nascosto dal post-masking (ipotesi).

**Prominenza e tonalità**
- **[P4]** TNR $\Delta L_T=L_t-L_n$, prominente se $\ge 8{,}0+8{,}33\lg(1000/f_t)$ (89,1 Hz–1 kHz) o ≥ 8,0 dB (1–11,2 kHz);
  PR $\Delta L_P=10\lg(10^{0{,}1L_M})-10\lg[(10^{0{,}1L_L}+10^{0{,}1L_U})\cdot0{,}5]$, prominente se $\ge 9{,}0+10\lg(1000/f_t)$ o
  ≥ 9,0 dB. 8 dB TNR ≈ 10–14 dB sopra la detettabilità (≈ −4 dB TNR). Risoluzione FFT < 1 % della frequenza (0,25 %
  consigliato per TNR). Tono ≤ P1(f) + 10 dB "not prominent". **[CALCOLATO in N2]** a 100 Hz TNR ≥ 16,3 e PR ≥ 19,0 dB; a 500 Hz 10,5/12,0.
- **[P5]** tonalità da autocorrelazione (tu_HMS; 1 kHz a 40 dB SPL = 1 tu), sensibile anche a "spectrally elevated
  bands or slopes of noise"; campionata a 187,5 Hz.
- *Limiti:* nati per rumore stazionario di macchine. *Tempo reale [INFERENZA di N2]:* il PR diventa un rilevatore di
  sfondo locale con soglia pubblicata (R3); la risoluzione ECMA è irraggiungibile a bassa frequenza con STFT a bassa
  latenza; costo e latenza di ECMA-418-2 ignoti. *Test:* R3 (indice entro ±1 dB da un PR di riferimento, r ≥ 0,95), R4
  (soglie psicometriche ABX/2AFC su stem), R13 (calibrazione dBFS ↔ dB SPL, niente rilevazione sotto P1(f) + 10 dB).

**Loudness, isofoniche, costanti di tempo**
- **[P1]** modello tempo-variante Glasberg & Moore 2002: sei FFT (Hann 64…2 ms per bande da 20–80 Hz a 4050–15 000 Hz),
  aggiornamento ogni 1 ms; $S'_n=\alpha S_n+(1-\alpha)S'_{n-1}$, $\alpha=1-e^{-T_i/T}$, T_i = 1 ms, α_a = 0,045, α_r = 0,02;
  lungo termine α_al = 0,01, α_rl = 0,0005. **[CALCOLATO in N2]** attacco ≈ 21,7 ms, rilascio ≈ 49,5 ms; lungo
  termine ≈ 99,5 ms e ≈ 2,0 s. **[P12] ISO 532-3:2023** (SR, [ISO](https://www.iso.org/standard/69856.html)): nessun valore
  unico oltre 5 s. **[P13] ISO 226:2023** (SR, [ISO](https://www.iso.org/standard/83117.html); Suzuki et al. 2024,
  [DOI 10.1250/ast.e23.66](https://doi.org/10.1250/ast.e23.66)): in pratica uguale alla 2003, solo toni puri.
- *Tempo reale e test (R7, R12):* smussatura a due strati (≈ 20/50 ms; ≈ 100 ms/2 s); modulazione del guadagno su
  ingresso stazionario < 0,5 dB a 1–20 Hz (limite ipotizzato); confronti sempre a loudness allineata (≤ 0,5 phon o ≤ 0,2 LU).

**Sharpness, roughness, brillantezza, harshness**
- **[P14]** (MathWorks su DIN 45692) $S=k\frac{\int N'(z)g(z)z\,dz}{\int N'(z)dz}$ acum, $g=1$ fino a 15,8 Bark poi
  $0{,}15e^{0{,}42(z-15{,}8)}+0{,}85$; **[CALCOLATO in N2]** la pesatura sale da ≈ 3,05–3,10 kHz. **[P15]** (SR): oltre 1 kHz di frequenza limite
  superiore il rumore a banda larga è giudicato un po' più "sharp" di un complesso armonico → la tonalità sembra
  moderare la sharpness, cosa che DIN 45692 non modella. **[P5]** roughness 20–~300 Hz di
  modulazione, massimo a 70 Hz. **[P17] Schubert & Wolfe 2006** (SR): brillantezza e centroide r = 0,513. **[P4]** P1(f)
  minima ≈ −17,4 dB SPL vicino a 3,3 kHz **[CALCOLATO in N2]**. Nessuno studio lega la harshness all'energia 2–5 kHz.
- *Tempo reale e test (R8–R10):* nessuna modulazione del guadagno a 20–300 Hz (Δroughness ≤ +0,02 asper, ipotesi);
  rilevare presto ma correggere piano a 2–5 kHz (ipotesi da validare con regressione sui giudizi); budget ΔS per l'aria
  (≤ 0,1–0,2 acum da validare) e test "aria armonica contro aria rumorosa" a loudness uguale.

**Udibilità di picchi e buchi**
- **[P8] Bücklein 1981** (SR, [AES 10291](https://www.aes.org/e-lib/browse.cfm?elib=10291)): picchi rilevati, valli di pari
  ampiezza sotto soglia. **[P9] Moore, Oldfield & Dooley 1989** (AB, [DOI 10.1121/1.397554](https://doi.org/10.1121/1.397554)):
  soglie crescenti al restringersi della banda, "particularly for the notches"; peggio a 8 kHz che a 1 kHz.
  **[P10] Toole & Olive 1988** (SR, [AES 5163](https://www.aes.org/e-lib/browse.cfm?elib=5163)): soglie in funzione di
  frequenza, Q e programma, non lette. **[P11] Olive et al. 1997** (SECONDARY): con rumore rosa soglie decrescenti al
  crescere di Q; con transitori e Q alto le antirisonanze sono rilevabili quanto le risonanze.
- *Tempo reale e test (R6):* tagli stretti per sopprimere, enhancement solo largo (shelf, tilt); replica 3-AFC alla
  Moore et al. sulle curve del plug-in (larghezze 0,125/0,25/0,5 × fc; 1 e 8 kHz; ≥ 5 ascoltatori).

**Udito ad alta frequenza ed età; affaticamento**
- **[P18]** (TC, [DOI 10.1007/s00405-022-07498-1](https://doi.org/10.1007/s00405-022-07498-1)): uomini 45–54 anni,
  mediane 45/60/55 dB HL a 12,5/14/16 kHz; a 16 kHz risponde solo il 48–53 % dei 55–64enni; peggioramento da ~35 anni.
  **[P19]** (SR, [JSLHR 2026](https://pubs.asha.org/doi/10.1044/2026_JSLHR-26-00256)): conferma, senza soglia normativa
  condivisa. **[P20] Vickers 2010** (SR, [AES 15598](https://www.aes.org/e-lib/browse.cfm?elib=15598)): nessuno studio
  controllato sull'affaticamento da ipercompressione.
- *Tempo reale e test (R11):* nessuna decisione di rilevazione sopra ~16 kHz; aria misurata, non solo ascoltata;
  variazione 10–20 kHz dei preset entro un limite dichiarato (±3 dB, ipotesi).

**Descrittori spettrali**
- **[P21] Peeters et al. 2011, Timbre Toolbox** — (TC) [DOI 10.1121/1.3642604](https://doi.org/10.1121/1.3642604):
  $p_k=a_k/\sum a_k$, centroide $\mu_1=\sum f_kp_k$, spread $\mu_2=(\sum(f_k-\mu_1)^2p_k)^{1/2}$, flatness
  $\frac{(\prod a_k)^{1/K}}{\frac1K\sum a_k}$, crest $\frac{\max a_k}{\frac1K\sum a_k}$, roll-off 95 %, flux = 1 − correlazione
  normalizzata, noisiness $E_N/E_T$; STFT Hamming 23,2 ms, hop 5,8 ms. **[P22] Kazazis et al. 2017** (SR): spread,
  skewness, kurtosis e slope errati nella v1.2.
- *Tempo reale e test (R14):* flatness/crest per ERB come indizi di tonalità economici; test unitari su casi analitici
  e confronto con una seconda implementazione. Nota di N2 (derivata, non dalle fonti): flatness del rumore bianco
  ≈ 0,85 sul modulo e ≈ 0,56 sulla potenza, quindi ogni soglia deve dichiarare lo spettro usato.

### 2.9 Elaborazione non lineare: aliasing, ADAA, percezione della distorsione, BWE (N3-Q5)

- **[X1] Larsen & Aarts 2004, *Audio Bandwidth Extension*** — [BOOK] (metadati e indice) — [flyer](https://www.sps.tue.nl/rmaarts/BWE_Book/AartsLarsenBWE.pdf):
  la BWE copre i metodi che aumentano la banda percepita o reale; il capitolo HF tratta dispositivi non lineari,
  filtraggio e spectral band replication (SR, non letto). *Ruolo:* quadro di riferimento per la ricostruzione dell'aria.
- **[X2] Parker, Zavalishin & Le Bivic, DAFx-16** — [PAPER] — [DAFx](https://dafx.de/paper-archive/details/vem_XXF5qBbfiWOH2RVVAA):
  approssimazione a tempo continuo del segnale, non linearità applicata e filtraggio analitico; aliasing molto ridotto,
  soprattutto con oversampling di basso ordine. **[X3] Bilbao, Esqueda, Parker & Välimäki 2017** — [PAPER] (record) —
  [dblp](https://dblp.org/rec/journals/spl/BilbaoEPV17): antiderivative antialiasing (ADAA) per non linearità senza
  memoria; il primo ordine coincide con [X2], ordini superiori migliorano molto l'SNR. **[X4] Zheleznov & Bilbao,
  DAFx-24** — [PAPER] — [PDF](https://dafx.de/paper-archive/2024/papers/DAFx24_paper_33.pdf): kernel cubici migliori per
  sistemi senza memoria, lineari preferibili per sistemi con stato (stabilità). **[X5] Notebook CCRMA** — [REVIEW] —
  [link](https://ccrma.stanford.edu/~jatin/Notebooks/adaa.html): con campioni consecutivi quasi uguali il quoziente è mal
  condizionato e si valuta la non linearità nel punto medio; consiglia ADAA del primo ordine con oversampling 2×.
- *Modello (derivato in N3, non citato da [X3]):* $y[n]=\frac{F(x[n])-F(x[n-1])}{x[n]-x[n-1]}$ con $F$ antiderivata di $f$;
  per $f(x)=ax$ si ottiene $y[n]=a\,\frac{x[n]+x[n-1]}{2}$, cioè mezzo campione di ritardo e modulo $|\cos(\pi f/f_s)|$.
  **[CALCOLATO in N3]** a 48 kHz −2,0 dB a 10 kHz e −11,7 dB a 20 kHz; a 96 kHz −2,0 dB a 20 kHz; a 192 kHz −0,5 dB.
  **[INFERENZA di N3]** in un percorso parallelo il ramo dry va ritardato della stessa frazione (0,5 campioni per ordine
  ADAA al tasso di elaborazione) e l'attenuazione equalizzata, altrimenti la somma dry+wet mostra creste e notch HF.
- **[X6] Kahles, Esqueda & Välimäki 2019** — [PAPER] (PDF open access, CC BY) — [PDF](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf):
  hard clipping di toni 27,5 Hz–4,186 kHz a 44,1 kHz con oversampling 8×, filtri ±1 dB in banda e ≥ 40 dB in
  attenuazione, punteggio ANMR (noise-to-mask ratio pesato A). Interpolazione lineare con shelf alto sufficiente in
  upsampling, zero-order hold insufficiente; in decimazione solo il CIC raggiunge una soppressione percettivamente
  sufficiente su tutto l'intervallo; per non linearità più dolci 2× o 4× possono bastare; confine udibile/inudibile
  ≈ −10 dB di NMR; ADAA e funzioni di correzione bandlimited più efficienti dell'oversampling, che resta generale.
- **[X7] Tan, Moore & Zacharov 2003** — [PAPER] (SR; testo a pagamento) — [AES 12197](https://www.aes.org/e-lib/browse.cfm?elib=12197):
  hard clipping e distorsioni a banda piena abbassano molto i giudizi, soft clipping e centre clipping poco; misura
  multitono correlata bene per distorsioni artificiali, meno per trasduttori reali; seguito 2004 con Rnonlin.
  **[X8] Geddes & Lee 2003** — [PAPER] (SR) — [AES 12465](https://www.aes.org/e-lib/browse.cfm?elib=12465): metrica Gm
  basata su Volterra e mascheramento, più peso alle non linearità a basso livello; 34 ascoltatori, 21 stimoli: THD e
  IMD senza relazione significativa, Gm r = 0,95. Soglie Gm < 1 / < 3 solo da slide non verificate [FORUM].
- *Limiti:* nessuno studio pubblico su IMD degli exciter, aliasing o enfasi della sibilanza (N3).
- *Tempo reale:* ADAA 1° ordine + 2× è la combinazione raccomandata dal tutorial; l'oversampling moltiplica il costo.
- *Esperimenti proposti [INFERENZA, da N3-Q5]:*
  - **NL1** — ritardo e attenuazione ADAA: sweep sinusoidale attraverso il percorso con $f(x)=ax$ a 1×/2×/4×; confronto
    del modulo con $|\cos(\pi f/f_s)|$ e del ritardo con 0,5 campioni per ordine (conferma per misura chiesta da N3).
  - **NL2** — aliasing: sweep logaritmico a pilotaggio massimo a 44,1 e 48 kHz, ANMR sotto il confine −10 dB di [X6];
    tabella CPU/qualità per 1×, 2×, 4× con e senza ADAA.
  - **NL3** — IMD HF-HF: toni gemelli 7 + 8 kHz e 11 + 12 kHz; livello dei prodotti differenza (1 kHz) nella regione di
    presenza; soglia da fissare dopo un pilota. Motivo: un passa-alto prima della non linearità non li impedisce.
  - **NL4** — percezione: MUSHRA/ABX a loudness allineata e confronto della capacità predittiva di THD/IMD contro
    ANMR e metriche tipo Gm/Rnonlin.

### 2.10 Aria nella voce

- **[X9] Monson, Hunter, Lotto & Story 2014** — [PAPER] (TC, PMC) — [PMC4059169](https://pmc.ncbi.nlm.nih.gov/articles/PMC4059169):
  energia ad alta frequenza (HFE) = bande d'ottava a 8 e 16 kHz (≈ 5,7–22 kHz), trascurata dalla ricerca vocale, con un
  ruolo maggiore del previsto in qualità della voce, localizzazione e intelligibilità; esperimenti senza banda piena
  possono essere confusi. **[X10] Seguiti di Monson** — [PAPER] (SR) — [PMC3985959](https://pmc.ncbi.nlm.nih.gov/articles/PMC3985959),
  [PMC5570078](https://pmc.ncbi.nlm.nih.gov/articles/PMC5570078): rilevazione dell'HFE migliore nell'ottava a 8 kHz che a
  16 kHz e dipendente dal livello; sensibilità alle differenze di HFE in vocali cantate da uomini.
- *Tempo reale [INFERENZA di N3]:* l'aria è percettivamente rilevante ma vicina alla soglia; sopra 16 kHz il guadagno
  udibile è piccolo rispetto ai rischi (rumore, aliasing, sollevamento del fruscio). Coerente con R11 (età) e con
  l'ipotesi [P15] che l'aria armonica suoni meno "sharp" di quella rumorosa.
- *Esperimento proposto [INFERENZA]:* ingressi passa-basso a 8, 11 e 16 kHz; energia ricostruita sopra il taglio e
  giudizi d'ascolto separati per l'ottava a 8 kHz e quella a 16 kHz, a loudness allineata (R12) e con ΔS riportato (R10).

## 3. Tabella riassuntiva

Latenza e costo sono **[STIMA]** delle note (48 kHz, per canale), da misurare. "0" = nessuna latenza oltre la STFT.

| Metodo | Tempo reale? | Latenza / costo | Ruolo in SPECTRAIR |
|---|---|---|---|
| STFT 2048, hop 512, finestre simmetriche [W13] | sì | ≈ 43 ms; 2 FFT/hop ≈ 20–25 Mflop/s | modo "HQ" di base |
| STFT asimmetrica 2048/256 [W15] | sì, da validare | ≈ 5–6 ms + buffering | modo bassa latenza; aliasing da misurare (E7) |
| Decision-directed sull'eccesso [W6][W7] | sì | 0; O(1)/bin | componente centrale anti-flicker |
| Floor, profondità massima, rilascio max-with-decay [W7][W16] | sì | 0; O(1)/bin | componente centrale |
| Smussatura cepstrale del log-guadagno [W8] | sì | 0; +1 coppia FFT/hop | candidato (brevetto da verificare, §4) |
| Guadagni da 40–120 bande ERB interpolate [W16] | sì | 0; O(bin) | candidato (risoluzione contro larghezza) |
| Blocchi causali (W ≤ 8 bin, solo frame passati) [W2] | sì | 0; O(1)/bin con somme correnti | candidato (E9) |
| Block thresholding adattivo SURE come pubblicato [W2] | no | (L−1) hop, ≈ 75 ms a L = 8 | solo render offline |
| Regola geometrica GA [W3] | sì | 0; pochi FLOP/bin | evidenza sulla smussatura, non regola del motore |
| Guardia di mascheramento [W4] | sì | 0; decine di bande | opzionale / diagnostica (E6) |
| NLM 2-D causale sulla mappa dei guadagni [W1][W12] | sì | 0; ≈ 10–50 M op/s | opzione di ricerca |
| NLM con frame futuri; SNR non causale di Cohen [W10] | no | look-ahead | escluso |
| Rilevatore stile Grachten su frame corti [W5] | sì | 0; trascurabile | rilevatore di riferimento (cautela IP, §4) |
| Finestra di 0,5 s sul guadagno istantaneo [W5] | no | ≈ 0,5 s | escluso |
| Predittore della profondità dai 0,5 s passati [W5] | sì (causale) | 0; inferenza NN qualche volta/s | opzionale, fase successiva |
| Mediana corrente in frequenza [W21] | sì | 0; trascurabile | candidato inviluppo (cautela IP) |
| Mediana temporale centrata [W21] | no | (k−1)/2 hop | solo offline |
| True envelope iterativo [W20] | sì | 0; ≈ 10–20 FFT/frame | opzionale, protezione del carattere |
| sliCQ / NSGT completa [W22] | no | ≥ 0,1–0,2 s; artefatti | solo offline (E8) |
| Analisi multi-FFT per bande [W22] | sì | latenza del percorso di applicazione; ≈ 2–3× STFT | candidato per la rilevazione LF |
| Griffin-Lim [W14] | non necessario | iterazioni di DFT | solo se un percorso sintetizza dal modulo |
| Δkurt^PI [W11] | offline / CI | ≈ 0,1 s per 5 s (MATLAB) | metrica di regressione |
| APS/PEASS [W11] | offline | ≈ 20 s per 5 s | solo valutazione |
| Indice di prominenza tipo PR [P4] | sì [INFERENZA di N2] | non stimato | rilevatore di sfondo locale (R3) |
| Tonalità ECMA-418-2 [P5] | ignoto | ignoto | benchmark |
| Flatness/crest per ERB [P3][P21] | sì ("cheap" per N2) | non stimato | indizio tonale/rumoroso (R5) |
| Chaos measure [P3] | da verificare | più costosa (N2) | classificatore più robusto (R5) |
| Costanti di tempo Glasberg & Moore [P1] | sì | 0 | smussatura a due strati (R7) |
| Loudness ISO 532-1/532-3 [P12] | offline | — | allineamento di loudness nei test (R12) |
| Sharpness DIN 45692, roughness ECMA-418-2 [P14][P5] | offline / metering | — | budget ΔS (R10), guardia Δroughness (R8) |
| ADAA 1° ordine + oversampling 2× [X3][X5] | sì | ritardo 0,5 campioni/ordine [CALCOLATO in N3]; l'OS moltiplica il costo | antialiasing del generatore (NL1–NL2) |
| Oversampling 8× con decimazione CIC [X6] | costoso | — | riferimento di qualità |
| THD/IMD con ANMR, Gm/Rnonlin, MUSHRA [X6][X7][X8] | offline | — | validazione percettiva (NL4) |

## 4. Cautele brevettuali (da verificare)

**Non sono conclusioni legali.** Le note citano questi brevetti solo da titoli o sintesi di ricerca e **non ne hanno
controllato lo stato**. Le scelte di progetto e i brevetti Oeksound sono registrati in
[docs/decisions/patents.md](../decisions/patents.md); ogni voce qui sotto va aggiunta alla tabella rivendicazioni /
soluzione prevista dalla regola 4 di quel documento prima di implementare la tecnica collegata.

| Brevetto | Dove compare | Tecnica collegata | Da controllare |
|---|---|---|---|
| US8271271B2 / EP2151820B1, "Method for bias compensation for cepstro-temporal smoothing of spectral filter gains" ([Google Patents](https://patents.google.com/patent/US8271271)) | N1, [W8] | smussatura cepstro-temporale del guadagno con compensazione del bias (N1 lo chiama "Siemens patent" in un'inferenza; titolare non verificato) | stato, rivendicazioni; se la variante SPECTRAIR senza compensazione del bias ne resta fuori |
| US6459914, "… spectrum dependent exponential gain function averaging" ([Google Patents](https://patents.google.com/patent/US6459914)) | N1, [W9], §2.1 | media del guadagno dipendente dallo spettro | stato, rivendicazioni |
| US6175602, "… using linear convolution and casual [sic] filtering" ([Google Patents](https://patents.google.com/patent/US6175602)) | N1, [W9], §2.1 | applicazione lineare e causale dei guadagni FFT | stato, rivendicazioni |
| US7359838, US8045719 ([PDF](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/7359838), [PDF](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8045719)) | N1, §2.1 | rimedi al time aliasing (supporto limitato, interpolazione del guadagno) | titoli, stato, rivendicazioni |
| US5040217A (AT&T/Johnston, [Google Patents](https://patents.google.com/patent/US5040217A/en)) | N2, [P23] | offset di mascheramento nella codifica percettiva | solo fonte di valori; stato non verificato |

Altre cautele **[INFERENZA]**: (a) il rilevatore "spettro meno spettro smussato" ([W5]) e l'inviluppo da mediana in
frequenza ([W21]) somigliano al filtraggio passa-alto lungo la frequenza escluso dalla regola 2 di patents.md: restano
rilevatori di riferimento negli esperimenti; (b) la smussatura cepstrale ([W8]) deve restare una maschera reale a fase
zero (regola 1); (c) patents.md cita Allen & Rabiner 1977, che N1 non ha potuto verificare (§1.3).

## 5. Bibliografia

Formato: ID · autori (anno) · titolo · sede · DOI/URL · etichetta · lettura. I brevetti sono in §4.

**Elaborazione spettrale (N1)**
- [W1] Lukin, Todd (2007). *Suppression of Musical Noise Artifacts in Audio Noise Reduction by Adaptive 2-D Filtering*. AES 123rd Conv., paper 7168. https://www.aes.org/e-lib/browse.cfm?elib=14226 · CONFERENCE · AB. Lavori MSU collegati (Lukin & Todd 2006; Tkachenko & Lukin 2010): https://imaging.cs.msu.ru/en/research/audio/noise · CIT.
- [W2] Yu, Mallat, Bacry (2008). *Audio Denoising by Time-Frequency Block Thresholding*. IEEE Trans. Signal Process. 56(5):1830–1839. DOI 10.1109/TSP.2007.912893 · https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf · PEER-REVIEWED · TC.
- [W3] Lu, Loizou (2008). *A geometric approach to spectral subtraction*. Speech Communication 50(6):453–466. DOI 10.1016/j.specom.2008.01.003 · PEER-REVIEWED · TC.
- [W4] Haulick, Linhard, Schrogmeier (1997). *Residual noise suppression using psychoacoustic criteria*. EUROSPEECH, 1395–1398. DOI 10.21437/Eurospeech.1997-389 · CONFERENCE · AB.
  Correlati: Tsoukalas, Mourjopoulos, Kokkinakis (1997), IEEE TSAP 5(6):497–514, DOI 10.1109/89.641296 (AB via SR); Virag (1999), IEEE TSAP 7(3):126–137, CIT in https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf; Hu, Loizou (2004), IEEE SPL 11(2):270–273, CIT in https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf; Nsabimana, Subbaraman, Zölzer (EUSIPCO 2009) https://new.eurasip.org/Proceedings/Eusipco/Eusipco2009/contents/papers/1569187772.pdf; JAES 2017, DOI 10.17743/jaes.2017.0003; Thiemann (2001, THESIS) https://www.mmsp.ece.mcgill.ca/Theses/2001/ThiemannT2001.pdf; Gustafsson et al. (1998) https://www.iks.rwth-aachen.de/publikationen/publications-detail//gustafsson98a/ (tutti SR).
- [W5] Grachten, Deruty, Tanguy (2019). *Auto-adaptive Resonance Equalization using Dilated Residual Networks*. ISMIR 2019, 405–411; arXiv:1807.08636. https://arxiv.org/abs/1807.08636v1 · CONFERENCE + PREPRINT · TC.
- [W6] Ephraim, Malah (1984; 1985). MMSE short-time spectral amplitude / log-spectral amplitude estimators. IEEE TASSP 32(6):1109–1121; 33(2):443–445. CIT in https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf · PEER-REVIEWED · non letto (DOI non verificati).
- [W7] Cappé (1994). *Elimination of the musical noise phenomenon with the Ephraim and Malah noise suppressor*. IEEE TSAP 2(2):345–349. DOI 10.1109/89.279283 · PEER-REVIEWED · TC.
- [W8] Breithaupt, Gerkmann, Martin (2007). *Cepstral Smoothing of Spectral Filter Gains for Speech Enhancement Without Musical Noise*. IEEE SPL 14(12):1036–1039. DOI 10.1109/LSP.2007.906208 · PEER-REVIEWED · TC. Seguito ICASSP 2008: https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-for-conf-pdf/2008-breithaupt-gerkmann-martin-ieee-int-conf-acoustics-speech-signal-processing-lasvegas-nv-usa-apr2008.pdf.
- [W9] Gustafsson, Nordholm, Claesson (2001). *Spectral subtraction using reduced delay convolution and adaptive averaging*. IEEE TSAP 9(8):799–807. https://bvbvf1.bib-bvb.de/vufind/PrimoRecord/cdi_proquest_miscellaneous_28621409 · PEER-REVIEWED · AB via SR.
- [W10] Goh, Tan, Tan (1998); Linhard, Haulick (1999); Malah, Cox, Accardi (1999): CIT in https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf. Cohen (2004); Matz, Hlawatsch (2000); Matz, Hlawatsch, Raidl (2001); Wolfe, Godsill (2001): CIT in https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf.
- [W11] Torcoli (2019). *An Improved Measure of Musical Noise Based on Spectral Kurtosis*. IEEE WASPAA, 90–94; arXiv:2105.13079. https://arxiv.org/abs/2105.13079 · CONFERENCE · TC (HTML). Uemura, Saruwatari et al. (IWAENC 2008) https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf e Miyazaki et al. (IEEE TASLP 2012) https://www.ieice.org/ken/paper/20080718SaF2/eng/ · SR.
- [W12] UCLA CAM report 08-56 https://ww3.math.ucla.edu/camreport/cam08-56.pdf; Galiano, Velasco, arXiv:1311.3269 https://arxiv.org/pdf/1311.3269; FFmpeg `anlmdn` https://ayosec.github.io/ffmpeg-filters-docs/4.4/Filters/Audio/anlmdn.html · SR.
- [W13] Smith, *Spectral Audio Signal Processing*, "Overlap-Add (OLA) STFT Processing". https://ccrma.stanford.edu/~jos/sasp/Overlap_Add_OLA_STFT_Processing.html · BOOK · pagina letta.
- [W14] Griffin, Lim (1984). *Signal estimation from modified short-time Fourier transform*. IEEE TASSP 32(2):236–243. DOI 10.1109/TASSP.1984.1164317 · PEER-REVIEWED · AB via SR. Perraudin, Balazs, Søndergaard (2013): CIT, https://dspace.mit.edu/handle/1721.1/15584.
- [W15] Wang, Wichern, Watanabe, Le Roux. *STFT-Domain Neural Speech Enhancement with Very Low Algorithmic Latency*. IEEE/ACM TASLP; arXiv:2204.09911. https://arxiv.org/abs/2204.09911 · AB. Wang et al. (2021) https://arxiv.org/abs/2106.11794 (anche fonte della citazione di Mauler & Martin); Wu, Braun (2024) https://arxiv.org/html/2409.10358v1 · SR.
- [W16] Valin. *A Hybrid DSP/Deep Learning Approach to Real-Time Full-Band Speech Enhancement* (RNNoise), arXiv:1709.08243. https://ar5iv.labs.arxiv.org/html/1709.08243 · PREPRINT · TC (HTML). PercepNet (2020), arXiv:2008.04259, https://arxiv.org/abs/2008.04259v2 · SR.
- [W17] Bitzer, LeBoeuf, Simmer (2008). *Evaluating perception of salient frequencies: Do mixing engineers hear the same thing?* AES 124th Conv. https://www.aes.org/e-lib/browse.cfm?elib=14592 · CONFERENCE · AB via snippet.
- [W18] Bitzer, LeBoeuf (2009). *Automatic Detection of Salient Frequencies*. AES 126th Conv., P9-7. https://www.aes.org/events/126/papers/session.cfm?code=P9 · CONFERENCE · solo programma.
- [W19] Dewey, Wakefield (2015). *Evaluation of an algorithm for the automatic detection of salient frequencies in individual tracks of multitrack musical recordings*. AES 138th Conv. https://www.aes.org/e-lib/browse.cfm?elib=17767 · CONFERENCE · SR.
- [W20] Röbel, Rodet (2005). *Efficient Spectral Envelope Estimation and Its Application to Pitch Shifting and Envelope Preservation*. DAFx-05. https://dafx.de/paper-archive/details/EDSTSaO17Gd_0LV03iwDfw · CONFERENCE · AB via SR. Seguito: https://hal.archives-ouvertes.fr/hal-01161347.
- [W21] FitzGerald (2010). *Harmonic/Percussive Separation using Median Filtering*. DAFx-10. https://dafx.de/paper-archive/details/DsmIVcydPX66AuaqEmKyTQ · CONFERENCE · AB via SR. Estensioni (ISSC 2014, librosa): https://audiolabs-erlangen.de/resources/MIR/FMP/C8/C8S1_HPS.html.
- [W22] Holighaus, Dörfler, Velasco, Grill (2013). *A framework for invertible, real-time constant-Q transforms*. IEEE TASLP 21(4):775–785; arXiv:1210.0084. https://arxiv.org/abs/1210.0084 · PEER-REVIEWED · TC (sliCQ). Precursore DAFx 2011: https://dafx.de/paper-archive/details/Arqzq2voolasngYBj1UckA · CIT.
- [W23] Välimäki, Reiss (2016). *All About Audio Equalization: Solutions and Frontiers*. Applied Sciences 6(5):129. DOI 10.3390/app6050129 · PEER-REVIEWED · AB via SR. Mix intelligente (Ma et al. 2013; Hafezi, Reiss 2015; De Man, Reiss 2013; Cartwright, Pardo 2013; Reed 2000; Reiss, Brandtsegg 2018): CIT in https://arxiv.org/pdf/1807.08636.
- [W24] DAFx25 paper 81 https://dafx25.dii.univpm.it/wp-content/uploads/2025/07/DAFx25_paper_81.pdf; arXiv:2407.16691 https://arxiv.org/html/2407.16691v1; DAFx26 paper 48 https://www.dafx.de/paper-archive/2026/papers/DAFx26_paper_48.pdf; Sound On Sound, Waves Curves Equator (contesto commerciale) https://www.soundonsound.com/reviews/waves-curves-equator; Reymore et al. (2022), Frontiers in Psychology, DOI 10.3389/fpsyg.2022.796422 · SR.

**Psicoacustica (N2)**
- [P1] Moore (2014). *Development and current status of the "Cambridge" loudness models*. Trends in Hearing 18. DOI 10.1177/2331216514550620 · PEER-REVIEWED · TC.
- [P2] Glasberg, Moore (1990). Hearing Research 47:103–138. DOI 10.1016/0378-5955(90)90170-T · PEER-REVIEWED · AB.
- [P3] Painter, Spanias (2000). *Perceptual coding of digital audio*. Proc. IEEE 88(4):451–515. DOI 10.1109/5.842156 · PEER-REVIEWED · TC.
- [P4] ECMA-418-1:2024, 3rd ed. https://ecma-international.org/wp-content/uploads/ECMA-418-1_3rd_edition_december_2024.pdf · STANDARD · TC.
- [P5] ECMA-418-2:2024, 3rd ed. https://ecma-international.org/wp-content/uploads/ECMA-418-2_3rd_edition_december_2024.pdf · STANDARD · TC.
- [P6] Bark scale, https://en.wikipedia.org/wiki/Bark_scale; Traunmüller (1990), JASA 88(1):97, DOI 10.1121/1.399849 (non letto) · SECONDARY.
- [P7] Mel scale, https://en.wikipedia.org/wiki/Mel_scale; https://auditory.org/postings/2009/559.html; https://auditory.org/postings/2011/205.html · SECONDARY · SR.
- [P8] Bücklein (1981). *The audibility of frequency response irregularities*. JAES 29(3):126–131. https://www.aes.org/e-lib/browse.cfm?elib=10291 · PEER-REVIEWED · SR.
- [P9] Moore, Oldfield, Dooley (1989). JASA 85:820–836. DOI 10.1121/1.397554 · PEER-REVIEWED · AB.
- [P10] Toole, Olive (1988). *The modification of timbre by resonances: perception and measurement*. JAES 36(3):122–142. https://www.aes.org/e-lib/browse.cfm?elib=5163 · PEER-REVIEWED · SR.
- [P11] Olive et al. (1997), voce AES presunta https://aes.org/publications/elibrary-page/?id=7868 (non aperta); fonte secondaria https://eprints.hud.ac.uk/id/eprint/24317/1/FazendaStephensonGoldberg-PerceptualThresholdsModalDecay.pdf · SECONDARY.
- [P12] ISO 532-3:2023. https://www.iso.org/standard/69856.html · STANDARD · SR.
- [P13] ISO 226:2023. https://www.iso.org/standard/83117.html; Suzuki, Takeshima, Kurakata (2024), Acoust. Sci. & Tech. 45(1):1–8, DOI 10.1250/ast.e23.66 · STANDARD + PEER-REVIEWED · SR.
- [P14] MathWorks, `acousticSharpness` (DIN 45692:2009, ISO 532-1:2017). https://www.mathworks.com/help/audio/ref/acousticsharpness.html · SECONDARY · pagina letta.
- [P15] EAA, atti "fa2026", articolo 000754 (autori e titolo non visti). https://dael.euracoustics.org/confs/fa2026/data/articles/000754.pdf · CONFERENCE · SR.
- [P16] Czedik-Eysenberg, Reuter (DAGA 2025). https://homepage.univie.ac.at/christoph.reuter/unterwegs/DAGA2025_Czedik-Eysenberg_Reuter_PAPER.pdf · CONFERENCE · SR.
- [P17] Schubert, Wolfe (2006). *Does timbral brightness scale with frequency and spectral centroid?* Acta Acustica united with Acustica 92:820–825. https://www.phys.unsw.edu.au/jw/reprints/SchubertWolfe06.pdf · PEER-REVIEWED · SR.
- [P18] *Extended high-frequency audiometry: hearing thresholds in adults*. Eur Arch Otorhinolaryngol. DOI 10.1007/s00405-022-07498-1 (PMC9244329) · PEER-REVIEWED · TC.
- [P19] JSLHR (2026), DOI 10.1044/2026_JSLHR-26-00256; rassegna https://pmc.ncbi.nlm.nih.gov/articles/PMC3606020 · PEER-REVIEWED · SR.
- [P20] Vickers (2010). *The loudness war: background, speculation, and recommendations*. AES 129th Conv., paper 8175. https://www.aes.org/e-lib/browse.cfm?elib=15598 · CONFERENCE · SR.
- [P21] Peeters, Giordano, Susini, Misdariis, McAdams (2011). *The Timbre Toolbox*. JASA 130(5):2902–2916. DOI 10.1121/1.3642604 · PEER-REVIEWED · TC.
- [P22] Kazazis et al. (ISMA 2017), paper 65. https://isma2017.cirmmt.mcgill.ca/proceedings/pdf/ISMA_2017_paper_65.pdf · CONFERENCE · SR.
- [P23] US5040217A (Johnston, AT&T). https://patents.google.com/patent/US5040217A/en · SECONDARY / PATENT · SR.
- [P24] MathWorks, descrittori spettrali. https://de.mathworks.com/help/audio/ug/spectral-descriptors.html · SECONDARY · SR.
- [P25] Siemens, TNR e PR. https://community.sw.siemens.com/articles/en_US/Knowledge/tone-to-noise-ratio-and-prominence-ratio · SECONDARY · SR.

**Elaborazione non lineare e aria (N3-Q5)**
- [X1] Larsen, Aarts (2004). *Audio Bandwidth Extension: Application of Psychoacoustics, Signal Processing and Loudspeaker Design*. Wiley, ISBN 0-470-85864-8. https://www.sps.tue.nl/rmaarts/BWE_Book/bwebook.html · BOOK · metadati e indice.
- [X2] Parker, Zavalishin, Le Bivic (2016). *Reducing the Aliasing of Nonlinear Waveshaping Using Continuous-Time Convolution*. DAFx-16, 137–144. https://dafx.de/paper-archive/details/vem_XXF5qBbfiWOH2RVVAA · PAPER.
- [X3] Bilbao, Esqueda, Parker, Välimäki (2017). *Antiderivative Antialiasing for Memoryless Nonlinearities*. IEEE SPL 24(7):1049–1053. https://dblp.org/rec/journals/spl/BilbaoEPV17 · PAPER · record (testo 403).
- [X4] Zheleznov, Bilbao (DAFx-24), paper 33. https://dafx.de/paper-archive/2024/papers/DAFx24_paper_33.pdf · PAPER.
- [X5] Notebook CCRMA sull'ADAA. https://ccrma.stanford.edu/~jatin/Notebooks/adaa.html · REVIEW.
- [X6] Kahles, Esqueda, Välimäki (2019). *Oversampling for Nonlinear Waveshaping: Choosing the Right Filters*. JAES 67(6):440–449. https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf · PAPER · open access.
- [X7] Tan, Moore, Zacharov (2003). *The Effect of Nonlinear Distortion on the Perceived Quality of Music and Speech Signals*. JAES 51(11):1012–1031. https://www.aes.org/e-lib/browse.cfm?elib=12197 · PAPER · SR.
- [X8] Geddes, Lee (2003). *Auditory Perception of Nonlinear Distortion*. AES 115th Conv. https://www.aes.org/e-lib/browse.cfm?elib=12465 · PAPER · SR. Stereophile (2006) https://stereophile.com/content/euphonic-distortion-naughty-nice-follow-july-2006 · REVIEW; slide https://www.scribd.com/doc/38159643/Distortion-Perception · FORUM, non verificate.
- [X9] Monson, Hunter, Lotto, Story (2014). *The perceptual significance of high-frequency energy in the human voice*. Frontiers in Psychology 5:587. https://pmc.ncbi.nlm.nih.gov/articles/PMC4059169 · PAPER · TC.
- [X10] Seguiti di Monson et al. https://pmc.ncbi.nlm.nih.gov/articles/PMC3985959; https://pmc.ncbi.nlm.nih.gov/articles/PMC5570078 · PAPER · SR.

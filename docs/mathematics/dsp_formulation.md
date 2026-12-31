# Formulazione matematica del DSP (Z-SPECTRA v0.6)

Ogni comportamento del motore è descritto qui da una procedura verificabile, con il riferimento al codice e,
dove una costante è stata scelta per misura, il numero misurato. $S(x; a, b)$ è lo *smoothstep* di Hermite
(0 sotto $a$, 1 sopra $b$, $C^1$ in mezzo). Livelli in dB, potenze lineari. *(v0.2)* e *(v0.3)* segnano le parti nuove o
cambiate nella versione indicata.

## 1. STFT e ricostruzione (`DSP/Analysis/StftProcessor.*`)

$$X_c(m,k)=\sum_{n=0}^{N-1}x_c[n+mH]\,w[n]\,e^{-j2\pi kn/N},\qquad w[n]=\sqrt{\tfrac12-\tfrac12\cos\tfrac{2\pi n}{N}}$$

Sintesi con overlap-add pesato (WOLA) e la stessa finestra:
$$y_c[n]=\frac{2H}{N}\sum_m w[n-mH]\;\mathrm{IDFT}\{Y_c(m,\cdot)\}[n-mH].$$
Poiché $w^2$ è la finestra di Hann periodica e $\sum_m \mathrm{Hann}[n-mH]=N/(2H)$ per $H=N/2,N/4,N/8$ (COLA), uno
spettro non modificato è ricostruito esattamente (errore misurato $<2\cdot10^{-5}$ in float per
$N=256\ldots4096$, overlap 2/4/8, blocchi da 1, 37 e 512 campioni).

**Latenza** $N-1$: un campione $s$ è completo quando arriva l'ultimo frame che lo contiene, al tempo
$T(s)=\max\{t_j\le s+N-1\}$; quindi un ritardo costante $D$ funziona se e solo se $D\ge\max_s(T(s)-s)=N-1$.
A questa si aggiunge il ritardo del generatore armonico (§6), sempre compensato: latenza totale
$N-1+D_h$, con $D_h=69$ campioni (filtri lunghi) o $37$ (Eco e Low Latency).

**FFT reale** *(v0.2)*: trasformata complessa su $N/2$ punti dei campioni pari/dispari impacchettati, più la
ricombinazione $X[k]=F_e[k]+W_N^kF_o[k]$; inversa con normalizzazione $1/N$. Con AVX2 e FMA la trasformata è di
Stockham in base 4 (nessuna inversione dei bit); senza, il codice portabile in base 2. Le due versioni sono
confrontate dai test con una DFT in doppia precisione.

**Prodotto spettrale e aliasing temporale.** Moltiplicare $X$ per un guadagno reale $G(k)$ equivale a una
convoluzione circolare con $g=\mathrm{IDFT}\{G\}$: un guadagno che varia bruscamente da bin a bin ha una $g$ lunga e
produce aliasing temporale. Per questo ogni curva di guadagno è smussata in frequenza (§5) prima
dell'applicazione; la conseguenza è che nessun taglio può essere più stretto di circa tre bin (61 Hz in Balanced).

## 2. Scale di frequenza (`DSP/Psychoacoustics/ErbScale.h`)

$\mathrm{ERB}(f)=24{,}7\,(4{,}37f/1000+1)$ Hz, $E(f)=21{,}4\log_{10}(4{,}37f/1000+1)$ (Glasberg & Moore 1990).
Il modello di mascheramento (§3.6) usa la scala Bark nella forma $z=7\,\mathrm{asinh}(f/650)$.

## 3. ZAPE — analisi (`Engine/ZAPE/*`)

Per frame, con $P(k)=|X(k)|^2$ (sul massimo fra i canali se linkato; moltiplicato per il *detector drive*).

### 3.1 Livello, tonalità, presenza
- **Livello mediato** $\bar P(k)\leftarrow P+a(\bar P-P)$, $\tau=40$ ms; $L(k)=10\log_{10}\bar P(k)$ (log veloce, errore
  $2\cdot10^{-6}$, test dedicato). Fondo scala: $L_{FS}=20\log_{10}(\tfrac N2\,\overline w)$, con $\overline w=2/\pi$ (sqrt-Hann) o
  $\tfrac12$ (Hann).
- **Tonalità** su $\pm0{,}5$ ERB (almeno $\pm4$ bin), con somme prefisse (costo O(1) per bin):
  $\tau(k)=1-2^{\overline{\log_2\bar P}}/\overline{\bar P}$. Misurato a $N=2048$: rumore bianco/rosa 0,10 in media (95°
  percentile 0,13–0,19); gobba di una risonanza +12 dB Q15 nel rumore rosa 0,27; tono armonico 0,97–0,99.
- **Presenza** (programma contro fondo):
  $p(k)=S(L_{reg}-L_{FS};-110,-90)\,\big[\tau+(1-\tau)\,S(L-L_{min};3,9)\big]$, con $L_{reg}$ livello medio dell'intorno di
  1 ERB e $L_{min}$ minimo lento per bin (scende subito, sale di 1 dB/s). Un parziale stazionario resta presente; il
  fruscio di fondo stazionario no.
- **Onset**: flusso positivo dei livelli di banda ERB, $t=S(\phi-\bar\phi;0{,}8,3)$. **Sibilanza**: quota di energia
  4–11 kHz $q$ e sua flatness $f$, $\sigma=S(q;0{,}25,0{,}6)\,S(f;0{,}15,0{,}4)$. **Livello HF** $L_{HF}$ (2–16 kHz), riferimento
  lento $L_{HF,ref}$ (salita 3 s, discesa 1 s), **brillantezza** $B=L_{HF}-L_{150..2000}$.

### 3.2 Picchi ed eccesso "leave-one-out"
**Picchi**: massimi locali di $L$ con qualità morbida
$q=S(\text{prominenza};1,3\,\mathrm{dB})\cdot S(L-L_{max,loc};-24,-12\,\mathrm{dB})$ (prominenza entro $\pm\max(3\text{ bin},0{,}25\,\mathrm{ERB})$,
massimo locale entro $\pm0{,}5$ ERB); posizione e livello interpolati parabolicamente. Decisioni continue: un piccolo
cambiamento di livello non fa entrare o uscire picchi.

**Eccesso** del picco $i$: retta $\ell_i(E)$ ai minimi quadrati pesati sui picchi vicini entro $\pm1{,}5$ ERB, **escluso il
picco stesso**, con pesi
$$w_j=q_j\,\big(1-S(|\tau_j-\tau_i|;0{,}25,0{,}5)\big)\,\big(1-S(|L_j-L_i|;18,30)\big)$$
(vicini dello stesso tipo e di livello confrontabile). $d_i=q_i\max(0,L_i-\ell_i(E_i))$, distribuito sui bin con una gaussiana
di larghezza $\sigma=0{,}5-0{,}38\cdot\mathrm{Detail}$ ERB, tagliata a $3\sigma$.

*(v0.2)* Servono $\sum w_j\ge1{,}5$ e almeno mezzo vicino di peso **sotto** il picco. Estrapolando la retta verso il basso dalle sole
parziali superiori la fondamentale di un basso a 55 Hz risultava 9 dB troppo forte e il suo taglio finiva sull'armonica successiva;
verso l'alto invece si può estrapolare, perché sopra la formante di un cantante lo spettro cala così ripido che non resta nulla di
confrontabile. Se entro $\pm1{,}5$ ERB i vicini non bastano si usano i tre picchi più vicini per lato: a 350 Hz di fondamentale le
parziali attorno a 700 Hz distano 3–5 ERB.

**Persistenza** *(v0.2: legata agli eventi)*: $X_p\leftarrow X+a(X_p-X)$ con $a=1-(1-a_p)\,p(k)$,
$\tau_p=0{,}15+1{,}05\cdot\mathrm{Selectivity}$ s. L'evidenza avanza solo mentre il bin porta programma e nelle pause resta
ferma: uno squillo eccitato da ogni colpo di batteria accumula evidenza da un colpo all'altro. L'evidenza istantanea è
invece pesata per la tonalità, $X_i=S(\tau;0{,}16,0{,}30)\,X$: nel rumore conta solo ciò che persiste alla stessa frequenza.

### 3.3 Analisi lunga della banda bassa *(v0.2)*
Una seconda FFT di sola analisi, $N_L=8192$ punti a 44,1/48 kHz (scalata con la frequenza), finestra di Hann, sui campioni
**già passati**, ogni 512 campioni circa: nessuna latenza aggiunta. Ha un analizzatore proprio (§3.1–3.5) e un bersaglio di
riduzione proprio $r_L$. Serve perché a $N=2048$ le armoniche di un basso a 55 Hz distano 2,3 bin.

Proiezione sui bin principali, pesata per la potenza (il bin principale riceve il taglio del parziale che ne porta
l'energia; un massimo semplice tagliava troppo il rumore), poi **il maggiore** fra i due tagli:
$$\tilde r(k)=\frac{\sum_{j\in k}P_L(j)\,r_L(j)}{\sum_{j\in k}P_L(j)},\qquad r(k)\leftarrow\max\big(r(k),\,w(k)\,\tilde r(k)\,p(k)\big),\qquad w(k)=1-S(f;f_1,1{,}8f_1)$$
con $f_1=\mathrm{clamp}(20\,\Delta f;500;2500)$ Hz ($\Delta f$ = risoluzione del modo). La presenza $p(k)$ del frame **attuale**
impedisce al taglio di restare dopo che la nota è finita. L'analisi lunga vede ciò che quella principale confonde (il basso),
quella principale ciò che la finestra lunga impasta (le parziali di una voce, che si muovono): sostituire l'una con l'altra
costava un terzo dei tagli attorno a 700 Hz sul canto.

### 3.4 Gobbe di lungo periodo *(v0.2)*
Su una griglia di 0,25 ERB, $e_t(g)$ è l'inviluppo dei picchi affidabili del frame (qualità e presenza ≥ 0,5, entro 30 dB dal
più forte in $\pm3$ ERB), lineare in dB fra picchi vicini; peso della base $u(g)=1$ entro 1 ERB da un picco, 0,25 entro 2;
peso del centro $c(g)=1-S(\text{dist};0{,}15,0{,}5)$ ERB. Per due scale di vicinato, **1–3 ERB** (risonanze fisse) e **2–6 ERB**
(risonanze larghe):
1. deviazioni **con segno** del centro dalla retta attraverso i due lati, $\delta_t$, e dalle rette di ciascun lato,
   $\delta^l_t,\delta^r_t$, calcolate solo se entrambi i lati hanno peso ≥ 2 **nello stesso frame**;
2. validità $j_t=1-S(\max(|\delta^l_t|,|\delta^r_t|);12,24\,\mathrm{dB})$: ciò che sta 12–24 dB sopra a tutto è un componente a sé (una
   nota, una fondamentale), non una risonanza di ciò che lo circonda;
3. confronto fra simili: $j_t$ è moltiplicato per $\max\big(\mu,\;1-S(|\tau_c-\bar\tau_{lati}|;0{,}25,0{,}5)\big)$, cioè parziali con parziali e
   rumore con rumore; il tono di un rullante sta sopra il suo stesso rumore a ogni colpo e perdeva 1,8 dB al default. Anche uno
   squillo è un tono dentro il rumore: per lui la regola si ritira quando Selectivity supera il 50 % ($\mu$, §3.5);
4. medie correnti $\bar\delta,\bar\delta^l,\bar\delta^r$ con peso $c\,j_t$, prima aritmetiche poi con memoria di $2{,}5+7{,}5\,v$ s di programma
   ($v$ = quanto la sorgente è una voce, §3.7: in 2,5 s di canto stanno solo tre-cinque vocali, e la loro media somiglia ancora
   a una serie di risonanze);
5. evidenza $X_s$ (o $X_w$) $=\max(0,\bar\delta)\cdot S\!\big(\tfrac{\min(\bar\delta^l,\bar\delta^r)}{\max(\bar\delta^l,\bar\delta^r)};0{,}1,0{,}4\big)\cdot S(\text{visto};0{,}1,0{,}4\,\mathrm s)\cdot S(\text{copertura};0{,}1,0{,}3)$.

I picchi che si muovono (formanti, melodie) si annullano nella media con segno; le gobbe ferme restano. *Scartato:* prendere
la parte positiva di ogni frame (tagliava le formanti fino a −2,8 dB); mediare prima l'inviluppo e confrontare dopo
(mescolava istanti diversi: raffiche di rumore sotto la fondamentale di una voce davano fino a −2 dB di taglio falso); una
penalità sulla dispersione $\bar\delta-\kappa\sigma$ (perdeva più risonanza di quanta voce proteggesse).

### 3.5 Profilo delle note *(v0.2)*
Dentro un frame una fondamentale non ha vicini sotto di sé: la risonanza di una cassa si vede solo **fra note diverse**. Per i
picchi tonali ($\tau\ge0{,}6$) di ogni frame, con $o_t$ scostamento del frame dal profilo (mediana dei punti già noti, media dei
livelli finché sono meno di tre):
$$Q(g)\leftarrow Q(g)+\tfrac{w}{\text{visto}(g)}\big(10^{(L_i-o_t)/10}-Q(g)\big),\qquad w=1-S(|g-g_i|;0{,}15,0{,}5\,\mathrm{ERB})$$
memoria 2 s, fiducia $S(\text{visto};0{,}045,0{,}15\,\mathrm s)$. La media è in **potenza**: conta l'attacco della nota, poco il suo
decadimento (in dB una risonanza di +10 si riduceva a +4). La gobba è l'altezza sopra la retta attraverso i due lati, con
simmetria rispetto alle due medie e la regola dei 12–24 dB del §3.4. Peso complessivo
$\mu=(1-v)\,S(\mathrm{Selectivity};0{,}5,0{,}75)$, con $v$ del §3.7: le formanti medie di una voce hanno la stessa forma. L'evidenza di
lungo periodo è $\max(\text{gobbe},\mu\cdot\text{note})$ per ciascuna scala. Costo sulle linee pulite: nel rapporto di validazione, §3.

### 3.6 Udibilità: modello di mascheramento *(v0.2, `MaskingModel`)*
L'eccesso risonante è trattato come il rumore di un codificatore percettivo; il segnale **senza** eccesso è ciò che lo maschera.
Su bande di 0,5 Bark, con $s(k)$ evidenza in dB e $I$ intensità (seno a fondo scala = 96 dB SPL):
$$R(b)=\sum_{k\in b}I(k)\,(1-10^{-s(k)/10}),\qquad B(b)=\sum_{k\in b}I(k)\,10^{-s(k)/10}$$
$B$ è diffuso con le pendenze di PEAQ (27 dB/Bark verso il basso, $\max(4;\,24+230/f-0{,}2L)$ verso l'alto) e normalizzato;
offset $O=t\max(15{,}5+z;24{,}5)+(1-t)\,5{,}5$ dB ($t$ tonalità); soglia $T=\max(T_q,\,M\,10^{-O/10})$ con $T_q$ soglia in quiete di
Terhardt. Peso della banda $S(10\log_{10}R/T;-3,3)$; il bin prende il **massimo** delle due bande attorno a sé (interpolando, la
banda vuota fra due parziali dimezzava il peso di un rimbombo ben udibile). Al più 200 analisi al secondo. "In stile" MPEG/PEAQ,
non conforme agli standard.

### 3.7 Formanti *(v0.2, `FormantTracker`)*
Da un frame proprio di 2048 campioni (43 ms, Hann) in ogni modo di qualità — quello di Low Latency è più corto di un periodo
glottico, quello di Ultra copre due vocali. Autocorrelazione della banda sotto 5,5 kHz come DFT inversa della potenza
pre-enfatizzata (equivale a decimare), finestra di ritardo gaussiana da 60 Hz, LPC di ordine 12 (Levinson-Durbin), inviluppo
$1/|A|^2$. Candidati: i primi tre picchi fra 150 e 2800 Hz con prominenza ≥ 2 dB e larghezza a −3 dB < 600 Hz (fino a 3200 Hz una
risonanza del microfono attorno a 3 kHz passava per terza formante e il suo taglio si dimezzava). Maschera
$F(k)=c_v\max_i\big(1-S(|f-F_i|;h_i,2h_i)\big)$, $h_i=\max(\tfrac{B_i}2,\tfrac{\mathrm{ERB}(F_i)}2)$, con decadimento di 100 ms. Confidenza di voce $c_v$:
$S(\bar\tau_{100..2000};0{,}35,0{,}6)$, per 0,3 se i candidati sono meno di due, mediata su 60 ms.
**Quanto la sorgente è una voce**, $v$: 1 in Vocal Integrity, $c_v$ mediata su 2 s in Hybrid, 0 negli altri modi.

### 3.8 Profilo del brano *(v0.3, `SongProfile`, `LongTermEvidence`)*
Le medie di lungo periodo della v0.2 dimenticano dopo 2,5 s (10 s per una voce) e ripartono da zero a ogni avvio: una risonanza fissa è
riconosciuta dopo circa un secondo, e un bounce che parte altrove taglia in modo diverso. Il profilo è la stessa evidenza **senza oblio**,
mediata su tutta la canzone, su una griglia che non dipende da frequenza di campionamento né da qualità: numeri ERB da 1 a 43 a passi di
0,25 (169 punti). Per l'analisi collegata, la banda bassa e ciascun canale contiene le gobbe strette e larghe (§3.4; simile contro simile, e
anche toni fra rumore), quelle del confronto fra note (§3.5) e, per le voci, l'altezza $h(z)$ della media dei livelli delle parziali
sopra la retta dei vicini a 0,75–1,5 ERB su entrambi i lati; poi il fondo (5° percentile del livello di ogni regione), il livello medio
2–16 kHz, la quota di voce, il taglio di banda e lo spettro medio (§3.9).

Quando un profilo è in uso, a ogni ripartenza l'evidenza persistente $X_p$ parte dalle gobbe strette del brano, $X_s$ e $X_w$ sono quelle del
brano (senza smussatura nel tempo), e fondo, riferimento HF e quota di voce partono dai suoi valori. Imparare non cambia il suono.

**Sulle voci il brano giudica meglio degli ultimi secondi**: dopo molte vocali le formanti di una nota tenuta si mediano, una risonanza no. Con
$\varphi_v=S(h;4,8\,\mathrm{dB})$ il fattore $1+v\varphi$ del §4 diventa
$$1+v(\eta-1),\qquad\eta=u+(3-u)\,\varphi_v,\quad u=0{,}6\,(1-\mathrm{sel}),$$
cioè il taglio triplica dove il picco resta in tutta la canzone e scende fino a un terzo (Selectivity 50 %) dove è solo la formante di una
nota tenuta. Usata come *quantità* di taglio la stessa evidenza arrivava a −3 dB di danno; come *giudice* no.

| Prima nota: taglio dei primi 100 ms rispetto a quello a regime | v0.2 | con il profilo |
|---|---|---|
| tono con altezza che scivola, 3,2 kHz | 1 % | 124 % |
| pizzicata, 165 Hz, Selectivity 75 % | 0 % | 79 % |
| rumore rosa, 3 kHz | 11 % | 166 % |
| voce sintetica, 3,5 kHz | 5 % | 82 % |
| pizzicata, 900 Hz | 0 % | 16 % |
| linea di basso, 220 Hz | 0 % | 5 % |

Le ultime due restano affidate all'evidenza che la singola nota raccoglie: la gobba del brano a quella frequenza non passa la soglia di default.
Lo stesso passaggio suonato da due punti d'avvio diversi differisce in media di 0,9–2,2 dB nei primi 100 ms (prima 2,0–3,6) e di 0,04–0,12 dB
dopo 1–2 s, 0,54 per la voce sintetica (prima 0,1–2,6). Dodici cantanti di VocalSet, profilo imparato da **altre** loro registrazioni con la stessa
risonanza (danno: banda peggiore della registrazione pulita; presa netta: cambiamento a una risonanza aggiunta di +10 dB meno quello della pulita, media
400–6000 Hz): canto dritto, presa −0,56 → −0,77 dB con meno danno (−2,06 → −1,67); vibrato −0,44 → −0,67 (−1,21 → −1,09); parlato −0,72 → −0,79
(−0,70 → −0,55).

### 3.9 Riferimento *(v0.3, ZRM: `SpectrumAverage`, `ToneMatch`)*
**Spettro medio** in sesti d'ottava da 20 Hz a 20 kHz, densità in dBFS/Hz: potenze $|X|^2$ di frame da 8192 punti (Hann), sommate sui canali; lo
stesso codice misura il file di riferimento e il brano mentre viene imparato (differenza 0,17 dB, test). Contano i frame con loudness pesata K
sopra −70 dB e sopra la media meno 30 dB; il gradino della soglia (1 dB) conta in parte, così una frazione di dB non sposta interi gruppi
di frame. Con 10 dB, come per la loudness, l'EQ del riferimento cambiava quali frame deboli contavano (respiri, consonanti, ricchi
di acuti): uno shelf di +4 dB si leggeva +7. I frame esclusi danno il livello delle **pause** $P(b)$.

**Curva**, calcolata una volta e poi ferma. Con $S$ lo spettro del brano e $R$ quello del riferimento, sulle bande che entrambi contengono
(entro 60 dB dalla loro banda più forte e sotto un eventuale passa-basso):
$$\Delta(b)=R(b)-S(b)-\overline{(R-S)}_{100\,\mathrm{Hz}-10\,\mathrm{kHz}},$$
oltre gli estremi l'ultimo valore, che svanisce in un'ottava; poi una gaussiana larga mezz'ottava a metà altezza. Limiti: dove servirebbe un
aumento di oltre 12 dB nulla (contato: il riferimento non si adatta); aumenti moltiplicati per $S(S(b)-P(b);9,15)$ (il brano deve sporgere dalle
sue pause) e per $1-S(\max(X_s,X_w);2,5)$ (non sulle risonanze fisse); portata morbida
$$G(b)=\mathrm{Amount}\cdot r\tanh\frac{\Delta(b)}r,\qquad r=\mathrm{Range}\big(1-\tfrac13(1-S(f;70,140))\big).$$
**Filtri** *(sull'uscita, in ogni modo)*: 29 campane a fase minima a $25\cdot2^{j/3}$ Hz, larghe mezz'ottava; ciascuna prende $G$ al proprio centro diviso
per una costante di progetto (quanto si sommano le gonne quando tutte chiedono lo stesso, circa 2,2). Nessun adattamento: con campane a mezza ottava una
gobba larga un'ottava arrivava al 62 %, con queste l'errore è 0,3 dB RMS. Un guadagno a banda larga mantiene la potenza pesata K del brano. Rampe di 2 s.

Distanza dal bilanciamento del riferimento (terzi d'ottava lisciati a un'ottava, 100 Hz–10 kHz, livelli allineati), RMS: rumore rosa contro una
copia inclinata 1,77 → 0,31 dB; voci contro lo stesso brano con un EQ noto 1,8 → 0,5–0,9 dB; contro un altro brano 1,6–2,6 → 1,2–1,5 dB. Loudness
invariata entro 0,03 dB. È un EQ statico: il fruscio nelle pause sale quanto la voce in quella banda.

### 3.10 LEARN *(dalla v0.3 alla v0.5, ZLS: `SettingsSearch`; dalla v0.6: §15.2)*
Otto secondi di programma, poi **ogni candidato è un passaggio completo del motore** sul pezzo catturato, due volte: com'è, e con quattro
risonanze note (sonde, +8 dB, Q 10) messe dove non risuona nulla, una per quarto di 400 Hz–8 kHz. Dove il pezzo risuona lo dice il suo profilo:
$J(k)=(1-v)\max(X_s,X_w)+v\,h\,S(h;3,5)$. Misure prese dai soli tagli $C(k,t)$:
- *tolto*: metà la presa alle sonde $\big(\overline{C_{sonda}}-\overline{C_{pulito}}\big)/8$ (media delle quattro, fra 0 e 1), metà la media di $\min(C,J)/J$ dove $J\ge3$ (solo le sonde se il pezzo non ha risonanze confermate);
- *collaterale*: taglio medio pesato con l'energia dove $J<1{,}5$, in dB;
- *sfarfallio*: variazione media del taglio da un frame al successivo dove agisce.

64 candidati di Halton su intervalli musicali (Depth 0,15–1; Sensitivity 0,2–0,9; Selectivity 0,15–0,85; Detail 0,25–0,85; Release 60–400 ms; Character
0,2–0,8), poi otto attorno a ciascuna scelta. *Naturale*: il più tolto con collaterale ≤ 0,25 dB; *leggera*: il più delicato che toglie almeno il 60 %
di quella; *decisa*: il più tolto entro 0,6 dB, solo se è almeno 2 punti in più. Sfarfallio ≤ 0,3 dB. Le regole della v0.2 (§11) propongono ancora
De-Ess e aria. Stesso ingresso, stesse proposte; non si misura mai la somiglianza con l'ingresso, e sceglie l'utente.

## 4. ZRCE / ZRCS — riduzione (`Engine/ZRCS/ResonanceControl.h`)

**Evidenza** *(v0.2)*: $s=\max\big((1-\mathrm{sel})X_i+\mathrm{sel}\,X_p,\;\mathrm{sel}\,X_s,\;(1-S(\mathrm{Detail};0,0{,}5))\,X_w\big)$.
Le risonanze larghe entrano solo con Detail sotto il 50 %: una gobba larga non si distingue da quelle naturali dello spettro
senza un modello della sorgente.

**Conferma** *(v0.2)*: $\varphi=S(\max(X_s,X_w);3,7\,\mathrm{dB})$. Un picco fermo da secondi non è una formante in movimento: la soglia
scende fino a metà e le protezioni si ritirano. **Sulle voci no** ($v\to1$): le formanti di una nota tenuta e quelle alte di un cantante
restano ferme anch'esse. Lì le protezioni restano, la soglia è 1,1 dB più alta e il taglio di ciò che la supera raddoppia: le formanti
naturali sporgono meno delle risonanze, quindi una soglia più alta con un taglio più ripido costa loro meno a parità di effetto.

$$\theta(k)=\max\Big(0{,}5;\;\big(\theta_0+1{,}1\,v-\mathrm{tilt}\cdot\log_2\tfrac{f}{1\,\mathrm{kHz}}\big)\big(1-\tfrac{(1-v)\varphi}2\big)-\beta(k)\Big),\qquad\theta_0=9-7{,}5\cdot\mathrm{Sensitivity}$$
$$r(k)=1{,}5\cdot\mathrm{Depth}\cdot\mathrm{Amount}\,(1+v\varphi)\,D_\beta(k)\,\kappa(s-\theta)\,\rho(f)\,p(k)\,(1-\mathrm{tp}\,t)\,\big(1-\pi(k)(1-(1-v)\varphi)\big)\,\big(1-a_o(1-m(k))\big)$$
- $\kappa$: ginocchio quadratico (3 dB in Soft, 0,5 dB in Hard). In Hard serve anche $S(L-L_{FS};-48,-36)$; in Soft la rilevazione è
  relativa e quindi indipendente dal livello (test: differenza < 1 dB fra −30 e −6 dB d'ingresso).
- $\rho(f)$: range Low/High con rampe di mezza ottava; $m(k)$: udibilità (§3.6), $a_o$ = Audible Only.
- *Provato e scartato*: togliere dalla conferma le gobbe tipiche di quella voce (nessun effetto: sono poche e isolate); spostare la regola dei
  12–24 dB a 18–30 o toglierla (nessun guadagno sulle voci, più danno sugli archi).
- $\pi=1-(1-\mathrm{cp}\cdot\mathrm{mov})\big(1-\mathrm{cp}\,F(k)-\tfrac{\mathrm{cp}}2\,\mathrm{id}(f)(1-c_v)\big)$: carattere. $\mathrm{mov}=1-X_p/\max(0{,}5,X_i)$ è il
  picco che non resta alla sua frequenza (zero quando decide l'evidenza di lungo periodo, ferma per costruzione); $F$ le formanti seguite; $\mathrm{id}(f)=S(f;120,220)(1-S(f;2200,3500))$ la regione fissa
  delle vocali, che conta solo quanto non si riconosce una voce.
- De-Ess: $+0{,}75\cdot\mathrm{DeEss}\cdot\sigma\cdot\mathrm{clamp}(L_{HF}-L_{HF,ref}-2;0,12)$ su 4–11 kHz.
- **Max Cut** *(v0.2: con pendenza)*: $r\le\mathrm{clamp}(\mathrm{MaxCut}+\mathrm{tilt_{MC}}\log_2\tfrac f{1\,\mathrm{kHz}};0;24)$ (test: mai superato).

Il fattore 1,5 compensa la sottostima dell'eccesso di una risonanza la cui gonna solleva anche i vicini.

**Bande** *(v0.2, `BandCurves`)*: $w_b(f)=\exp\big(-\tfrac12(\log_2(f/f_b)/s_b)^2\big)$, $s_b=\mathrm{Focus}/2{,}355$ ottave;
$\beta=\sum_bw_b\,\mathrm{Sens}_b$ (dB), $D_\beta=\prod_b(1+w_b(\mathrm{Depth}_b-1))$, attack e release moltiplicati per
$\prod_b(\mathrm{Att}_b)^{w_b}$ e $\prod_b(\mathrm{Rel}_b)^{w_b}$.

## 5. ZTCE — coerenza temporale (`Engine/ZTCE/*`)

1. Smussatura in frequenza della curva bersaglio con gaussiana di 0,25 ERB (almeno 0,8 bin): nessun bin isolato.
2. Per bin, in dB: $y\leftarrow t+a(y-t)$ con $a$ di attack se il guadagno si allontana da 0 dB e di release altrimenti,
   $\tau(f)=\tau_{1k}\cdot\mathrm{clamp}((1000/f)^{0{,}35};0{,}5;2)$ (più veloce in alto), per il moltiplicatore delle bande.
3. Limite di velocità: 400 dB/s per la riduzione, 200 dB/s per il lift.

*Provato e scartato (v0.2):* un attack che dipende dall'evidenza (30, 60, 90 ms dove è debole) abbassa l'indicatore di rumore
musicale del 9 % e il taglio del 14 %: a parità di taglio non migliora.

## 6. ZHRE / ZAPEI — enhancement

### 6.1 Lift spettrale (`SpectralAir.h`)
Guadagno lento sullo spettro esistente (nessuna frequenza nuova):
$$E(k)=\mathrm{Ceiling}\big[\mathrm{Mid}\,e^{-\frac12(\log_2(f/5000)/0{,}7)^2}+\mathrm{High}\,S(\log_2f;\log_28k,\log_214k)\big]\cdot\lambda_{Z}\cdot p(k)\cdot(1-S(f;0{,}40f_s,0{,}45f_s))$$
$$\lambda_Z=\big(1-0{,}7\,\mathrm{dyn}\,S(L_{HF}-L_{HF,ref};-6,6)\big)\big(1-0{,}8\,S(B;-14,-4)\big)\big(1-\mathrm{sp}\,\sigma\big)$$

### 6.2 Generatore armonico (`HarmonicExciter.*`)
Parallelo, solo armoniche; *(v0.2)* a $4f_s$ invece di $2f_s$, in due stadi: $1\times\leftrightarrow2\times$ con 127 prese (banda passante fino a
20 kHz, attenuata da 24 kHz a 48 kHz; 63 prese in Eco, Low Latency e Zero Latency), $2\times\leftrightarrow4\times$ con 23.
$x_{hp}=\mathrm{HP}_2(x,3\,\mathrm{kHz})$, $u=g\,x_{hp}$, $g=1+9\cdot\mathrm{Excitation}$, $f(u)=\tanh(u+b)-\tanh b$;
ADAA del primo ordine $y_n=\frac{F(u_n)-F(u_{n-1})}{u_n-u_{n-1}}$ con $F(u)=\ln\cosh(u+b)-u\tanh b$; sottrazione della parte lineare
$f'(0)\,r_n$, $r_n=\frac{u_n+u_{n-1}}2$.

**Timbre** *(v0.2)*: $b=0{,}6\cdot\mathrm{Timbre}$. Con $b=0$ restano solo le dispari; vicino a $b=0{,}66$ si annulla $\tanh'''$ e dominano le pari.
Misurato (seno a 3,5 kHz), pari rispetto alle dispari: 0 % → −138 dB; 25 % → −8 (è il suono della v0.1); 50 % → −2;
75 % → +3; 100 % → +7 dB.

*Componente in fase (Bussgang).* Un saturatore compressivo meno la sua pendenza per piccoli segnali contiene ancora una componente
in fase con l'ingresso: per $u=A\cos\theta$ il termine cubico dà $\tfrac34c_3A^3$ alla fondamentale, tre volte la terza armonica.
Sommata in parallelo **taglia** la banda d'ingresso (misurato prima della correzione: −4,1 dB su un seno a 12 kHz di ampiezza 0,3
con Density 1); con più componenti il guadagno in fase dipende dalla frequenza. Rimedio: regressione ai minimi quadrati, in corsa,
su quattro regressori $g_0=r$, $g_i=\mathrm{HP}_2(g_{i-1},2{,}7f_{src})$:
$$y_h=y-\textstyle\sum_i k_ig_i,\qquad (R+\rho I)\,k=r_{yg},\quad \rho=10^{-3}\,\mathrm{tr}R,$$
correlazioni mediate da due poli in cascata (2 × 2,5 ms), soluzione di Cholesky ogni 8 campioni, coefficienti interpolati
linearmente. Poi $h=\mathrm{LP}_2(\mathrm{HP}_2(y_h/g,4{,}8\,\mathrm{kHz}),\min(0{,}42f_s,20\,\mathrm{kHz}))$ e decimazione. Ampiezza:
$\mathrm{Density}\cdot\lambda_Z\cdot g_{noise}\cdot g_{supp}\cdot12$.

*Aliasing*, componenti non armoniche in 20 Hz–20 kHz, seno di ampiezza 0,5 con Density e Excitation al 100 % a 48 kHz: da −88 dB
(3,5 kHz) a −78 dB (15 kHz); la v0.1 a 2× stava fra −50 e −61 dB da 7 a 15 kHz. I valori "sotto −104 dB" pubblicati con la v0.1 erano
misurati a 1, 3,5, 6 e 12 kHz: a 1, 6 e 12 kHz (sottomultipli di 48) gli alias cadono sulle armoniche e non si vedono.

### 6.3 Restauro della banda *(v0.2, `BandRestorer`; con Algorithm v0.6: §15.1)*
**Rivelatore**: spettro medio di lungo periodo (3 s di programma) in bande di 250 Hz; un taglio è la frequenza più bassa in cui la media
delle tre bande sotto supera di almeno 25 dB **tutto** ciò che sta sopra, tenuta per 1,5 s. Un'attenuazione naturale, per quanto
scura, perde pochi dB su quella distanza.
**Generazione**: lo stesso generatore con $b=0{,}6$ (seconde armoniche) prende l'ottava sotto il taglio $f_c$, con il livello d'ingresso
normalizzato dall'inviluppo della sorgente (la seconda armonica cresce con il quadrato), e la restituisce sopra $f_c$ (passa-alto
del 4° ordine). Il livello continua la pendenza $m$ dell'ottava sotto il taglio, con 6 dB/ottava di margine:
$$\rho=\frac{\sum_{f>f_c}10^{(L_c+(m-6)\log_2(f/f_c))/10}}{\sum_{f_c/2}^{f_c}\bar P},\qquad g=\mathrm{Restore}\cdot\min\big(10;\sqrt{\rho\,P_{src}/P_{gen}}\big),$$
$P_{src}$ e $P_{gen}$ inseguiti con 5 ms. La quantità è sempre dell'utente e non dipende dal taglio trovato (§ brevetti).

## 7. ZSCI e ZSB — coordinamento, stereo e budget

**Regole ZSCI**: $E_c(k)\leftarrow E(k)\,\big(1-S(R_c(k);0{,}2;1{,}5)\big)\,\big(1-S(\mathrm{Depth}\cdot\mathrm{Amount};0;0{,}5)\,\varphi(k)\big)$. Il primo fattore toglie il lift
dove si riduce ed è applicato due volte: sulle curve bersaglio (così il budget vede ciò che verrà applicato) e sui guadagni già
smussati. Il secondo *(v0.2)* lo toglie da una risonanza **confermata** ($\varphi$, §4) anche mentre il suo taglio riposa, fra due note o
quando il picco cade fra due parziali: senza, in quei momenti l'aria restituiva ciò che il taglio aveva tolto. Voce sintetica con una
risonanza a 6 kHz: in serie tornano 1,4 dB dei 2,0 tolti, coordinate 0,0. $g_{supp}=1-S(\bar R_{5..16k};0{,}5;4)$: niente armoniche dove la
soppressione toglie energia HF.

**Link adattivo** *(v0.2, L/R)*: $\ell(k)=1-(1-\mathrm{Link})(1-\gamma^2(k))$, con $\gamma^2=\frac{|\overline{X_LX_R^*}|^2}{\overline{|X_L|^2}\,\overline{|X_R|^2}}$ mediata su
150 ms: dove i canali portano lo stesso segnale tagli indipendenti sposterebbero l'immagine.
**Bilanciamento Mid/Side** *(v0.2)*: i bersagli di M e S sono moltiplicati per $\min(1,1\mp b)$, $b\in[-1,1]$, separatamente per tagli e aria.

**Vettore di trasformazione** (per frame, sulle curve bersaglio):
$$\mathbf d=\Big[\tfrac{D_{res}}{3\,\mathrm{dB}},\tfrac{D_{bright}}{2\,\mathrm{dB}},\tfrac{D_{harm}}{0{,}1},\tfrac{D_{trans}}{2\,\mathrm{dB}},\tfrac{D_{stereo}}{1{,}5\,\mathrm{dB}}\Big]$$
- $D_{res}=\sum P R/\sum P$; $D_{bright}=|\Delta(\text{quota di energia }2..16\,\mathrm{kHz})|$ in dB, al primo ordine;
- $D_{harm}$ = ampiezza relativa delle armoniche generate; $D_{trans}=t\cdot\overline{R}_{1..8k}$; $D_{stereo}=\overline{|R_L-R_R|}$.

$$J=\mathbf d^T W\mathbf d,\qquad W=\begin{bmatrix}1&0{,}3&&&\\0{,}3&1&&&\\&&1&&\\&&&1{,}5&\\&&&&1{,}5\end{bmatrix},\qquad J_{max}=(0{,}25+9b^2)\cdot m$$
($b$ = Spectral Budget, $m=0{,}5$ in Mix Bus, illimitato con $b=1$ e in Creative). Se $J>J_{max}$: bisezione su $\lambda_e\in[0,1]$ (scala
dell'enhancement) con $\lambda_r=1$; se non basta, $\lambda_e=0$ e bisezione su $\lambda_r$. Le scale scendono in ~2 frame e risalgono in
0,4 s. Il costo è un vincolo di coordinamento, non una misura della qualità.

## 8. Uscita

- Percorso dry ritardato della latenza; mix $y=\mathrm{mix}\cdot g_m\,y_{wet}+(1-\mathrm{mix})\,y_{dry}$.
- **Ascolto** *(v0.2)*: il percorso principale porta sempre il segnale elaborato; Reduction Only, Enhancement Only e l'ascolto di una banda
  usano una **seconda** versione sintetizzata, così ascoltare non cambia ciò a cui reagiscono generatore e budget. Vale
  $x_{dry}-\text{tolto}+\text{aggiunto}=y$ (test).
- **Gain Match a loudness uguale** *(v0.2)*: $g_m=\mathrm{clamp}\big(\sqrt{\overline{K(y_{dry})^2}/\overline{K(y_{wet})^2}};0{,}25;4\big)$ con pesatura K di
  BS.1770-5, 1,5 s di media, 0,1 s di assestamento dei filtri, fermo sotto −70 LUFS.
- **Misuratore LUFS** *(v0.2)*: 400 ms, 3 s, integrata con soglia assoluta −70 LUFS e relativa −10 LU, su istogramma da 0,1 LU (memoria
  fissa); entro 0,03 LU dai segnali EBU Tech 3341.
- **Limitatore true-peak** *(v0.2)*: rivelatore a 8 fasi con 32 prese per fase (sinc con finestra di Kaiser, β = 8); guadagno richiesto → minimo su
  1,5 ms → release 80 ms → media mobile di 1,5 ms, così il guadagno è arrivato quando arriva il picco. Ritardo 16 + 72 = 88
  campioni a 48 kHz. L'esempio a 4 fasi e 12 prese della raccomandazione leggeva 0,15–0,2 dB di meno sui segnali ricchi in alto e il
  limitatore lasciava passare 0,14 dB; ora al più 0,08 dB su nove segnali a 44,1, 48 e 96 kHz.
- **Soft clip**: lineare fino a 3 dB sotto il soffitto $c$, poi $k+(c-k)\tanh\frac{|x|-k}{c-k}$; nessuna latenza, controlla solo i picchi dei campioni.

## 9. Zero Latency *(v0.2, `Engine/ZRCS/DynamicBank.*`)*

La STFT (2048 punti, passo 512) analizza soltanto; l'audio passa per dodici campane e due filtri d'aria in serie, a variabili di stato
con integrazione trapezoidale. Con $A=10^{G/40}$, $g=\tan(\pi f/f_s)$, $k=1/(QA)$:
$$a_1=\tfrac1{1+g(g+k)},\;a_2=ga_1,\;a_3=ga_2,\quad v_3=x-s_2,\;v_1=a_1s_1+a_2v_3,\;v_2=s_2+a_2s_1+a_3v_3,$$
$$s_1\leftarrow2v_1-s_1,\;\;s_2\leftarrow2v_2-s_2,\qquad y=x+\tfrac1Q\big(A-\tfrac1A\big)v_1.$$
$A$, $g$ e $1/Q$ si muovono campione per campione lungo un passo: a gradini creerebbero bande laterali.

**Adattamento della curva** a ogni frame: una campana in uso segue il punto più alto entro 1/6 d'ottava; le campane si mettono una dopo
l'altra dalla più profonda, ciascuna con la larghezza del suo picco a metà profondità per 0,8, e si sottraggono dalla curva (i dB in
cascata si sommano); quelle libere prendono i picchi rimasti più alti; due passate correggono le profondità per le gonne sovrapposte.
Un picco riceve una campana da 0,35 dB e la tiene fino a 0,1 dB. Il fattore 0,8 minimizza l'errore (0,26 dB RMS con otto picchi, 0,37 senza).
Aria: campana a 5 kHz con Q 0,83 e shelf a 10,6 kHz con Q 0,9. Le armoniche arrivano 37 campioni dopo, in parallelo: sono frequenze nuove
e non creano filtri a pettine.

**Il costo è il tempo**: nessun campione è trattenuto, ma il taglio arriva dopo il suono. Nella v0.2 una parziale che sale di 12 dB era tagliata a
metà dopo 51 ms (20 ms in Balanced, rispetto all'audio allineato): metà finestra (21 ms), attesa del frame e lisciamento dei livelli (40 ms).

**Ciò che è noto resta nei filtri** *(v0.3)*. Fra due note resta il taglio che il passato giustifica da solo, $r_n(k)$: la formula del §4 con
evidenza $\max(X_p,\mathrm{lungo\;periodo})$ (la nota successiva supererà i vicini di quanto hanno fatto in media le ultime), senza presenza
né transienti, con l'udibilità media di quel posto (circa un secondo di programma). Con Transient Protection al 100 % non resta nulla: gli attacchi
sono protetti del tutto ($r_n$ è moltiplicato per $1-\mathrm{tp}^2$).

**Un'analisi corta fa da ponte** *(v0.3)*. 1024 punti, finestra di Hann che sale su 7/8 e scende sull'ultimo 1/8 (baricentro 6 ms nel passato), livelli
che salgono in 5 ms, ogni 256 campioni; la sua evidenza istantanea conta dove il vicinato è chiaramente tonale (tonalità 0,45–0,65) o dove il
picco sporge di 5–8 dB, quella persistente viene dall'analisi lunga. Entra solo finché quella è indietro: $b=p_{corta}\,S(\max(\Delta_{regione},\Delta_{parziale}-2);1,4\,\mathrm{dB})$, con
$\Delta$ il livello dell'analisi corta meno quello che la lunga riporta ancora e $p_{corta}$ la sua presenza. Sotto 350 Hz non entra (le parziali si confondono), pieno da 700. Il bersaglio:
$$r=\max\big(r_{lunga},\;b\,w(f)\,r_{corta},\;\max(b,1-p_{lunga})\,(1-\mathrm{tp}^2)\,r_n\big).$$
Mentre un suono continua, $b=0$ e $p=1$: tutto resta come nella v0.2. Con un profilo del brano le campane partono già impostate prima del primo
campione. Una finestra asimmetrica anche per l'analisi lunga accorciava il ritardo di 6 ms ma toglieva il 12 % del taglio sulle voci vere: scartata.
Frame ogni 256 campioni, analisi lunga ogni 512 (subito a un attacco); l'attacco conta mezza rampa delle campane.

| Note dopo una pausa di 1,2 s, risonanza a 3 kHz | 0–10 ms | 10–30 ms | 30–60 ms | a regime |
|---|---|---|---|---|
| v0.2 | −0,17 | −0,58 | −2,47 | −3,54 |
| v0.3 | −1,78 | −2,28 | −3,15 | −3,55 |

Una parziale che sale di 20 dB a 3 kHz: −4,8 dB dopo 20 ms (−6,4 dopo 150), prima nulla fino a 25 ms. Sulle voci mai usate, la quota del taglio di Balanced che manca scende
da 7,5–12,3 % a 5,1–8,1 %. Rumore bianco e rosa: nessun taglio, come prima.

## 10. CPU adattiva e SIMD *(v0.2)*

- **Eco** analizza un frame sì e uno no; un aumento di 6 dB in una di quattro bande (40–300–2000–7000–18000 Hz) fa analizzare subito.
- **Silenzio**: sotto −120 dBFS per 1 s e con tutti i guadagni a 0 dB non si analizza né si applica nulla. *(v0.3)* In Zero Latency l'analisi
  riposa anche quando nei filtri restano i tagli in attesa della nota successiva. Il rumore di fondo stimato non scende sotto −110 dBFS nel
  silenzio digitale: prima il fruscio che veniva dopo passava per programma per minuti.
- Il **generatore** riposa a guadagno zero; la decisione è presa al frame, quindi il risultato non dipende dal blocco dell'host.
- I **canali collegati** smussano una curva sola.
- **Kernel vettoriali** (`DSP/Simd`): FFT, FIR, saturatore ADAA, pesi dei vicini, diffusione gaussiana, smussature, livelli, applicazione dei
  guadagni. Due tabelle, AVX2 + FMA e portabile, scelte all'avvio; ogni kernel è confrontato con la versione portabile dai test. I filtri
  ricorsivi elaborano due canali per volta (SSE2).

## 11. Regole di Learn *(dalla v0.2 alla v0.5, `Engine/LearnCollector.h`, tolto nella v0.6: §15.2)*

Otto secondi di programma (le pause non contano), poi regole fisse: soglia = 95° percentile dell'evidenza + 0,5 dB, da cui Sensitivity;
Depth $=\mathrm{clamp}(0{,}25+0{,}05\,(\text{mediana dei massimi}-\text{soglia});0{,}25;0{,}75)$; Mid e High Air solo se la brillantezza $B$ è sotto −18 dB (fino al 40 e
50 % a −30); De-Ess dalla quota di frame sibilanti oltre il 6 % (fino al 50 %). Nessun addestramento: lo stesso ingresso dà lo stesso
risultato, e le misure sono mostrate.

## 12. Indicatori fuori linea *(v0.2, `Research/Python/zsp/`)*

- **Rumore musicale** (Uemura et al. 2008): $\ln\frac{\mathrm{kurt}(P_{out})}{\mathrm{kurt}(P_{in})}$ di rumore bianco che passa per i guadagni chiesti dal programma via
  sidechain, con $\mathrm{kurt}=E[P^4]/E[P^2]^2$ e ogni bin diviso per la sua media (rumore gaussiano: 6; autotest 6,01).
- **Forma sul programma** (Torcoli 2019): variazione della kurtosis lungo la frequenza dello spettrogramma pesato A, letta contro lo stesso
  segnale passato per un EQ statico con la curva media.
- **ANMR** (Kahles, Esqueda, Välimäki 2019): rapporto rumore/maschera pesato A dell'aliasing di un seno; sotto −10 dB è considerato
  inudibile. La nostra versione attraversa −10 dB dove la curva pubblicata, ma è 10–13 dB più ripida ai due estremi: serve a scegliere, non a
  certificare.
- **Rnonlin** (Tan, Moore, Zacharov, Mattila 2004): correlazione pesata in 40 bande gammatone; 1 = nessuna distorsione percepibile.

Nessuno di questi indicatori è stato validato con ascolti su soppressori di risonanze.

## 13. Aggiunte della v0.4

**Canali** (`Engine/Channels.h`). Fino a 16 canali; ogni canale ha un gruppo $g$, un flag "elaborato" e un peso di loudness $w$
(BS.1770: 1,41 per surround, laterali e wide, altrimenti 1). Lo spettro di un gruppo è la somma delle potenze dei suoi canali; analisi e
taglio sono del gruppo. L'LFE non è elaborato: riceve solo la latenza e lo stadio d'uscita. Loudness: $L=-0{,}691+10\log_{10}\sum_c w_c\,
\overline{y_c^2}$ con pesatura K.

**Istanze che si parlano** (`Engine/ZLINK/LinkBoard.*`). Ogni istanza pubblica su frame di 20 ms della timeline la densità del suo ingresso
(dBFS/Hz) su 60 punti a 1/6 d'ottava da 20 Hz, con il suo fondo; legge il frame che finisce 4 frame (80 ms) prima dell'inizio del suo
blocco (senza posizione di riproduzione: l'ultimo frame, se più giovane di 250 ms). La chiave di un'istanza è la combinazione (potenze
sommate) di ciò che pubblicano le istanze del suo gruppo con ruolo più alto (Lead > Support > Background). Sulla chiave vale la regola
Unmask della v0.2 (§ 7), moltiplicata per Make Room e per la rilevanza $S(K-K_{max};-40,-20)$ (solo dove la chiave è entro 20–40 dB dal
suo massimo). Solo rapporti di livello: nessun modello di loudness parziale (vedi `docs/decisions/patents.md`).

**Low Latency** come Zero Latency (§ 9) con l'audio ritardato di $D$ = latenza della v0.3 (292 campioni a 48 kHz): le campane seguono
un'analisi che vede $D$ campioni prima.

**Zero Latency, analisi corta a richiesta.** Livelli dell'analisi corta in sei bande (300 Hz–16 kHz); se uno sale di 3 dB rispetto al frame
precedente, evidenza corta e ponte girano per sei frame; altrimenti l'analisi corta aggiorna solo i livelli (`SpectralAnalyzer::track`).

**De-Ess** (dopo la lisciatura, `ResonanceControl::deEssDb`): $D=0{,}9\cdot\mathrm{DeEss}\cdot S(\sigma;0{,}35;0{,}75)\cdot E_{HF}\cdot
\mathrm{Amount}$, pesato in frequenza da $S(f;3{,}2;4{,}5\,\mathrm{kHz})\,(1-S(f;11;14\,\mathrm{kHz}))$, con $\sigma$ probabilità di
sibilante ed $E_{HF}$ eccesso dell'alta frequenza; attacco immediato, rilascio 15 ms; moltiplicato per $\lambda_R$ e per la quota di
sovrapposizione come gli altri tagli.

**Exciter**: passa-basso Butterworth del 4° ordine a 10 kHz su ciò che entra nel generatore (§ 6.2).

**Tonal Focus** (`Engine/ZTCE/TonalMask.h`). $H_k$ = mediana di $P_k$ sugli ultimi 7 frame, $P^\perp_k$ = mediana sui 17 bin attorno a $k$
nello stesso frame; $m_k=H_k/(H_k+P^\perp_k)$; con il guadagno lineare $g_k$ del taglio: $g'_k=1-\phi\,m_k(1-g_k)-(1-\phi)(1-g_k)$, cioè
$g'=1-(1-g)\,[\,1-\phi(1-m)\,]$ con $\phi$ = Tonal Focus (a $\phi=1$: $g'=1-m(1-g)$).

**Rilevatore addestrato** (`Engine/ZLD/*`). 74 bande di mezzo ERB da 2,79 ERB (circa 80 Hz–16 kHz); per banda 15 caratteristiche
dell'analisi (eccessi istantaneo, persistente, statico, largo; tonalità; presenza; livello sopra il fondo; protezione delle formanti; quota
di voce; onset; sibilanza; $\log_2(f/1\,\mathrm{kHz})$; taglio delle regole; livello rispetto alla banda più forte; evidenza dell'analisi
bassa). Rete $15\to24\to12\to1$, ReLU, uscita logistica $p$. Sulle voci, con quota di voce $v$: taglio delle regole $\times\,[1+v\,(0{,}85\,(0{,}5+p)-1)]$.

**Surgical Bass.** Sotto 400 Hz il percorso principale si moltiplica per $S(f;250;400)$; la differenza la fanno campane a variabili di stato
(§ 9) che seguono il taglio dell'analisi lunga (5,9 Hz per bin a 48 kHz) pesato da $1-S(f;250;400)$, lisciato con attacco e rilascio
del taglio principale.

## 14. Aggiunte della v0.5 (con Algorithm v0.5, salvo Deep Range)

**Conferma dal rumore** (`SpectralAnalyzer::updateNoiseEvidence`, `ResonanceControl::computeTargets`). Rumorosità del frame fra 1 e
12 kHz: $\nu=\sum_k p_k\pi_k(1-t_k)/\sum_k p_k\pi_k$ ($p$ potenza, $\pi$ presenza, $t$ tonalità); peso $w=S(\nu;0{,}55;0{,}8)$. Sulla
griglia di 0,25 ERB, livello di cella $L_g$ (dB) e gobba $b_g=L_g-\tfrac12(\bar L_{g-12..g-4}+\bar L_{g+4..g+12})$; medie con memoria di
un minuto di frame rumorosi: $B_g=\sum w\bar\pi_g b_g/\sum w\bar\pi_g$, fiducia $T_g=\min(1,\sum w\bar\pi_g/f_r)$ ($f_r$ frame al
secondo); per la CPU si aggiorna un frame sì e uno no. Per bin: $T_k\leftarrow T_k\,S(f;800;1500)$, $s_k=S(B_k;2;5)$. Sulle voci (quota $v$), senza profilo del brano:
$$\text{conferma}=\text{fixedPeak}\,(1-T_k+T_k s_k),\qquad \text{taglio}\times\big(1-v\,T_k(1-s_k)\big).$$

Limite: una /s/ ha una forma sua (un picco fra 5 e 9 kHz che cambia con chi parla) e finisce anch'essa in $B_g$; in quella zona la
conferma dal rumore non distingue una risonanza della ripresa dalla sibilante.

**De-Ess v0.5**: $D=1{,}35\,a(\mathrm{DeEss})\,S(q;0{,}55;0{,}80)\,S(\phi;0{,}15;0{,}4)\,E_{HF}\,\mathrm{Amount}$ con $q$ quota di
4-11 kHz nella potenza del frame, $\phi$ piattezza di quella banda, $a(d)=d$ fino a 0,5 e $0{,}5+1{,}5(d-0{,}5)$ sopra; rilascio 6 ms.

**Aria v0.5**: $\text{bell}=\exp(-\tfrac12 z^2)$, $z=\log_2(f/f_m)/\sigma$ con $f_m$ = Mid Air Focus (7 kHz di default; 5 kHz per la
presenza) e $\sigma=0{,}35$ sotto, $0{,}9$ sopra;
$\text{shelf}=S(\log_2 f;\log_2 7;\log_2 11)$; scala $\min(\text{livello},\,1-0{,}6\,S(\text{brillantezza};-10;0))\cdot\text{sib}$; sui bin
rumorosi in più $t+(1-t)\,S(L-\text{fondo};3;12)\,(1-0{,}8\,S(\text{brillantezza};-14;-4))$; dopo la lisciatura, sul frame sibilante
$\times\big(1-\text{SibProt}\,S(q;0{,}3;0{,}55)\big)$. Il generatore d'armoniche conserva la scala della v0.4. Zero e Low Latency:
campana a $7{,}5\,\mathrm{kHz}\cdot f_m/7\,\mathrm{kHz}$ (Q 1,2), alta quanto la media della curva attorno a $f_m$ meno ciò che vi
porta lo shelf ($0{,}3\,(f_m/7\,\mathrm{kHz})^3$ della sua altezza), e shelf a 9 kHz (Q 0,8).

**Deep Range** (anche con Algorithm v0.4): con $\delta=S(\mathrm{Depth};0{,}5;1)$, per ciò che supera la soglia
$r=s\,[\,\mathrm{over}+\delta\,\theta\,S(\mathrm{over};0;\kappa)\,]$ ($\theta$ soglia, $\kappa$ ginocchio): verso il 100 % si toglie
tutto l'eccesso invece della parte sopra la soglia.

## 15. Aggiunte della v0.6
Medie e minimi quadrati, nessuna rete. Le costanti stimate vengono da registrazioni con licenza libera di persone mai usate per giudicare
(`Research/Experiments/v06_material.py`: insiemi *fit*, *dev*, *held*).

### 15.1 Restauro della banda (Algorithm v0.6, `Engine/ZHRE/LostBand.*`)
Taglio $f_c$ dal rilevatore di §6.3, con tre differenze: cerca da 3,25 kHz (telefono), con un salto richiesto di 40 dB lì che scende a 25 dB a
4,5 kHz; i primi cinque frame dopo il silenzio non contano (l'inizio della riproduzione a metà di un suono mette un gradino nello spettro);
trovato il taglio, da 7 kHz in su la generazione parte dove il livello ha lasciato di 10 dB le tre bande sotto, al massimo 1,25 kHz più in basso (la coda di un
ricampionatore). Sotto i 7 kHz scende al massimo di 250 Hz, sotto i 6 di nulla (salvo il telefono, trovato a 4,25 kHz): sopra la formante del cantante una voce cade ripida quanto un
filtro (v0.6.1).

**Sorgente e bande.** $s$ è l'ottava $[f_c/2,\,0{,}97 f_c]$ (Butterworth passa-banda del sesto ordine). Sopra il taglio ci sono $M\le 8$ terzi
d'ottava $[f_c2^{j/3},\,f_c2^{(j+1)/3}]$ fino a 20 kHz. Con ordine dispari (3 per lato) due bande vicine sono in quadratura sul bordo comune: la
somma lì è piatta.

**Due sorgenti sommate, mai alternate.**
$$r(t)=\sum_j b_j(t)\,H_j\{s(t)\,w(t)\}+e(t)\sum_j a_j(t)\,H_j\{h(t)\}$$
$w$ è rumore bianco di varianza 1, *lo stesso per tutti i canali*: $E[s_Lw\cdot s_Rw]=E[s_Ls_R]$, quindi ciò che i canali hanno in comune sotto il
taglio ce l'hanno anche sopra, e l'inviluppo del rumore è $|s|$, impulsi dell'altezza compresi. $h$ è l'uscita del generatore armonico (§6.2) con
l'ingresso di ogni canale portato allo stesso livello, $e$ l'inviluppo della sorgente a 5 ms.

**Quanto forte.** Ogni 1,33 ms, sulle potenze degli ultimi 13,3 ms (almeno un periodo sopra i 75 Hz), sia $L_j$ il livello in dB di una banda
relativo a quello di $s$. Due regole:

- *pendenza*: $L^{p}_j=\ell_c+(m-6)\log_2(f_j/f_c)+10\log_{10}(B_j/250)$ meno il livello medio di $s$, con $m$ la pendenza dello spettro medio (3 s)
  nell'ottava sotto il taglio (la regola di §6.3, banda per banda);
- *rette*: $L^{r}_j=\mathbf w_j\cdot\mathbf x+g\,\mathbf v_j\cdot\mathbf x$, con $\mathbf x$ una costante e sette livelli sotto il taglio (quattro mezze
  ottave, poi tre parti uguali fino a 200 Hz) relativi a $s$, e $g=1/(1+e^{\ell_{basso}/3})$, $\ell_{basso}$ la somma in dB delle ultime tre: vicino a 1 quando l'energia
  sta appena sotto il taglio (consonanti, piatti), a 0 quando sta molto più in basso (vocali).

I pesi sono minimi quadrati a otto tagli distanti un terzo d'ottava (`LostBandWeights.h`), interpolati in $\log f_c$; gli ingressi restano nell'intervallo
in cui sta il 99 % dei fotogrammi, il risultato sotto il livello che un fotogramma su duecento supera.

**Quale delle due.** $d$ è la differenza fra le due mezze ottave più alte, $\sigma_d$ la sua deviazione standard su 3 s di programma:
$$L_j=L^r_j+q\,(L^p_j-L^r_j),\qquad q=S(f_c;4{,}5,7{,}5\text{ kHz})\;\frac{1}{1+e^{\sigma_d-4}}$$
Nelle canzoni $\sigma_d$ sta attorno a 3 dB (la pendenza si può continuare), nelle voci a 5-7 (cambia di continuo). Sotto i 4,5 kHz nessuna pendenza regge
due ottave di estrapolazione.

**Tetto lento** *(v0.6.1)*. In 169 registrazioni intere la densità di un terzo d'ottava sopra una frequenza supera quella appena sotto di oltre 8 dB in circa una su cento. Quindi, con
$\langle\cdot\rangle$ la media su 3 s di programma pesata con la potenza della sorgente, $L_j\leftarrow L_j+\min\big(0,\;C_j-10\log_{10}\langle 10^{L_j/10}\rangle\big)$, dove $C_j$ è la densità media misurata in
$[0{,}87,0{,}97]f_c$ (da 7 kHz in su $[0{,}80,0{,}87]f_c$) più 8 dB, riportata alla larghezza della banda. Abbassa tutti i momenti insieme: il rapporto fra consonanti e vocali non cambia.

**Quanta parte armonica.** $\tau_j=\big(1-S(F;0{,}30,0{,}50)\big)\,e^{-0{,}6\,d_j}$, con $F$ la piattezza spettrale dell'ottava sotto il taglio e $d_j$ la distanza in
ottave dal taglio. In registrazioni integre lo spettro diventa rumore allontanandosi, allo stesso modo in voci, chitarre e canzoni; con questa legge la
ripetizione della banda generata al periodo dell'altezza è quella vera (`v06_texture.py`). Dove il generatore ha poco da dare (copre un'ottava sola,
sottile ai bordi) il resto lo mette il soffio: $b_j^2=(10^{L_j/10}-\text{ciò che danno le armoniche})/\beta_j$, con $\beta_j$ la quota di rumore bianco che passa per $H_j$.

### 15.2 LEARN (`Engine/ZLS/SoundEvidence.*`, `SettingsSearch.*`)
**Il modello.** Un filtro somma gli stessi dB a tutto ciò che lo attraversa: $x_t(z)=V_t(z)+R(z)$, inviluppo in dB attraverso i picchi, media del
fotogramma tolta. $R$ è ciò che si cerca.

**Atteso.** $\mu_t(z)=\sum_{|z'-z|>1\,\text{ERB}}W_{zz'}x_t(z')+c_z$, minimi quadrati su registrazioni senza gobbe aggiunte, ciascuna passata due volte per
una catena morbida casuale perché la previsione segua la tinta di un microfono invece di impararne uno. Una gobba stretta non si vede nei punti che
la predicono.

**Eccesso.** Ogni parziale vota dov'è: per ogni posto $g$ (0,25 ERB) l'altezza che meglio spiega gli scarti dei parziali entro 1 ERB,
$\hat a_g=\sum\phi\,r/\sum\phi^2$, con $\phi(\Delta)=\frac{1}{1+4\Delta^2}-\ell_g$ la forma di una gobba di Q 8 meno ciò che le sue falde aggiungono all'atteso.

**Suoni, non secondi.** I fotogrammi di forma simile (8 dB RMS, 200 Hz-9 kHz) sono un suono; ogni suono ha un voto, $w=n/(n+6)$. Suoni intonati e
rumorosi (respiri, consonanti) votano a parte. Per ciascun tipo:
$$v=\sigma_P^2+\frac{\hat\sigma^2}{\sum w},\qquad \hat\sigma^2=\frac{(\sum w)\,S^2+4\,\sigma_S^2}{\sum w+4}$$
$\sigma_P$ (fra persone) e $\sigma_S$ (fra suoni) vengono dalle registrazioni. I due testimoni si uniscono pesati per $1/v$; se si contraddicono,
$(\hat a_1-\hat a_2)^2/(v_1+v_2)>2{,}7$, vale il più basso.

**Certezza.** Tre spiegazioni: niente ($\mathcal N(0,v)$), una gobba aggiunta ($\pi=0{,}06$, $7\pm3{,}5$ dB), una gobba ferma *della sorgente* ($\varepsilon_g$ fra 0,5 e
8 %, $6\pm2{,}5$ dB). La terza serve ai cantanti: molti hanno una formante alta ferma fra 6,5 e 12 kHz, a una frequenza diversa per ciascuno e
presente in ogni canzone. $\varepsilon_g$ è stimata con aspettazione e massimizzazione sulle registrazioni e lisciata su 3 ERB. Si giudica fra 150 Hz e 11 kHz: più in alto la
previsione vede da un lato solo e il fondo della registrazione passava per una gobba.

**Dalla certezza alla banda.** Il taglio che costa meno in media ([neural_design.md](neural_design.md), §6) è $G^*=\big[\mu_R+h\ln\!\big(p(1+\tfrac1\kappa)-1\big)\big]_+$, con $\kappa$ il
prezzo di un dB tolto alla sorgente contro uno di risonanza lasciato: 1,5 (*light*, solo sopra il 60 % di certezza), 0,667 (*natural*, 40 %), 0,43 (*firm*, 30 %). La banda sul
punto ha Sensitivity $4+8\rho$ dB e Depth $1+\rho$, $\rho=G^*/\mu_R$.

**Ricerca.** 48 impostazioni di sei manopole (sequenza di Halton) sul motore vero, su 8 s scelti dove il suono cambia di più, con quattro risonanze
note aggiunte dove niente sporge; i tre finalisti si rifanno per intero, poi altre cinque vicino al migliore. Per ogni candidato $C(f)$ è il taglio medio
pesato con l'energia; $\text{dentro la sorgente}=(1-p)\,C+p\,[C-h]_+$, mediato per ERB (*collateral*) e nel suo ERB peggiore (*worst*). Limiti:
0,08/0,5 dB, 0,15/0,9, 0,35/1,8; sfarfallio 0,3 dB. Dove il limite del punto peggiore è superato si aggiunge uno **scudo**: una banda libera con Depth sotto
il 100 %, il cui effetto (moltiplica il taglio) si conosce senza rifare il giro. Si massimizza $0{,}75\cdot\text{tolto}+0{,}25\cdot\text{preso}$.

**Le altre manopole.** De-Ess: quanto le consonanti forti (4-11 kHz, metà più forte dei fotogrammi con oltre il 55 % dell'energia lì) superano −6,5 dB rispetto al corpo delle
vocali forti, il livello sotto cui stanno tre voci da studio non trattate su quattro; la quantità dalla curva misurata del comando. Aria: come nella v0.2 (programma scuro), ma non se gli acuti
non seguono il suono (scendono nelle pause meno della metà del corpo e meno di 9 dB: è fruscio) né se la registrazione finisce prima. Restore 80 % dove è stato trovato un taglio sotto i 17 kHz: più su quasi nessuno sente.


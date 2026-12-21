# Formulazione matematica del DSP (Z-SPECTRA v0.2)

Ogni comportamento del motore è descritto qui da una procedura verificabile, con il riferimento al codice e,
dove una costante è stata scelta per misura, il numero misurato. $S(x; a, b)$ è lo *smoothstep* di Hermite
(0 sotto $a$, 1 sopra $b$, $C^1$ in mezzo). Livelli in dB, potenze lineari. *(v0.2)* segna le parti nuove o
cambiate rispetto alla v0.1.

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

### 6.3 Restauro della banda *(v0.2, `BandRestorer`)*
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

**Il costo è il tempo**: nessun campione è trattenuto, ma il taglio arriva dopo il suono. Una parziale che sale di 12 dB è tagliata a metà dopo
51 ms (20 ms in Balanced, rispetto all'audio allineato).

## 10. CPU adattiva e SIMD *(v0.2)*

- **Eco** analizza un frame sì e uno no; un aumento di 6 dB in una di quattro bande (40–300–2000–7000–18000 Hz) fa analizzare subito.
- **Silenzio**: sotto −120 dBFS per 1 s e con tutti i guadagni a 0 dB non si analizza né si applica nulla.
- Il **generatore** riposa a guadagno zero; la decisione è presa al frame, quindi il risultato non dipende dal blocco dell'host.
- I **canali collegati** smussano una curva sola.
- **Kernel vettoriali** (`DSP/Simd`): FFT, FIR, saturatore ADAA, pesi dei vicini, diffusione gaussiana, smussature, livelli, applicazione dei
  guadagni. Due tabelle, AVX2 + FMA e portabile, scelte all'avvio; ogni kernel è confrontato con la versione portabile dai test. I filtri
  ricorsivi elaborano due canali per volta (SSE2).

## 11. Learn *(v0.2, `Engine/LearnCollector.h`)*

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

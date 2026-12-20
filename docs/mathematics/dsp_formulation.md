# Formulazione matematica del DSP (Z-SPECTRA v0.1)

Ogni comportamento del motore è descritto qui da una procedura verificabile, con il riferimento al codice e,
dove una costante è stata scelta per misura, il numero misurato. $S(x; a, b)$ è lo *smoothstep* di Hermite
(0 sotto $a$, 1 sopra $b$, $C^1$ in mezzo). Livelli in dB, potenze lineari.

## 1. STFT e ricostruzione (`DSP/Analysis/StftProcessor.*`)

$$X_c(m,k)=\sum_{n=0}^{N-1}x_c[n+mH]\,w[n]\,e^{-j2\pi kn/N},\qquad w[n]=\sqrt{\tfrac12-\tfrac12\cos\tfrac{2\pi n}{N}}$$

Sintesi con overlap-add pesato (WOLA) e la stessa finestra:
$$y_c[n]=\frac{2H}{N}\sum_m w[n-mH]\;\mathrm{IDFT}\{Y_c(m,\cdot)\}[n-mH].$$
Poiché $w^2$ è la finestra di Hann periodica e $\sum_m \mathrm{Hann}[n-mH]=N/(2H)$ per $H=N/2,N/4,N/8$ (COLA), uno
spettro non modificato è ricostruito esattamente (errore misurato $<2\cdot10^{-5}$ in float per
$N=256\ldots4096$, overlap 2/4/8, blocchi da 1, 37 e 512 campioni).

**Latenza** $N-1$: un campione $s$ è completo quando arriva l'ultimo frame che lo contiene, al tempo
$T(s)=\max\{t_j\le s+N-1\}$; quindi un ritardo costante $D$ funziona se e solo se $D\ge\max_s(T(s)-s)=N-1$.
L'implementazione emette il campione più vecchio del buffer subito dopo l'eventuale frame (verificato a ogni
modo e frequenza).

FFT reale propria: trasformata complessa radix-2 su $N/2$ punti dei campioni pari/dispari impacchettati, più la
ricombinazione $X[k]=F_e[k]+W_N^kF_o[k]$; inversa con normalizzazione $1/N$ (verificata contro una DFT diretta).

**Prodotto spettrale e aliasing temporale.** Moltiplicare $X$ per un guadagno reale $G(k)$ equivale a una
convoluzione circolare con $g=\mathrm{IDFT}\{G\}$: un guadagno che varia bruscamente da bin a bin ha una $g$ lunga e
produce aliasing temporale. Per questo ogni curva di guadagno è smussata in frequenza (§5) prima dell'applicazione.

## 2. Scale di frequenza (`DSP/Psychoacoustics/ErbScale.h`)

$\mathrm{ERB}(f)=24{,}7\,(4{,}37f/1000+1)$ Hz, $E(f)=21{,}4\log_{10}(4{,}37f/1000+1)$ (Glasberg & Moore 1990).
Riferimento per le larghezze di banda, non modello completo dell'udito. Bark (Traunmüller) e Mel solo per confronti.

## 3. ZAPE — analisi (`Engine/ZAPE/SpectralAnalyzer.*`)

Per frame, con $P(k)=|X(k)|^2$ (sul massimo fra i canali se linkato; moltiplicato per il *detector drive*):

1. **Livello mediato** $\bar P(k)\leftarrow P+a(\bar P-P)$, $\tau=40$ ms; $L(k)=10\log_{10}\bar P(k)$ (log veloce:
   esponente dai bit del float più polinomio di grado 6 su $[1,2)$, errore $2\cdot10^{-6}$, test dedicato).
   Riferimento di fondo scala: $L_{FS}=20\log_{10}(\tfrac N2\cdot\tfrac2\pi)$ (seno a fondo scala con finestra sqrt-Hann).
   *Errore corretto*: i primi coefficienti del log veloce erano sbagliati (errore 0,3 unità, 0,9 dB) e
   l'analisi dipendeva dal livello d'ingresso; lo ha rivelato il test di indipendenza dal livello.
2. **Tonalità** su una finestra rettangolare di $\pm0{,}5$ ERB (almeno $\pm4$ bin), con somme prefisse di
   $\log_2\bar P$ e di $\bar P$ (costo O(1) per bin): $\tau(k)=1-2^{\overline{\log_2\bar P}}/\overline{\bar P}$.
   Misurato a $N=2048$: rumore bianco/rosa media 0,10 (95° percentile 0,13–0,19); gobba di una risonanza
   +12 dB Q15 nel rumore rosa 0,27; tono armonico 0,97–0,99.
3. **Presenza** (programma contro fondo):
   $p(k)=S(L_{reg}-L_{FS};-110,-90)\,\big[\tau+(1-\tau)\,S(L-L_{min};3,9)\big]$, con $L_{reg}$ livello medio
   dell'intorno di 1 ERB (non del singolo bin: le valli profonde fra i parziali non devono commutare la soglia)
   e $L_{min}$ minimo lento per bin (segue i minimi subito, sale di 1 dB/s). Un parziale stazionario (il cui
   minimo coincide con il suo livello) resta presente; il fruscio di fondo stazionario no.
   *Errore corretto*: la prima versione usava solo $L-L_{min}$ e bloccava la riduzione sui toni stazionari.
4. **Picchi**: massimi locali di $L$ con qualità morbida
   $q=S(\text{prominenza};1,3\,\mathrm{dB})\cdot S(L-L_{max,loc};-24,-12\,\mathrm{dB})$ (prominenza entro
   $\pm\max(3\text{ bin},0{,}25\,\mathrm{ERB})$, massimo locale entro $\pm0{,}5$ ERB); posizione e livello interpolati
   parabolicamente. Decisioni continue: un piccolo cambiamento di livello non fa entrare o uscire picchi.
5. **Eccesso "leave-one-out"** di ogni picco $i$: retta $\ell_i(E)$ ai minimi quadrati pesati sui picchi vicini
   entro $\pm1{,}5$ ERB, **escluso il picco stesso**, con pesi
   $$w_j=q_j\,\big(1-S(|\tau_j-\tau_i|;0{,}25,0{,}5)\big)\,\big(1-S(|L_j-L_i|;18,30)\big)$$
   (vicini dello stesso tipo — parziali con parziali, rumore con rumore — e di livello confrontabile; se
   $\sum w_j<1{,}5$ non c'è evidenza). Eccesso $d_i=q_i\max(0,L_i-\ell_i(E_i))$, distribuito sui bin con una
   gaussiana tabulata di larghezza $\sigma=0{,}5-0{,}38\cdot\mathrm{Detail}$ ERB.
   Un'armonica sull'inviluppo dei vicini ha $d\approx0$; un'armonica sollevata da una risonanza ha il suo
   sollevamento (sottostimato quando la gonna della risonanza solleva anche i vicini). Esperimenti E01–E02:
   la media locale (spettro meno spettro smussato) dava falsi positivi di 27–48 dB sulle armoniche.
   *Errori corretti* (telemetria dell'analizzatore): picchi casuali del rumore delle sibilanti presi per
   risonanze; rumore in decadimento 50 dB sotto gli ultimi parziali che trascinava giù la retta (falso
   eccesso di 27 dB a 15,8 kHz, ora circa 1 dB).
6. **Persistenza** dell'eccesso grezzo $X_p\leftarrow X+a_p(X_p-X)$, $\tau_p=0{,}15+1{,}05\cdot\mathrm{Selectivity}$ s; l'evidenza
   istantanea è invece pesata per la tonalità, $X_i=S(\tau;0{,}16,0{,}30)\,X$: nel rumore conta solo ciò che persiste
   alla stessa frequenza (una risonanza sì, i picchi casuali no).
7. **Onset**: flusso positivo dei livelli di banda ERB, $\phi=\overline{\max(0,\Delta L_b)}$; $t=S(\phi-\bar\phi;0{,}8,3)$.
8. **Sibilanza**: quota di energia 4–11 kHz $q$ e sua flatness $f$; $\sigma=S(q;0{,}25,0{,}6)\,S(f;0{,}15,0{,}4)$.
9. **Livello HF** $L_{HF}$ (2–16 kHz), riferimento lento $L_{HF,ref}$ (salita 3 s, discesa 1 s), **brillantezza**
   $B=L_{HF}-L_{150..2000}$.

## 4. ZRCE / ZRCS — riduzione (`Engine/ZRCS/ResonanceControl.h`)

$$s(k)=(1-\mathrm{sel})X_i+\mathrm{sel}\,X_p,\qquad \theta(k)=\theta_0-\mathrm{tilt}\cdot\log_2\frac{f}{1\,\mathrm{kHz}},\quad\theta_0=9-7{,}5\cdot\mathrm{Sensitivity}$$
$$r(k)=1{,}5\cdot\mathrm{Depth}\cdot\mathrm{Amount}\cdot\kappa(s-\theta)\cdot\rho(f)\cdot p(k)\cdot(1-\mathrm{tp}\,t)\cdot(1-\mathrm{cp}\cdot\mathrm{mov})\cdot(1-\tfrac{\mathrm{cp}}2\,\mathrm{id}(f))$$
- $\kappa$: ginocchio quadratico (3 dB in Soft, 0,5 dB in Hard). In Hard la riduzione richiede anche
  $S(L-L_{FS};-48,-36)$ (soglia assoluta come un dynamic EQ); in Soft la rilevazione è relativa e quindi
  indipendente dal livello (test: differenza < 1 dB fra −30 e −6 dB d'ingresso).
- $\rho(f)$: range Low/High con rampe di mezza ottava. $p(k)$: presenza (§3.3).
- $\mathrm{mov}=1-X_p/\max(0{,}5,X_i)$: picco che non persiste alla sua frequenza (formante, transitorio).
- $\mathrm{id}(f)=S(f;120,220)\,(1-S(f;2200,3500))$: regione delle formanti vocaliche.
- De-Ess: $+0{,}75\cdot\mathrm{DeEss}\cdot\sigma\cdot\mathrm{clamp}(L_{HF}-L_{HF,ref}-2;0,12)$ su 4–11 kHz.
- $r(k)=\min(r,\mathrm{MaxCut})$ (test: mai superato).
Il fattore 1,5 compensa la sottostima dell'eccesso di una risonanza larga quanto la spaziatura delle armoniche.

## 5. ZTCE — coerenza temporale (`Engine/ZTCE/*`)

1. Smussatura in frequenza della curva bersaglio con gaussiana di 0,25 ERB (almeno 0,8 bin): nessun bin isolato.
2. Per bin, in dB: $y\leftarrow t+a(y-t)$ con $a$ di attack se il guadagno si allontana da 0 dB e di release
   altrimenti, $\tau(f)=\tau_{1k}\cdot\mathrm{clamp}((1000/f)^{0{,}35};0{,}5;2)$ (più veloce in alto).
3. Limite di velocità: 400 dB/s per la riduzione, 200 dB/s per il lift.

## 6. ZHRE / ZAPEI — enhancement

**Lift spettrale** (`SpectralAir.h`), in dB, guadagno lento sullo spettro esistente (nessuna frequenza nuova):
$$E(k)=\mathrm{Ceiling}\big[\mathrm{Mid}\,e^{-\frac12(\log_2(f/5000)/0{,}7)^2}+\mathrm{High}\,S(\log_2f;\log_28k,\log_214k)\big]\cdot\lambda_{Z}\cdot p(k)\cdot(1-S(f;0{,}40f_s,0{,}45f_s))$$
$$\lambda_Z=\big(1-0{,}7\,\mathrm{dyn}\,S(L_{HF}-L_{HF,ref};-6,6)\big)\big(1-0{,}8\,S(B;-14,-4)\big)\big(1-\mathrm{sp}\,\sigma\big)$$
(dettaglio debole più del picco forte, meno su sorgenti già brillanti, niente sulle sibilanti, niente sul fondo).

**Generatore armonico** (`HarmonicExciter.*`), parallelo, solo armoniche:
$x_{hp}=\mathrm{HP}_2(x,3\,\mathrm{kHz})$ a $2f_s$ (halfband FIR Kaiser 63 tap), $u=g\,x_{hp}$, $g=1+9\cdot\mathrm{Excitation}$,
$f(u)=\tanh(u+b)-\tanh b$ ($b=0{,}15$, armoniche pari e dispari);
ADAA del primo ordine $y_n=\frac{F(u_n)-F(u_{n-1})}{u_n-u_{n-1}}$ con $F(u)=\ln\cosh(u+b)-u\tanh b$;
sottrazione della parte lineare $f'(0)\frac{u_n+u_{n-1}}2$; $h=\mathrm{LP}_2(\mathrm{HP}_2(y/g,4{,}8\,\mathrm{kHz}),0{,}42f_s)$;
decimazione halfband. Latenza 31 campioni, compensata sul percorso principale. Misure (48 kHz, tono 3,5 kHz,
Density 1, Excitation 0,7): armoniche a −14,4 dB dal segnale; componenti non armoniche −68 dB; nessuna armonica
generata da un tono a 200 Hz (< −80 dB). Ampiezza: $\mathrm{Density}\cdot\lambda_Z\cdot g_{noise}\cdot g_{supp}\cdot12$.

## 7. ZSCI e ZSB — coordinamento e budget

**Regole ZSCI**: $E_c(k)\leftarrow E(k)\,(1-S(R_c(k);0{,}5;3))$ (niente lift dove si riduce);
$g_{supp}=1-S(\bar R_{5..16k};0{,}5;4)$ (niente armoniche dove la soppressione toglie energia HF); strategie dei modi (§5
dell'architettura).

**Vettore di trasformazione** (per frame, sulle curve bersaglio):
$$\mathbf d=\Big[\tfrac{D_{res}}{3\,\mathrm{dB}},\tfrac{D_{bright}}{2\,\mathrm{dB}},\tfrac{D_{harm}}{0{,}1},\tfrac{D_{trans}}{2\,\mathrm{dB}},\tfrac{D_{stereo}}{1{,}5\,\mathrm{dB}}\Big]$$
- $D_{res}=\sum P R/\sum P$; $D_{bright}=|\Delta(\text{quota di energia }2..16\,\mathrm{kHz})|$ in dB causata da tutti i guadagni;
- $D_{harm}$ = ampiezza relativa delle armoniche generate (dalle potenze misurate del generatore);
- $D_{trans}=t\cdot\overline{R}_{1..8k}$; $D_{stereo}=\overline{|R_L-R_R|}$.

$$J=\mathbf d^T W\mathbf d,\qquad W=\begin{bmatrix}1&0{,}3&&&\\0{,}3&1&&&\\&&1&&\\&&&1{,}5&\\&&&&1{,}5\end{bmatrix},\qquad J_{max}=(0{,}25+9b^2)\cdot m$$
($b$ = Spectral Budget, $m=0{,}5$ in Mix Bus, illimitato con $b=1$ e in Creative). Se $J>J_{max}$: bisezione su
$\lambda_e\in[0,1]$ (scala dell'enhancement) con $\lambda_r=1$; se non basta, $\lambda_e=0$ e bisezione su $\lambda_r$.
Le scale scendono in ~2 frame e risalgono in 0,4 s. Il costo è un vincolo di coordinamento, non una misura
universale della qualità: le scale di normalizzazione sono punti di partenza da calibrare con gli ascolti.
Test: con budget 0 l'enhancement scende sotto il 60 % prima di toccare la riduzione; senza enhancement da
cedere, la riduzione scende.

## 8. Uscita

Percorso dry ritardato della latenza; mix $y=\mathrm{mix}\cdot g_m\cdot y_{wet}+(1-\mathrm{mix})\,y_{dry}$;
$g_m=\mathrm{clamp}\big(\sqrt{\overline{y_{dry}^2}/\overline{y_{wet}^2}};0{,}25;4\big)$ su 1,5 s quando Gain Match è attivo
(applicato con costante di 50 ms); Delta $=y_{wet}-y_{dry}$ (verificato esatto).

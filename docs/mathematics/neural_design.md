# Reti neurali per ZYGOTE SPECTRAIR: formulazione e piano di addestramento

> **Stato: studio, 26/12/2026.** Nessuna riga del plug-in è cambiata, nessuna rete è stata addestrata e per questo documento non c'è nessuna misura nuova. I numeri vengono dai rapporti già
> pubblicati di questo progetto o da conti fatti a mano, segnati **[conto]**; ciò che si potrà sapere solo misurando è segnato **[da misurare]**. Il perché delle scelte, il confronto con gli altri
> prodotti e le decisioni aperte stanno nello [studio](<../research/reports/Intelligenza artificiale in SPECTRAIR.md>); fonti e critiche nelle
> [note di ricerca](<../research/research_notes/Intelligenza artificiale in SPECTRAIR/>).

## 1. L'idea in quattro righe

1. Una rete piccola impara **una cosa sola: come suona una voce**. Per ogni banda dice quanto dovrebbe essere forte *visto tutto il resto dello spettro*, e quanto ne dubita. Non decide nulla.
2. Ciò che sporge da quella previsione è un **voto** sulla catena di registrazione (microfono, stanza, EQ). I voti si contano per **suoni diversi**, non per secondi.
3. Il taglio si ricava **in forma chiusa** dai voti e dal loro dubbio. Quanto è grave sbagliare è una manopola, non un peso della rete.
4. La stessa distribuzione fa da giudice alle proposte dell'assistente. Restore ha una rete sua, più piccola (§7).

## 2. Il modello

Per ogni frame $t$ e per 74 bande di mezzo ERB $b$ (80 Hz-16 kHz, la griglia che il motore ha già) sia $x_t(b)$ il livello in dB dell'inviluppo meno la **media dei dB** di tutte le bande dello stesso frame.
Un filtro moltiplica lo spettro, quindi in dB si somma:

$$x_t(b)=\underbrace{V_t(b)}_{\text{voce}}+\underbrace{R(b)}_{\text{catena, costante}}+\varepsilon_t(b)$$

La media dev'essere dei dB e non dell'energia: solo così la catena sposta tutti i frame della stessa quantità.

$R$ è ciò che vogliamo togliere. Da un solo spettro fermo non si può: qualunque curva si può spostare da $R$ dentro $V$. Tre cose lo rendono possibile, e sono i tre pezzi di questo progetto: sapere quali $V$ sono
plausibili (§3), sentire $V$ cambiare mentre $R$ resta (§4), avere testimoni che la voce non modella allo stesso modo (§5).

$R$ è definita a meno di una costante. Una risonanza è locale e si distingue; una tinta larga resta ambigua, ed è giusto così: da una voce sola nessuno può sapere se è scura lei o il microfono.

## 3. La rete: come suona una voce

### 3.1 Un punto cieco lungo la frequenza

La domanda per ogni banda è: *dati i livelli di tutte le altre, fuori da un margine di $\pm m$ bande, quanto dovrebbe essere forte questa?*

$$p\big(V_t(b)\,\big|\,x_t(b'):|b'-b|>m,\;c_t\big)=\mathrm{Logistica}\big(\mu_t(b),\,s_t(b)\big)$$

$c_t$ sono pochi numeri che il motore calcola già: altezza, quanto il suono è intonato, tonalità per banda, forza della voce rispetto alla sua media.

**La larghezza del punto cieco fa già metà del lavoro.** A 3 kHz un ERB è largo $24{,}7\,(4{,}37\cdot3+1)=349$ Hz: un margine di ±1 ERB copre circa 700 Hz. Una risonanza da +10 dB e Q 12 è larga 244 Hz a metà
altezza; il gruppo di formanti che fa la formante del cantante occupa circa 1 kHz ([nota sul canto](<../research/research_notes/Punti deboli quinta versione/singing_held_notes.md>)). Della prima la rete non vede nulla,
nemmeno i fianchi, e la previsione resta bassa: scarto grande. Della seconda vede i fianchi da entrambi i lati e la aspetta: scarto piccolo. Troppo stretto e la risonanza si tradisce da sola, troppo largo e la rete
tira a indovinare: il pilota prova 1, 2 e 3 ERB.

**Realizzazione in un solo passaggio.** Due pile di convoluzioni *causali lungo la frequenza*, una che sale dai bassi e una che scende dagli acuti. L'uscita della prima, spostata di $m+1$ bande, vede solo ciò che sta
sotto $b-m$; quella della seconda solo ciò che sta sopra $b+m$. Un piccolo strato per banda le unisce. Così **la rete non può vedere la risposta, per costruzione**: l'errore più comune degli addestramenti, un ingresso che
contiene già la soluzione, qui è impossibile. L'idea del punto cieco viene dal restauro di immagini; qui guarda lo spettro di una voce.

- Pesi uguali per ogni banda più un'etichetta di posizione: ciò che impara su una gobba a 1 kHz vale a 4 kHz. Con poche persone è la differenza fra imparare e ricordare a memoria.
- Dilatazioni 1, 2, 4, 8, 16, tre bande per volta: ogni pila arriva a 62 bande, praticamente tutto lo spettro.
- Porta razionale $a\cdot\tfrac12\big(1+\tfrac{q}{1+|q|}\big)$: nessun esponenziale, stessi bit su ogni processore.
- **Nessuna decisione del motore fra gli ingressi.** La rete di oggi riceve anche "il taglio che chiedono le regole": quando nella v0.5 le regole sono cambiate, i suoi ingressi sono cambiati senza che fosse riaddestrata.

| | canali | pesi | operazioni per valutazione | quando |
|---|---|---|---|---|
| **Dal vivo** | 24 | circa 38 000 | 2,7 milioni **[conto]** | solo quando arriva un suono nuovo (§4): al massimo una dozzina di volte al secondo |
| **Studio** | 96 | circa 580 000 | 43 milioni **[conto]** | brano intero, LEARN SONG, esportazione |

Conto: ogni strato fa $3\cdot C\cdot 2C$ prodotti per banda; con $C=24$ sono 3456, per 74 bande e 10 strati 2,56 milioni, più 0,18 dell'unione. A 12 valutazioni al secondo sono 33 milioni di prodotti al secondo. Il
carico vero è **[da misurare]**, e solo quando sarà chiesto.

### 3.2 Che cosa si addestra a dire

Si parte da voci pulite, si colora lo spettro con una catena a caso (§8) e si chiede alla rete la banda **com'era prima**. Il costo è il CRPS, che per la logistica è in forma chiusa:

$$\mathcal L=\sum_{t,b}\omega_t(b)\;s\,\big[z+2\ln(1+e^{-z})-1\big],\qquad z=\frac{V_t(b)-\mu_t(b)}{s_t(b)}$$

I pesi $\omega$ contano in soglie d'ascolto, non in dB: $1/3$ fra 500 Hz e 5,6 kHz, $1/5$ nell'ottava degli 8 kHz, $1/9$ più su ([nota](<../research/research_notes/Intelligenza artificiale in SPECTRAIR/orecchio_e_giudici.md>), § 3); zero dove la banda è coperta dal fondo.

Il CRPS non è una scelta di gusto. È il doppio dell'integrale, su tutti i livelli fra 0 e 1, del costo-quantile ([fonte](https://ar5iv.labs.arxiv.org/html/2102.00968)), e il costo-quantile è **esattamente** il prezzo del §6. Minimizzarlo prepara
la rete a ogni prezzo che l'utente sceglierà. È una regola propria, si vince solo dicendo la distribuzione vera, e cresce linearmente con gli errori grandi: in un addestramento breve pochi casi strani non comandano.

### 3.3 L'avversario da battere: la stessa domanda senza rete

Se le voci fossero gaussiane, con media $m$ e covarianza $\Sigma$ stimate su persone diverse, la risposta sarebbe una formula, con $N$ le bande fuori dal margine:

$$\mu(b)=m_b+\Sigma_{bN}\Sigma_{NN}^{-1}(x_N-m_N),\qquad s^2(b)=\Sigma_{bb}-\Sigma_{bN}\Sigma_{NN}^{-1}\Sigma_{Nb}$$

Nessun addestramento: una media, una covarianza, un sistema lineare per banda. È il **cancello 0** del §11. Se la rete non fa almeno il 15 % meglio, nel plug-in va la formula.

### 3.4 La variante che non sente la catena

Se agli ingressi si dà solo ciò che non cambia quando a *tutti* i frame si aggiunge la stessa curva (scarti dalla media corrente, differenze nel tempo, altezza), l'errore della stima **non dipende dalla catena**: spostando ogni frame di
$r$ la rete non vede differenza, i voti crescono tutti di $r$ e il dubbio resta uguale. Si addestra su voci pulite, senza simulare filtri. Perde però il timbro fermo della persona, che al punto cieco serve. Il pilota
confronta le due; possono anche stare insieme.

## 4. Diversità, non durata

### 4.1 Il difetto di oggi, in una formula

Il motore conferma una risonanza quando un picco **resta**: $\varphi=S(\max(X_s,X_w);3,7\,\mathrm{dB})$ con medie di secondi, e sulle voci il taglio di ciò che è confermato raddoppia. Su una nota tenuta resta anche la formante.
Mille frame della stessa nota sono la **stessa prova ripetuta mille volte**.

### 4.2 Quanto vale una prova ripetuta

Siano $d_1\dots d_n$ gli scarti $x-\mu$ di $n$ frame dello stesso suono in una banda, con varianza $s^2$ e correlazione $\rho$ fra loro:

$$\operatorname{Var}(\bar d)=\frac1{n^2}\big(n\,s^2+n(n-1)\rho\,s^2\big)=s^2\,\frac{1+(n-1)\rho}{n}\;\xrightarrow[n\to\infty]{}\;\rho\,s^2 .$$

Un suono tenuto a lungo vale al più $1/\rho$ frame: con $\rho\approx1$, **un voto, per quanto duri**. Sommare i frame come se fossero indipendenti fa credere di sapere troppo: con gli stessi numeri d'esempio, dopo un minuto dichiara un
errore di 0,08 dB dove quello vero è almeno 2,3 ([nota](<../research/research_notes/Intelligenza artificiale in SPECTRAIR/matematica_dell_evidenza.md>)).

Il principio è noto altrove. Nel riconoscimento del parlante le statistiche dei frame vicini si scalano, e un sistema del 2016 trova migliore il fattore 0,33 ([§ 3.3](https://ar5iv.labs.arxiv.org/html/1611.00514)). Un fattore fisso però sconta allo stesso modo una
nota ferma e una frase; contare i suoni diversi no.

### 4.3 La memoria dei suoni

Il motore tiene fino a 32 "suoni sentiti". Per ognuno: la forma media (con cui si riconosce), i frame avuti $n_k$, la media degli scarti $\bar d_k(b)$. Un frame nuovo va al suono più somigliante, che ne affina la media; se nessuno gli
somiglia apre un suono nuovo, e **solo allora la rete lavora**. Per banda, con $K$ suoni:

$$W_k=\frac{1}{s_k^2}\cdot\frac{n_k}{1+(n_k-1)\rho},\qquad \Lambda=\sum_kW_k,\qquad D=\frac1\Lambda\sum_kW_k\bar d_k,\qquad S^2=\frac1{K-1}\sum_kW_k(\bar d_k-D)^2$$

**$S^2$ è il controllo di onestà.** Se la varianza vera dei voti è $\theta$ volte quella dichiarata, la media di $S^2$ è $\theta$, qualunque sia la causa. Se la gobba balla da un suono all'altro $S^2$ sale e il dubbio cresce da solo; se è alta uguale in suoni
diversi resta vicino a 1. La costanza è la firma della catena. La formante di un cantante invece cambia con la forza: quando la voce cresce di 10 dB la zona attorno a 3 kHz cresce di circa 15 (Gauffin e Sundberg, nella nota sul canto), un
microfono resta com'è. Piano e forte contano quindi come suoni diversi.

- La somiglianza si misura sulla *forma* dell'inviluppo, non sull'altezza: la stessa vocale su un'altra nota ha le stesse formanti, non è una prova nuova. Altezze diverse affinano però la forma del suono, che nelle voci acute una nota sola campiona in
  pochi punti.
- **Il raggio dei gruppi non si sceglie a occhio**: stringendolo i suoni si moltiplicano e la fiducia cresce gratis. Si fissa dove, su voci pulite, $S^2\approx1$.
- Con pochi suoni $S^2$ è troppo ottimista: sotto quattro si usa il dubbio dichiarato, poi si corregge per $(K-1)/(K-3)$.
- Se la catena cambia (un altro microfono a metà brano) due tratti in disaccordo se ne accorgono, e la memoria ricomincia.

Poche somme per banda, nessuna ricorrenza da addestrare, nessuna deriva dopo dieci minuti.

## 5. Tre livelli di dubbio e due testimoni

Ascoltare di più la stessa persona non toglie ciò che quella persona ha *sempre*: la formante del cantante sta attorno a 3 kHz in tutte le vocali. Lo scarto si scompone in tre parti, frame, suono e persona, e l'ultima è un pavimento
$\sigma_P(b)$ che non scende con l'ascolto:

$$v_j(b)=\sigma_{P,j}^2(b)+\frac{\max(1,S_j^2)}{\Lambda_j}$$

$j$ dice il **tipo di testimone**: suoni intonati ($j=1$) e suoni soffiati, cioè respiri e consonanti ($j=2$). Una formante modella soprattutto i primi, il microfono entrambi. Se sono d'accordo si uniscono pesati per quanto sono sicuri:

$$\frac1v=\frac1{v_1}+\frac1{v_2},\qquad \hat y=v\Big(\frac{D_1}{v_1}+\frac{D_2}{v_2}\Big)$$

**Se non lo sono, non si fa la media.** Otto e zero darebbero quattro e mezzo *con meno dubbio di prima* (numeri del § 6.1), e la lettura giusta è un'altra: una gobba che c'è solo nelle vocali è la voce. Quando $(D_1-D_2)^2/(v_1+v_2)$ supera 2,7 (una volta su dieci se fossero d'accordo) vale il più basso dei due. In quell'esempio è 2,74.

È la forma esatta di ciò che la v0.5 fa a mano con la "conferma dal rumore", con i suoi stessi limiti: sotto circa 1 kHz i suoni soffiati non hanno energia, i respiri hanno picchi propri fin verso 3 kHz, e fra 5 e 9 kHz la /s/ ha il suo. Il secondo testimone conta quanto è credibile banda per banda, e dove non lo è tace.

**Quanto vale $\sigma_P$?** È il numero che dice quanto in alto può arrivare il progetto **[da misurare]**. Tre appigli dalla letteratura, nelle note: fra 17 persone e un solo microfono lo spettro in terzi d'ottava varia di 2-3 dB al centro e
di 3-6 agli estremi (Moore e altri, 2008), *prima* di tener conto del resto dello spettro; la stima classica della catena, senza reti, sbaglia di 3-4 dB dopo circa 9 secondi (Gaubitch e altri, 2011); una rete da 18 000 pesi, da 4 secondi di parlato, di
3,4 dB in media su bande larghe un'ottava ([2019](https://ar5iv.labs.arxiv.org/html/1911.06245)). Per gobbe strette e per il canto non ho trovato nessun numero.

## 6. Dal dubbio al taglio

**A priori.** In quasi tutte le bande non c'è nulla. Con probabilità $1-\pi$ è $R=0$; con probabilità $\pi$ è $R\sim\mathcal N(\mu_1,\sigma_1^2)$. Dopo i voti:

$$p=\frac{\pi\,\mathcal N(\hat y;\mu_1,\sigma_1^2+v)}{\pi\,\mathcal N(\hat y;\mu_1,\sigma_1^2+v)+(1-\pi)\,\mathcal N(\hat y;0,v)},\qquad
\mu_R=\frac{\sigma_1^2\hat y+v\mu_1}{\sigma_1^2+v},\qquad \sigma_R^2=\frac{\sigma_1^2v}{\sigma_1^2+v},\qquad h=\frac{\sqrt3}{\pi}\sigma_R$$

**Il prezzo.** Lasciare un dB di risonanza costa $a$, togliere un dB alla voce costa $c$. Il costo atteso del taglio $G$ è $a\,\mathbb E[(R-G)_+]+c\,\mathbb E[(G-R)_+]$.

**Proposizione.** Il taglio che costa meno è

$$\boxed{\;G^*=\Big[\mu_R+h\,\ln\!\Big(p\,\big(1+\tfrac ac\big)-1\Big)\Big]_+\,,\qquad G^*=0\ \text{ se }\ p\le\frac c{a+c}\;}$$

*Dimostrazione.* La derivata del costo è $-a\,P(R>G)+c\,P(R\le G)$: si annulla dove $P(R\le G)=\frac a{a+c}$, cioè al quantile. Con una logistica di uguale varianza al posto della gaussiana, $P(R\le G)=1-p+p\,\sigma\big(\tfrac{G-\mu_R}h\big)$. Ne segue
$\sigma(\cdot)=q=1-\frac{c}{(a+c)\,p}$, e $\ln\frac q{1-q}=\ln\big(p(1+\frac ac)-1\big)$. Se $1-p\ge\frac a{a+c}$ la massa in zero basta da sola: nessun taglio conviene. ∎

Con $c=4a$ si taglia solo se la risonanza è probabile più dell'80 %, e si resta sotto la media tanto quanto si dubita. Le manopole acquistano un significato esatto: *Character* è il prezzo $c/a$, *Depth* moltiplica $G^*$, *Max Cut* lo limita. Nessuna
richiede di riaddestrare. Il quantile come scelta a prezzi diversi è matematica classica; la massa in zero è ciò che lascia **intatte** le bande sane.

### 6.1 Un esempio con i conti fatti a mano

Numeri **ipotetici**, scelti solo per mostrare come ragiona la formula: gobba osservata di 8 dB, $\pi=0{,}1$, $\mu_1=6$, $\sigma_1=4$, $s=4$, $\rho=1$, $\sigma_P=3$ dB, prezzo 4 a 1.

| Che cosa si è sentito | $v$ | $p$ | Taglio |
|---|---|---|---|
| una nota tenuta, anche per un minuto | 25 | 0,23 | **0 dB** |
| 12 suoni intonati diversi, sempre la stessa gobba | 10,3 | 0,59 | **0 dB**: potrebbe essere la formante del cantante |
| gli stessi, e in 4 respiri o consonanti la gobba **non c'è** | 5,8 | 0,23 | **0 dB**: era la voce |
| gli stessi, e in 4 respiri o consonanti la gobba **c'è** | 5,8 | 0,93 | **5,4 dB** su 8 |

*Conto della quarta riga.* $v_1=9+16/12=10{,}33$; $v_2=9+16/4=13$; $v=5{,}76$. Rapporto di verosimiglianza $0{,}1956/0{,}00161=122$; quote a posteriori $122/9=13{,}5$, $p=0{,}931$. $\mu_R=(16\cdot8+5{,}76\cdot6)/21{,}76=7{,}47$;
$\sigma_R=2{,}06$, $h=1{,}13$; $\ln(0{,}931\cdot1{,}25-1)=-1{,}81$; $G^*=7{,}47-2{,}05=5{,}42$ dB.

**Un difetto da conoscere: è ripida.** In quella riga, fra 7 e 8 dB di gobba il taglio passa da 0 a 5,4 **[conto]**. Per questo la curva scivola in 1-2 secondi, e nella prima versione $G^*$ fa da **tetto** al taglio delle regole; diventa quantità solo se
l'ascolto lo merita. (Nella v0.3 l'evidenza del brano, usata come quantità, faceva fino a 3 dB di danno; come giudice no.)

### 6.2 Dove entra nel motore

Oggi la rete può solo moltiplicare il taglio delle regole per $0{,}85\,(0{,}5+p)$, cioè fra 0,43 e 1,28. **Anche una rete perfetta, messa lì**, alzerebbe la presa al massimo del 28 % e non toglierebbe mai più del 57 % di un taglio sbagliato **[conto]**. Va cambiato il posto, prima della rete:

1. **Strato della catena**: la curva $G^*(b)$, quasi ferma, è l'inverso della colorazione. Ferma vuol dire anche niente sfarfallio.
2. **Strato dinamico**: le regole di oggi lavorano su ciò che resta, per le risonanze che dipendono dalla nota. Sulle voci la conferma non viene più dalla durata ma da $p(b)$.
3. La rete dice *quanto è permesso* per banda; *dove esattamente* lo decide il bin, come ora: una risonanza più stretta di una banda resta un taglio stretto.

**Se non riconosce la voce, si ritira.** Scarti troppo grandi su tutto lo spettro, $S^2$ alto, testimoni in disaccordo, suoni lontani da ogni gruppo: il peso dello strato va a zero e resta il motore di oggi.

## 7. Gli altri usi

**Il giudice di LEARN.** LEARN prova già decine di impostazioni sul motore vero; il punto debole è chi giudica (studio, § 2.3). Con la distribuzione di $R$ il costo atteso di una curva di taglio $C(b)$ è in forma chiusa:

$$J=\sum_b\omega(b)\Big\{p\,h\big[a\ln(1+e^{(\mu_R-C)/h})+c\ln(1+e^{(C-\mu_R)/h})\big]+(1-p)\,c\,C\Big\}$$

È lo stesso costo del §6: motore e assistente non possono più pensarla diversamente. Un cercatore però sfrutta sempre i buchi del suo giudice: con 4097 prove ci si è avvicinati secondo il giudice e allontanati dal bersaglio vero
([TAPE, 2026](https://arxiv.org/html/2610.40759)). Quindi: pochi candidati, come oggi; intervalli musicali; una seconda misura mai ottimizzata; e **"qui non serve nulla" sempre fra le proposte**.

**L'assistente che sa di non sapere.** Dopo pochi secondi mostra la catena con il suo dubbio ("+6 dB a 3,2 kHz, sicuro; +3 dB a 240 Hz, dubbio") e **chiede ciò che gli serve**. Che cosa chiedere lo dice il §5: il testimone con il $v_j$ più grande. Se dubitano i
suoni soffiati, "respira, o di' *s* e *f*"; se dubitano quelli intonati, "un'altra vocale" o "la stessa, più piano". $K_1$ e $K_2$ sono la barra di avanzamento.

**Restore, con una rete sua.** Un brevetto Fraunhofer (US11562764B2, indicato come attivo fino al 26/08/2038) rivendica reti che dallo spettro ricavano i parametri della banda mancante di un generatore grezzo, e ogni variante della prima rivendicazione ha uno strato
**convoluzionale**. La rete del §3 è convoluzionale: per Restore non si usa. Se servirà, sarà una rete densa con memoria, circa 30 000 pesi e 2,8 milioni di prodotti al secondo ([nota](<../research/research_notes/Intelligenza artificiale in SPECTRAIR/aria_e_ricostruzione.md>)), da
far esaminare prima di pubblicare. E prima ancora, senza reti: un ramo di soffio nel generatore, poi la **prova dell'oracolo** (l'inviluppo vero dentro il nostro generatore). Se nemmeno quello batte la regola all'ascolto, nessuna rete lo farà.

**Aria: nessuna rete.** L'idea di alzare gli acuti fino a dove una voce "dovrebbe" averli, misurato contro stimato, è ciò che rivendicano due brevetti Sony (2033 e 2034, `patents.md`), e nessun ascolto trovato la sostiene. Restano le curve della v0.5; l'assistente può
al più mostrare un numero.

## 8. Dati

Il materiale si ascolta una volta sola: diventa 74 livelli da un byte per frame, **25 MB per ora di voce** **[conto: 74 × 93,75 × 3600]**. Cento ore stanno in 2,5 GB, dentro la scheda video. In più si tiene **un rappresentante per suono**, non ogni
frame: circa cinque suoni al secondo, 1,3 milioni in 75 ore **[conto]**. La diversità vale anche per chi impara.

| Raccolta | Persone | Uso | Licenza |
|---|---|---|---|
| VCTK 0.92, microfono 1 | 110 | voce parlata | CC BY 4.0 |
| VCTK 0.92, **microfono 2** (condensatore a banda larga, stessa ripresa) | 108 | **esame con catene vere**: la differenza fra i due microfoni è nota | CC BY 4.0; 10,9 GB da scaricare |
| AVID (quattro forze di voce), TSP, PTDB-TUG (laringografo) | 42 + 24 + 20 | parlato, sforzo, testimoni intonato/soffiato | CC BY 4.0; tipo BSD; ODbL |
| VocalSet | 20 | canto | CC BY 4.0 |
| LibriVox | oltre 500 lettori, microfoni di casa | catene vere e sconosciute: due metà della stessa lettura devono dare la stessa $R$ | pubblico dominio |
| ChoralSingingDataset, vocadito | 16 e altri | **solo esame finale**, mai aperti prima, mai nei pesi | vocadito CC BY 4.0; l'altra da ricontrollare |

Controllate alla fonte e **escluse**: SingStyle111 (la CC BY 4.0 è dell'articolo, i dati sono ["per ricerca"](https://zenodo.org/records/10265401); si può chiedere agli autori) e Dagstuhl ChoirSet ([non commerciale](https://zenodo.org/record/4608395)).

Divisione per **persona e per raccolta**, mai per file. Le voci tenute da parte fino alla v0.5 sono ormai conosciute: non valgono più come esame. Con una sola raccolta il suo microfono diventerebbe "voce": la media di ogni raccolta si stima a parte.

**Catene da simulare** (in dB sono somme, quindi quasi gratis): curve di microfoni veri ([25 microfoni](https://zenodo.org/records/4633508), CC BY 4.0; alcuni restano fuori per l'esame), da zero a tre gobbe di Q 4-20 e da +3 a +12 dB, ondulazioni di 1-3 dB (una catena vera è fatta soprattutto di
queste), pendenze e scaffali larghi segnati come "nessuna risonanza", passa-alto; poi ciò che non è un filtro: stanza (code esponenziali per banda), rumore di
fondo, compressione, taglio da codec. Un quarto delle scene resta **senza alcuna catena**: imparare a non fare nulla è metà del lavoro.

## 9. Addestramento veloce

| Scelta | Perché |
|---|---|
| Tutto in dB di banda, tutto nella memoria della scheda | nessuna lettura, decodifica o trasformata durante l'addestramento |
| Colorare è sommare un vettore | ogni scena è nuova e non costa nulla |
| Un suono, un esempio | nessun minuto speso su mille frame uguali |
| Solo convoluzioni corte scritte come prodotti di matrici, precisione mista a 16 bit | è ciò che la RTX 2060 fa meglio (niente bf16, niente compilatore Triton) |
| Muon sulle matrici interne, AdamW sul resto; tasso scelto **per la durata** e non copiato da una prova corta; media dei pesi decisa dopo la corsa | regole già verificate in altri addestramenti ZYGOTE ([ricerca](https://github.com/ZygoteCode/ZYGOTE-GATE/blob/main/docs/research/neural2_training_in_an_hour.md)) |
| Durata a orologio: il tasso scende a zero sul tempo | il training finisce al minuto detto |

**Tempi [conto, da confermare con una prova generale di un minuto].** Un passo da 65 536 suoni costa circa 0,53 mila miliardi di prodotti (andata e ritorno). Con il 20-30 % della potenza di targa a 16 bit sono 0,3-0,4 s. In **20 minuti** circa 3000-4000 passi: ogni suono visto
circa 170 volte, ogni volta con una catena diversa. La rete Studio è 16 volte più pesante per suono: 40-60 minuti con lotti più piccoli. Riferimento reale: le due reti di ZYGOTE DEESS, 22 minuti e 36 secondi in tutto sulla stessa scheda.

## 10. Errori da evitare prima, non dopo

Ognuno è già successo in un progetto ZYGOTE o sta scritto nei nostri rapporti.

| Errore già visto | Come si evita **prima** |
|---|---|
| La misura divideva le voci con la stessa grandezza del rivelatore, e gli dava ragione (v0.5) | risonanze d'esame messe sull'audio con un filtro vero, mai sulle bande; microfoni veri; laringografo |
| Bello sulle voci di taratura, molto meno sulle altre: LEARN SONG −0,97 contro −1,47 dB | si pubblica solo il numero di persone **e raccolte** mai viste |
| Un giudice sicuro di ciò che non può sapere (LEARN a 7-11 kHz) | il dubbio fa parte della risposta, e il costo lo usa |
| L'ingresso conteneva la risposta | punto cieco: impossibile per costruzione, e un test lo verifica |
| Le regole cambiano e la rete resta quella di prima | nessuna decisione del motore fra gli ingressi; un test confronta gli ingressi con quelli di addestramento |
| Il punteggio che sceglie i pesi premiava la rete sbagliata | si sceglie con il costo del §6 applicato dal motore vero |
| Costanti tarate su una rete di prova e tenute per quella buona | $\sigma_P$, $\pi$, raggio dei gruppi e prezzo si ristimano dopo ogni addestramento |
| Il ronzio di una pausa lunga imparato come voce | un suono conta quanto è credibile che sia voce |
| 44,1 kHz diverso da 48 | bande in hertz veri a ogni frequenza, prova a 44,1/48/96 |
| Una divisione per nome di file lasciava la stessa persona da due parti | elenco delle persone scritto e controllato prima di partire |
| Ripartire da pesi buoni con il tasso pieno li rovina | un decimo del tasso sui blocchi già addestrati |
| Una curva spostata cambia i preset senza che nessuno se ne accorga (v0.5) | `v05_presets.py` fa parte dell'esame |
| Una licenza letta in un riassunto e non alla fonte (due raccolte di canto, oggi) | si apre la pagina della raccolta prima di scaricare |
| Un numero ottimo e un suono che non piace | ascolto alla cieca prima di diventare motore di serie; nessun giudice appreso nell'addestramento, solo formule |
| Calcoli lanciati mentre un altro addestramento usa il computer (oggi) | nessun calcolo senza via libera, nemmeno su processore |

## 11. Cancelli: che cosa deve essere vero per andare avanti

| | Che cosa | Dove, quanto | Si passa se |
|---|---|---|---|
| **0** | **La misura che decide, senza reti.** Quanto sbaglia la formula del § 3.3 su persone e raccolte mai viste: $s$, $\rho$, $\sigma_P$ intonato e soffiato, per gobbe strette. E quanto distingue una risonanza aggiunta: deve superare l'area 0,71 della rete di oggi | processore, pochi minuti, **quando il proprietario dà il via** | con 12 suoni intonati e 4 soffiati il dubbio totale $\sqrt v$ è sotto 3 dB fra 1 e 8 kHz. Se è sopra 5 il progetto si ferma qui e non si addestra nulla |
| **1** | **Rete finta che sa la verità** dentro il motore, sulle voci della gara: il massimo che *quel posto* permette | processore | canto dritto meglio di −0,88 dB alla presa della gara, nessun altro gruppo peggiore |
| **2** | Prove del laboratorio: impara a memoria due scene; con ingressi azzerati va peggio; punto cieco esatto; due semi per conoscere il caso | scheda, 1-2 minuti l'una, a comando | tutte |
| **3** | **Pilota**: rete contro la formula, con 1, 3, 10 e 30 suoni; margine 1, 2 o 3 ERB; punto cieco contro ingressi sordi alla catena (§ 3.4) | scheda, 4 prove da 3-4 minuti, **a comando** | errore più basso di almeno il 15 %, altrimenti **si usa la formula**; e gli intervalli al 50 e al 90 % contengono il vero nel 50 e nel 90 % dei casi |
| **4** | Addestramento vero | scheda, 20 minuti dal vivo; 40-60 Studio solo se nel pilota una rete più grande vince di almeno il 5 % (18 000 pesi bastavano nel lavoro più vicino); **solo su ordine del proprietario** | |
| **5** | Esame: gara sulle voci mai aperte, coppie di microfoni veri, 86 casi di regressione, preset, ogni qualità e frequenza di campionamento | processore | nessuna misura peggiore; canto dritto davanti ad almeno due dei tre prodotti che oggi ci precedono |
| **6** | Le orecchie: 40 coppie alla cieca, sei ripetute, a pari loudness ([protocollo](<../research/research_notes/Intelligenza artificiale in SPECTRAIR/orecchio_e_giudici.md>), § 7) | mezz'ora di una persona | la rete ha almeno 14 preferenze di vantaggio: motore di serie. Altrimenti resta un'opzione spenta |

**Da dove vengono i 3 e i 5 dB [conto].** Con le formule del §6 e gli stessi valori dell'esempio, quanto si potrebbe togliere a seconda del dubbio totale:

| Dubbio totale $\sqrt v$ | gobba da 6 dB | da 8 dB | da 10 dB |
|---|---|---|---|
| 2,4 dB | 0 | **5,4** | **7,3** |
| 3,0 dB | 0 | 0 | **6,1** |
| 3,2 dB | 0 | 0 | **5,1** |
| 5 dB | 0 | 0 | **0** |

A 3 dB si toglie la maggior parte di una risonanza da 10 lasciando stare una nota tenuta pulita; per una da 8 bisogna scendere attorno a 2,7. A 5 non si può fare niente di utile, con qualunque rete. La stima classica del 2011 stava a 3-4, tinta larga compresa: **proprio sulla soglia**. È lì che una rete può fare la differenza, o non farla, e
lo si sa prima di addestrarla.

## 12. Il passo senza reti

Tutto il §4, il §5 e il §6 funzionano con **qualunque** previsione. Al posto della rete si può mettere ciò che il motore ha già: lo scarto $d_t(b)$ diventa l'eccesso del picco rispetto ai vicini ($X_i$), e $s$ una costante per banda stimata sulle voci. Restano la memoria dei
suoni, i due testimoni, il pavimento e il taglio a prezzo.

- **Voci**: la conferma per durata sparisce; una nota tenuta vale un voto.
- **Strumenti**: un suono è una nota (è ciò che il profilo delle note fa già da Selectivity 50 % in su); per i tamburi è un colpo. Un'unica legge al posto di tre regole diverse.
- **LEARN SONG** diventa la stessa memoria riempita con tutto il brano.

È un cambiamento piccolo, si prova con la suite di regressione e la gara che abbiamo già, e dice quanta parte del guadagno viene dal principio e quanta dalla rete. Se basta, la rete non serve.

## 13. Che cosa è nostro e che cosa no

| Pezzo | Già pubblicato |
|---|---|
| frame meno lo spettro atteso della sua classe, poi media | Gaubitch e altri 2011, senza dubbio e senza decisione; Mahé e Gilloire 2003 |
| precisioni che si sommano | Neural Processes, xi-vector |
| varianza della media di un gruppo correlato; quantile come scelta a prezzi diversi; massa in zero | statistica classica |
| modello della voce più una curva fissa | codebook più scostamento fisso, 1996 (US5590242); BABE-2 sul canto e BUDDy, 2024: fuori linea e molto pesanti |
| punto cieco | restauro di immagini |
| rete che dice una distribuzione, DSP che decide in forma chiusa | ZYGOTE DEESS, e prima la riduzione del rumore |

**Non trovata altrove**, in una ricerca limitata: la catena completa (voti per *suono diverso*, pavimento per persona, due testimoni, prezzo, taglio di risonanze in tempo reale), $S^2$ fra suoni come controllo di onestà di un equalizzatore, il punto cieco lungo la frequenza per
riconoscere una risonanza, e un assistente che chiede i suoni che gli mancano. "Non trovata" non vuol dire "certamente nuova": le rivendicazioni dei brevetti non erano leggibili, e un professionista deve guardarle prima di una distribuzione commerciale.

**Da tenere lontano** (dettagli nella [nota sugli assistenti](<../research/research_notes/Intelligenza artificiale in SPECTRAIR/assistenti_e_consigli.md>) e in [patents.md](../decisions/patents.md)): reti da cui escono i *valori delle manopole* (Adobe, Yamaha, Sony); riconoscitori della sorgente che
scelgono impostazioni (iZotope, LANDR, Dolby); archivi di lavori di fonici (Waves). Da far leggere per intero: Shure US12671941B2 e Fraunhofer WO2021239255, vicini al LEARN di oggi.

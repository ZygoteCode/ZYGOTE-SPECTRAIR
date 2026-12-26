# La matematica dell'evidenza: separare la catena dalla voce e dichiarare il dubbio

Nota del 2026-12-26 per ZYGOTE SPECTRAIR. **[V]** pagina primaria aperta (nove documenti letti per intero, gli altri per estratto mirato). **[S]** visto solo nel risultato di una ricerca. **[I]** deduzione o calcolo mio, su carta: nessun programma eseguito. I numeri d'esempio sono ipotesi, non misure.

## In dieci righe

1. **Verdetto.** «La rete dice, il DSP decide» regge. La somma semplice dei frame no: crede di sapere troppo.
2. Consiglio di sommare **per suono diverso**, dopo aver tolto da ogni frame la forma attesa della voce.
3. L'errore dichiarato ha un pavimento, la differenza fra persone, che l'ascolto non toglie.
4. La dispersione fra suoni controlla se la rete è troppo sicura, senza altre somme.
5. Il taglio è un quantile, con una probabilità concentrata su «nessuna risonanza»: sotto una certa fiducia vale esattamente zero.
6. Con gli stessi numeri d'esempio, dopo un minuto la somma semplice dichiara un errore di 0,08 dB, quella consigliata almeno 2,3 dB.
7. Se la rete vede solo grandezze indifferenti alla catena, il suo errore non dipende dalla catena: si addestra su voci pulite.
8. Rischio principale: ciò che una persona ha sempre uguale, come il formante del cantante, è indistinguibile dalla catena. Nessuna rete lo risolve; altri testimoni sì.
9. Secondo rischio: vicino alla soglia il taglio sale ripido.
10. Quasi tutti i pezzi sono pubblicati; l'antenato più vicino è del 2011. Nostra può dirsi la combinazione, che non ho trovato altrove.

## La formulazione consigliata [I]

**La rete.** Vede solo grandezze che non cambiano se a tutti i frame si aggiunge la stessa curva: scarti dalla media corrente, differenze nel tempo, altezza, sonorità. Dà $\gamma_{tk}$, la probabilità che il frame $t$ sia il suono $k$ (circa 32 classi, numero da scegliere), e $\hat V_t(b)$, il livello che quella voce dovrebbe avere nella banda $b$.

**Le somme.**
$$n_k=\sum_t\gamma_{tk},\qquad F_k=\sum_t\gamma_{tk}\,(E_t-\hat V_t),\qquad d_k=F_k/n_k$$

**Il voto di un suono.** $\sigma_u^2$ è la varianza di un frame attorno alla forma attesa; $\rho$ è la quota che resta uguale finché il suono è lo stesso.
$$v_k=\frac{n_k}{1+(n_k-1)\rho},\qquad W_k=\frac{v_k}{\sigma_u^2},\qquad \Lambda=\sum_kW_k,\qquad D=\frac1\Lambda\sum_kW_kd_k$$
Un suono tenuto a lungo vale al più $1/\rho$ frame.

**Il dubbio.** Con $K$ suoni sentiti e varianza $\sigma_P^2$ fra persone:
$$S^2=\frac1{K-1}\sum_kW_k(d_k-D)^2,\qquad \nu=\sigma_P^2+\frac{\max(1,S^2)}\Lambda$$
Con un solo suono $S^2$ non esiste e vale 1.

**La distribuzione di $R$.** Prima di ascoltare: nessuna risonanza con probabilità $1-q_0$, altrimenti una gaussiana di varianza $\sigma_R^2$. Dopo:
$$w=\frac{\sigma_R^2}{\sigma_R^2+\nu},\quad \mu=wD,\quad P=w\nu,\quad \operatorname{logit}p=\operatorname{logit}q_0+\tfrac12\ln(1-w)+\frac{\mu^2}{2P}$$

**Il taglio.** $a$ è il prezzo di un dB di risonanza rimasta, $c$ quello di un dB di voce tolta. Approssimando la gaussiana con una logistica di uguale varianza, $h=\sqrt{3P}/\pi$:
$$\boxed{\;g^*=\Big[\mu+h\ln\!\big(p\,(1+\tfrac ac)-1\big)\Big]_+,\qquad g^*=0\ \text{ se }\ p\le\tfrac c{a+c}\;}$$

Esempio: gobba misurata $D=10$ dB, $\sigma_R=\sigma_u=6$ dB, $\rho=0{,}7$, $\sigma_P=2{,}5$ dB, $q_0=0{,}2$, $c=3a$, molti frame per suono.

| Suoni diversi sentiti | 1 | 3 | 5 | 10 | infiniti |
|---|---|---|---|---|---|
| Dubbio $\sqrt P$ (dB) | 4,1 | 3,2 | 2,9 | 2,7 | 2,3 |
| Taglio (dB) | 0 | 0 | 2,4 | 5,8 | 7,1 |

**Fra bande.** Per una voce una gobba stretta è rara, una pendenza larga no: le varianze banda per banda non lo vedono. Con le matrici di covarianza, $\mu=\Sigma_R(\Sigma_R+\Sigma_\nu)^{-1}D$ e $P=\Sigma_R-\Sigma_R(\Sigma_R+\Sigma_\nu)^{-1}\Sigma_R$: un filtro di Wiener lungo la frequenza, dove il segnale è la catena e il rumore è la voce. Dieci soluzioni al secondo su 74 bande costano circa 5,4 milioni di moltiplicazioni, una rete da 154 ingressi e due strati da 128 circa 5: un quinto del limite.

### Dimostrazioni brevi [I]

1. **L'errore non dipende dalla catena.** Se $E_t\to E_t+r$ con $r$ costante, la rete non vede differenza: $d_k$ e $D$ crescono di $r$, $\Lambda$ e $S^2$ restano uguali. Quindi $D-R$ si comporta allo stesso modo con ogni filtro. ∎ Rumore, compressori e saturazione rompono la proprietà.
2. **$S^2$ misura l'eccesso di fiducia.** Se la varianza vera di $d_k$ è $\theta/W_k$ e i suoni sono indipendenti, $\mathbb E\sum_kW_k(d_k-D)^2=K\theta-\theta$, dunque $\mathbb E\,S^2=\theta$: $S^2/\Lambda$ è la varianza giusta, qualunque sia la causa. ∎ Uno scarto uguale in tutti i suoni resta invisibile: per questo serve $\sigma_P^2$.
3. **Che cosa fissa $R$.** $(V_t,R)$ e $(V_t-r,\,R+r)$ danno gli stessi dati. Se le voci stessero in $v_0+\mathrm{span}(U)$, la parte di $R$ ortogonale a $U$ si leggerebbe in un frame; quella dentro $U$ mai, senza conoscere la media di $V$. ∎
4. **Il quantile.** La derivata del costo atteso $a\,\mathbb E(R-g)_++c\,\mathbb E(g-R)_+$ è $-a\,P(R>g)+c\,P(R\le g)$, nulla dove $F(g)=a/(a+c)$; con $F(g)=1-p+p\,\sigma\big(\tfrac{g-\mu}h\big)$ segue la formula. Con un costo derivabile in zero ogni banda con $p>0$ verrebbe tagliata: solo uno spigolo lascia intatte quelle sane. ∎

## Risposte alle domande

### 1. Somme, attenzione, frame correlati, oblio

- **Sommare precisioni funziona.** Nei [Neural Processes](https://object.cloud.sdsc.edu/v1/AUTH_da4962d3368042ac8337e2dfdd3e7bf3/ml-papers-txt/ICLR/2021/bayesian_context_aggregation_for_neural_processes__8a1485c5.txt) batte la media ed è quasi sempre almeno pari all'auto-attenzione, con costo lineare [V]. Negli [xi-vector](https://ar5iv.labs.arxiv.org/html/2108.05679) i pesi sono un softmax nel tempo delle log-precisioni, cioè un'attenzione [V].
- **Conta portare il dubbio alla decisione.** Con una rete moderna gli xi-vector non superano chiaramente gli x-vector; usare la covarianza nel punteggio, con una normalizzazione adatta, riduce l'errore del [14,5-41,3 %](https://arxiv.org/pdf/2302.11763) [V].
- **Dimensione.** Per funzioni qualsiasi di $M$ elementi servono [$M$ dimensioni](https://ar5iv.labs.arxiv.org/html/1901.09006) [V]. Riassunti esatti di dimensione fissa esistono solo per la famiglia esponenziale; regola pratica, [il doppio dei parametri](https://ar5iv.labs.arxiv.org/html/2010.10079) [V]. [BayesFlow](https://ar5iv.labs.arxiv.org/html/2003.06281) ne usa 128 e addestra con lunghezze casuali [V].
- **L'attenzione vince quando gli elementi vanno confrontati.** Contare i caratteri *diversi* di un insieme: [60 % contro 44 %](https://ar5iv.labs.arxiv.org/html/1810.00825) [V]. È il nostro caso; le somme per classe lo risolvono senza attenzione [I].
- **Calibrazione.** I posteriori neurali possono essere [troppo sicuri](https://ar5iv.labs.arxiv.org/html/2110.06581); insiemi di reti e taratura aiutano [V]. Sommare stime di singole osservazioni accumula errori: rendono meglio [gruppi di 3-6](https://ar5iv.labs.arxiv.org/html/2209.14249) [V].
- **Frame correlati.** Nel riconoscimento del parlato, 18 % di parole sbagliate con frame veri e [0,5 %](https://ar5iv.labs.arxiv.org/html/1003.0206) con frame ricampionati indipendenti [V]. Rimedio in uso: scalare la verosimiglianza, [di più se i vettori sono più fitti](https://arxiv.org/pdf/2002.11356) [V]. Da [$n_\text{eff}=n/(1+2\sum_t\rho_t)$](https://mc-stan.org/docs/2_33/reference-manual/effective-sample-size.html) [V], con memoria $\tau_c$ restano $1/(2\tau_c)$ sguardi al secondo: 5 con 100 ms, non 94 [I]. Le modulazioni del parlato culminano a 4,3-5,4 Hz, quelle degli strumenti solisti [sotto 2 Hz](https://www.biorxiv.org/content/10.1101/059683v1.full-text) [V]: il canto va contato più lentamente [I].
- **Saturazione.** Nel posteriore di [Miller e Dunson](https://ar5iv.labs.arxiv.org/html/1506.06101) il campione efficace è $n\alpha/(n+\alpha)$ e non supera $\alpha$ [V]: la stessa forma del nostro pavimento, con $\alpha=\sigma_u^2/\sigma_P^2$ [I].
- **Oblio** [I]. Moltiplicare $n_k$ e $F_k$ per $\varphi<1$ nei soli frame di voce, tenendo fuori l'ipotesi iniziale. Per i cambi improvvisi, due tratti disgiunti: $(D_1-D_2)^2/(S_1^2/\Lambda_1+S_2^2/\Lambda_2)$ è circa un $\chi^2$ a un grado di libertà se nulla è cambiato. Scatta anche se cambia cantante.

### 2. Identificabilità, tempo, errore residuo

- **Riconoscimento del parlante.** Persona e canale sono termini separati e le covarianze [si sommano](https://fit.vut.cz/research/group/speech/public/publi/2013/cumani_icassp2013_0007644.pdf) [V], come in $\nu$.
- **Calibrazione cieca dei guadagni.** Con segnali in un sottospazio noto di dimensione $m$ su $n$ sensori bastano [$(n-1)/(n-m)$ istantanee](https://ar5iv.labs.arxiv.org/html/1512.07293), a meno di una scala [V]. Il limite è conoscere il sottospazio, non il tempo [I].
- **Telecamere a infrarossi.** Stesso problema: un difetto fisso sotto una scena che si muove. Un oggetto che si muove poco [resta impresso nella correzione](https://scholarsmine.mst.edu/ele_comeng_facwork/7083) per migliaia di immagini [V]. È la nostra nota tenuta [I].
- **Tempo.** Al telefono servono 2-4 s, poi l'errore smette di calare; per alcune persone resta udibile più a lungo, perché il loro spettro [oscilla attorno al riferimento](https://www.isca-archive.org/eurospeech_2001/mahe01_eurospeech.pdf) comunque si allunghi la media [V]. [Kaldi](https://kaldi-asr.org/doc/structkaldi_1_1OnlineCmvnOptions.html) usa una finestra di 6 s e fino a 2 s di statistiche generali all'avvio [V].
- **Errore.** [Gaubitch et al. 2011](https://www.eurasip.org/Proceedings/Eusipco/Eusipco2011/papers/1569425211.pdf): 3-4 dB pesati con circa 9 s, quasi indipendenti dal canale [V], come prevede la dimostrazione 1. Fra 17 persone e un solo microfono lo spettro in terzi d'ottava varia di 2-3 dB al centro e di 3-6 agli estremi (PubMed, [Moore et al. 2008](https://doi.org/10.1097/AUD.0b013e31818246f6)) [V].
- Oltre $K^*=\rho\sigma_u^2/\sigma_P^2$ suoni diversi (4 nell'esempio) il pavimento pesa più di ciò che resta da ascoltare [I].

### 3. Decisione con prezzi diversi

| Costo | Taglio migliore: gaussiana; logistica | Comportamento [I] |
|---|---|---|
| $a$, $c$ per dB | $\mu+\sigma\Phi^{-1}\!\big(\tfrac a{a+c}\big)$; $\mu-h\ln\tfrac ca$ | sconto proporzionale al dubbio; con la probabilità in zero, zero esatto |
| $a$, $c$ per dB² (expettile) | solo numerico; $\mu-hx$, con $x=(1-\tfrac ac)\ln(1+e^x)$ | sconto minore ($0{,}76\,h$ contro $1{,}10\,h$ con $c=3a$); taglia un po' ovunque |
| LINEX, $e^{\alpha e}-\alpha e-1$ | $\mu-\tfrac{\alpha\sigma^2}2$; $\mu-\tfrac1\alpha\ln\tfrac{\pi h\alpha}{\sin\pi h\alpha}$ | sconto quadratico; diverge per $h\alpha\to1$ |

- La prima e la terza forma gaussiana sono in [Christoffersen e Diebold](https://www.philadelphiafed.org/-/media/frbp/assets/working-papers/1997/wp97-11.pdf) [V]; le logistiche sono mie [I].
- Con una sola campana, per ogni costo omogeneo il taglio è $\mu$ più una costante per la scala: quantile ed expettile differiscono di un numero. La scelta conta quando c'è la probabilità in zero [I].
- Il quantile attraversa le funzioni monotone: limitato fra 0 e Max Cut resta esatto [I].
- La mediana a posteriori con probabilità in zero è [una soglia](https://arxiv.org/abs/math/0410088) [V]; la nostra è la stessa regola con un altro quantile.
- $w$ è il guadagno di Wiener; [James-Stein](https://ar5iv.labs.arxiv.org/html/2404.03422) lo stima dai dati [V]. [Ephraim e Malah](https://malah.net.technion.ac.il/files/2017/12/Ephraim_Speech_Enhancement_Minimum_ASSP85.pdf) minimizzano l'errore quadratico del logaritmo [V]: è la media a posteriori in dB, il caso a prezzi uguali [I].
- **Scelta: prezzo per dB**, arrotondato entro ±0,5 dB. In una banda sana ($p=0{,}05$) restano meno di 0,01 dB [I].

### 4. Punteggi per l'addestramento

- Il CRPS è [il doppio dell'integrale del costo-quantile](https://ar5iv.labs.arxiv.org/html/2102.00968) su tutti i livelli [V]. Il livello $\tau=a/(a+c)$ è il nostro costo: minimizzare il CRPS prepara la rete a **ogni** prezzo che l'utente sceglierà [I].
- La forma logistica è [nota](https://ar5iv.labs.arxiv.org/html/1709.04743) [V]. Con la probabilità in zero, posto $\eta(z)=z+2\ln(1+e^{-z})$ [I]:
$$\mathrm{CRPS}=(1-p)|y|+p\,h\,\eta\!\big(\tfrac{y-\mu}h\big)-p(1-p)\,h\,\eta\!\big(\tfrac\mu h\big)-p^2h$$
- La verosimiglianza gaussiana trascura i casi difficili; il rimedio è pesarla con [$\sigma^{2\beta}$, $\beta=0{,}5$](https://ar5iv.labs.arxiv.org/html/2203.09168) [V]. In addestramenti brevi preferisco il CRPS, che cresce solo linearmente con gli errori grandi [I].
- **Bande vicine.** Se il costo totale è la somma dei costi di banda, il taglio migliore dipende solo dalle distribuzioni di ogni banda [I]: la correlazione serve nella stima, non nel punteggio. Sull'energy score [gli studi si contraddicono](https://ar5iv.labs.arxiv.org/html/1910.07325) [V].

### 5. Catene simulate e casi fuori dalla simulazione

- Un'ipotesi iniziale sbagliata entra come [rapporto fra le due ipotesi](https://ar5iv.labs.arxiv.org/html/1905.07488); correggerla dopo può dare covarianze non valide [V]. Qui sta fuori dalla rete, in tre numeri per banda ($q_0,\sigma_R,\sigma_P$), e si cambia senza riaddestrare [I].
- La simulazione serve solo per ciò che non è un filtro. La catena media delle raccolte entra però in $\hat V$: con una sola raccolta il suo microfono diventa «voce» [I].
- Per riconoscere un caso estraneo si confrontano i [riassunti appresi](https://ar5iv.labs.arxiv.org/html/2406.03154) con quelli simulati; riassunti troppo piccoli non vedono certi errori [V].
- Controlli a costo quasi nullo [I]: $S^2$ alto, sonori e sordi in disaccordo, frame lontani da ogni classe. Il dubbio cresce, il taglio va a zero, restano le regole. $S$ è il [rapporto di Birge](https://arxiv.org/html/2406.08293v3) della metrologia; con pochi suoni va corretto per $(K-1)/(K-3)$ sulla varianza [V].

### 6. Arte nota

| Pezzo | Già pubblicato |
|---|---|
| frame meno spettro della sua classe, poi media | [Gaubitch et al. 2011](https://www.eurasip.org/Proceedings/Eusipco/Eusipco2011/papers/1569425211.pdf), 1024 classi, senza dubbio [V] |
| riferimento per classe di voce, scelto anche con l'altezza | [Mahé e Gilloire 2003](https://www.isca-archive.org/eurospeech_2003/mahe03_eurospeech.pdf) [V]; brevetto [US7359857](https://patents.google.com/patent/US7359857) [S] |
| precisioni sommate, pavimento, quantile, soglia | fonti dei punti 1-3 [V] |
| rete che dà media e varianza, guadagno in forma chiusa | [riduzione del rumore](https://ar5iv.labs.arxiv.org/html/2305.08744) [V] |
| modello della voce più curva fissa | [BABE-2](https://arxiv.org/html/2403.18636), [BUDDy](https://arxiv.org/html/2405.04272), fuori linea [V] |
| microfono da pochi secondi; dubbio su una stanza | [MicAugment](https://ar5iv.labs.arxiv.org/html/2010.09658); [Xiang et al. 2026](https://arxiv.org/abs/2607.01527) [V] |
| confronto fra media della voce e norma | brevetti [US2866001](https://patents.google.com/patent/US2866001), [US5915235](https://patents.google.com/patent/US5915235), [US9099084](https://patents.google.com/patent/US9099084) [S] |

**Possiamo dire nostra** la catena completa (voti per suono, dubbio con pavimento, prezzo, taglio di risonanze in tempo reale) e l'uso di $S^2$ fra suoni come controllo di onestà in un equalizzatore, precisando «non trovato in una ricerca limitata».

## Critica dell'idea, punto per punto

**(1) Somma di frame.** L'architettura è giusta, il conteggio no. Due dettagli rompono la dimostrazione 1:
- il livello del frame deve essere la media dei dB fra le bande, non l'energia totale, altrimenti la catena sposta ogni frame in modo diverso;
- la sibilanza misurata come quota di energia dipende dalla catena.

**(2) Decisione in forma chiusa.** È la parte più solida, con tre cautele:
- con infiniti suoni e i numeri d'esempio, il taglio passa da 0 a 4,6 dB fra 7,1 e 8 dB di gobba;
- i picchi si sentono [più degli avvallamenti](https://www.aes.org/e-lib/browse.cfm?elib=10291) uguali [S]: $c>a$ è una scelta a favore della voce, da provare all'ascolto;
- nel motore l'evidenza del brano, usata come quantità di taglio, faceva fino a 3 dB di danno; come giudice no (`dsp_formulation.md` §3.8).

**(3) Varietà della voce e residuo.** È pubblicata, ma pesante: BABE-2 fa 51 passi con 100 ottimizzazioni ciascuno [V]. Un modello capace di disegnare una formante stretta disegna anche una risonanza. Nel caso lineare gaussiano coincide con (1) [I]. La terrei come controllo fuori linea.

**Aggiunta: contare i suoni diversi.** È la correzione giusta e risolve la nota tenuta. Dove è nota o sbagliata [I]:
- $s^2[\rho+(1-\rho)/n]$ è la varianza della media di un gruppo con correlazione interna, classica nei sondaggi (a memoria, fonte non riaperta).
- $s^2/K$ vale solo con un frame per suono; altrimenti è $\tfrac{s^2}K\big[\rho+\tfrac{1-\rho}n\big]$. Con durate diverse servono i pesi $v_k$, non voti uguali.
- $K$ dipende dal raggio dei gruppi: stringendolo la fiducia cresce gratis. Va fissato dove, su voci pulite, $S^2\approx1$.
- I gruppi fatti con distanze fra frame ignorano la catena, ed è un pregio. Dicono però quanti suoni, non quali.
- I suoni di una persona non sono indipendenti: la parte comune è $\sigma_P^2$, la stessa formula un livello più su.
- **Sonori e sordi** sono l'idea migliore, perché abbassano il pavimento: 2,5 e 4 dB insieme danno 2,1. Ma sotto circa 1 kHz i sordi non hanno energia, e fra 5 e 9 kHz la /s/ ha un picco suo. Se discordano, due gaussiane fanno la media: 8 e 0 dB diventano 5,8 con *meno* dubbio, mentre la lettura giusta è «è la voce». Serve il controllo $(D_1-D_2)^2/(\nu_1+\nu_2)$, oppure una probabilità di picco personale per ciascun testimone: otto ipotesi per banda, tutte in forma chiusa.
- Il pavimento non cala ascoltando la stessa persona; cala con un'altra persona nella stessa catena o con il rumore delle pause.
- Probabilità in zero e quantile $a/(a+c)$: corretti e pubblicati (punto 3).

## Che cosa ne segue

1. Prima di ogni rete, misurare su voci pulite $\sigma_u$, $\rho$ e $\sigma_P$, anche per le sole gobbe strette: decidono quanto spazio ha l'idea.
2. Provare le formule con classi fisse, senza rete. La rete deve battere quella base a 1, 3, 10 e 30 suoni.
3. Addestrare su più raccolte pulite, con durate casuali, con il CRPS.
4. Accettare solo se gli intervalli al 50 e al 90 % contengono il vero nel 50 e nel 90 % dei casi, per ogni $K$, su persone mai sentite.
5. Usare $g^*$ dapprima come tetto al taglio delle regole, poi come quantità.
6. Scegliere $c/a$ all'ascolto.

## Non trovato

- Un equalizzatore dinamico che accumuli la risposta della catena con il suo dubbio: assente in circa 50 ricerche. L'assenza non è provata: Google Patents e la biblioteca AES hanno rifiutato la lettura, quindi nessuna rivendicazione è stata letta.
- Non aperti: l'articolo 2013 di Gaubitch, Balzano e Nowak sui sensori, l'analisi fattoriale di Kenny, l'oblio stabilizzato di Kárný e Kulhavý, il testo di Bücklein.
- Da verificare: la normalizzazione cepstrale per fonema degli anni '90, che ricordo e che potrebbe precedere il conteggio per suono.
- Nessun dato su $\sigma_P$ per gobbe strette, su $\rho$ e $\sigma_u$ nel canto, sulle modulazioni del canto, sui secondi necessari a uno spettro medio stabile.
- PCA robusta con componente costante: non approfondita.
- Formule e tabella non sono state controllate con un programma.

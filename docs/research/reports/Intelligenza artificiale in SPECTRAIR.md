# Intelligenza artificiale in ZYGOTE SPECTRAIR: dove serve, dove no, quanto può rendere

> **Studio del 26/12/2026.** Solo lettura, ricerca e conti a mano: nessun codice del plug-in cambiato, nessuna rete addestrata, nessuna misura nuova. I numeri di SPECTRAIR vengono dai rapporti già
> pubblicati; **[conto]** = calcolato a mano, **[da misurare]** = lo dirà solo una misura. Formule, reti, dati e piano di addestramento: [neural_design.md](../../mathematics/neural_design.md).
> Fonti esterne: le note in [research_notes](<../research_notes/Intelligenza artificiale in SPECTRAIR/>). I nomi dei prodotti sono marchi dei rispettivi titolari, citati per dire che cosa fanno.

## 1. Il verdetto

1. **Sì, ha senso, ma in un posto preciso.** SPECTRAIR ha già la forza per togliere una risonanza; gli manca la **certezza** che sia una risonanza e non la voce. Sulle voci oggi toglie
   0,6-1,2 dB di una risonanza da 10. Il freno è il dubbio, e togliere dubbi è ciò che una rete sa fare.
2. **Una rete sola, due usi**: riconosce la colorazione di microfono e stanza (il punto debole del canto) e fa da giudice all'assistente. Per Restore una seconda rete, minuscola, e solo se una prova senza reti
   dice che serve. Per l'aria **nessuna rete**: la ricerca ha bocciato quella che era una mia idea.
3. **La rete non decide e non tocca il suono.** Dice che cosa sa e quanto ne dubita; il taglio esce da una formula. Così resta piccola, controllabile, veloce da addestrare.
4. **L'idea che conta di più non è nemmeno una rete**: contare i *suoni diversi* in cui un picco ritorna, invece dei *secondi* che dura. Il motore di oggi fa il contrario, e per questo sbaglia sulle
   note tenute. Vale anche per gli strumenti e si può fare senza IA.
5. **Un consigliere che indovina il preset sarebbe solo pubblicità.** Un assistente che *misura* la catena, dice quanto è sicuro e chiede ciò che gli manca sarebbe utile davvero.
6. **Prima di addestrare qualunque cosa c'è una misura di pochi minuti**, senza reti, che dice se il progetto può funzionare. Se dice no, ci si ferma lì. La letteratura dice che il risultato è **sul filo**: non è
   una formalità.

## 2. Quattro fatti nei nostri numeri

### 2.1 Il freno è il dubbio, non la potenza

| Materiale | Quanto toglie di una risonanza da +10 dB | Perché |
|---|---|---|
| Voci, impostazioni di serie | 0,6 (canto) - 1,2 dB (lettura) | protezioni, soglia più alta: potrebbe essere una formante |
| Voci, Depth 100 % e Deep Range | 1,1 (canto dritto) - 2,5 dB (lettura) | stesse protezioni; sul canto dritto costa 4,4 dB di danno |
| Linee melodiche di strumenti | da 2 a 4,8 dB nei casi migliori | lì il motore osa di più |

(`VALIDATION_v0.5.md`, `COMPETITORS_v0.5.md`, `VALIDATION_v0.2.md`, `VALIDATION_v0.4.md`.) Il motore potrebbe togliere molto di più già oggi, *Max Cut* è 12 dB: non lo fa perché non sa se può.

### 2.2 Confrontare suoni diversi è il salto più grande che il progetto abbia mai fatto

Nella v0.2 il motore ha cominciato a confrontare **le note fra loro** invece di guardare una nota per volta. Risonanza fissa da +10 dB, prima e dopo:

| Linea | 165 Hz | 280 Hz | 420 Hz | 900 Hz |
|---|---|---|---|---|
| chitarra pizzicata | −0,04 → **−2,21** dB | −0,12 → **−2,09** | −0,01 → −0,29 | −1,94 → **−4,51** |
| archi | −0,01 → −0,01 | −0,04 → **−1,83** | −0,04 → −0,85 | −1,28 → **−4,27** |

Nessuna rete: solo il principio giusto. Sulle voci quel confronto è spento, e al suo posto c'è la **durata**: un picco che resta per secondi viene confermato e il suo taglio raddoppia. Ma su una nota
tenuta resta anche la formante del cantante. Mille istanti della stessa nota sono la stessa prova ripetuta mille volte.

Lo conferma LEARN SONG, che sente *altre* canzoni della stessa persona: a pari presa il danno sul canto dritto scende da −2,02 a −1,47 dB, e fra 200 e 3000 Hz da −1,25 a −0,49.

### 2.3 LEARN ha un giudice che non sa quando dubitare

LEARN prova fino a 89 impostazioni sul motore vero: la ricerca funziona. Chi sceglie è una regola. Ecco che cosa crede e che cosa succede, imparando su una registrazione e giudicando su un'altra della
stessa persona (canto dritto, sei cantanti tenuti da parte, `VALIDATION_v0.3.md`; motore della v0.3, non rimisurato dopo):

| | Danno che il giudice crede di fare | Danno fra 200 e 3000 Hz | Danno in tutto lo spettro | Presa |
|---|---|---|---|---|
| impostazioni di partenza | 0,145 | −1,11 dB | −2,96 dB | −0,35 dB |
| proposta *leggera* | **0,098** | −0,90: **meglio** | **−4,37: peggio** | −0,42 dB |
| proposta *naturale* | 0,186 | −1,29 | −6,20 | −0,56 dB |

Nella zona delle vocali il giudice ha ragione. Sopra scava fino a 6 dB nelle gobbe attorno a 7 e 11 kHz di quelle registrazioni, convinto che siano il microfono. Forse lo sono, forse sono i cantanti: con quel
materiale **non lo sappiamo nemmeno noi** (`VALIDATION_v0.5.md`). Il difetto è un altro: gioca tutto su una cosa dubbia senza saperlo e senza dirlo. Sul parlato letto, dove il dubbio è poco, LEARN alza la presa da
−0,65 a −1,54 dB.

**Un assistente vale quanto il suo giudice**, e un giudice serve quando sa dire "non sono sicuro". È lì che l'IA cambia qualcosa, non nell'indovinare le manopole.

### 2.4 La rete che abbiamo già è nel posto sbagliato

Dalla v0.4 c'è una rete minuscola (circa 700 pesi) che riconosce una risonanza aggiunta. Distingue così così (area ROC 0,71; 0,5 è il caso) perché guarda **una banda e un istante per volta**: non sa
che vocale suona né che cosa ha sentito prima. Ma il limite vero è un altro: può solo moltiplicare il taglio delle regole fra 0,43 e 1,28. **Anche se fosse perfetta** alzerebbe la presa al
massimo del 28 % **[conto]**. E fra i suoi ingressi c'è il taglio delle regole, che nella v0.5 è cambiato senza che lei fosse riaddestrata.

## 3. Dove l'IA alza davvero la qualità

| | Che cosa farebbe | Che cosa cambia per chi usa il plug-in | Prova che serve | Costo | Verdetto |
|---|---|---|---|---|---|
| **1. Orecchio della catena** | per ogni banda dice quanto una voce *dovrebbe* essere forte, visto tutto il resto; lo scarto che ritorna in suoni diversi è il microfono o la stanza | toglie molto di più quando è sicuro, niente quando dubita; note tenute lasciate in pace | § 2.1, § 2.2, il punto debole numero uno della gara | 38 000 pesi, al massimo una dozzina di valutazioni al secondo | **Sì, per primo** |
| **2. Assistente e LEARN** | la stessa rete giudica le impostazioni e disegna la catena con il suo dubbio | un consiglio spiegato, che dice quando non è sicuro e chiede ciò che gli manca | § 2.3 | quasi nulla: è la rete 1 | **Sì, insieme al primo** |
| **3. Restore** | una seconda rete dice quanto dovevano essere forti gli acuti perduti, istante per istante | una /s/ ricostruita da /s/ e una vocale da vocale; oggi hanno la stessa pendenza | solo per tagli fra 4 e 12 kHz; sopra i 15 la regola basta | 30 000 pesi | **Forse**: prima un ramo di soffio nel generatore e la prova dell'oracolo, senza reti |
| **4. De-Ess** | usare la rete **già addestrata** di ZYGOTE DEESS (stesso proprietario, stessa licenza) | l'inizio di ogni S preso davvero: primi 10 ms da −0,97 a −3,01 dB nel suo plug-in, /t/ quasi intatte | misure pubblicate di quel progetto | zero addestramento; circa 0,12 miliardi di prodotti al secondo per canale | **Possibile**: scelta di prodotto |
| **5. Strumenti** | contare le note diverse invece dei secondi, con gli eccessi che il motore calcola già | risonanze del corpo e della stanza riconosciute prima | § 2.2 | **nessuna rete** | **Sì, a parte** |

### 3.1 In tempo reale, accanto al DSP

La rete 1 lavora dal vivo senza latenza aggiunta: la colorazione di un microfono non cambia da un istante all'altro, quindi non serve anticiparla. Lavora **solo quando arriva un suono nuovo**; su una nota
tenuta non fa nulla, perché non c'è nulla da imparare. Il suo risultato è una curva quasi ferma: toglie la catena senza sfarfallio, che oggi è 0,43 dB con Deep Range contro 0,20 di chi usa una curva
fissa. Ciò che dipende dalla nota resta alle regole dinamiche.

Per le altre decisioni prese in tempo reale (attacchi, sibilanti, quanto è voce) nei nostri rapporti non c'è un difetto che giustifichi una rete ciascuna.

### 3.2 L'assistente, come lo vedrebbe l'utente

```
 ASSISTANT    suoni diversi  ########....  8 di 12      respiri e consonanti  ##..  2 di 4

 La tua catena      +6 dB a 3,2 kHz    sicuro
                    +3 dB a 240 Hz     dubbio: di' qualche parola con la A e con la O
                    sopra 5 kHz        pulita: non tocco nulla

 [ LEGGERA ]   [ NATURALE ]   [ DECISA ]   [ QUI NON SERVE NULLA ]
```

Dieci o venti secondi, come fanno gli altri. Quattro differenze: **misura** invece di classificare; **mostra il dubbio**; **sa che cosa chiedere** per toglierselo; può rispondere che **non serve nulla**. Con meno suoni
di quelli necessari non propone nulla: meglio nessun consiglio che uno sbagliato.

### 3.3 Dal vivo e Studio

| | Dal vivo | Studio |
|---|---|---|
| Quando | in ascolto, tutti i modi, anche Zero Latency | brano intero (LEARN SONG, FROM FILE), esportazione |
| Rete | 24 canali, circa 38 000 pesi | 96 canali, circa 580 000 pesi |
| Che cosa sente | ciò che ha già suonato | tutto il brano, prima e dopo |
| A che cosa serve la potenza in più | – | meno dubbio per ogni suono |

Entrambe facoltative, con un interruttore; spente, il motore resta identico campione per campione, come oggi con *Algorithm*.

## 4. Dove non serve

| Idea | Perché no |
|---|---|
| Indovinare genere, strumento e preset | i 271 preset hanno già ricerca ed etichette; "voce maschile, pop" non dice nulla del microfono che la riprende. È anche il terreno dei brevetti iZotope, LANDR e Dolby |
| Prevedere direttamente i valori delle manopole | in un ascolto del 2026 (16 persone) due dei tre modelli di questo tipo hanno preso voti **più bassi del suono non trattato**: 34,9 e 16,2 contro 39,1 ([fonte](https://arxiv.org/html/2512.01559)). È anche il terreno di Adobe, Yamaha e Sony |
| Una rete che muove le manopole mentre suona | il taglio segue già il suono; una manopola che si muove da sola aggiunge sfarfallio e toglie fiducia |
| **Aria "naturale" con una rete** | era una mia idea: alzare gli acuti fino a dove quella voce dovrebbe averli. Nessun ascolto trovato la sostiene, e confrontare misurato e stimato è ciò che rivendicano due brevetti Sony fino al 2033-2034. Restano le curve della v0.5 |
| Una maschera neurale per ogni bin, o una voce rigenerata | molto più calcolo, artefatti propri, e il rischio di cambiare la voce. SPECTRAIR deve togliere una colorazione, non rifare un cantante |
| Un giudice estetico già pronto | quello esaminato lavora in mono a 16 kHz: sopra gli 8 kHz, dove sta l'aria, è sordo |
| Un exciter neurale | le armoniche di oggi sono già senza ripiegamento; nessuna prova trovata che una rete le farebbe migliori |
| Descrivere il suono a parole | curioso da mostrare, ma aggiunge un modello pesante per scegliere fra impostazioni che un clic già sceglie |

## 5. Che cosa fanno gli altri

Quindici assistenti esaminati su pagine ufficiali, manuali e recensioni ([nota](<../research_notes/Intelligenza artificiale in SPECTRAIR/assistenti_e_consigli.md>)).

- **Che cosa fanno.** Quasi tutti seguono lo stesso schema: ascoltano da 3 a 60 secondi, scelgono o si fanno dire un profilo, spostano la curva verso quel bersaglio. Il manuale di Ozone 9 lo spiega senza misteri: somiglianza a dieci
  generi, una curva bersaglio che li mescola, il fattore di cresta per la dinamica.
- **Quanta rete c'è.** Solo tre dichiarano una rete neurale nelle pagine lette: pure:EQ, Curves AQ, AI-Loudener.
- **Che cosa manca.** In nessuna pagina letta c'è una ricerca che prova molte impostazioni nel motore vero (LEARN lo fa), né una prova d'ascolto, né un assistente che dica quanto è sicuro. Il più vicino a noi è RESO, che mostra i picchi con
  la riduzione suggerita: statistica, senza rete.
- **Che cosa dicono gli utenti** (campioni piccoli): bene la velocità e il secondo parere; male gli acuti spinti, la troppa elaborazione su mix già buoni, la resa su bus e mix interi.
- **Che cosa dice la scienza.** Le regole semplici reggono sui compiti semplici, e il confronto con il "non fare nulla" manca spesso. Cercare aiuta, ma chi cerca sfrutta il giudice: con 4097 prove ci si è avvicinati secondo il giudice e
  **allontanati** dal bersaglio vero ([fonte](https://arxiv.org/html/2610.40759)).

Quindi un assistente "come gli altri" non alzerebbe la posta. Uno che misura, dubita e chiede sì: non l'ho trovato in nessuno dei prodotti esaminati.

**Attenzione ai brevetti.** Shure US12671941B2 (2044) e Fraunhofer WO2021239255 sono vicini al LEARN **che il plug-in ha già oggi**. È un plug-in libero e gratuito, ma prima di qualunque uso commerciale vanno letti da un professionista.

## 6. Quanto può rendere

Nessun numero promesso: quello lo dirà la prima misura. Ciò che si può dire ora:

- **Il massimo teorico è enorme**: con la catena nota il taglio giusto è il suo inverso, danno zero. La distanza fra 0,6-1,2 dB e 10 è quasi tutta dubbio.
- **Il minimo dimostrato** è ciò che già fa l'informazione in più, usata in modo grezzo: −27 % di danno a pari presa con le altre canzoni della stessa persona, −61 % fra 200 e 3000 Hz.
- **Il limite fisico**: una sola nota non basta mai, a nessuna rete. E la tinta larga (voce scura o microfono scuro?) resta ambigua per sempre: lì il plug-in deve tacere.
- **Il numero che decide** è il dubbio che resta dopo aver ascoltato. Con 3 dB, su una gobba da 10 se ne potrebbero togliere circa 6 (oggi 0,6-1,2) senza toccare una nota tenuta pulita; con 5, nulla **[conto, su valori d'esempio]**.

**Che cosa ha ottenuto chi ci ha provato** ([nota sulla stima della catena](<../research_notes/Intelligenza artificiale in SPECTRAIR/stima_cieca_della_catena.md>), [nota sulla matematica](<../research_notes/Intelligenza artificiale in SPECTRAIR/matematica_dell_evidenza.md>)):

- Una rete piccola, circa 18 000 pesi, stima la risposta di una stanza da 4 secondi di parlato con un errore medio di **3,4 dB**, su bande larghe un'ottava e fino a 4 kHz ([fonte](https://ar5iv.labs.arxiv.org/html/1911.06245)). Il metodo
  classico senza reti, nel 2011, stava a 3-4. Per risonanze strette o per il canto **non ho trovato nessun numero pubblicato**.
- Siamo quindi **sul filo** dei 3 dB, non comodamente sotto. A nostro favore: contare i suoni diversi, usare i respiri (buoni testimoni soprattutto sopra i 3 kHz) e cercare solo gobbe strette, non tutta la curva. L'attesa ragionata, non misurata, è 2-3 dB fra 2 e
  5 kHz dopo almeno tre suoni diversi e qualche respiro.
- Una catena vera somiglia più a molte irregolarità da 1-3 dB che a una campana da +10. Su una registrazione buona il guadagno sarà quindi **piccolo**; può essere grande dove c'è un difetto vero: stanza che rimbomba, microfono scadente, EQ sbagliato. È giusto così:
  dove non c'è niente da togliere il plug-in non deve togliere niente.
- Diciottomila pesi bastavano: **la grandezza della rete non è il collo di bottiglia**. La rete Studio, quindici volte più grande di quella dal vivo, si addestra solo se nel pilota una più grande vince davvero.

## 7. Che cosa può andare storto

1. **Il dubbio non scende abbastanza.** È il rischio più grande, ed è il motivo della misura prima di tutto il resto.
2. **Pochi cantanti.** Le voci parlate con licenza libera sono centinaia, i cantanti una ventina: altre due raccolte che sembravano libere, controllate alla fonte, non lo sono.
3. **Una voce ha difetti suoi.** Una formante stretta presente in ogni vocale e in ogni respiro di una persona sembra una catena, e in parte lo è: la tromba è lei.
4. **Catene simulate troppo semplici.** Una gobba sola non è un microfono. Servono curve vere e l'esame con due microfoni che riprendono la stessa voce.
5. **La decisione è ripida.** Vicino alla soglia il taglio passa da zero a 5 dB per 1 dB di gobba in più. Per questo si muove lentamente e all'inizio fa solo da tetto alle regole di oggi.
6. **Il numero bello e il suono brutto.** Ascolto alla cieca prima di accenderla di serie, qualunque cosa dicano le misure.
7. **Il tempo.** Laboratorio, motore C++, prove: è lavoro da una versione intera (v0.6); l'addestramento è la parte più breve.

### 7.1 Chi giudica

Dalla [nota sull'orecchio](<../research_notes/Intelligenza artificiale in SPECTRAIR/orecchio_e_giudici.md>):

- **Nessun giudice automatico** sa dire se una voce trattata è meno aspra e ancora naturale. Quelli che lavorano a 16 kHz non sentono nemmeno l'aria. Ottimizzare contro un giudice ne alza il voto, non la qualità: lo mostra uno studio di dicembre 2026 su nove giudici del parlato.
  Quindi formule per addestrare, orecchie per decidere.
- **La nostra misura conta tutti i dB uguali, l'orecchio no.** Fra 500 Hz e 5,6 kHz una differenza larga si sente da circa 1,5 dB, una stretta (Q 10) da 3 (valori presi da sintesi, gli articoli originali non erano leggibili); nell'ottava degli 8 kHz da 5; più su da 8-10. Un dB perso attorno a 3 kHz pesa quindi come circa 3 dB
  attorno a 8. In quattro cantanti su sei la nostra banda peggiore sulle note tenute sta fra 7 e 11 kHz (`COMPETITORS_v0.5.md`): una parte del distacco potrebbe sentirsi meno di quanto dicano i numeri. **La misura della gara non si cambia per questo**, sarebbe comodo;
  se ne aggiunge una accanto, pesata, per tutti i prodotti.
- **Mezz'ora basta per scegliere fra due motori** se uno piace circa tre volte su quattro: 40 coppie alla cieca a pari loudness, sei ripetute, vince chi ha almeno 14 preferenze di vantaggio. Il protocollo è pronto nella nota.

## 8. Ordine proposto

| Passo | Che cosa | Usa il computer? | Serve il via del proprietario? |
|---|---|---|---|
| 0 | la misura che decide, senza reti | processore, pochi minuti, a computer libero | sì |
| 1 | contare i suoni diversi nel motore, senza reti (voci e strumenti) | normale sviluppo | sì |
| 2 | laboratorio e rete finta che sa la verità: quanto rende al massimo quel posto nel motore | processore | sì |
| 3 | pilota contro la formula, quattro prove da 3-4 minuti | scheda, circa un quarto d'ora | sì |
| 4 | addestramento vero | scheda, 20 minuti dal vivo; 40-60 Studio, se il pilota dice che serve | **solo su suo ordine** |
| 5 | esame, orecchie, versione v0.6 | processore | sì |

I passi 0 e 1 valgono anche se poi non si addestra nulla.

## 9. Limiti di questo studio

- Nessuna misura nuova. Le previsioni di costo e di durata sono conti a mano, da confermare con una prova generale.
- L'esempio numerico del progetto usa valori ipotetici, scelti per mostrare come ragiona la formula.
- "Non trovato altrove" è l'esito di una ricerca limitata, non una prova di novità; le rivendicazioni complete dei brevetti non erano leggibili.
- Delle pagine lette le note dicono quali sono primarie, quali viste solo in un risultato di ricerca e quali sono deduzioni.

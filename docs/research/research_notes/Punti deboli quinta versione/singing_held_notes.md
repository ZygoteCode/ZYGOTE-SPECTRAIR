# Note tenute nel canto: distinguere i picchi naturali della voce dalle risonanze aggiunte (microfono, stanza, EQ)

Nota compilata il 2026-12-22 per la v0.5 di ZYGOTE SPECTRAIR. Debolezza misurata (dal compito): su VocalSet «straight» (note senza vibrato), a parità di riduzione di una risonanza aggiunta di +10 dB con Q 12, la banda ERB peggiore della registrazione pulita cambia di −2,1 dB con SPECTRAIR, di −0,75 dB con iZotope Ozone 12 Stabilizer e di −0,9 dB con oeksound soothe2. Le bande peggiori cadono spesso a 2,8-3 kHz (formante del cantante) e a 7-11 kHz (gobbe fisse delle registrazioni VocalSet). La nota parte da `Gara concorrenti e quarta versione/vocal_detection.md` (test di invarianza T1-T5, sonda del vibrato T4, voto per segmento, conferma tra ranghi, memoria per frequenza, brevetti già esaminati) e da `Tecniche DSP per SPECTRAIR seconda versione/formant_tracking.md` (LPC, DAP, true envelope, scelta del lifter). Quel materiale qui viene solo richiamato. Il nuovo riguarda le note **dritte**, dove il vibrato manca.

**Etichette.** [PAPER] articoli, atti, tesi; [OFFICIAL] manuali e pagine dei produttori; [PATENT] brevetti; [FORUM] recensioni, forum, blog, riviste di settore; [CODE] codice (nessuno consultato in questa nota); [INFERENCE] calcoli e ragionamenti miei. **Profondità**, dopo l'etichetta: «full» testo letto (anche dal livello di testo di un PDF scansionato), «abstract», «snippet» (solo la sintesi del motore di ricerca), «bibliografico» (riferimento classico non riletto), «nota precedente» (fonte già letta in una nota del progetto). I calcoli usano il bell RBJ a 48 kHz. Niente qui è consulenza legale.

## D1. Che cosa distingue formanti, formante del cantante, formanti alte e parziali di una nota tenuta da una risonanza fissa aggiunta

### Takeaway
Su una nota dritta tenuta voce e catena sono entrambe ferme, quindi nulla nel tempo le separa. La strettezza non le separa: in fonazione le risonanze R3-R4 del tratto vocale (2,4-4 kHz) sono larghe 85-95 Hz secondo una misura e fino a circa 180 Hz secondo un'altra, cioè meno del bell di prova +10 dB Q 12 o quanto lui (153 Hz a −3 dB dal picco a 3 kHz, 181 Hz a 3,6 kHz). Restano quattro firme:
- il livello rispetto a quello che una voce con quelle F1 e F2 dovrebbe avere: per Sundberg il formante del cantante è proprio un eccesso di almeno 6 dB su questa previsione;
- la larghezza dell'intera gobba: il cluster F3-F5 occupa circa 1 kHz, il bell di prova 244 Hz a metà guadagno a 3 kHz;
- la covarianza con lo sforzo vocale: +15 dB di L3 per +10 dB di livello;
- l'invarianza tra tipi di sorgente: vocali, fricative, respiri, rumore di fondo.

L'invarianza tra vocali e note fallisce proprio sul formante del cantante, che è fermo in frequenza e in parte uguagliato in livello tra le vocali. Le gobbe di VocalSet a 7 e 11 kHz sono probabilmente difetti della catena (condensatore AT2020 in cabina, cantante vicino al microfono). I test di invarianza le classificano quindi correttamente come «fisse»: si salvano solo con una soglia minima di prominenza e di Q, non con un test voce/catena.

### Cited Findings
**Formante del cantante: natura, posizione, livello**
- Aree del tratto vocale di un baritono da risonanza magnetica, misurate su un modello acustico fisico (ACMOD). Per una vocale cantata, probabilmente [a:], le prime cinque formanti sono 519, 944, 2283, 2818 e 3262 Hz. F5 − F3 ≈ 1000 Hz, quindi F3-F5 formano un cluster, a conferma che il formante del cantante è un fenomeno di risonanza. F4, e in parte F5, sono molto sensibili all'area del tubo laringeo: F4 vi è legata fortemente, ma non del tutto. — [PAPER, full] [Sundberg, «The singer's formant revisited», STL-QPSR 36(2-3):83-96, 1995](https://www.speech.kth.se/qpsr/1995/1995_36_2-3_083-096.pdf)
- Ogni vocale ha energia vicino a 3 kHz: lì cadono F3 e/o F4, che anche il rumore glottico eccita. Quindi un picco vicino a 3 kHz non basta a definire il formante del cantante: bisogna confrontare il livello osservato con quello previsto. — [PAPER, full] [Sundberg 1995](https://www.speech.kth.se/qpsr/1995/1995_36_2-3_083-096.pdf)
  - Regola di Fant (1960), riportata nel lavoro: se la distanza tra due formanti si dimezza, entrambe guadagnano 6 dB e la valle tra loro 12 dB.
  - Con F1 = 0,5 kHz e F2 = 1 kHz, la differenza prevista tra L1 e L3 è circa 30 dB; con F2 = 1,8 kHz scende a meno della metà.
  - Ipotesi del modello: sorgente a −12 dB/ottava, F4 = 3,5 kHz e F5 = 4,5 kHz come valori tipici, distanze minime fra formanti adiacenti.
  - Secondo il testo OCR, sulle vocali ideali L3 relativo va da −45 dB in [u:] a +20 dB in [i:]: il segno del secondo valore va controllato sulla figura.
- Definizione proposta: una vocale ha il formante del cantante se L3 supera di almeno 6 dB il valore previsto da F1 e F2. — [PAPER, full] [Sundberg 1995](https://www.speech.kth.se/qpsr/1995/1995_36_2-3_083-096.pdf)
  - Un parlatore con voce educata era a circa 4 dB; tutti gli 8 cantanti lirici maschi mostravano un formante chiaro; nei 3 soprani il risultato variava.
  - Ad altezze alte conta la distanza tra il parziale e il picco formantico, quindi i livelli «ideali» delle formanti non si stimano bene.
  - Gauffin e Sundberg (1989), citati: con +10 dB di livello globale di una vocale, L3 di un cantante cresce di 15 dB.
  - Il formante del cantante è molto più forte nelle vocali in cui L3 è di solito basso: il cantante riduce la differenza di timbro tra vocali anteriori e posteriori nella parte alta dello spettro.
  - La misura proposta non è stata verificata con test d'ascolto.
- Il formante del cantante nasce soprattutto dal raggruppamento di F3, F4 e F5. Il suo livello rispetto a F1 dipende dalla vocale e dall'intensità, e nei professionisti varia tra le vocali più che nelle voci non educate. La frequenza centrale sale un poco con la tessitura della classe vocale. — [PAPER, nota precedente] [Sundberg 2001, J Voice 15(2):176-186](https://doi.org/10.1016/S0892-1997(01)00019-4)
- FHE (frequenza a metà energia nella banda del formante del cantante): soprani 3092 ± 284 Hz, tenori 2705 ± 221 Hz, baritoni 2454 ± 206 Hz, bassi 2384 ± 164 Hz. Secondo gli autori non dipende da f0, vocale e volume. — [PAPER, nota precedente] [Müller et al. 2022, Sci Rep 12:17921](https://www.nature.com/articles/s41598-022-22821-w)
- Due atti ICPhS 1995 riportano tre risultati; non ho verificato quale risultato appartenga a quale atto. — [PAPER, snippet] [ICPhS 1995 p13.1_238](https://www.coli.uni-saarland.de/Phonetics/icphs/ICPhS1995/13_ICPhS_1995_Vol_1/p13.1_238.pdf); [ICPhS 1995 p13.1_262](https://www.coli.uni-saarland.de/Phonetics/icphs/ICPhS1995/13_ICPhS_1995_Vol_1/p13.1_262.pdf)
  - La banda del formante del cantante è circa il doppio (p < 0,0001) della banda teorica delle formanti alle stesse frequenze.
  - Più F3 e F4 sono distanti, più il livello del formante del cantante è basso.
  - Il livello cresce con gli anni di studio.
- Studio pilota su un solo basso-baritono. Con il modello di Fant mostra che restringere la banda di certe formanti alza il livello del formante del cantante, e indica le bande strette come un possibile fattore della sua produzione. Pone la regione del formante a 2,4-3,6 kHz. Le bande non sono misurate direttamente ma dedotte da un coefficiente di riflessione glottico selettivo. — [PAPER, full] [Millhouse, Clermont & Davis, SST 2002](https://assta.org/proceedings/sst/sst2002/Papers/Millhouse070.pdf)

**Larghezza delle risonanze del tratto vocale**
- Impedenza del tratto vocale misurata attraverso le labbra (10 soggetti, 10 Hz-4,2 kHz). — [PAPER, full] [Hanna, Smith & Wolfe 2016, JASA 139(5):2924-2936](https://www.phys.unsw.edu.au/jw/reprints/HannaBandwidth.pdf)
  - A glottide chiusa, tra 300 Hz e 4 kHz, le risonanze legate alle prime tre formanti sono larghe circa 50-90 Hz negli uomini e 70-90 Hz nelle donne. La banda cresce di circa 1 Hz ogni 100 Hz negli uomini e di 0,5 Hz ogni 100 Hz nelle donne.
  - In fonazione le bande crescono. Uomini: R1 da 45 a 85 Hz, R2 da 60 a 90 Hz, R3 da 65 a 85 Hz (circa 2,4 kHz), R4 da 75 a 95 Hz (circa 3,5-3,6 kHz). Donne: R3 da 75 a 90 Hz (2,9 → 2,6 kHz), R4 da 95 a 90 Hz (3,7 → 3,96 kHz).
  - Gli autori avvertono che i dati di banda più usati per modellare la voce (Childers e Wu; Hawks e Miller) vengono da misure a glottide chiusa e potrebbero non rappresentare le bande del parlato o del canto.
  - Citano Pham Thi Ngoc e Badin (1994): in fonazione, per la [a] francese, B_R1 cresce del 40-120 % (qui circa 90 %) e le risonanze alte fino al 140 % rispetto alla glottide chiusa. Applicato a R4 (75 Hz) darebbe circa 180 Hz.
- Hawks e Miller stimano la banda di una formante dalla sola frequenza centrale, con equazioni di regressione su misure di parlato naturale. Non ho recuperato i coefficienti. — [PAPER, abstract (sintesi del motore di ricerca)] [Hawks & Miller 1995, JASA 97:1343-1344](https://profiles.wustl.edu/en/publications/a-formant-bandwidth-estimation-procedure-for-vowel-synthesis-4372/)

**Micro-variazioni di f0 senza vibrato; vibrato**
- Nelle note tenute le fluttuazioni di f0 si dividono in andamento lento (trend), vibrato (per lo più 5-6 Hz) e jitter. Il jitter di base vale circa 2-3 cent ed è maggiore sulle note basse e sulle vocali con F1 alta. — [PAPER, snippet] [Rasch, ICPhS 1983](https://www.coli.uni-saarland.de/Phonetics/icphs/ICPhS1983/p10.2_288.pdf)
- Jitter medio dei cantanti circa 0,97 cent con vibrato e 0,55 cent senza (autori non verificati; non so quale dei due atti lo contenga). — [PAPER, snippet] [ICPhS 1995 p13.1_202](https://www.coli.uni-saarland.de/Phonetics/icphs/ICPhS1995/13_ICPhS_1995_Vol_1/p13.1_202.pdf); [ICPhS 1995 p13.1_002](https://www.coli.uni-saarland.de/Phonetics/icphs/ICPhS1995/13_ICPhS_1995_Vol_1/p13.1_002.pdf)
- Vibrato dei cantanti classici: 5-7 Hz, estensione da ±34 a ±123 cent, in media ±71 cent. — [PAPER, nota precedente] [PMC8995401](https://pmc.ncbi.nlm.nih.gov/articles/PMC8995401); [rassegna che cita Prame 1997](https://pressto.amu.edu.pl/index.php/ism/article/download/15017/14759/30310)

**Formanti che si spostano con nota e vocale**
- Nel canto F1 cresce con F0. I soprani accordano R1 su f0 tra 500 e 1000 Hz. Il cluster del formante del cantante compare in tenore e baritono, non nei due soprani dello studio pilota. — [PAPER, nota precedente] [Liu, Wang & Liang, J Voice](https://doi.org/10.1016/j.jvoice.2023.10.016); [Joliveau, Smith & Wolfe 2004](https://www.phys.unsw.edu.au/jw/reprints/Joliveauetal.pdf); [Garnier et al. 2010](https://hal.archives-ouvertes.fr/hal-00480078/file/GARNIER-JASA-2010.pdf)

**Zona alta (5-11 kHz)**
- Nella LTAS di tenori e baritoni in registro di testa c'è una seconda zona di energia a 7,5-8,4 kHz (attribuzione tra due record non verificata). — [PAPER, nota precedente] [KoreaMed](https://synapse.koreamed.org/articles/1158251)
- Gli ascoltatori notano differenze di livello dell'energia ad alta frequenza (HFE) nelle vocali cantate da uomini. — [PAPER, nota precedente] [PMC3985959](https://pmc.ncbi.nlm.nih.gov/articles/PMC3985959); [PMC5570078](https://pmc.ncbi.nlm.nih.gov/articles/PMC5570078)

**VocalSet e catena di ripresa**
- VocalSet comprende 20 cantanti professionisti: 11 uomini e 9 donne nel testo dell'articolo, mentre il record Zenodo del dataset riporta il contrario. — [PAPER, full] [Wilkins et al., ISMIR 2018](https://ismir2018.ismir.net/doc/pdfs/114_Paper.pdf); [Zenodo](https://zenodo.org/records/1193957)
  - Voci: soprano, mezzosoprano, controtenore, tenore, baritono, basso.
  - Ripresa in una cabina «di qualità da studio» con un condensatore cardioide Audio-Technica AT2020; cantanti in piedi, vicini al microfono.
  - Arpeggi, scale e note lunghe sulle vocali a, e, i, o, u; le note lunghe sono solo in Do maggiore. Tre brani sono cantati sia con vibrato sia in straight.
  - 3560 file WAV per 10,1 ore. Tra le tecniche ci sono varianti di dinamica e tempo (slow e fast, piano e forte), indicate anche nei nomi dei file.
- AT2020: capsula electret da 16 mm, cardioide, 20 Hz-20 kHz. — [FORUM, full] [recordinghacks, AT2020](https://recordinghacks.com/microphones/Audio-Technica/AT2020)
- La scheda tecnica dà solo la gamma e un grafico. Una pagina di recordinghacks descrive un picco di presenza che sale da 2 kHz fino a +5 dB a 6 kHz, ma non è chiaro se si riferisca all'AT2020 o all'AT2010. Una recensione parla di enfasi di presenza intorno a 5 kHz. Nessuna curva misurata trovata mostra picchi a 7 o 11 kHz. — [OFFICIAL, snippet] [scheda AT2020](https://www.farnell.com/datasheets/2364729.pdf); [FORUM, snippet] [recordinghacks, AT2010](https://recordinghacks.com/microphones/Audio-Technica/AT2010); [TV Technology](https://www.tvtechnology.com/miscellaneous/testing-the-audiotechnica-at2020-microphone)

### Inferences
- [INFERENCE] **Il bell di prova è largo quanto una formante.** Bell RBJ +10 dB, Q 12, fs = 48 kHz, A = 10^(10/40) = 1,778, confrontato con le risonanze del tratto in fonazione (Hanna et al. 2016):

| Frequenza | Larghezza a −3 dB dal picco | Larghezza a metà guadagno (+5 dB) | Banda dei poli f/(Q·A) | Banda degli zeri f·A/Q | Risonanze vocali vicine, in fonazione |
|---|---|---|---|---|---|
| 1 kHz | 52 Hz | 83 Hz | 47 Hz | 148 Hz | R1-R2: 75-90 Hz |
| 2 kHz | 103 Hz | 165 Hz | 94 Hz | 296 Hz | R2: 90 Hz (1,4-1,5 kHz) |
| 3 kHz | 153 Hz | 244 Hz | 141 Hz | 445 Hz | R3: 85-90 Hz (2,4-2,6 kHz) |
| 3,6 kHz | 181 Hz | 289 Hz | 169 Hz | 534 Hz | R4: 90-95 Hz (3,6-3,96 kHz) |
| 7 kHz | 317 Hz | 505 Hz | 328 Hz | 1037 Hz | nessun dato |
| 8 kHz | 346 Hz | 551 Hz | 375 Hz | 1186 Hz | nessun dato |
| 11 kHz | 396 Hz | 631 Hz | 516 Hz | 1630 Hz | nessun dato |

  - Le bande di Hanna sono misurate attraverso le labbra; nello spettro irradiato le formanti possono essere più larghe. Con l'aumento fino al 140 % riportato da Pham Thi Ngoc e Badin, R4 arriverebbe a circa 180 Hz, cioè quanto il bell di prova a 3,6 kHz.
  - Fra 2 e 4 kHz le risonanze vocali vanno quindi da circa la metà a circa la stessa larghezza del bell. La regola «stretto = risonanza» non separa la voce dal bell, e può perfino invertire la decisione quando la voce è più stretta.
  - La larghezza serve solo in due modi: come larghezza dell'intera gobba (cluster F3-F5) oppure come soglia minima sopra circa 5 kHz.
- [INFERENCE] **Quanto il bell alza un parziale** (bell di prova a 3 kHz, parziale a distanza d dal centro).

| d | 0 Hz | 50 Hz | 100 Hz | 150 Hz | 200 Hz | 250 Hz | 300 Hz | 400 Hz | 500 Hz |
|---|---|---|---|---|---|---|---|---|---|
| Guadagno | +10,0 dB | +8,4 dB | +6,0 dB | +4,2 dB | +3,0 dB | +2,2 dB | +1,7 dB | +1,1 dB | +0,8 dB |

  - Il parziale più vicino al centro sta al massimo a f0/2: con f0 = 100 Hz riceve almeno +8,4 dB, con f0 = 200 Hz almeno +6,0 dB.
  - Con f0 = 800 Hz (soprano) può stare a 400 Hz e ricevere solo +1,1 dB.
  - Una risonanza fissa è quindi vista in modo molto diverso da nota a nota. Per le voci acute la riduzione misurata va riferita a quanto la risonanza è davvero eccitata, altrimenti il confronto fra prodotti dipende da dove cade il bell rispetto alle armoniche.
- [INFERENCE] **Sonda di f0 sulle note dritte.** Uno scarto di c cent a 3 kHz vale Δ = 3000·(2^(c/1200) − 1): 1 cent = 1,73 Hz, 3 cent = 5,20 Hz, 10 cent = 17,4 Hz.
  - **Al picco** l'AM è quadratica, `ΔL = 10·log10(1 + (2Δ/B)²)`. Su una formante con B = 90-130 Hz vale 0,003-0,006 dB a 1 cent, 0,03-0,06 dB a 3 cent, 0,3-0,6 dB a 10 cent. Sul bell di prova vale 0,003, 0,022 e 0,24 dB. La sonda T4 della quarta versione (AM al picco) è inutile sulle note dritte.
  - **Sul fianco** l'AM è lineare. La pendenza massima di una risonanza a due poli è 8,686/B dB/Hz: 0,097 dB/Hz con B = 90 Hz e 0,067 dB/Hz con B = 130 Hz. Il bell di prova arriva a 0,052 dB/Hz a 3 kHz, 0,023 a 8 kHz e 0,020 a 11 kHz.
  - Una deriva lenta di ±3 cent dà quindi ±0,27-0,5 dB a 3 kHz; una di ±10 cent dà ±0,9-1,7 dB a 3 kHz e ±1,1-1,3 dB a 8-11 kHz.
  - Il jitter da periodo a periodo (0,5-3 cent) si media dentro la finestra di 42,7 ms. Conta solo la deriva lenta tra un frame e l'altro, che sulle note dritte di VocalSet va misurata.
  - Anche quando c'è, la deriva misura solo la pendenza locale dell'inviluppo, cioè la larghezza della gobba, non la sua origine. Utile sopra 5 kHz per stimare Q, non per separare voce e catena tra 2 e 4 kHz.
- [INFERENCE] **Perché il formante del cantante sembra una risonanza della catena.** La FHE non dipende da f0, vocale e volume (Müller), F4 è legata al tubo laringeo (Sundberg 1995) e il cantante uguaglia il timbro alto tra le vocali (Sundberg 1995). Il test T1 (frequenza assoluta ferma tra vocali) dice quindi «fisso», e anche il livello varia meno che nel parlato. Senza un modello esplicito della voce l'evidenza di invarianza punta sempre al taglio.
- [INFERENCE] **Quanto eccesso è naturale a 2,2-3,6 kHz.**
  - Nel modello di Sundberg (parlato) F3, F4 e F5 stanno a 2,5, 3,5 e 4,5 kHz, cioè su circa 2 kHz; nel baritono misurato stanno su circa 1 kHz (2283-3262 Hz). Le due distanze F3-F4 e F4-F5 si dimezzano più o meno entrambe.
  - Con la regola di Fant ogni dimezzamento vale +6 dB sulle formanti (+12 dB sulla valle). Ne segue un eccesso naturale di circa +6 / +12 dB sopra una previsione «da parlato», coerente con il criterio LsF ≥ 6 dB.
  - In quella zona una gobba larga quanto il cluster e alta fino a circa 6 dB (prudente) o 10-12 dB (voci maschili liriche) sopra la previsione va considerata voce. Il valore va tarato su VocalSet.
- [INFERENCE] **Covarianza con lo sforzo (T3 della quarta versione), ora con un numero.**
  - +15 dB di L3 per +10 dB di livello globale vuol dire circa +5 dB di L3 − L1 ogni +10 dB, cioè una pendenza di circa 0,5 dB/dB, se L1 segue il livello globale. Un filtro fisso dà 0 dB/dB, quindi la soglia di 0,1 dB/dB della quarta versione è compatibile.
  - Servono almeno circa 6 dB di escursione sulla stessa vocale. Offline VocalSet li offre con le versioni forte e piano; in sessione li danno crescendo e diminuendo.
- [INFERENCE] **Nuovo test T6: invarianza tra tipi di sorgente.** Una risonanza di microfono o stanza colora tutto ciò che passa per la catena: vocali sonore, fricative, respiri, rumore di fondo tra le frasi. Il formante del cantante esiste solo nei frame sonori cantati, perché dipende dalla configurazione del tubo laringeo.
  - Un eccesso che compare alla stessa frequenza anche nei respiri e nelle fricative, ciascuno confrontato con il proprio modello medio, è catena; un eccesso solo nei frame sonori è voce.
  - Limiti: le fricative hanno picchi propri tra 4 e 10 kHz, per cui conta l'invarianza dell'eccesso tra fricative diverse, non il picco. Nelle note lunghe di VocalSet ci sono solo i respiri. Il peso del test va tenuto basso finché non è misurato.
- [INFERENCE] **Le gobbe di VocalSet a 7 e 11 kHz.** Se sono della catena, ferme su tutte le note e su tutti i cantanti, nessun test voce/catena le salva: sono risonanze vere che il benchmark considera «pulite» per convenzione.
  - Quello che può separarle dal bell di prova è la forma. A 7 kHz il bell è largo 505 Hz a metà guadagno (circa f/13,9), a 11 kHz 631 Hz (circa f/17,4).
  - Sopra 5 kHz si può chiedere, per chiamare «risonanza» una gobba, larghezza a metà eccesso ≤ f/6 (Q ≥ 6) ed eccesso ≥ 4 dB sopra un inviluppo liscio. Il bell di prova passa; una gobba di presenza di un condensatore con Q 2-4 e +2/+4 dB resta fuori.
  - Prima di scegliere le soglie vanno misurati Q e guadagno delle gobbe: LTAS di VocalSet per cantante, confrontata con LTAS di altri dataset. Una gobba presente in tutti i cantanti alla stessa frequenza è catena.
  - Se le gobbe risultano strette e alte (Q ≥ 6, almeno 5 dB), sono indistinguibili dalla prova per qualunque proprietà del segnale. Allora tagliarle è corretto, e il limite va dichiarato nel rapporto del confronto.
- [INFERENCE] **Voci acute.** Con f0 ≥ 400 Hz nella zona 2,4-3,6 kHz cadono 1-3 parziali, ognuno isolato fra valli profonde. Un confronto «picco contro bin vicini» li vede tutti come risonanze strette. Lì l'evidenza va calcolata sull'inviluppo (D2) e sommata su più note.

### Gaps
- Gli atti ICPhS 1995 sulla banda del formante del cantante non sono stati letti (HTTP 404): manca un valore in Hz.
- Nessuna fonte trovata su frequenze, bande e livelli di F5-F7 sopra 4,5 kHz nel canto, né su picchi vocali naturali a 7-11 kHz oltre la LTAS citata.
- Non ho trovato il lavoro di Ternström e Friberg sulle piccole variazioni di f0. Mancano quindi la deviazione standard della deriva lenta di f0 nelle note dritte e la sua scala temporale: va misurata su VocalSet straight.
- Nessuna curva misurata dell'AT2020 trovata. L'origine delle gobbe a 7 e 11 kHz (capsula, preamplificatore o cabina) non è verificata.
- Il valore «+20 dB in [i:]» di Sundberg 1995 viene da OCR e va controllato sulla figura 9. Le equazioni di Fant (1970) per i livelli delle formanti non sono state lette.
- I coefficienti di Hawks e Miller non sono stati recuperati.
- Le bande di Hanna et al. valgono attraverso le labbra e fino a 4,2 kHz. Mancano misure di banda delle formanti irradiate nel canto lirico sopra 3 kHz.

## D2. Tecniche: evidenza tra note, analisi armonica o pitch-sincrona, tracciamento dei parziali, inviluppo spettrale oltre LPC-12 sopra 3,5 kHz

### Takeaway
Sulle note dritte la famiglia più solida è «prima spiegare la voce, poi guardare il residuo». Si parte da un inviluppo che segue f0 (true envelope con n_c ≈ fs/(2·f0), smoothing alla CheapTrick o DAP sulle armoniche). Lo si campiona fitto unendo più note o più frame della stessa vocale (analisi multi-frame) e lo si confronta con un inviluppo atteso: la previsione dei livelli da F1 e F2 alla Fant/Sundberg, oppure un dizionario di spettri cantati puliti come in Gaubitch et al. Ogni nota conta come un voto. I picchi si classificano poi per eccesso sull'atteso, larghezza della gobba, covarianza con lo sforzo e tipo di sorgente, non per strettezza locale o per persistenza in frame. Resta un limite di principio: nella zona del formante del cantante, su una sola vocale dritta, un picco stretto della voce e un bell hanno la stessa firma. Lì le soglie possono allentarsi solo quando arrivano prove di sforzo, di tipo di sorgente o di cambio di vocale. La letteratura sul controllo del feedback offre criteri e soglie già pronti (PHPR, PNPR, IMSD, persistenza). Il suo test centrale però (un innesco non ha armoniche) non vale per una risonanza passiva, che colora parziali della serie armonica della voce.

### Cited Findings
**Inviluppo da più frame o più note**
- Multi-frame analysis (MFA): l'inviluppo si stima da molti tratti di parlato con la stessa forma del tratto vocale ma armoniche in posizioni diverse, che così riempiono l'inviluppo tra i picchi. L'errore sommato su tutte le armoniche di tutti i frame si minimizza ai minimi quadrati. — [PAPER, snippet] [Shiga & King, Eurospeech 2003](https://www.cstr.ed.ac.uk/downloads/publications/2003/shiga_eurospeech03a.pdf); [abstract](https://pgc.lel.ed.ac.uk/archive/2003/abstracts/shiga.html)
  - Gli inviluppi armonici di un solo frame dipendono dalla f0 di quel frame e spostano i picchi formantici quando un'armonica cade vicino a una formante.
  - Con una procedura iterativa la sorgente, che dipende da f0 e potenza, si separa dal filtro, che dipende dagli articolatori; gli esperimenti mostrano variazioni spettrali chiaramente legate a f0 e potenza. — [PAPER, snippet] [Shiga & King, Eurospeech 2003b](https://www.cstr.ed.ac.uk/downloads/publications/2003/shiga_eurospeech03b.pdf)
  - Con il clustering articolatorio (LBG) i frame simili si raggruppano; il metodo è testato su due parlatori MOCHA. — [PAPER, snippet] [Shiga & King, ICSLP 2004](https://www.cstr.ed.ac.uk/downloads/publications/2004/shiga_icslp04a.pdf); [tesi 2005](https://www.cstr.ed.ac.uk/downloads/publications/2005/phd_thesis_shiga.pdf)
- Nakano e Goto usano finestre gaussiane che seguono f0 su frame brevi, poi integrano i frame vicini per stabilizzare l'inviluppo. — [PAPER, snippet] [Nakano & Goto, SAPA 2012](https://staff.aist.go.jp/m.goto/PAPER/SAPA2012nakano.pdf)
- CheapTrick ha tre passi legati a f0: finestra adattiva e spettro di potenza, smoothing in frequenza, liftering nel cepstro. In una lettera IEICE del 2015 batte due stimatori moderni per accuratezza e stabilità nel tempo, ed è robusto al rumore additivo e agli errori di f0. — [PAPER, snippet] [IEICE Trans. Inf. & Syst. E98.D(7), 2015](https://www.jstage.jst.go.jp/article/transinf/E98.D/7/E98.D_2015EDL8015/_article/-char/en)
  - Una variante semplificata salta lo smoothing per risparmiare calcolo e precalcola finestre e lifter per valori interi di f0, con una perdita di accuratezza dichiarata accettabile. — [PAPER, snippet] [arXiv 2104.04668](https://arxiv.org/pdf/2104.04668)
- True envelope: cepstro iterativo che si aggiorna con il massimo tra spettro e inviluppo corrente, lifter di forma Hamming. Il semplice smoothing cepstrale segue la media dello spettro, non i picchi. Una versione in tempo reale riduce il tempo di calcolo di un fattore da 2 a 9. — [PAPER, snippet] [Röbel & Rodet, DAFx 2005](https://dafx.de/paper-archive/details/EDSTSaO17Gd_0LV03iwDfw); [HAL 01161347](https://hal.archives-ouvertes.fr/hal-01161347)
  - TE-LPC, DAP e la scelta tra DAP e TE, che dipende da f0 e dalla forma dell'inviluppo. — [PAPER, nota precedente] [formant_tracking.md; Röbel, Villavicencio & Rodet 2007](https://www.bohrium.com/paper-details/on-cepstral-and-all-pole-based-spectral-envelope-modeling-with-unknown-model-order/812004242205179905-2594)

**Stima di un canale fisso dalla voce**
- Gaubitch, Brookes e Naylor stimano la risposta in ampiezza di un canale acustico da un solo microfono. — [PAPER, abstract e snippet] [Gaubitch et al. 2013 (PDF)](https://www.commsp.ee.ic.ac.uk/~ndg/papers/Gaubitch2013b.pdf); [dblp](https://dblp.uni-trier.de/rec/journals/taslp/GaubitchBN13.html); [EUSIPCO 2011](https://www.phon.ucl.ac.uk/project/clear/documents/gaubitch2011eusipco.pdf); [EUSIPCO 2009](https://www.commsp.ee.ic.ac.uk/~ndg/papers/ndg_eusipco_2009.pdf)
  - Un classificatore GMM su MFCC filtrati RASTA, robusti al canale, sceglie per ogni frame il più vicino di un dizionario di spettri medi di voce pulita.
  - Senza rumore, il canale è la differenza in dB tra lo spettro osservato e il modello scelto.
  - La versione del 2009 usava un solo spettro medio a lungo termine (LTASS).
  - La versione del 2013 (IEEE TASLP 21(10):2162-2171) stima diverse risposte di canale entro una distanza di Itakura ≤ 0,5 con SNR ≥ 10 dB.
- Il modello source-filter-decay di Klapuri separa un'eccitazione legata al parziale da una risposta del corpo legata alla frequenza. — [PAPER, nota precedente] [Klapuri 2007](https://www.sciweavers.org/node/84832)

**Tracciamento dei parziali**
- Modello sinusoidale con tracce nascita-continuazione-morte. — [PAPER, bibliografico] [McAulay & Quatieri 1986, IEEE TASSP 34(4):744-754](https://doi.org/10.1109/TASSP.1986.1164910)
- SMS separa una parte deterministica (parziali tracciati) da una stocastica (residuo). — [PAPER, bibliografico] [Serra & Smith 1990, Computer Music Journal 14(4):12-24](https://doi.org/10.2307/3680788)

**Criteri del controllo del feedback**
- Confronto di criteri di rilevazione dell'innesco esistenti e nuovi, in un quadro unico. — [PAPER, full (pagina dell'abstract)] [van Waterschoot & Moonen, JAES 58(11):923-940, 2010](https://ftp.esat.kuleuven.be/pub/SISTA/vanwaterschoot/abstracts/09-207.html)
  - I criteri sono pensati anche per segnali musicali.
  - Le etichette dei file audio dimostrativi riportano soglie come PHPR 36-44 dB, PNPR 12 dB e IMSD 0,1-1 dB.
  - La maggior parte dei criteri esistenti avrebbe una probabilità di falso allarme intollerabile; questa frase viene da un record non letto per intero. — [PAPER, snippet] [lirias](https://lirias.kuleuven.be/retrieve/425246)
- PTPR, PAPR, PNPR, PHPR e IPMP sono indicati come criteri di riferimento. Un lavoro aggiunge uno stadio a cascata che riconosce i falsi allarmi. — [PAPER, snippet] [MDPI Acoustics 4(4):60](https://www.mdpi.com/2624-599X/4/4/60)
- Una tesi TU Delft sceglie PHPR con notch Butterworth del secondo ordine. — [PAPER (tesi), snippet] [TU Delft](https://repository.tudelft.nl/file/File_87bc66ea-6377-481a-bd8a-5213cbf917ce?preview=1)
- Un brevetto degli anni '90 alza la soglia di innesco nella banda del pitch vocale (130-300 Hz), perché lì la voce sarebbe scambiata per innesco. Lo stato non è verificato; che sia scaduto per età è una mia deduzione (D5). — [PATENT, snippet] [US5442712A](https://patents.google.com/patent/US5442712A/en)

**Previsione del livello atteso**
- Sundberg prevede L3 da F1 e F2 con le equazioni di Fant (1970), assumendo sorgente a −12 dB/ottava, e confronta L3 osservato con quello previsto. — [PAPER, full] [Sundberg 1995](https://www.speech.kth.se/qpsr/1995/1995_36_2-3_083-096.pdf)

### Inferences
- [INFERENCE] **Proposta di motore: «voce spiegata, poi residuo».** Si applica solo al lato analisi; latenza invariata, perché le decisioni usano frame passati.
  1. **Inviluppo per frame che segue f0.** True envelope con n_c = fs/(2·f0): a 48 kHz vale 300 per f0 = 80 Hz, 240 per 100 Hz, 120 per 200 Hz, 60 per 400 Hz, 30 per 800 Hz. In alternativa un passo singolo alla CheapTrick: 2 FFT invece delle 2·k del TE iterativo. Sulle note tenute l'inviluppo cambia lentamente, quindi lo si può calcolare un hop su 2-4, con un quarto del costo.
  2. **Campionamento fitto tra note.** Per ogni gruppo di vocale (i cluster cepstrali della quarta versione) si tiene un serbatoio dei campioni (frequenza, livello del parziale meno la pendenza della sorgente) delle ultime N = 3-5 note. Il passo di campionamento scende da f0 a circa f0/N. Si adatta una spline in scala ERB e si cercano le gobbe, con larghezza a metà eccesso. La memoria è di pochi kB: 6-8 gruppi per circa 200 punti.
  3. **Inviluppo atteso E(f).** Due strade:
     - previsione dei livelli 2-5 kHz da F1 e F2 dell'LPC-12 con le regole di Fant, come fa Sundberg;
     - regressione appresa per classe vocale da (F1, F2, livello globale, pendenza spettrale) ai livelli delle bande ERB tra 2 e 5 kHz, addestrata su canto pulito ripreso con microfoni diversi, così che nessuna gobba di un singolo microfono entri nel modello (VocalSet da solo non basta).
     Eccesso: x(f) = osservato − E(f).
  4. **Decisione per gobba, su due scale** (soglie di partenza, da tarare):
     - **Zona del formante del cantante** (FHE della classe ± 1,5 deviazioni standard, regola della quarta versione). L'eccesso si divide in una componente larga L_b(f), cioè x lisciato su circa 800 Hz (la larghezza del cluster), e una stretta N(f) = x − L_b.
       - La componente larga è voce fino ad A = 6 dB + 0,5·(L − L_rif) dB, dove il secondo termine è lo sforzo (D1); oltre A è risonanza.
       - La componente stretta contiene sia i singoli picchi F3, F4 e F5 del cluster sia un eventuale bell. Si taglia sopra N_min, che all'inizio deve superare l'altezza naturale dei picchi del cluster (da misurare con E3; partenza 4-6 dB).
       - Controllo facoltativo dello schema: nel baritono misurato il cluster ha tre picchi distanti circa 450-550 Hz (2283, 2818, 3262 Hz). Un quarto picco, o uno molto più alto degli altri, è sospetto.
     - **2-5 kHz fuori dalla zona:** risonanza se x ≥ 3-4 dB su una gobba singola larga ≤ f/8.
     - **Sopra 5 kHz:** risonanza solo se x ≥ 4-6 dB e Q ≥ 6 (larghezza a metà eccesso ≤ f/6). Il resto è colore, lasciato al bilanciamento tonale o al riferimento.
  5. **Un contesto, un voto** (D2 della quarta versione). Una nota dritta lunga vale un voto, non centinaia di frame.
  6. **Legge di taglio:** taglio = Depth × rampa(P) × [max(0, L_b − A) + max(0, N − N_min)]. Su una gobba vocale sotto le soglie il taglio è zero qualunque sia Depth.
     - Il prezzo, calcolato: un bell di +10 dB a 3 kHz su una voce senza formante del cantante, lisciato su 800 Hz, si divide in circa 4,0 dB larghi (sotto A) e 6,0 dB stretti al picco (5,1 e 6,7 dB con lisciatura su 600 e 1000 Hz). Con N_min = 5 dB restano solo circa 1 dB tagliabili.
     - Nella zona, quindi, una nota dritta su una sola vocale non lascia quasi spazio. È un limite di principio, non di taratura: lì un picco stretto della voce e un bell hanno la stessa firma.
  7. **Soglie che si allentano con l'evidenza discriminante.** N_min e A scendono, per esempio fino a 2 dB e 0 dB, solo quando la banda ha raccolto prove che separano davvero:
     - pendenza rispetto allo sforzo < 0,1 dB/dB su almeno 6 dB di escursione (T3);
     - presenza nei respiri, nelle fricative o nel rumore di fondo (T6);
     - un picco stretto fermo mentre F3 si sposta con la vocale (T1, che vale per F3 ma non per F4, legata al tubo laringeo).
     Finché queste prove mancano, la zona resta nello stato «indeterminato» della quarta versione (taglio limitato, per esempio al 30 % della Depth). Il progetto ha già un punto debole separato sulla riduzione massima: va verificato che questa legge non lo peggiori fuori dalla zona.
  8. **Classificatore per banda già presente:** come ingressi aggiungere x(f), la larghezza della gobba, la pendenza rispetto allo sforzo, il numero di note distinte, la varietà di ranghi h e la presenza in frame non sonori (T6). La persistenza in frame va normalizzata per numero di contesti, perché sulle note tenute misura solo la durata.
- [INFERENCE] **Criteri del feedback adattati.**
  - PNPR (picco contro vicini) è già il cuore di SPECTRAIR, ed è proprio ciò che sbaglia sulle formanti strette.
  - PHPR (un innesco non ha armoniche) non si applica: una risonanza passiva alza un parziale che appartiene alla serie armonica.
  - IMSD (pendenza del livello costante nel tempo) misura la crescita di un innesco, assente in una risonanza passiva.
  - La persistenza (IPMP) è il motivo del problema sulle note tenute.
  - Da quella letteratura conviene prendere la cascata «rilevazione morbida → riconoscimento dei falsi allarmi» (MDPI): nel nostro caso il secondo stadio è il modello della voce. Utile anche l'idea di US5442712A (probabilmente scaduto per età) di alzare la soglia dove la voce ha energia attesa.
- [INFERENCE] **Firma polo-zero (bassa fiducia).** Un bell ha poli e zeri vicini (a 3 kHz, banda dei poli 141 Hz, degli zeri 445 Hz) e torna a 0 dB su entrambi i lati. Una formante aggiunta a una cascata di soli poli cambia invece la pendenza sopra di sé. In un fit all-pole dell'inviluppo, una gobba che il modello spiega solo con poli molto stretti più un residuo a «cappello» sarebbe più probabilmente un bell. Ma la cascata reale (F3-F5 più la correzione dei poli alti) maschera questa differenza: va provata su dati sintetici prima di usarla.
- [INFERENCE] **Sonda del rumore nelle pause (bassa fiducia).** Il rumore acustico di fondo tra le frasi passa per microfono e stanza ma non per il tratto vocale, quindi le gobbe fisse della catena dovrebbero comparire anche lì. Vale solo se il rumore acustico supera il rumore proprio del microfono e del preamplificatore, che non è filtrato dalla capsula allo stesso modo. Sui file di VocalSet va verificato prima di usarlo.
- [INFERENCE] **Esperimenti da fare prima di scrivere codice.**
  - E1: LTAS di VocalSet straight per cantante e in comune, per isolare le gobbe fisse (Q e guadagno).
  - E2: deviazione standard della deriva lenta di f0 (frame da 42,7 ms) sulle note lunghe straight.
  - E3: eccesso osservato meno previsto (Sundberg/Fant) nella zona 2,2-3,6 kHz per voce, vocale e dinamica (forte/piano), con la sua pendenza in dB/dB.
  - E4: ablazione di ogni modifica: voto per nota; legge di eccesso; soglia minima di Q sopra 5 kHz; T6.
  - Metriche:
    - banda peggiore sul pulito;
    - riduzione del bell di prova a 2,8, 3,2, 7 e 11 kHz, centrato su un'armonica e tra due armoniche;
    - nessuna regressione sul parlato, dove SPECTRAIR è già il migliore.
  - Obiettivo proposto: banda peggiore ≤ 0,75 dB (Stabilizer), mantenendo ≥ 90 % della riduzione del bell di prova fuori dalla zona del formante del cantante. Dentro la zona, su una sola vocale dritta, la riduzione va misurata e il limite dichiarato (punto 6).

### Gaps
- Non ho verificato i parametri esatti di CheapTrick (lunghezza della finestra, larghezza dello smoothing, coefficienti del lifter) né il suo DOI su Speech Communication.
- Non ho trovato valutazioni pubblicate di TE, CheapTrick o DAP sul canto acuto sopra 3,5 kHz. MFA è stata provata su parlato (MOCHA), non su canto.
- Il metodo di Gaubitch è valutato su parlato; nessuna valutazione su canto trovata.
- Il testo completo di van Waterschoot e Moonen 2010 non è stato letto: le soglie vengono dalle etichette dei file dimostrativi.
- Non ho letto implementazioni open source ([CODE]) di questi stimatori in questa sessione.

## D3. Come si comportano i prodotti commerciali sulle voci tenute (solo documentazione pubblica)

### Takeaway
Nessun produttore documenta un meccanismo per le note tenute o per distinguere formanti da risonanze. Quello che è documentato indica un riferimento per frame o una curva di riferimento, senza accumulo di evidenza nel tempo:
- soothe confronta ogni frame con un contorno spettrale liscio; in soft mode lavora sulla prominenza relativa, in hard mode sui livelli assoluti delle armoniche;
- Curves Equator e smart:EQ usano come riferimento una curva imparata dalla sorgente stessa;
- Stabilizer in Shape spinge verso un target, in Cut ha la Sensitivity;
- Gullfoss usa un modello uditivo di componenti dominanti e dominate, con una finestra di decisione di 20 ms.

Questo spiega i numeri misurati: i picchi vocali stazionari fanno parte del loro riferimento e non accumulano «prove» con la durata. La persistenza di SPECTRAIR invece le accumula.

### Cited Findings
**oeksound soothe2 e soothe3**
- soothe2 ha due modi. Soft è predefinito, più trasparente e con meno artefatti; hard serve per i problemi ostinati. Con il modo cambia il significato degli altri controlli. — [OFFICIAL, nota precedente e snippet] [manuale soothe2](https://oeksound.com/manuals/soothe2/); [PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
  - Sharpness regola la larghezza (Q) dei tagli: più alta dà tagli più profondi e stretti, e se è eccessiva produce rumore e distorsione non risonante.
  - Selectivity fa da soglia su quali risonanze tagliare: più alta, solo le più prominenti.
  - Depth è «referenziale», non in dB assoluti.
  - Il manuale non dà valori numerici predefiniti.
- Il brevetto oeksound ricava il contorno dello spettro con un passa-alto lungo la frequenza, poi passa a fase minima con la trasformata di Hilbert e convolve. Il rilevamento è quindi relativo a un contorno liscio per frame. — [PATENT, nota precedente] [US10587238B2](https://patents.google.com/patent/US10587238B2/en)
- Manuale soothe3 (consultato il 2026-12-22, ultima modifica 2026-12-07). — [OFFICIAL, full] [manuale soothe3](https://oeksound.com/manuals/soothe3)
  - Soft mode usa una soglia adattiva che segue il segnale e rileva le risonanze per prominenza relativa, indipendentemente dal livello d'ingresso. È consigliato per segnali con forte dinamica tra le frasi, come la voce.
  - Hard mode dipende dal livello e reagisce ai livelli assoluti delle armoniche.
  - Detail sostituisce sharpness e selectivity: più detail dà tagli più stretti e profondi, e in soft mode usa costanti di tempo di rilevazione un po' più lente.
  - L'attack dipende dalla frequenza ed è più veloce in alto.
  - Un release lento è più stabile ed evita la distorsione di fase dei filtri che si adattano in fretta durante tagli drastici.
  - Max cut limita la riduzione massima.
  - Latenza a 44,1-48 kHz: 2304 campioni normale, 3456 a fase lineare, 0 in low latency. In low latency non c'è lookahead e il plug-in reagisce più tardi ai cambiamenti, per esempio al vibrato.
  - Il manuale non parla di note tenute, formanti o tecnica di canto.

**iZotope Ozone Stabilizer**
- Stabilizer è un EQ adattivo: in Shape bilancia il tono, in Cut sopprime automaticamente le risonanze. — [OFFICIAL, snippet] [iZotope, Stabilizer](https://www.izotope.com/en/products/ozone/features/stabilizer)
- Controlli: Amount, Speed, Smoothing e Sensitivity, più quantità separate per basse, medie e alte. In Cut il controllo Smoothing diventa Sensitivity e agisce sulla rilevazione. In Ozone 10 Shape e Cut non si usano insieme. Ozone 11 ha aggiunto l'ascolto Delta e Ozone 12 nuovi target di genere. — [FORUM, snippet; attribuzione per frase non verificata] [MusicTech, Ozone 10](https://musictech.com/reviews/plug-ins/izotope-ozone-10-advanced-review/); [Production Expert, Ozone 10](https://www.production-expert.com/production-expert-1/izotope-ozone-10-mastering-suite-first-look?format=amp); [Sound On Sound, Ozone 11](https://www.soundonsound.com/reviews/izotope-ozone-11-advanced); [Sound On Sound, Ozone 12](https://www.soundonsound.com/reviews/izotope-ozone-12-advanced)
- Un ingegnere usa in Cut Amount 40-70, riduzione massima 3-6 dB e Sensitivity alta: è una preferenza personale. — [FORUM] [mastrng](https://mastrng.substack.com/p/ozone-stabilizer)

**Waves Curves Equator**
- Funzionamento di Curves Equator. — [OFFICIAL, full] [Waves, deep dive](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression)
  - Learn costruisce, dall'ascolto di un tratto rappresentativo o di una sidechain, una curva su misura che guida la soppressione.
  - La soglia predefinita è una linea piatta, modellabile con Shape (Pink, Warm), Tilt e nodi; un nodo con guadagno positivo riduce il lavoro in quella zona.
  - Sensitivity agisce come il ginocchio di un compressore. Precision alta usa molte bande strette e tagli più profondi e mirati; bassa privilegia il bilanciamento tonale.
  - Curve Smooth rende più dolce la curva imparata; attack e release funzionano come in un compressore multibanda.
  - Equator Live è una variante a latenza zero, con Freeze Curve.
  - Nessuna menzione di note tenute, armoniche o formanti.
- Sound On Sound lo descrive come simile per concetto a soothe e capace di domare risonanze e asprezza della voce. — [FORUM, snippet] [Sound On Sound](https://www.soundonsound.com/reviews/waves-curves-equator)

**Soundtheory Gullfoss**
- Manuale 1.11, revisione 1.3 del 2021-11-16. — [OFFICIAL, full] [manuale Gullfoss](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
  - Latenza circa 20-21 ms (2 ms in Gullfoss Live), circa 1000 aggiornamenti al secondo del modello di percezione uditiva e circa 300 dell'equalizzatore.
  - Servono 20 ms di segnale per prendere una decisione di EQ; Live deve in parte prevedere il futuro, soprattutto sui cambi rapidi.
  - Recover agisce sulle componenti dominate, Tame su quelle dominanti (0-200 %). Bias sposta il confine tra le zone da recuperare e da domare; Brighten orienta lo smascheramento verso il basso o verso l'alto.
  - Dichiara di preservare loudness percepita e dinamica.
  - Nessuna menzione di risonanze strette, note tenute o formanti.

**sonible smart:EQ 4**
- smart:filter si calcola dopo un ascolto di circa 10 s (minimo circa 6 s, massimo regolabile). Il profilo calibra il filtro su una sorgente; si consiglia di iniziare con «Universal». — [OFFICIAL, snippet] [manuale smart:EQ 4 (DE)](https://sonible.com/wp-content/uploads/2024/03/manual-smEQ4_DE.pdf)
- Il controllo Adaptive leviga i segnali molto dinamici e Smoothing rende il filtro più dolce. Le bande normali hanno comportamento dinamico (Threshold, Ratio, Attack, Release, Range). — [OFFICIAL, snippet] [pagina prodotto](https://sonible.com/?p=485991)
- In smart:EQ live l'apprendimento continuo adatta il filtro alla sorgente, oppure si ferma da solo raggiunto un equilibrio spettrale. — [OFFICIAL, snippet] [manuale smart:EQ live](https://www.sonible.com/wp-content/uploads/2022/05/manual-smartEQ-live_download.pdf)

### Inferences
- [INFERENCE] **Perché perdiamo sulle note tenute.**
  - soothe confronta ogni frame con un contorno liscio. Il cluster F3-F5, largo circa 1 kHz, sta in buona parte dentro quel contorno, e la riduzione non cresce con la durata della nota.
  - Equator e smart:EQ prendono come riferimento la curva della sorgente stessa, quindi le formanti del cantante diventano «normali» per costruzione.
  - Stabilizer in Shape tende a un target di genere; per Cut il meccanismo è ignoto.
  - SPECTRAIR invece somma prove nel tempo: su una nota dritta lunga ogni frame conferma la formante (la pseudo-replicazione descritta nella quarta versione). Il divario −2,1 / −0,75 / −0,9 dB è quello che ci si aspetta da questa differenza di architettura.
- [INFERENCE] **Che cosa imitare e che cosa no.** L'idea utile dei concorrenti è che il riferimento sia la voce stessa. L'equivalente per SPECTRAIR è l'inviluppo atteso di D2, una previsione del modello della voce corrente, non una curva imparata dalla sorgente da imporre come soglia. Resta così distinto da Learn e Adaptive e dalle rivendicazioni Adobe di D5. Da non imitare: rinunciare alla memoria, che resta il vantaggio di SPECTRAIR sulle risonanze che compaiono solo su certe note.
- [INFERENCE] **Costanti di tempo.** soothe3 rallenta la rilevazione quando i tagli sono stretti e consiglia un release lento contro la distorsione di fase. Coerente con un percorso di taglio a frequenza fissa e variazione lenta per le risonanze confermate, e veloce solo per i picchi stretti certificati.

### Gaps
- La documentazione ufficiale di Ozone 12 Stabilizer non è leggibile (HTTP 403 su docs.izotope.com). Non so come Cut rilevi le risonanze né se Speed e Smoothing esistano ancora in Ozone 12.
- Nessun produttore pubblica dichiarazioni su voci tenute, formanti o canto senza vibrato.
- Il manuale inglese di smart:EQ 4 non è stato letto; Neutron 5 Sculptor non è stato esaminato qui.
- Il comportamento interno di Gullfoss (come stima il mascheramento) non è descritto nel manuale.

## D4. Confronti misurati o studi d'ascolto sulla soppressione di risonanze nel canto

### Takeaway
Non ho trovato studi d'ascolto peer-reviewed né confronti misurati di soppressori di risonanze sul canto, tanto meno sulle note tenute. Il lavoro accademico più vicino è Grachten, Deruty & Tanguy (ISMIR 2019): una rete prevede il fattore di attenuazione preferito dai fonici, ma l'abstract non dice se il materiale fosse vocale. Il resto sono recensioni e forum. Il banco di prova M13 del progetto è quindi il dato misurato più specifico disponibile; la v0.5 dovrebbe aggiungere un test d'ascolto cieco.

### Cited Findings
- Grachten, Deruty e Tanguy (ISMIR 2019) usano un equalizzatore dinamico che rileva le risonanze e le attenua di un fattore scelto dall'utente, più una rete neurale che prevede il fattore ottimo dall'audio. Un esperimento in cui fonici sceglievano il fattore preferito su un insieme di brani fornisce le etichette. Entrambe le architetture prevedono le preferenze significativamente meglio di una baseline. L'abstract non descrive il criterio di rilevazione né il materiale. — [PAPER, abstract] [arXiv 1807.08636](https://arxiv.org/abs/1807.08636)
- Confronti tra soothe2, Gullfoss e DSEQ su KVR: solo opinioni. Per esempio Gullfoss non sarebbe un buon «notcher»; un utente preferisce soothe2 e Smooth Operator per le risonanze della voce. — [FORUM, snippet] [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=8141044)
- Sound On Sound descrive soothe come soppressore dinamico per medie e alte frequenze, orientato alla voce. — [FORUM, snippet] [Sound On Sound, soothe](https://www.soundonsound.com/reviews/oeksound-soothe)
- Una recensione di RESO (Mastering The Mix) nota che non sempre trova le fondamentali problematiche e che richiede moderazione. — [FORUM, snippet] [Mix](https://www.mixonline.com/technology/reviews/mastering-the-mixs-reso-plug-in-a-real-world-review)
- Un articolo accademico non letto descrive soothe2 e RESO come soppressori dinamici di risonanze. — [PAPER, snippet] [ProQuest 3181406191](https://www.proquest.com/docview/3181406191)
- Anche la misura del formante del cantante di Sundberg (1995) è dichiarata da verificare con test d'ascolto. — [PAPER, full] [Sundberg 1995](https://www.speech.kth.se/qpsr/1995/1995_36_2-3_083-096.pdf)

### Inferences
- [INFERENCE] **Protocollo per la v0.5.**
  - Stimoli per classe vocale × vocale × tecnica (straight, vibrato), più parlato. Bell di prova a più frequenze, sia su un'armonica sia tra due armoniche, perché per le voci acute la quantità eccitata cambia di 9 dB (D1).
  - Metriche:
    - banda ERB peggiore e mediana sul pulito;
    - riduzione della prova normalizzata per l'eccitazione effettiva;
    - le stesse misure separate per zona (sotto 700 Hz, 2,2-3,6 kHz, sopra 5 kHz).
  - Test d'ascolto cieco con riferimento nascosto e un'ancora, su 10-20 estratti, per confermare che 0,75 dB sulla banda peggiore sia davvero inudibile nelle zone 2,8-3 kHz e 7-11 kHz.
- [INFERENCE] **Equità del confronto.** Gli altri prodotti tagliano poco anche il bell di prova quando questo cade tra armoniche distanti. La parità di riduzione va verificata nella stessa posizione rispetto alle armoniche, altrimenti il confronto premia chi taglia meno ovunque.

### Gaps
- La AES E-Library e il JAES non sono stati interrogati direttamente: un'assenza non è provata.
- Testo completo di Grachten et al. non letto: materiale, criterio di rilevazione e numeri del test ignoti.
- Il contenuto dell'articolo ProQuest è ignoto.

## D5. Brevetti su discriminazione formanti/risonanze o soppressione adattiva al pitch

### Takeaway
Non ho trovato brevetti che rivendichino proprio «distinguere le formanti vocali dalle risonanze aggiunte» in un soppressore di risonanze. I vicini attivi sono tre:
- Adobe US8965756B2: equalizzazione della colorazione nel parlato con più medie a costanti di tempo diverse confrontate con una forma di riferimento; attivo fino al 2033-12-25 secondo Google;
- la famiglia Nuance WO2014039028A1 / US9805738B2: esaltazione delle formanti nella riduzione del rumore, con finestre regolate dall'affidabilità della rilevazione; stato del membro US non verificato;
- Tencent US10339953B2: innesco rilevato con energia pesata per la sensibilità dell'orecchio, entropia spettrale o PAPR e contatori; attivo fino al 2037-06-12.

L'elenco della quarta versione resta valido: oeksound (due famiglie), Wallander, Cerence, Asahi Kasei, iZotope. Arte nota utilizzabile, abbandonata o scaduta per età (la scadenza per età è una mia deduzione):
- US5442712A: soglia d'innesco alzata nella banda del pitch vocale;
- US4490843: EQ dinamico che non aggiunge guadagno sulle formanti;
- US3180936A: armoniche nelle formanti e fra le formanti trattate in modo diverso;
- US20090110218A1: abbandonato.

### Cited Findings
- **US8965756B2**, Adobe (prima Adobe Systems), inventori Duwenhorst e Schmitz, «Automatic equalization of coloration in speech recordings». Priorità 2011-03-14, concesso 2015-02-24, attivo con scadenza aggiustata 2033-12-25 secondo Google. — [PATENT, full (pagina)] [Google Patents](https://patents.google.com/patent/US8965756B2/en)
  - Rivendicazioni indipendenti 1, 10 e 16: forma spettrale di riferimento ricavata da un segnale di riferimento (anche una risposta piatta); forma stimata dell'ingresso con più medie a costanti di tempo diverse (almeno due tra breve, media, lunga); confronto per ottenere un guadagno per filtro; equalizzazione.
  - Dipendenti: normalizzazione a una soglia, confronto per banda tra le medie, guadagni limitati a un massimo.
  - La descrizione indica costanti di circa 1/3/10 s in un punto e 1/10/20 s in un altro. Non parla di formanti, pitch o frame sonori.
- **WO2014039028A1**, Nuance Communications, «Formant dependent speech signal enhancement», inventori Krini, Schalk-Schupp e Buck. Priorità 2012-09-04; la domanda PCT risulta cessata. Famiglia: US9805738B2, CN104704560B, DE112012006876B4; lo stato dei singoli membri non è indicato. — [PATENT, full (pagina)] [Google Patents](https://patents.google.com/patent/WO2014039028A1/en)
  - Rivendicazione 1: spettri a breve termine del segnale del microfono; componenti formantiche stimate come zone ad alta densità di energia (anche picchi LPC, rivendicazione 2); fattori di guadagno regolati dinamicamente per esaltare le formanti.
  - Rivendicazione 5: finestre regolate in funzione dell'affidabilità della rilevazione delle formanti; con bassa affidabilità si esalta meno.
  - Le finestre dipendono anche dal fonema e dall'SNR (rivendicazioni 6-7).
- **US10339953B2**, Tencent, «Howling detection method and apparatus». Priorità 2016-07-20, concesso 2019-07-02, attivo fino al 2037-06-12 secondo Google. — [PATENT, full (pagina)] [Google Patents](https://patents.google.com/patent/US10339953B2/en)
  - Rivendicazione 1: energia alle frequenze prestabilite pesata con coefficienti di sensibilità dell'orecchio; decisione sull'innesco da quei valori.
  - Descrizione: entropia spettrale o rapporto picco/media, curva derivata dai dati di uguale loudness BS 3383, contatori su più finestre.
  - Non usa pitch, armoniche o formanti.
- **US5442712A**, «Sound amplifying apparatus with automatic howl-suppressing function»: innesco rilevato con il rapporto picco/media in una regione. Le componenti del pitch vocale (130-200 Hz negli uomini, 200-300 Hz nelle donne) possono essere scambiate per innesco, quindi lì la soglia sale. — [PATENT, snippet] [Google Patents](https://patents.google.com/patent/US5442712A/en)
- **US4490843**, «Dynamic equalizing»: compensazione dei bassi che non aggiunge quasi guadagno alle frequenze formantiche della voce; boost limitato sotto 200 Hz. — [PATENT, snippet] [Google Patents](https://patents.google.com/patent/US4490843)
- **US3180936A**: riduce le armoniche nelle zone fra le formanti rispetto a quelle nelle formanti ed evita di esagerare le formanti grandi rispetto alle piccole. — [PATENT, snippet] [Google Patents](https://patents.google.com/patent/US3180936A/en)
- **US20090110218A1**, Allan L. Swain, «Dynamic equalizer», abbandonato secondo Google (priorità 2007-10-31). Il brevetto riguarda l'EQ di una stanza misurata con un chirp; tra le varianti c'è la scelta di una frequenza rappresentativa su un picco di risonanza stretto per sopprimere risonanze. Tra i brevetti che lo citano c'è l'Adobe US8965756B2. — [PATENT, full (pagina)] [Google Patents](https://patents.google.com/patent/US20090110218A1/en)
- Altri trovati, stato non verificato. — [PATENT, snippet]
  - US20160157037A1: innesco con rapporto innesco/rumore sopra soglia e in crescita per più cicli. — [Google Patents](https://patents.google.com/patent/US20160157037A1/ko)
  - EP1718110A1: allpass a fase regolabile per distinguere l'innesco da altri toni. — [Google Patents](https://patents.google.com/patent/EP1718110A1/en)
- Restano valide, dalla quarta versione:
  - oeksound US10587238B2, fino al 2037-10-26 (contorno con passa-alto lungo la frequenza, fase minima, convoluzione);
  - oeksound FI131506B1 / EP4513895A2 / US20260057866A1 (risposta di forma combinata con una di livello);
  - Wallander US9515630B2, fino al 2033-05-21 (bell che segue il pitch più guadagno compensativo);
  - Cerence US9865277B2, fino al 2033-07-10 (finestre attorno a f0 e alla formante);
  - Asahi Kasei US12382217B2, fino al 2044-02-14;
  - iZotope US10635389B2, fino al 2038-05-24.
  — [PATENT, nota precedente] [vocal_detection.md, D6](https://patents.google.com/patent/US10587238B2/en)

### Inferences
- [INFERENCE] **Adobe.** Da evitare la combinazione: medie dell'ingresso a più costanti di tempo confrontate con una forma spettrale di riferimento per ricavare guadagni di EQ per banda. L'inviluppo atteso di D2 è un modello della voce corrente, non la forma di un segnale di riferimento, e serve a limitare i tagli, non a fissare guadagni per assomigliare a un riferimento. La funzione di reference matching della terza versione, che confronta con un riferimento, va però fatta controllare a un professionista contro queste rivendicazioni.
- [INFERENCE] **Nuance.** La protezione delle formanti va realizzata come tetto al taglio (meno attenuazione), non come fattori di guadagno che esaltano le formanti con finestre regolate dall'affidabilità. La pesatura per confidenza del tracker LPC-12 di SPECTRAIR è vicina nello spirito: restringerla a «limita la riduzione» e chiedere un parere sullo stato di US9805738B2.
- [INFERENCE] **Tencent.** Non usare come innesco dell'evidenza la combinazione energia pesata per uguale loudness + entropia spettrale + contatori di finestre.
- [INFERENCE] **Vincoli della quarta versione, da rispettare con le nuove proposte.**
  - Niente Hilbert, fase minima o convoluzione, né guadagno come prodotto di una risposta di forma e una di livello (oeksound).
  - Niente bell che insegue il pitch con guadagno compensativo (Wallander).
  - Niente finestre attorno a f0 con smorzamento extra quando manca un'armonica (Cerence).
- [INFERENCE] **Arte nota a favore.** Alzare le soglie dove la voce ha energia attesa (US5442712A), non amplificare le formanti (US4490843) e trattare diversamente le armoniche in formante e fuori (US3180936A) sono idee pubbliche e scadute per età. Le numerazioni sono degli anni '60-'90, oltre i 20 anni di durata; la scadenza è una mia deduzione, non verificata sulle pagine.

### Gaps
- Non letti: rivendicazioni e stato di US9805738B2, rivendicazioni di US5442712A, US4490843 e US3180936A (solo sintesi), stato di US20160157037A1 ed EP1718110A1.
- Ricerca fatta con un motore generale su patents.google.com: nessun elenco per titolare consultato (iZotope, oeksound, Waves, sonible, Soundtheory, Native Instruments), quindi un'assenza non è provata. Domande recenti (2025-2026) non pubblicate o non indicizzate possono mancare.
- Nessun parere legale: le vie d'uscita proposte sono indicazioni tecniche da far verificare a un professionista prima della release.

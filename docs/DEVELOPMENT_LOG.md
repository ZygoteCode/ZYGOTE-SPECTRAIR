# ZYGOTE SPECTRAIR — Diario di sviluppo

Registro cronologico delle decisioni, degli errori trovati e delle misure. Le date sono assolute.

## 2026-12-20 · M0 · Audit del repository e dell'ambiente
**Richiesta del proprietario**: nuovo progetto separato da ZYGOTE COMP, specifica "ZYGOTE SPECTRAIR — Master
Engineering & Research Specification"; README in inglese; ricerca con agenti in parallelo; stesso stile grafico di
ZYGOTE COMP; commit + push a ogni blocco; a ogni aggiornamento importante una release completa (non pre-release)
con changelog in inglese e VST3.

**Audit**: nessun codice esistente (cartella e repository nuovi). Toolchain verificata: Visual Studio con MSVC,
CMake 4.3 e Ninja inclusi, Git, GitHub CLI autenticata, Python 3.11. Dipendenze: JUCE 9.0.7 e Catch2 3.16.1 alle
stesse versioni fissate dei progetti fratelli (copiate dalla cartella di ZYGOTE COMP, sola lettura; lo script
`scripts/fetch_dependencies.ps1` le riscarica dalle sorgenti ufficiali). Codici del plug-in: produttore `Zygt`,
plug-in `ZgSa` (nessuna collisione con i progetti fratelli).

**Vincoli**: progetto distinto da ZYGOTE COMP (i file di COMP si leggono soltanto, per riusare script e stile
grafico); licenza AGPL-3.0 per via di JUCE (docs/decisions/licensing.md); nessuna dipendenza oltre lo stack
dichiarato senza approvazione; nessun materiale audio protetto nel repository.

## 2026-12-20 · M1 · Ricerca
Sei filoni in parallelo (agenti), note con fonti etichettate in `docs/research/research_notes/Risonanze spettrali e
aria armonica/`: soothe2/soothe3; Fresh Air ed exciter; concorrenza estesa (dynamic EQ e resonance tamer);
letteratura scientifica sull'elaborazione STFT e sugli artefatti; psicoacustica; lamentele degli utilizzatori.
Sintesi: `docs/research/reports/`, `competitive_analysis.md`, `scientific_literature.md`, `user_pain_points.md`.
Risultati che hanno cambiato il progetto: due brevetti oeksound (US10587238B2, FI131506B1) → regole di progetto
in `docs/decisions/patents.md` (maschere STFT a fase zero, modello a picchi "leave-one-out", niente filtri a fase
minima ricavati con Hilbert, niente rilevatore "spettro meno spettro smussato" nel motore); nessun concorrente
coordina soppressione e generazione armonica (spazio di differenziazione); le lamentele più ripetute sono il
suono spento per eccesso di intervento e la profondità difficile da impostare (→ Gain Match, Delta, budget,
protezioni).

## 2026-12-20 · M2 (prima parte) · Fondamenta DSP
FFT reale propria (verificata contro una DFT diretta fino a N = 4096), STFT in streaming con overlap-add pesato
(finestre sqrt-Hann in analisi e sintesi, normalizzazione 2H/N), scale ERB/Bark/Mel. Misure: ricostruzione con
errore massimo < 2·10⁻⁵ (float) per N = 256…4096, overlap 2/4/8, blocchi da 1, 37 e 512 campioni; latenza
costante **N − 1 campioni** (dimostrazione: un campione è completo quando arriva l'ultimo frame che lo contiene,
al più N − 1 campioni dopo); nessuna allocazione durante l'elaborazione. Un valore atteso del test ERB era
calcolato male (40,2 invece di 40,88 ERB fra 20 Hz e 20 kHz): corretto il test, non il codice.

## 2026-12-20 · M3–M8 · Motore Z-SPECTRA
**Implementazione** (`docs/architecture/z_spectra_architecture.md`, `docs/mathematics/dsp_formulation.md`):
ZAPE (spettro mediato, picchi con qualità morbida, eccesso "leave-one-out" pesato per tipo e livello, tonalità,
presenza, persistenza, onset, sibilanza, livello HF, brillantezza), ZRCS, ZTCE, ZHRE (lift dinamico e generatore
armonico ADAA + 2×), ZAPEI, ZSCI, ZSB; 5 modi di qualità, 7 modi, L/R e M/S, link, sidechain Key/Unmask,
monitor, gain match.

**Esperimenti prima del codice**: E01 (la media locale dello spettro dà falsi positivi di 27–48 dB sulle
armoniche; l'inviluppo dei picchi informato da f0 funziona sui toni gravi ma non su toni acuti e voce), E02
(eccesso di ogni picco rispetto ai vicini escluso sé stesso: contrasto 10,9 dB contro 0,5 sul tono, ma sulla voce
le formanti hanno la stessa firma di una risonanza → persistenza e protezione del carattere).

**Errori trovati e corretti** (in ordine; ognuno trovato da una misura o da un test):
1. *Guardia sul rumore per bin*: un minimo lento per bin segue il livello di un tono stazionario e bloccava la
   riduzione (−2 dB invece dei 6 attesi). Sostituita dalla "presenza" (soglia assoluta + minimo solo nelle zone
   rumorose).
2. *Danno collaterale sulla voce*: la prima misura (bin lineari) era dominata dalle fricative; misura per bande
   ERB e per segmento; De-Ess separato da Sibilance Protection.
3. *Exciter applicato dall'inizio del blocco*: l'intensità decisa a ogni frame valeva dal primo campione del
   blocco, quindi l'uscita dipendeva dalla dimensione del blocco (test bit a bit fallito); elaborazione spezzata
   ai confini dei frame.
4. *Test del budget non significativo*: il segnale non trasformava abbastanza; diviso in due casi (enhancement
   ceduto per primo; riduzione scalata quando non c'è enhancement da cedere).
5. *Picchi casuali del rumore presi per risonanze* (snapshot della GUI: −8 dB a 14 kHz dopo le sibilanti):
   eccesso istantaneo pesato per la tonalità.
6. *Falso eccesso di 27 dB in cima a una serie armonica*: il rumore in decadimento 50 dB sotto gli ultimi parziali
   (e reso "tonale" dalla finestra della tonalità) trascinava giù la retta dei vicini. Due ipotesi sbagliate prima
   della diagnosi con la telemetria dell'analizzatore; correzione: vicini pesati per livello simile (18–30 dB) e
   per tipo (tonalità simile).
7. *Risonanza nel rumore non più vista* dopo la correzione 5: i vicini venivano pesati per tonalità assoluta;
   ora per somiglianza di tipo, e nel rumore conta solo l'evidenza persistente.
8. *CPU*: oltre il 25 % di un core in Balanced (oltre il tempo reale a 96 kHz in High Quality). Profilo dal codice:
   `exp()` per bin per picco, kernel gaussiano largo per la tonalità, `pow()` nel budget, modulo intero nel FIR.
   Ottimizzazioni: gaussiana tabulata, somme prefisse, budget linearizzato, FIR a buffer doppio, log/exp veloci.
9. *Log veloce sbagliato*: i miei primi coefficienti avevano 0,3 unità di errore (0,9 dB); l'analisi dipendeva dal
   livello d'ingresso. L'ha preso il test di indipendenza dal livello; nuovi coefficienti (errore 2·10⁻⁶) e test
   di accuratezza dedicato.
10. *Soglia assoluta per bin*: le valli fra i parziali commutavano la soglia; ora sul livello dell'intorno ERB.

## 2026-12-20 · M9–M10 · Plug-in, GUI, preset
Plug-in JUCE con 37 parametri, bus sidechain stereo opzionale, cambio di qualità sul thread dei messaggi,
bypass senza clic con latenza mantenuta. GUI con la stessa identità di ZYGOTE COMP (tema, manopole, font):
display spettrale, pannello di attività, pagine, A/B, undo/redo, copy/paste, finestra scalabile; strumento di
snapshot offline. 255 preset in 36 categorie, generati da uno script con un obiettivo per preset e validati dai
test (schema, campi, valori finiti in elaborazione) e dalla verifica oggettiva del report di validazione.

## 2026-12-21 · M11 · Validazione v0.1 (`Research/Reports/VALIDATION_v0.1.md`)
La prima esecuzione della suite di validazione ha trovato due errori, uno nel motore e uno nella misura.

11. *Harmonic Density abbassava gli acuti.* Il test di coordinamento A/B/C/D mostrava −1,05 dB nella banda dell'aria
    con il solo enhancement (B). Ipotesi: il saturatore tanh meno la sua pendenza per piccoli segnali contiene ancora
    una componente in fase con l'ingresso (termine cubico: alla fondamentale tre volte la terza armonica), che sommata
    in parallelo taglia la banda d'ingresso. Verifica: calo alla fondamentale proporzionale ad A² e a Density (seno a
    12 kHz: −0,04 dB ad ampiezza 0,03, −0,40 a 0,1, −4,1 a 0,3). Test scritto prima della correzione (falliva: −4,12 dB
    da solo, −6,24 dB per un tono debole accanto a uno forte, +1,84 dB sul tono forte ruotato in fase dai filtri
    d'uscita). Correzione in quattro passi, ognuno misurato: regressione a due bande (residuo −1,72 dB: la divisione
    IIR ruota la fase e due guadagni diversi lasciano un errore in quadratura); quattro regressori in cascata (−0,19 dB);
    i coefficienti aggiornati a gradini ogni 8 campioni creavano componenti non armoniche a −70 dB (prima −152);
    interpolazione lineare −77 dB; correlazioni mediate a due poli (l'ondulazione a 2f andava in aliasing alla
    frequenza di soluzione) −111 dB. CPU invariata entro il rumore di misura (la cache di F(u_{n−1}) dimezza le chiamate
    trascendenti). Effetto sulle vocali sintetiche, 9–14 kHz, Density 0,5: da −1,94 a +0,50 dB.
12. *Valli riempite dalla misura.* Il tono con vibrato mostrava +9,9 dB in una valle fra le armoniche (−54 dB rispetto
    alla banda più forte); identico con Depth 0 e senza vibrato, quindi non era il processore (null test −131 dB).
    Causa: l'uscita allineata alla latenza aveva gli ultimi campioni a zero e i frame di analisi a cavallo del gradino
    spargevano energia nelle valli. Correzione nel banco di prova (`zsp/render.py`): silenzio aggiunto in coda prima
    del rendering, uscita allineata completa, telemetria troncata alla fine originale. Con la misura corretta il caso
    dà −0,000 dB con Depth 0 e −0,13 dB di peggior banda con le impostazioni di default. Le cifre "peggior banda"
    degli esperimenti E03/E04 riportate più sopra erano gonfiate da questo errore; valgono quelle del report di
    validazione.
13. *Coordinamento debole.* Con l'exciter corretto il test A/B/C/D mostrava D appena migliore di C (banda della
    risonanza +0,30 contro +0,48 dB). Misura sulle curve applicate: dove il motore tagliava più di 1 dB l'aria
    aggiungeva ancora 0,81 dB (1,32 senza coordinamento). Cause: i tagli del rilevamento soft sono piccoli (mediana
    0,48 dB, 90° percentile 1,41 dB) mentre la regola ZSCI bloccava il lift solo fra 0,5 e 3 dB (un taglio di 1 dB
    toglieva il 10 % del lift); e la regola agiva sui bersagli, prima dello smussamento che riporta il lift dai bin
    vicini. Correzione: soglie 0,2–1,5 dB, regola applicata anche ai guadagni smussati. Risultato: lift dove si taglia
    più di 1 dB 0,05 dB; banda della risonanza +0,03 dB (C: +0,48); aria 9–14 kHz +1,57 dB (C: +1,65); fricative
    +0,16 dB (C: +0,44).

## 2026-12-21 · v0.2 · Ricerca
Sette filoni in parallelo sulle tecniche della seconda versione: analisi multirisoluzione e FFT, seguire le formanti, modelli di
mascheramento, misure del rumore musicale, estensione di banda, distorsione percepita, EQ a latenza zero e loudness. Sintesi con 99 fonti in
`docs/research/reports/Tecniche DSP per SPECTRAIR seconda versione.md`. Decisioni che ne sono uscite: una sola via di sintesi e una seconda
analisi più lunga; un solo generatore nel tempo con la quantità decisa dall'utente (brevetti: `docs/decisions/patents.md`); campane a
variabili di stato con guadagni interpolati campione per campione; indicatori oggettivi prima di toccare le costanti di tempo.

## 2026-12-21 · v0.2 · Rilevazione: basso, larghe, squilli, voce, udibilità
Numerazione degli errori continua da quella della v0.1.

14. *Fondamentale del basso +9 dB.* La retta dei vicini estrapolata da un solo lato passava per i parziali più alti, uno dei quali
    alzato dalla risonanza. Ora si interpola soltanto (vicini su entrambi i lati). Era così anche nella v0.1.
15. *Gobbe larghe che tagliavano le formanti* (−2,8 dB): la parte positiva presa a ogni frame non si annulla quando la formante si
    muove. Ora la media è delle deviazioni con segno.
16. *Il ginocchio prima di un'attenuazione letto come gobba di 4,9 dB* (13,2 kHz, voce sintetica): regola di simmetria, la gobba deve
    superare la tendenza di entrambi i lati.
17. *Test dello squillo non valido*: un filtro risonante su un colpo non è uno squillo; ora una sinusoide smorzata.
18. *"Peggiore banda −1,4 dB" della v0.1*: era un picco stabile a 7,9 kHz della voce sintetica, non una formante.
19. *Maschera che dimezzava un rimbombo udibile*: fra due parziali del basso c'è una banda vuota e il peso era interpolato; ora il massimo
    delle due bande attorno al bin.
20. *Raffiche di rumore sotto una voce → tagli falsi alla fondamentale* fino a 2 dB (voci vere −1,4 dB a 216–266 Hz): l'inviluppo era mediato
    prima e confrontato dopo, quindi mescolava istanti diversi. Ora i confronti sono frame per frame, solo quando centro e lati sono presenti
    insieme. Provata e scartata una penalità sulla dispersione (media − κσ): perdeva più risonanza di quanta voce proteggesse.
21. *Evidenza persa al bin del picco* (**anche nella v0.1**): quando il picco interpolato stava appena sopra il suo bin la gaussiana tabulata
    veniva letta con indice negativo e valeva zero. Trovato riscrivendo il ciclo in AVX2: i due percorsi non davano lo stesso risultato. Con la
    correzione la voce di prova passa da −1,33 a −1,48 dB.
22. *Risonanze del corpo invisibili sulle melodie* (0,0 dB): dentro un frame una fondamentale non ha vicini sotto di sé. Aggiunto il profilo delle
    note; la prima versione mediava i dB lungo il decadimento e di +10 dB ne vedeva 4 → media in potenza. Entra solo sopra Selectivity 50 %
    e mai sulle voci, perché una nota ricorrente gli somiglia.

## 2026-12-21 · v0.2 · Enhancement
23. *La mia misura dell'aliasing della v0.1 era lusinghiera.* Tre delle quattro frequenze di prova (1, 6 e 12 kHz, sottomultipli di 48) hanno
    alias che cadono esattamente sulle armoniche e non si vedono: a 12 kHz −142 dB, a 12,007 kHz −67 con le stesse impostazioni. Con toni
    forti e spinta massima la v0.1 a 2× sta fra −50 e −61 dB da 7 a 15 kHz. Generatore portato a 4×: −78…−88 dB. L'affermazione è corretta nel README e nel changelog.
24. *Restauro 11 dB sotto il previsto*: la seconda armonica cresce con il quadrato dell'ingresso; ora la sorgente è normalizzata dal suo
    inviluppo e il livello segue la pendenza della registrazione (entro −2,6 dB).
25. *Metriche percettive*: l'ANMR andava calibrato contro la curva pubblicata (rapporto per banda, non fra le somme); il gammatone di scipy è
    instabile a 50 Hz → quattro poli complessi in cascata.

## 2026-12-21 · v0.2 · Prestazioni
Kernel AVX2 + FMA con versione portabile di riferimento, FFT di Stockham in base 4, generatore a blocchi con i due canali affiancati, Eco che
analizza un frame sì e uno no più gli attacchi, silenzio e generatore a riposo, canali collegati smussati una volta sola. CPU in Balanced da 7,9 a
circa 3,8 % di un core.
26. *Scritture con maschera AVX2 molto lente su AMD* se usate a ogni giro: ora solo per i resti.
27. *Decisioni di riposo prese per blocco* avrebbero reso il risultato dipendente dall'host: si decidono al frame (test bit a bit).
28. *Misure di CPU sporcate da altri programmi*: il migliore di più passate.

## 2026-12-21 · v0.2 · Zero Latency, ascolto, uscita
29. *Ascoltare cambiava l'elaborazione* (**anche nella v0.1**): in Reduction Only ed Enhancement Only il generatore e il budget reagivano al
    segnale ascoltato. Ora il percorso principale è sempre quello elaborato e l'ascolto è una seconda versione; test: ingresso − tolto +
    aggiunto = uscita.
30. *Campane troppo larghe*: le gonne di una campana cadono più piano di quelle di un picco gaussiano; larghezza per 0,8, errore da 0,37 a
    0,26 dB RMS con otto picchi.
31. *Limitatore oltre il soffitto di 0,14 dB*: il rivelatore a 4 fasi e 12 prese dell'esempio BS.1770 legge meno del vero sui segnali ricchi in
    alto. Ora 8 fasi e 32 prese: al più 0,08 dB su nove segnali a 44,1, 48 e 96 kHz (latenza da 78 a 88 campioni).

## 2026-12-21 · v0.2 · Rumore musicale: taratura con esito negativo
Con l'indicatore di Uemura le impostazioni di default stanno già molto sotto il limite (≤ 0,04 contro 0,2). Un attack più lento dove l'evidenza è
debole (30, 60, 90 ms) riduce l'indicatore del 9 % e il taglio del 14 %: a parità di taglio non migliora, quindi non è stato adottato.

## 2026-12-21 · v0.2 · Interfaccia e preset
32. *Ricerca nel browser asincrona* e *annulla di Learn registrato solo dal timer di JUCE*: resi sincroni; altrimenti la prima freccia dopo aver
    scritto agiva sull'elenco vecchio.
33. *Prove dei preset non rilevabili*: una nota tenuta non ha energia fra i parziali e un filtro Q 10 non è uno squillo. Ora melodie e uno squillo
    smorzato.
34. *Taratura automatica che andava agli estremi* sui preset il cui caso il motore non può rilevare: conservano i valori di progetto.

Aggiunti 16 preset (271 in tutto); dopo la correzione del rilevatore sul canto, ritarati tutti su voci parlate e cantate: 113 hanno cambiato Depth o
Sensitivity, 6 conservano i valori di progetto. **Nessuno li ha ancora ascoltati.**

## 2026-12-21 · v0.2 · Il canto che non era canto
35. **Errore di misura**: i sei file VocalSet usati dalla suite erano gli estratti *parlati* (il primo in ordine alfabetico), chiamati "canto" nel
    rapporto. L'ha scoperto il confronto con il README della v0.1, che li diceva "spoken". Sul canto vero la v0.2 era **peggiore della v0.1**:
    note tese, banda più toccata −2,00 → −2,51 dB e presa di una risonanza −0,86 → −0,69.
36. *Cause*, separate una per una con interruttori temporanei: vicini richiesti su entrambi i lati (sopra la formante del cantante non c'è nulla di
    confrontabile; voci acute con parziali a 3–5 ERB senza vicini); analisi lunga che sostituiva quella principale sotto 500–900 Hz; formanti
    cercate fino a 3,2 kHz, che proteggevano una risonanza a 3 kHz; conferma che abbassava la soglia anche dove sta ferma una formante.
37. *Secondo errore di misura, trovato provando le correzioni*: con file di 10 s una memoria più lunga sembrava più delicata solo perché l'evidenza
    arrivava a metà file. Ora i file sono ripetuti fino a 16 s e misurati dai 6 s; la presa è netta (meno ciò che si taglia alla voce intatta).
38. *A regime anche la batteria pulita perdeva 1,8 dB* al tono del rullante (190 Hz) con le impostazioni di default: confronto fra simili anche
    nell'evidenza di lungo periodo; ora 0,1 dB, e gli squilli restano presi con Selectivity oltre il 50 %.
39. *Provati e scartati*: soglia della conferma relativa alle gobbe tipiche della voce; regola dei 12–24 dB spostata o tolta; più peso all'evidenza
    lunga sulle voci; memoria di 25 s. Nessuno migliora la presa a parità di danno.

Regola nuova del banco di prova: due gruppi di persone disgiunti, uno per tarare e uno mai usato, sempre parlato **e** canto
(`Research/Experiments/v02_voices.py`). Esito: parlato meglio della v0.1, canto alla pari con meno variazioni nella zona delle vocali.

## 2026-12-21 · v0.2 · Validazione (`Research/Reports/VALIDATION_v0.2.md`)
Ogni confronto con la v0.1 è misurato oggi, sugli stessi segnali, con il renderer costruito dal suo tag, anche a parità di danno.
40. *Costo del profilo delle note sottostimato*: su poche linee sembrava al più −1,6 dB; misurato da solo, acceso contro spento, su 30 linee
    pulite è −0,4 dB di mediana e quasi −2 dB nel caso peggiore. Il rapporto ora contiene questa misura.
41. *L'aria riempiva la risonanza mentre il taglio riposava*: le regole ZSCI bloccavano il lift solo dove si tagliava in quel momento. Ora il lift
    non tocca una risonanza confermata. L'ha mostrato il test A/B/C/D rifatto dopo le correzioni (D da −0,83 a −0,17 dB alla risonanza).
42. *Quel test mescolava centro e fianchi* della risonanza in una banda ERB da 670 Hz e confrontava modi diversi. Rifatto: tutto in Hybrid, centro e lati
    separati, per frame (concatenare i segmenti aggiungeva clic più forti dell'aria di una vocale). In serie l'aria restituisce 1,4 dei 2,0 dB
    tolti; coordinata 0,0, con la stessa aria attorno.

## 2026-12-21 · v0.3 · Profilo del brano
43. *Medie della canzone sugli ultimi 2,5 s*: il profilo imparato era deciso dalla fine del brano. Ora tutto il programma pesa allo stesso modo.
44. *Sulle voci, l'evidenza della canzone usata come quantità di taglio*: più danno (fino a −3 dB nella banda peggiore). Usata come **giudice** (quanto
    un picco resta in tutta la canzone decide la forza del taglio) prende di più con meno danno, anche sui cantanti mai usati.
45. *Provato e scartato*: confronto fra note anche con la Selectivity di default quando il brano è noto: più danno che presa (chitarra larga −0,92 → −1,74,
    synth −0,46 → −1,64). Resta legato a Selectivity.
46. *Scoperta*: quasi tutti i cantanti di VocalSet hanno gobbe a 7 e 11 kHz, cioè la catena di ripresa: parte del "danno" misurato sul canto è un taglio giusto.
47. *Errore della v0.2 trovato scrivendo i test*: nel silenzio digitale il rumore di fondo stimato scendeva a −200 dB e per minuti il fruscio passava per
    programma (e prendeva l'aria). Ora si ferma a −110 dBFS.

## 2026-12-21 · v0.3 · Zero Latency più rapido
48. *Finestra asimmetrica per l'analisi principale*: 6 ms in meno di ritardo, ma sulle voci vere il taglio medio scendeva del 12 % (picchi meno
    separati). Scartata: la lunga decide **quanto**, una corta solo **quando** (ponte finché la lunga è indietro).
49. *Errore di misura*: con blocchi da 512 e frame ogni 256 il renderer registrava un frame su due; l'asse dei tempi era sbagliato di un fattore 2 e la prima
    misura diceva "ritardo 0 ms, metà del taglio perso". Ora blocchi da 256.
50. *Frame più fitti da soli non accorciano nulla* (28 contro 27 ms): l'attacco discreto copriva già l'86 % in un frame. Ora l'attacco conta mezza rampa.
51. *Il taglio noto fra due note era troppo timido* (−0,5 contro −3,5 dB a regime) perché calcolato con Selectivity × evidenza persistente. La nota successiva
    supera i vicini di quanto hanno fatto in media le ultime: con l'evidenza persistente intera, −1,8 dB nei primi 10 ms.
52. *L'analisi corta scartava anche i toni*: in 1024 punti un tono armonico ha tonalità 0,6. Aggiunta la regola dell'eccesso netto (5–8 dB).
53. *Costo*: il ponte ricalcolava i tagli quasi a ogni frame sul rumore (0,67 % di CPU). Ora solo dove l'analisi corta vede un picco suo (0,16 %).

## 2026-12-21 · v0.3 · Brano di riferimento
54. *Banco di 19 campane a mezza ottava e lisciatura larga*: un EQ di un'ottava arrivava al 62 %. Ora 29 campane a un terzo d'ottava.
55. *Fondo preso dal profilo del brano* (5° percentile) per la regola "niente aumenti sul fruscio": su un programma stazionario coincide col livello medio
    e non si aumentava mai nulla. Ora il livello di ciò che il gate esclude (le pause).
56. *Gate a gradini di 1 dB*: una frazione di dB spostava interi gruppi di frame, fino a 10 dB d'errore nelle bande deboli. Il gradino della soglia ora conta in
    parte.
57. *Regola del passa-basso di un codec* (15 dB in un terzo d'ottava): scattava su una nota mancante di una voce. Ora tutto, per un'ottava, deve restare
    20 dB più basso.
58. *Gate relativo di 10 dB, come per la loudness*: l'EQ del riferimento cambiava quali respiri e consonanti contavano, e uno shelf di +4 dB si leggeva
    +7. Con 30 dB, stesso brano con EQ noto: 1,79 → 0,52 dB (prima 1,13).
59. *Metro del test*: i terzi d'ottava di una voce contengono le note; il bilanciamento si misura sui livelli lisciati a un'ottava.

## 2026-12-21 · v0.3 · LEARN, plug-in
60. *Tre proposte per soli limiti di taglio collaterale*: dove la rimozione satura, la leggera e la decisa erano la stessa. Ora la leggera è la più delicata che
    toglie almeno il 60 % della naturale, la decisa solo se toglie chiaramente di più.
61. *Errore di misura*: nella validazione la riga "firm" comprendeva le persone per cui quella proposta non esiste, misurate con le impostazioni di default.
    Ora si contano solo quelle offerte, con il punto di partenza sugli stessi file.
62. *A/B della v0.2*: l'editor teneva una **copia** degli slot e le due impostazioni si perdevano chiudendo la finestra, al contrario di quanto diceva il changelog.
    Il primo test passava anche con l'errore, perché usava gli slot del processore; riscritto premendo il pulsante dell'editor.

## 2026-12-21 · v0.3 · Validazione (`Research/Reports/VALIDATION_v0.3.md`)
Zero Latency e regressione contro il renderer costruito dal tag v0.2.0; in Balanced nessuno degli 86 casi cambia di 0,05 dB.
63. *Il messaggio del commit di Zero Latency* diceva "danno invariato entro 0,06 dB" sulle voci: era sbagliato. Il rapporto misura +0,02–0,21 dB nella banda
    peggiore (al più 0,08 fra 200 e 3000 Hz) insieme a una presa più alta del 4–40 %.
64. *Misura della CPU con il computer occupato*: la prima diceva 5,6 % per Balanced (stamattina 3,9). Altri programmi lavoravano; non si potevano fermare. Rifatta
    tenendo il migliore di 15–45 passaggi: 3,9 %, come nella v0.2.

## 2026-12-22 · v0.4 · Gara con gli altri prodotti
Host VST3 offline (`spectrair_bench_host`) e `v04_competitors.py`: stessi file, stesso volume, ogni prodotto lungo la propria
quantità, valori interpolati alla stessa riduzione; presa = cambiamento con la risonanza meno quello della voce intatta nella
stessa banda (tagliare la voce pulita lì non è un merito). Rapporto: `Research/Reports/COMPETITORS_v0.4.md`.
65. *Gli stati di Ozone* non espongono il modo di Stabilizer come parametro: lo stato è JSON compresso dentro un blocco VC2!/JUCE
    in base64 (`zsp/vst3state.py`) e si cambia lì.
66. *smart:EQ 4* non avvia l'apprendimento in un host offline: non misurato, ed è scritto.
67. *Risultato scomodo*: sul canto tenuto SPECTRAIR tocca la voce pulita più degli altri a pari presa. Scritto in README,
    CHANGELOG e rapporto, non nascosto.

## 2026-12-22 · v0.4 · Surround e istanze
68. *Stack overflow*: con otto exciter e generatori del restauro dentro il motore, il motore e il processore non stavano più nello
    stack dei test. Exciter e generatori ora in vettori allocati in prepare (per coppia di canali); i test creano i processori
    sull'heap.
69. *Test surround misurato fra due armoniche* (2500 Hz): il taglio si legge su un parziale (2420 Hz).
70. *Istanze: tagli fuori dalla zona del Lead*: aggiunto il peso di rilevanza S(chiave − picco della chiave; −40, −20).
71. *Ordine di elaborazione degli host*: REAPER elabora in anticipo, Cubase pre-carica; una bacheca "ultimo valore" dava bounce
    diversi. Ora frame di 20 ms legati alla timeline, letti 4 frame indietro.

## 2026-12-22 · v0.4 · Qualità DSP
72. *Lisciatura dei guadagni deboli in Ultra* contro il rumore musicale: nessun effetto sull'indicatore. Il confronto che sembrava
    funzionare girava senza le voci vere (variabili d'ambiente dei dataset non caricate nella stessa shell). Tolta.
73. *Zero Latency, primo filtro sul "suono nuovo"* (1,5 dB in 8 bande): scattava di continuo sul rumore. Ora 3 dB in 6 bande da 300 Hz.
74. *Il primo rilevatore addestrato stimava i dB* di risonanza aggiunta: troppo timido (prendeva meno delle regole). Sostituito da un
    classificatore che pesa i tagli delle regole, salvato all'epoca con la migliore area ROC sulle persone di validazione.
75. *Peso della fondamentale nel profilo delle note* (0,25 e 0,5) e *conferma dei soli picchi stretti sulle voci*: risultati misti
    (presa sul vibrato −13 %), tolti.
76. *Script che confrontavano due renderer da più thread* passando l'eseguibile in una variabile d'ambiente condivisa: potevano
    usare quello sbagliato. `zsp.render.render()` ora riceve il renderer.
77. *Surgical Bass acceso di default*: più presa ai corpi, ma tagli falsi più profondi sulle note ricorrenti (−1,41 → −2,01 dB).
    Diventa un'opzione spenta; spenta, ogni modo è identico a prima.
78. *CPU*: con il rilevatore addestrato la v0.4 sembrava il 10–16 % più pesante della v0.3 in Balanced e HQ. Misurando con e senza,
    alternati, il costo era tutto nella rete valutata banda per banda; valutata per tutte le bande insieme (vettori lungo le bande,
    uscita identica bit per bit) il costo scende sotto il rumore di misura.
79. *Misure di CPU su un computer occupato da altri lavori*: fra due esecuzioni dello stesso codice ±5–8 %. Ora v0.3.0 e v0.4 si
    alternano modo per modo e si riporta il rapporto (`PERF_v0.4.md`).

## 2026-12-22 · v0.4 · Validazione (`Research/Reports/VALIDATION_v0.4.md`)
Con le opzioni nuove spente 21 dei 30 casi di `v04_identity.py` sono identici alla v0.3.0 bit per bit; i 9 che cambiano sono
quelli voluti. Suite di regressione: nessun caso che non sia una voce cambia di 0,05 dB.

## 2026-12-22 · v0.5 · Punti deboli del confronto
Base: renderer, VST3 e banco della v0.4.0 tenuti a parte; ogni misura confronta v0.4 e v0.5 sugli stessi file. Il nuovo
parametro Algorithm tiene le sessioni vecchie sulla v0.4: `v04_identity.py` dà 30 casi su 30 identici.
80. *Le leve esistenti non bastavano*: uno sweep di Detail, Character, Selectivity, Release, Attack e Sensitivity sulle voci dev
    sposta il canto lungo la stessa curva danno/presa (meno danno solo con meno presa).
81. *Il profilo del brano imparato dallo stesso file* (tetto di un giudizio "voce" automatico) alzava la presa e anche il danno: la
    formante del cantante e altre gobbe fisse di VocalSet (6-8 kHz; vedi 90) restano ferme come la risonanza aggiunta.
82. *La fisica che mancava* (nota di ricerca sul canto): una risonanza della catena filtra anche respiri e consonanti, una formante
    no. La conferma dal rumore riduce il danno sul canto senza togliere presa; sotto 1 kHz dava 4 valori peggiori nella suite di
    regressione (i respiri hanno formanti proprie): limitata sopra 1 kHz, 39 valori migliori e nessuno peggiore (38 col motore finale).
83. *De-Ess nel dominio del tempo* (rivelatore di 1,5 ms, latenza come anticipo): con la misura della gara peggiorava le vocali;
    con una misura fine (finestre di 5 ms lontane dalle sibilanti) toccava vocali e banda sotto 4 kHz che la versione spettrale
    non tocca. Tolto; resta la porta sulla quota di 4-11 kHz.
84. *Prima legge profonda*: abbassare la soglia sopra il 50 % faceva passare i picchi naturali (danno raddoppiato). La soglia ora
    decide solo se tagliare; il resto dell'eccesso si toglie in cima. Il cedimento delle protezioni delle voci dava poca presa in
    più e molto danno: tolto. Diventa un interruttore (Deep Range), perché i preset forti non cambino.
85. *Aria spostata in alto, tre effetti non voluti trovati dai test*: il fruscio dopo il silenzio digitale saliva di 1,46 dB (la
    guardia di brillantezza della v0.4 lo frenava: tenuta sui bin rumorosi), le sibilanti salivano quasi quanto le vocali (lift
    tolto subito sui frame sibilanti), e l'exciter, che condivide la scala, suonava più forte (tiene la scala della v0.4).
86. *smart:EQ 4 non imparava nel banco*: elaborazione offline più veloce del tempo reale senza coda dei messaggi. Con una fase in
    tempo reale (audio su un thread al ritmo reale, coda dei messaggi in funzione, editor aperto fuori schermo) impara.
87. *La gara partita con il VST3 ancora a "0.4.0"*: fermata e rifatta dopo aver portato la versione a 0.5.0, perché i risultati
    portano la versione del plug-in.
88. *Una misura che dava ragione al rivelatore*: la gara divideva vocali e sibilanti con la quota di 4-11 kHz del frame, la stessa
    grandezza con cui il De-Ess della v0.5 decide. Le "vocali" erano per costruzione i frame lasciati stare: −0,07 dB contro −0,19 di
    Pro-DS sembrava un vantaggio. Etichette nuove, che non guardano quella banda (laringografo di PTDB-TUG; altrove periodicità sotto
    1,2 kHz, tarata sul laringografo), e tutti i prodotti rimisurati: sui frame sonori SPECTRAIR e Pro-DS sono pari. Regola per il
    futuro: le classi di una misura non si definiscono con la grandezza che il rivelatore usa.
89. *Pro-DS misurato solo in Wide Band*, il suo default, che abbassa tutto il segnale: il confronto sotto 4 kHz era a nostro favore.
    Aggiunto Split Band (−0,16 contro −0,20 dB; SPECTRAIR −0,01).
90. *"Risonanze vere della catena" a 7-11 kHz in VocalSet*: l'avevo scritto, ma non è dimostrato. I frame rumorosi mostrano una gobba di
    oltre 2 dB attorno a 7,2 kHz in 9 cantanti su 12, però il picco si sposta fra 6,2 e 7,8 kHz e una /s/ ha il suo nella stessa zona.
    I testi ora dicono che non lo sappiamo.
91. *smart:EQ 4 confrontato alla presa degli altri*: non ha un controllo di quantità, quindi va confrontato alla sua (−1,27 dB). Lì, con
    Deep Range, la voce pulita si muove uguale (−2,04 contro −2,10 dB).
92. *CPU dell'analisi dei rumori*: mappa bin → banda calcolata una volta, un frame sì e uno no, logaritmo veloce. Stesso risultato sulle
    voci e sulla suite di regressione; nel caso tipico la v0.5 costa da 0 a 7 % in più della v0.4.0 (`PERF_v0.5.md`).
93. *"Voci mai usate, misurate una volta"*: non era vero. Le stesse persone avevano mostrato i punti deboli della v0.4 e nella v0.5 sono
    state misurate tre volte. Nessuna costante è stata scelta su di loro; i testi ora dicono "tenute da parte" e spiegano perché.
94. *I preset di presenza avevano perso la presenza*: con Mid Air salita da 5 a 7 kHz, "Presence Lift" dava a 4-6,3 kHz +0,43 dB invece
    di +1,15, e altri venti preset lo stesso. Trovato solo confrontando i preset della v0.4.0 con quelli della v0.5 poco prima del
    rilascio (`v05_presets.py`): la gara e la suite di regressione non li guardano. Nuovo parametro Mid Air Focus (default 7 kHz: 30 casi
    su 30 identici bit per bit al motore già misurato), 23 preset a 5 kHz con Mid Air ritoccata per la presenza di prima (entro 0,03 dB),
    preset salvati con la v0.4 aperti a 5 kHz. Regola per il futuro: chi sposta una curva confronta anche i preset.
95. *Il suggerimento di Deep Range* parlava ancora delle protezioni che cedono, tolte dal motore ore prima: testi dell'interfaccia
    riletti contro il codice prima del rilascio.
96. *Due ctest lanciati insieme subito dopo una build pulita* hanno scritto in contemporanea l'elenco dei test (scoperta PRE_TEST):
    226 invece di 113, con metà delle due esecuzioni sovrapposte. Prima `ctest -N` una volta sola, poi le parti in parallelo.
97. *LEARN SONG sul canto, prima sulle voci dev*: danno sul dritto da −1,66 a −0,97 dB con più presa, sembrava la soluzione. Sui cantanti
    tenuti da parte, col metodo della gara, da −2,02 a −1,47: aiuta, ma Stabilizer (−0,89) e soothe2 (−1,16) restano davanti. I testi
    danno il secondo numero.
98. *Un test fermo per sempre* (0,16 s di CPU in cinque minuti) sul PC saturo da altre build. Traccia: il thread dei timer di JUCE usciva
    e aspettava il loader lock; il lucchetto era del thread 24532, che non esisteva più. Il `juce::ThreadPool` di ogni istanza (dalla
    v0.3.0) uccide il suo thread se non finisce entro 500 ms: ucciso durante lo stacco dalle DLL, blocca il processo intero, cioè l'host.
    Sostituito da `BackgroundWorker`: thread solo quando c'è lavoro, sempre atteso, mai ucciso. Regola: in un plug-in nessun
    `ThreadPool` di JUCE e nessuno `stopThread` con un tempo limite.

## 2026-12-26 · Studio: dove l'intelligenza artificiale serve davvero
Solo lettura, ricerca e conti a mano; nessuna riga del plug-in cambiata, nessun addestramento. Un calcolo statistico sulle voci, avviato
mentre il computer serviva ad altro, è stato fermato dal proprietario e non ha dato risultati: è il "cancello 0" del piano. Rileggere i nostri rapporti
con quella domanda in testa ha trovato tre cose che c'erano già e nessuno aveva visto.
99. *LEARN sul canto dritto*: con la proposta leggera il "collaterale" che stima scende da 0,145 a 0,098; fra 200 e 3000 Hz il danno vero
    scende davvero (−1,11 → −0,90 dB), ma in tutto lo spettro sale da −2,96 a −4,37 (`VALIDATION_v0.3.md`): scava nelle gobbe a 7-11 kHz di
    VocalSet, che non sappiamo se siano il microfono o i cantanti. La ricerca è buona; al giudice manca il dubbio. (Prima stesura dello studio:
    "LEARN peggiora il canto", mezza verità, corretta rileggendo il README.)
100. *Il rilevatore addestrato è nel posto sbagliato*: può moltiplicare il taglio delle regole solo fra 0,43 e 1,28, quindi anche perfetto
    alzerebbe la presa al massimo del 28 %. In più riceve in ingresso il taglio delle regole, cambiato nella v0.5 senza riaddestrarlo.
101. *Sulle voci la durata vale come prova*, e su una nota tenuta non lo è: mille istanti della stessa nota sono la stessa prova. Sugli
    strumenti il confronto fra note diverse (v0.2) è stato il salto più grande di tutto il progetto (−0,04 → −2,21 dB a 165 Hz).

## 2026-12-30 · v0.6: Restore e LEARN rifatti, senza reti
Richiesta del proprietario dopo lo studio del 26: le due cose che lo studio dava per possibili senza reti. Materiale nuovo per il progetto (VCTK, TSP,
URSing, GuitarSet, Free Music Archive), diviso per persona in *fit*, *dev* e *held*; *held* guardato una volta sola, alla fine.
102. *Restore non era mai stato misurato su voci vere*, solo su rumore sintetico (entro 3 dB). Sulle voci metteva 3-6 dB di troppo sulle vocali e fino a
    8 di meno sulle consonanti: l'ordine contrario a quello vero. Metà dell'errore non era la regola ma come veniva suonata: la stessa pendenza,
    applicata banda per banda, sbaglia 6,3 dB invece di 8,4. Il quadrato di un'ottava piatta è un triangolo, vuoto proprio accanto al taglio.
103. *Sopra il taglio una voce è soffio che pulsa*: la struttura fine si ripete al periodo dell'altezza 0,20-0,29 (rumore: 0,10), l'inviluppo 0,42. La v0.5
    dava 0,27-0,50 e 0,61-0,76: ronzava. Rumore moltiplicato per la banda sorgente, lo stesso per tutti i canali, dà la pulsazione e l'immagine stereo
    senza misurarle.
104. *Costante di 42,7 dB nella prima tabella dei pesi*: per la banda 16-20 kHz il bersaglio era tenuto alla soglia d'udito, e la retta aveva imparato la
    soglia invece del suono. Avrebbe generato ultrasuoni forti. Ora il bersaglio è il livello vero, e la soglia serve solo a giudicare.
105. *Una regola sola non bastava*: le rette battono la pendenza sulle voci, la pendenza batte le rette sulle canzoni. Le distingue una quantità che il
    motore ha già: quanto varia nel tempo la pendenza appena sotto il taglio (canzoni 3 dB, voci 5-7).
106. *L'inizio della riproduzione a metà di un suono* mette un gradino nel primo fotogramma, che resta nella media del rilevatore per secondi: la fine di
    una telefonata non veniva trovata mai, quella a 12 kHz in 3,6 s invece di 1,5. I primi cinque fotogrammi non contano più.
107. *LEARN valeva quanto le impostazioni di serie.* Imparando su una registrazione e giudicando su un'altra della stessa sorgente (32 casi): di serie toglie
    il 6 % di una coloritura per 0,25 dB di danno; la proposta naturale della v0.5 il 5 % per 0,37, la decisa il 2 % per 0,54. Il motivo: per lui
    ogni cantante pulito aveva in media 7 risonanze. Nella v0.3 l'esame c'era, ma misurava danno e presa separati e senza il confronto "di serie".
108. *Una banda messa sul punto giusto* toglie quattro volte tanto (da −0,9 a −4,0 dB su +10) e non sposta niente altrove: le mani c'erano dalla v0.2,
    mancava sapere dove metterle.
109. *Simulare la risonanza sommando dB all'inviluppo* dava un'area ROC di 0,99-1,00; sull'audio vero 0,86-0,99. Una nota acuta ha poche parziali e raramente
    ne cade una in cima. Ora ogni parziale vota per la gobba che meglio la spiega.
110. *"A 12,7 kHz c'è un difetto del microfono di VCTK"*: l'avevo detto, era falso. Lo stesso punto compariva in una voce sintetica: vicino alla fine della
    scala la previsione vede da un lato solo. Si giudica fino a 11 kHz.
111. *Le gobbe a 7-11 kHz dei cantanti* (punto aperto dalla v0.4) cambiano frequenza da persona a persona (7,0; 7,4; 8,0; 9,7; 10,7; 11,0; 11,5 kHz) e tornano in
    ogni registrazione della stessa: sono della voce. Terza spiegazione nella formula, accanto a "niente" e "aggiunta".
112. *Prove dentro la ricerca larga*: mettere le quattro risonanze note nella stessa passata dimezza il lavoro, ma alza il totale che vede il budget
    spettrale e i tagli sembrano più piccoli; i finalisti superavano i limiti. Ora i primi tre si rifanno per intero.
113. *La confidenza del rilevatore di formanti non riconosce una voce*: 0,18 su chi legge, 0,56 sulle chitarre. Il De-Ess ora dipende da ciò che separa davvero:
    fotogrammi con l'energia fra 4 e 11 kHz (in tutte le 64 voci, in nessuna delle 24 chitarre) e almeno quattro suoni intonati diversi.
114. *Brevetti cercati tardi*: QNX US7912729B2 (armoniche per le vocali, rumore per le consonanti) è il più vicino e non era nelle nostre note. Le differenze sono in
    `patents.md`; la ricerca andava fatta prima di scrivere il codice.
115. *L'esame finale ha trovato due sciocchezze che i numeri medi non mostravano*: LEARN proponeva Restore per gli MP3 che finiscono a 18-19 kHz (3 canzoni su 47
    anche in sviluppo: bastava guardare), dove nessuno sente; e su un brano elettronico chiamava "consonanti" i piatti. Ora il limite è 17 kHz e il testo dice "s
    sounds or cymbals". Le costanti di Restore e dell'orecchio non sono state toccate dopo l'esame.
116. *Le parole non seguivano le percentuali*: "sure (62 %)", "likely (45 %)". Ora *possible* da 40, *likely* da 60, *sure* da 85, e le tre forze partono da 60, 40 e 30.
117. *LEARN poteva azzerare in silenzio il De-Ess dell'utente* (dalla v0.2): se la voce non ne ha bisogno la proposta vale zero, e nessun testo lo diceva. Ora la pagina lo scrive.
118. *Nell'esame LEARN trova meno che in sviluppo*: da 60 % in su, il 26 % delle risonanze di +10 dB sulle voci lette contro il 57 % di *dev*. Tarare su cinquanta registrazioni
    promette sempre un po' troppo: per questo i testi danno solo i numeri dell'esame.
119. *Verifica finale* (31/12/2026): build pulita senza avvisi, 124 test; 33 casi identici bit per bit alla v0.5.0 con Algorithm v0.5, con v0.4 e, senza Restore, con v0.6; una sessione salvata dal
    VST3 della v0.5.0 installato si apre nella v0.6.0 con Algorithm v0.5 e dà gli stessi campioni, anche con Restore acceso.

## 2026-12-31 · v0.6.1: ciò che l'esame della v0.6.0 non guardava
120. *Restore seppelliva la voce sotto il taglio.* Preparando cinque ascolti per il proprietario, la v0.6 sembrava più scura dell'originale; misurando il bilanciamento su tutto l'esame è
    uscito altro: in 9 registrazioni cantate su 80 tagliate a 4 kHz, da 9 a 29 dB di troppo fra 3,3 e 3,9 kHz. La regola che cercava la fine vera di un file (la coda di un ricampionatore) scambiava per coda la caduta
    naturale sopra la formante del cantante. L'esame confrontava solo le bande *sopra* il taglio, e nella media il danno spariva. Regola: di ogni generatore misurare anche dove non dovrebbe
    fare niente, e guardare i casi peggiori accanto alla media.
121. *Il test scritto per il difetto ha bocciato la prima correzione*: partenza giusta ma ancora +25 dB, perché il livello stimato viene dall'ottava sotto, dove sta la formante. Da qui il tetto di 8 dB su ciò che la registrazione
    ha appena sotto la fine, lento, che può solo abbassare. Statistica da 169 registrazioni intere (`v06_balance.py --jumps`).
122. *Un caso perso rispetto alla v0.5*: canzone con bassi forti tagliata a 4 kHz, salto misurato 30 dB (il fondo è la dispersione della finestra), richiesti 31. Ora 28,75 a 4 kHz e 25 da 4,25.
123. *Provato e lasciato*, su *dev*: dinamica della stima × 1,3 e × 1,5 (bilanciamento migliore a 8 kHz, peggiore sulle voci a 4), margine della pendenza 3, 0 e −3 dB/ottava invece di 6 (canzoni più giuste a 8 kHz, troppo forti a 6).
    Sulle canzoni la v0.6 resta circa 3 dB più scura del vero: è il prossimo punto di Restore.
124. *L'esame è stato guardato due volte*: la correzione è stata decisa su *fit* e *dev*, ma il difetto è stato visto anche lì. I numeri di Restore nel rapporto sono quelli della v0.6.1.
125. *Verifica finale della v0.6.1*: build pulita senza avvisi, 125 test, 33 casi identici alla v0.5.0 per ciascun algoritmo (v0.6 con Restore spento), sessione vera della v0.5.0 identica, esame di Restore rifatto con il programma
    definitivo (stessi numeri del rapporto). Casi peggiori di LEARN guardati per la prima volta: nessuna sorpresa.

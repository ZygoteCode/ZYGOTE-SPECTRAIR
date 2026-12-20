# ZYGOTE SPECTRAIR — Analisi competitiva

> Stato al 2026-12-20 (ricerca, M1). Che cosa fanno, in modo documentato, i prodotti con cui SPECTRAIR sarà
> confrontato, dove falliscono, quali capacità restano scoperte. Non è una classifica: nessuna superiorità è
> affermata senza misure. Brevetti oeksound e regole per restarne distinti: [`patents.md`](../decisions/patents.md).

## In sintesi
1. Il vocabolario della soppressione (curva di soglia, selettività, tempi, link, delta, learn) è ormai comune: è il
   minimo, non un vantaggio. soothe3 resta il riferimento; le critiche a soothe riguardano quanto toglie, non dove
   [INFERENCE].
2. Fresh Air è documentato solo nei controlli; l'ipotesi più coerente, da misurare, è un lift HF parallelo
   dipendente dal livello in stile Dolby A (§3).
3. Varco principale: nessuno documenta soppressione coordinata con generazione armonica, né enhancement attento a
   sibilanti, rumore e code; seguono latenza, transienti, link per frequenza, tetto inclinabile, delta per stadio,
   CPU (§5.4) [INFERENCE]. Non esistono misure indipendenti: il benchmark dovrà produrle (§6).

## 1. Nota di metodo
- **Fonti:** solo le note del 2026-12-20: [oeksound_soothe.md][n-soothe], [air_exciters.md][n-air],
  [competitors_extended.md][n-comp] (~34, ~36 e 35 ricerche; manuali PDF di soothe2 e Gullfoss) e le voci sui
  prodotti di [user_pain_points.md][n-pain]; le altre due note solo per nome di prodotto.
- **Etichette:** [OFFICIAL] produttore · [MANUAL] manuali · [INTERVIEW] staff del produttore · [REVIEW]
  recensioni · [FORUM] forum · [PATENT] · [PAPER] · [INFERENCE] ragionamento, non un fatto · (snippet) estratto di
  ricerca, pagina non letta · n.d. non documentato nelle fonti lette (non vuol dire assente) · n.a. non
  applicabile. Le sigle tra parentesi quadre sono link (URL in fondo al sorgente).
- **Non accessibile:** Reddit e, per errore 403, Gearspace, VI-Control, Cakewalk, homerecording.com, Logic Pro
  Help: i conteggi delle lamentele sono limiti inferiori sbilanciati verso KVR [n-pain]; alcune pagine di
  recensioni e produttori [n-comp]; articoli a pagamento, manuale SPL completo, brevetto BBE, curva dell'Inflator
  [n-air]; testi completi dei brevetti [n-soothe]. Nessun audio misurato, nessuna misura indipendente, nessun
  benchmark accademico per i resonance suppressor [n-sci].
- **Regole:** solo comportamento documentato; una sola citazione diretta (sotto le 15 parole); soglie di §6 da
  calibrare in `docs/validation/benchmark_strategy.md` (in preparazione) e con ascolti alla cieca.

## 2. oeksound soothe2 e soothe3

### 2.1 Stato ed elaborazione documentata
- **Versioni:** soothe3 da 1.0.3 (19/05/2026) a 1.1.2 (16/12/2026), senza modifiche registrate a DSP, latenza o
  artefatti [OFFICIAL] [s3c]; $259 / £199 / €229, upgrade $55 / £45 / €50 [REVIEW] [sosn]; iLok su 3 macchine
  [OFFICIAL] [s3p]. soothe2 da 1.0.0 (23/01/2020) a 1.3.3 (15/05/2025), ora legacy [OFFICIAL] [s2c]; iLok su 2
  macchine [OFFICIAL] [kvs2]. soothe live è la variante per console [MANUAL] [slm].
- **Principio:** dynamic resonance suppressor che riduce solo dove e quando serve (asprezza da ripresa
  ravvicinata, fango, sibilanti, accumuli di basso) [MANUAL] [s2m]; le risonanze si trovano "comparing them to
  neighboring frequency areas" [MANUAL] [slm]; la curva pesa la sensibilità del rilevatore, come un EQ inverso o di
  sidechain, e non è un EQ [MANUAL] [s2m] [slm].
- **Filtro:** dinamico, a fase minima per default e lineare come opzione in soothe3 [MANUAL] [s3m]. Nessuna non
  linearità, quindi nessun oversampling contro l'aliasing: in soothe2 serviva all'accuratezza in basso, in soothe3
  non serve; resolution e quality fissano la frequenza di aggiornamento dei filtri [OFFICIAL] [oos].
- **Catena di soothe2:** M/S opzionale, rilevazione (sidechain o ingresso, input trim, link, analisi), applicazione,
  trim del wet, mix [MANUAL] [s2m]; l'input trim fa da drive del solo rilevatore [INFERENCE].
- **Lettura:** soothe3 è più consapevole del bilanciamento tonale (Tommi Gröhn) [INTERVIEW] [sosn]; fatti coerenti
  con un'analisi a frame, nessun algoritmo documentato [INFERENCE]; due brevetti Oeksound Oy, senza legame noto con
  una versione [PATENT] [gp1] [gp2].

### 2.2 Controlli
| Funzione | soothe2 | soothe3 |
|---|---|---|
| Modo | soft (default): trasparente, preserva i transienti, poco dipendente dal livello; hard: più attivo, facile da esagerare | soft a soglia adattiva (variazioni relative del tono); hard sui livelli armonici assoluti |
| Depth | drive del rilevatore, −18…+18 dB solo referenziali, notch fino a 60 dB; da regolare per ogni ingresso | non in dB assoluti, notch fino a 40 dB |
| Larghezza | sharpness 0–10 (in eccesso lascia residuo rumoroso), selectivity 0–10 (10: solo risonanze evidenti; 0: bilanciamento generale) | Detail (alto: tagli stretti; nel soft, rilevazione più lenta) |
| Attack, release | referenziali, attack più rapido in alto; release lento contro la distorsione di fase | più Tilt di Detail, attack e release (sotto ~500 Hz, sopra ~2 kHz) |
| Curva | low/high cut a 6/12/24/48 dB [REVIEW] [mrs2], 4 bande con sens, Q, balance, band listen | fino a 8 bande, anche band-pass, focus per banda |
| Tetto | n.d. | Max Cut in dB reali [REVIEW] [sos3] |
| Livelli, monitor | mix, trim del wet, input trim nascosto, delta, soft bypass | Wet trim prima del mix, Out gain dopo, delta, band listen |
| Stereo | L/R o M/S, link 0–100 % (0 = dual mono), balance | link, Stereo focus, multicanale fino a 9.1.6 con gruppi pesati |
| Sidechain | chiave esterna sul rilevatore, allineamento a carico della DAW | uso con chiave citato da SOS [REVIEW] [sos3] |
| Qualità | spectral oversample, resolution eco/high/ultra, qualità di render separata | normal/high/ultra (risoluzione temporale), modo low latency |

Fonti, salvo indicazione: [MANUAL] [s2m] [s2w] [s3m].

### 2.3 Latenza e CPU
| soothe3, campioni | 44.1/48 kHz | 88.2/96 kHz | 176.4/192 kHz |
|---|---|---|---|
| Regular | 2304 | 4704 | 9408 |
| Low latency | 0 | 96 | 192 |
| Linear phase | 3456 | 7008 | 14016 |

[MANUAL] [s3m]. A 48 kHz 2304 campioni sono 48 ms e la fase lineare aggiunge 24 ms [INFERENCE]. Il modo low
latency forza qualità normale e fase minima e perde il lookahead, quindi reagisce più tardi, per esempio sul
vibrato [MANUAL] [s3m]. soothe2: circa 45 ms [REVIEW] [sos2]. CPU: oversample e resolution alti molto onerosi, eco
circa a metà ma con artefatti, nessun risparmio in bypass, anche in soothe3 [MANUAL] [s2m] [s2w] [s3m]; nessuno
pubblica cifre [n-soothe].

### 2.4 Comportamento e debolezze
- **Produttore** [MANUAL] [s2m] [s3m]: soft mode e attack lenti preservano i transienti, la qualità alta aiuta su
  batteria e pianoforte, il tilt dell'attack conserva il punch; selectivity secondo il tipo di sibilante; filtri
  veloci e profondi danno distorsione di fase, sharpness o Detail (hard) eccessivi residuo rumoroso, eco artefatti.
  Una distorsione in bassissima frequenza sotto forte riduzione è stata corretta in 1.1.3 [OFFICIAL] [s2c].
- **Stampa** (nessuna misura oltre la latenza): togliere grana può nuocere al ruolo di uno strumento, la sidechain
  dipende dalla DAW [REVIEW] [sos2]; mancano attack e release per banda [REVIEW] [mrs2]; Max Cut è la funzione
  preferita, lo si vorrebbe inclinabile [REVIEW] [sos3]; qualità superiore a soothe2, che a volte cambiava troppo le
  voci [REVIEW] [tape3]; si può ancora esagerare fino ad appiattire, ed è caro [REVIEW] [wry]; oeksound stessa
  ammette che si può esagerare [INTERVIEW] [mrf].
- **Utenti** (KVR, limiti inferiori, codici di [n-pain]): sovra-elaborazione (RS-1: 7 utenti in 4 thread e una
  recensione, 3 contrari) [FORUM] [k586] [k592] [k492] [k610]; brillantezza aggiunta (RS-2, un utente, v1) [FORUM]
  [k492]; transienti impastati (RS-3) [FORUM] [k585] [k610]; depth difficile (RS-7), dynamic EQ preferito (RS-8,
  5 utenti), prezzo (RS-12, 6 utenti) [FORUM] [k592] [k586].

Le critiche riguardano quanto si toglie, non l'accuratezza della rilevazione; soothe3 risponde con tetto rigido,
tilt delle costanti di tempo e soft mode indipendente dal livello [INFERENCE].

### 2.5 Da soothe2 a soothe3
| Classe | Cambiamenti |
|---|---|
| Sostanziali | algoritmo riprogettato senza oversampling spettrale [OFFICIAL] [oos]; soft a soglia adattiva quasi indipendente dal livello, hard a soglia fissa [MANUAL] [s3m], [REVIEW] [sosn]; Detail al posto di sharpness e selectivity (un controllo indipendente in meno) [REVIEW] [mrf]; notch massimo da 60 a 40 dB [MANUAL] [s2m]; modo a 0 campioni senza lookahead, fase lineare, Max Cut in dB, tilt delle costanti di tempo, multicanale 9.1.6 [MANUAL] [s3m] |
| Minori o cosmetici | Wet trim e Out gain, focus al posto di balance, 8 bande eliminabili, browser dei preset, finestra ridimensionabile [MANUAL] [s3m]; accessibilità (1.1.0) [OFFICIAL] [s3c] |
| Distribuzione | VST2 abbandonato [OFFICIAL] [kvs2] [s3p]; progetti soothe2 non compatibili [REVIEW] [sos3] |

Fondere sharpness e selectivity e rallentare la rilevazione a Detail alto suggerisce tagli stretti più smussati
nel tempo, contro la distorsione di fase e il residuo documentati per soothe2 [INFERENCE].

## 3. Slate Digital Fresh Air

### 3.1 Documentato e non documentato
- Processore dinamico delle alte basato su exciter vintage modificati da unità Dolby A, con più processi paralleli
  e due manopole; promette alte senza asprezza, senza misure; per voci, batteria, tracce e mix bus; gratuito nella
  Free Collection [OFFICIAL] [fa].
- Controlli: Mid Air (presenza), High Air (aria), Link (le due manopole insieme), Trim (compensa l'aumento di
  livello), bypass reale, meter dBFS con spia di clip; sviluppato da Kilohearts [MANUAL] [fam].
- Non pubblicati: bande, pendenze, rapporti, soglie, costanti di tempo, latenza, oversampling, CPU, comportamento
  su transienti e sibilanti, eventuali armoniche [MANUAL] [fam]; nessuna misura pubblica su Gearspace e KVR
  [FORUM] [kvfa].
- Molto leggero sulla CPU (snippet) [REVIEW] [pe], facile da esagerare (snippet) [REVIEW] [ph]. Utenti: mix rovinati
  esagerando la banda alta, iLok richiesto (3 utenti) [REVIEW] [kvfr], [FORUM] [k620]; ultimo in un test informale
  contro Clariphonic 2 e Air Shelf, preferito da un altro per l'azione dinamica [FORUM] [k620]. Nessuna lamentela
  verificata su fruscio, aliasing o sibilanti (thread Gearspace inaccessibile) [n-pain].

### 3.2 Ipotesi e test che le discriminano
| Ipotesi [INFERENCE] | Coerenza | Firma attesa → test |
|---|---|---|
| H1 compressione verso l'alto, parallela, di 1–2 bande passa-alto (encode Dolby A) | la più coerente: dinamico, parallelo, Dolby A, serve un Trim; due manopole come le due bande alte del Dolby A (3 e 9 kHz [REVIEW] [wiki]), ma Slate non dà frequenze | guadagno HF che cala col livello, nessuna armonica, code alzate più dei picchi, fruscio alzato → (b), (c), rumore rosa a −60 dBFS |
| H2 armoniche HF in side-chain (stile Aphex) | compatibile, non documentata | armoniche e IMD → (c), (d) |
| H3 shelving dipendente dal livello | altra descrizione di H1 | legge di livello → (b), (e) |
| H4 shelving statico | contraddice la descrizione dinamica | guadagno costante → (b) |
| H5 dipendenza dai transienti | nessuna evidenza | attacco diverso dal sustain → (e) |

Protocollo black-box sull'uscita di una copia con licenza [INFERENCE] [n-air]: (a) impulso e null (latenza); (b)
sweep da −60 a 0 dBFS a passi di 10 dB, a varie posizioni delle manopole; (c) toni a 1, 3, 6 kHz; (d) IMD 60 Hz +
7 kHz e 11 + 12 kHz; (e) burst (attack, release); (f) voce a loudness allineata, picchi a breve termine 5–10 kHz
contro il livello a lungo termine; (g) segnali solo L e solo R. Un lift alla Dolby A spiegherebbe la promessa di
nessuna asprezza (meno boost alle sibilanti forti), ma alzerebbe il fruscio [INFERENCE].

## 4. Concorrenti estesi ed exciter

### 4.1 Famiglie
Soppressori per frequenza (Curves Equator, Smooth Operator Pro, DSEQ3, Pro-Q 4; spiff sui transienti), bilanciatori
adattivi (Gullfoss, bloom, smart:EQ 4, Stabilizer), dinamica a bande (Pro-Q 4, Nova, Pro-DS, Pro-MB) [INFERENCE]
[n-comp]. Enhancer: (A) generatori di armoniche (Aphex, Inflator, Ozone Exciter); (B) ridistributori (BBE,
Vitalizer secondo SPL, Dolby A); (C) boost EQ (Clariphonic, Maag). I dynamic EQ sono meno aspri ma non creano
armoniche mancanti [REVIEW] [sose]; i generatori sì, con rischio di distorsione, aliasing e IMD [INFERENCE]
[n-air].

### 4.2 Schede: risonanze, bilanciamento, dinamica
Per ogni prodotto: che cosa *risolve*, che cosa *non risolve*, dove è *efficace*, dove *fallisce*, che cosa resta
*al fonico*.

**Soundtheory Gullfoss** (1.12.1, $199 [OFFICIAL] [kvgf]). *Risolve:* unmasking con un EQ guidato da un modello
uditivo; Recover e Tame tagliano e alzano a loudness percepita costante [MANUAL] [gfm]. *Non risolve:* la singola
risonanza [INFERENCE]. *Efficace:* bus, mix, stem. *Fallisce:* Live (~2 ms) deve prevedere, male sulle
percussioni [MANUAL] [gfm]; alza rumore a 15–22 kHz e code (snippet) [FORUM] [kgg] [kgb]; fase variabile,
patina lucida [FORUM] [k573]. *Al fonico:* limitare la gamma (50–250 Hz in basso) [FORUM] [kgb], allineare la
sidechain [MANUAL] [gfm].

**Waves Curves Equator** ($79). *Risolve:* soppressione e unmasking; Learn crea in pochi secondi la curva di
soglia, anche dalla sidechain; delta; split L-R e M-S; Equator Live a latenza zero [OFFICIAL] [wdd]. *Non
risolve:* il boost [INFERENCE]; latenza standard non pubblicata [OFFICIAL] [wdd]. *Efficace:* chitarra acustica,
voci aspre, batteria, unmasking sui bus. *Fallisce:* troppo zelante sui rullanti; se esagerato, la traccia emerge
meno. *Al fonico:* rifinire la curva appresa [REVIEW] [soscv].

**oeksound bloom.** *Risolve:* tono adattivo verso quattro controlli, tagliando e alzando solo quando serve;
squash verso l'alto e il basso; bassa latenza [OFFICIAL] [bloom]. *Non risolve:* la soppressione mirata
[INFERENCE]; M/S, sidechain e delta n.d. [OFFICIAL] [bloom]. *Efficace:* modellazione tonale ampia [REVIEW]
[mtbl]. *Fallisce:* attack e release cambiano il colore più dei transienti (snippet) [REVIEW] [sosbl];
sovra-elaborato per un utente [FORUM] [k610]. *Al fonico:* sentire che cosa toglie, senza delta; prezzo (£169)
[REVIEW] [mtbl].

**oeksound spiff** (1.4.4). *Risolve:* taglio o boost di transienti per frequenza con filtri dinamici, senza
crossover (dichiarato) [OFFICIAL] [spiff]. *Non risolve:* risonanze stazionarie [INFERENCE]; latenza e CPU n.d.
*Efficace:* click di bocca, transienti ammorbiditi, mix iper-compressi, plettro [OFFICIAL] [spiff]. *Fallisce:*
n.d. *Al fonico:* le risonanze sostenute [INFERENCE].

**Baby Audio Smooth Operator Pro** ($129). *Risolve:* nodi con offset dalla soglia globale, Lo/Hi Preserve, Detail,
Isolation, Peak/RMS, L/R o M/S con link fino al dual mono. *Non risolve:* la spiegabilità (manuale stringato,
controlli enigmatici). *Efficace:* riequilibrio quasi senza artefatti abbassando la soglia globale; Lo Preserve.
*Fallisce:* forse più difficile di soothe2 [REVIEW] [sosso]; soglia fissa della v1 rigida per un utente [FORUM]
[k610]. *Al fonico:* imparare controlli granulari [INFERENCE].

**sonible smart:EQ 4** (1.2.0). *Risolve:* bilanciamento verso un profilo o un riferimento dopo almeno 6 s;
unmasking a gruppi fino a 10 tracce con priorità; bande dinamiche; M/S; Auto Gain [OFFICIAL] [son]. *Non risolve:*
le risonanze, non documentate [INFERENCE]. *Efficace:* punto di partenza rapido. *Fallisce:* niente sandboxing,
formati non mescolabili in un gruppo. *Al fonico:* latenza del modo minimo senza cifre [OFFICIAL] [son].

**FabFilter Pro-Q 4.** *Risolve:* EQ con bande dinamiche e Spectral Dynamics dentro la banda; taglia e alza; EQ
Match; M/S per banda; modi Character [OFFICIAL] [pq4]; [MANUAL] [pqsd]. *Non risolve:* lo spettrale a bassa
latenza, sempre a fase lineare [MANUAL] [pqsd]; il link continuo [FORUM] [red]. *Efficace:* asprezza di chitarre
e voci in una banda nota [MANUAL] [pqsd]. *Fallisce:* 3072/5120/9216 campioni (~70/116/209 ms a 44.1 kHz) e
pre-ringing alle risoluzioni alte [MANUAL] [pqpm]; ~100–128 ms estesi alla sessione (snippet) [FORUM] [fflat];
pre-ringing in basso [FORUM] [red]. *Al fonico:* latenza di sessione [INFERENCE].

**FabFilter Pro-DS.** *Risolve:* de-essing Single Vocal o Allround (anche HF di mix), Wide o Split Band a fase
lineare, lookahead 15 ms, Range, link regolabile [OFFICIAL] [pds]. *Non risolve:* risonanze fuori dalle sibilanti
[INFERENCE]. *Efficace:* sibilanti vocali [OFFICIAL] [pds]. *Fallisce:* n.d. *Al fonico:* le altre asprezze; è il
benchmark del de-essing [INFERENCE].

**FabFilter Pro-MB.** *Risolve:* multibanda a bande libere; Dynamic Phase senza latenza né pre-ringing;
compressione anche verso l'alto, espansione, gate; sidechain, M/S e link per banda [OFFICIAL] [pmb]. *Non
risolve:* risonanze strette e mobili [INFERENCE]. *Efficace:* dinamica di banda a latenza zero [OFFICIAL] [pmb].
*Fallisce:* n.d. *Al fonico:* trovare le risonanze [INFERENCE].

**TDR Nova / Nova GE** (2.2.3). *Risolve:* EQ dinamico parallelo, quattro bande con dinamica completa (versione
gratuita), delta, Sum/Diff, sidechain; GE con più bande e funzioni equal loudness [OFFICIAL] [nova]. *Non risolve:*
molte risonanze mobili [INFERENCE]; a frequenza fissa insegue male l'intonazione. *Efficace:* bande note, rapido e
preciso per alcuni utenti [FORUM] [k592]. *Fallisce:* n.d. *Al fonico:* trovare e seguire le risonanze
[INFERENCE].

**TBProAudio DSEQ3** (3.9.17, 79 €). *Risolve:* soppressione in frequenza con bande che si autoregolano, soglia
adattiva o curva utente, limite di riduzione, delta, spettrografo della riduzione, A/B a loudness allineata, L/R e
M/S [OFFICIAL] [dseq]. *Non risolve:* il boost, per un utente [FORUM] [k585]. *Efficace:* economico, preferito a
soothe per il prezzo da un utente [FORUM] [k592]. *Fallisce:* pre-ringing (note di vibrafono in dissolvenza)
[FORUM] [k563]; impastato sui transienti [FORUM] [k585]. *Al fonico:* la validazione, con una sola recensione
utente [OFFICIAL] [dseq].

**iZotope** (Ozone 12 Stabilizer e Clarity, Neutron 5 Sculptor e Unmask). *Risolve:* Stabilizer Shape
(bilanciamento) e Cut (risonanze), 25 target di genere (snippet) [OFFICIAL] [izs]; Clarity psicoacustico (snippet)
[OFFICIAL] [izc], [REVIEW] [oz11]; Sculptor dynamic EQ intelligente, Unmask fra plug-in [REVIEW] [n5]. *Non
risolve:* interni e latenze documentati [INFERENCE]. *Efficace:* suite con target di genere. *Fallisce:* Mix
Assistant aggressivo sui bus di batteria [REVIEW] [n5]; curva di apprendimento ripida [REVIEW] [oz12]. *Al fonico:*
latenza di Neutron, con moduli a latenza zero dall'elaborazione modificata [REVIEW] [n5].

### 4.3 Schede: exciter ed enhancer
**Aphex Aural Exciter** (brevetto US 4,150,253, scaduto; plug-in Type III). *Risolve:* crea contenuto HF:
passa-alto (~1 o ~4 kHz), soglia opzionale, clipping morbido su una polarità (armoniche pari e dispari basse),
somma al 20–70 % d'ampiezza [PATENT] [gpa], cioè da −14.0 a −3.1 dB [INFERENCE]; il Type III aggiunge Tune
(700 Hz–7 kHz), Timbre, Density, Mix e Drive [MANUAL] [aph]. *Non risolve:* sibilanti, rumore, IMD fra acute
[INFERENCE]. *Efficace:* materiale spento, più del BBE. *Fallisce:* aspro e affaticante se esagerato [REVIEW]
[sose]; con Tune basso esalta S e F e un de-esser poi spesso non basta; l'orecchio si abitua e il Mix sale [REVIEW]
[sosq]; null voluto vicino a Tune (*phase pulling*) [MANUAL] [aph]. *Al fonico:* Tune alto, compressione prima,
bypass frequenti [REVIEW] [sosq]; colore conteso: Aphex chiama più aspre le pari, iZotope chiama Warm il modo solo
pari [MANUAL] [aph] [oz9].

**SPL Vitalizer.** *Risolve:* per SPL, EQ psicoacustico che accentua armoniche esistenti con filtri ripidi e
rotazioni di fase, non un generatore (snippet) [MANUAL] [spl]. *Non risolve:* il contenuto assente; meccanismo
conteso, con sintesi di armoniche secondo una recensione del 1994 (snippet) [REVIEW] [muz] [sose]. *Efficace:*
basso compatto. *Fallisce:* alza il rumore, esaspera sibilanti e distorsioni [REVIEW] [sose]. *Al fonico:*
sibilanti e rumore [INFERENCE].

**BBE Sonic Maximizer.** *Risolve:* ritardi per banda (sotto 150 Hz ~2.5 ms, fino a 1.2 kHz ~0.5 ms) e controllo
dinamico sopra 1.2 kHz, senza armoniche e con poco o nessun boost sui segnali deboli. *Non risolve:* armoniche
mancanti. *Efficace:* materiale buono, senza asprezza. *Fallisce:* su materiale spento rende meno dell'Aphex
[REVIEW] [sose]. *Al fonico:* la ricostruzione [INFERENCE].

**Sonnox Oxford Inflator.** *Risolve:* loudness e carattere con curva dipendente dal livello, Effect, Clip 0dB e
Band Split (snippet) [MANUAL] [inf4] [inf9]. *Non risolve:* l'aria in senso stretto, è a banda piena [INFERENCE];
curva non pubblicata [MANUAL] [inf9]. *Efficace:* calore valvolare, armoniche alte minime a Curve centrale [MANUAL]
[inf9]. *Fallisce:* a banda piena crea IMD basso-acuti [INFERENCE], che il manuale lega a band split e clip
(snippet) [MANUAL] [inf4]. *Al fonico:* gain staging [INFERENCE].

**Kush Clariphonic.** *Risolve:* EQ parallelo solo in boost sommato al segnale non trattato (Focus; Clarity a
quattro bande) (snippet) [REVIEW] [kush] [tokush]. *Non risolve:* la dinamica, statico per un utente [FORUM]
[k620]. *Efficace:* primo in un test informale di air band [FORUM] [k620]. *Fallisce:* insieme, Focus e Clarity
abbassano l'estremo acuto di qualche dB, misura di un recensore (snippet) [REVIEW] [kush] [tokush]. *Al fonico:*
sibilanti, fase fra percorsi paralleli [INFERENCE].

**Maag EQ4 Air Band.** *Risolve:* shelf solo in boost a 2.5–40 kHz, fino a +15 dB, con una pendenza che tocca anche
sotto il punto dello shelf (snippet) [OFFICIAL] [eq4]. *Non risolve:* la dinamica, shelf statico per un utente
[FORUM] [k620]. *Efficace:* inclinazione ampia; a 20 e 40 kHz agisce la pendenza sotto i 20 kHz [INFERENCE].
*Fallisce:* alza le sibilanti con il resto [INFERENCE]. *Al fonico:* dosarlo [INFERENCE].

**iZotope Ozone Exciter** (Ozone 9). *Risolve:* saturazione fino a 4 bande, modi da Analog a Dual Triode, Amount,
Mix, Stereo o Mid/Side, oversampling contro l'aliasing, Post Filter sul wet [MANUAL] [oz9]. *Non risolve:*
sibilanti (n.d.); latenza non dichiarata. *Efficace:* scelta di colore, aliasing ridotto a costo di CPU [MANUAL]
[oz9]. *Fallisce:* n.d.; il Post Filter mostra che il produttore tratta le alte aggiunte come rischio [INFERENCE].
*Al fonico:* scegliere modo e profilo [INFERENCE].

**Dolby A, trucco encode-only.** *Risolve:* quattro bande (sotto 80 Hz, 80 Hz–3 kHz, sopra 3 e sopra 9 kHz); in
encode i contenuti deboli salgono di ~10 dB, ~15 dB in cima; soglia ~−40 dB, 2:1 (snippet) [REVIEW] [wiki]; senza
le bande basse, HF deboli più brillanti e forti quasi invariate, senza armoniche secondo un venditore di emulazioni
[OFFICIAL] [at]. *Non risolve:* contenuto mancante, fruscio [INFERENCE]. *Efficace:* aria sulle voci (aneddoti)
[FORUM] [aps]; code e respiri salgono, le sibilanti forti poco [INFERENCE]. *Fallisce:* tempi e soglie senza fonte
primaria [n-air]. *Al fonico:* gate o espansione sotto il rumore [INFERENCE].

## 5. Matrice di capacità
**Y** documentato · **P** parziale · **N** documentato come assente · **n.d.** non documentato nelle fonti lette ·
**n.a.** non applicabile · * nota sotto. Le colonne GF…IZ riprendono la matrice di [n-comp] (− diventa n.d.); le
altre derivano da §2–§4.

### 5.1 Matrice A — risonanze, bilanciamento, dinamica
s2 soothe2 · s3 soothe3 · GF Gullfoss · CE Curves Equator · BL bloom · SP spiff · SO Smooth Operator Pro · SM
smart:EQ 4 · PQ Pro-Q 4 · DS Pro-DS · MB Pro-MB · NV Nova/GE · DQ DSEQ3 · IZ iZotope.

| Capacità | s2 | s3 | GF | CE | BL | SP | SO | SM | PQ | DS | MB | NV | DQ | IZ |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Soppressione per frequenza | Y | Y | Y | Y | P | P | Y | n.d. | Y | n.d. | n.d. | n.d. | Y | P |
| Boost adattivo | N* | n.d. | Y | n.d. | Y | Y | n.d. | n.d. | Y | N | Y | n.d. | N* | P |
| Modello uditivo esplicito | n.d. | n.d. | Y | n.d. | P | n.d. | P | n.d. | n.d. | n.d. | n.d. | P | n.d. | P |
| Curva appresa o target | n.d. | n.d. | n.d. | Y | Y | n.d. | n.d. | Y | P | n.d. | n.d. | n.d. | Y | Y |
| Curva di soglia/pesatura utente | Y | Y | P | Y | P | n.d. | Y | P | P | P | P | P | Y | n.d. |
| Tetto di riduzione in dB | n.d. | Y | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | P* | n.d. | n.d. | Y | n.d. |
| Transienti | P | P | P | n.d. | P | Y | P | n.d. | n.d. | n.d. | P | n.d. | n.d. | n.d. |
| Sidechain o unmasking | P | P* | P | Y | n.d. | n.d. | n.d. | Y | P | n.d. | P | P | P | Y |
| L/R + M/S | Y | Y | P | Y | n.d. | n.d. | Y | Y | Y | P | Y | Y | Y | n.d. |
| Link continuo | Y | Y | n.d. | P | n.d. | n.d. | Y | n.d. | N | Y | Y | n.d. | n.d. | n.d. |
| Delta | Y | Y | n.d. | Y | N* | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | Y | Y | n.d. |
| Latenza bassa o zero | n.d. | Y | Y | Y | Y | n.d. | n.d. | Y | P | n.d. | Y | n.d. | n.d. | P |
| Fase lineare | n.d.* | Y | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | Y | Y | Y | n.d. | Y | n.d. |
| Loudness compensata | P* | P* | Y | Y | n.d. | n.d. | n.d. | Y | n.d. | n.d. | n.d. | P | P | n.d. |
| Generazione armonica | N* | N* | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | P* | n.d. | n.d. | n.d. | n.d. | n.d. |
| Latenza pubblicata | P* | Y | Y | n.d. | n.d. | n.d. | n.d. | n.d. | Y | P | P | n.d. | n.d. | n.d. |
| CPU pubblicata | P* | n.d. | P* | n.d. | n.d. | n.d. | n.d. | n.d. | P* | n.d. | n.d. | n.d. | n.d. | n.d. |

\* Boost N: soothe2 solo taglia [FORUM] [k610]; DSEQ, senza versione [FORUM] [k585].
DS tetto P: controllo Range [OFFICIAL] [pds], tetto per [INFERENCE]. s3 sidechain: citata da SOS [REVIEW] [sos3].
BL delta N: alla data della recensione [REVIEW] [mtbl]. s2 fase lineare: nessuna opzione documentata [INFERENCE].
Loudness P: trim manuale del wet [MANUAL] [s2m] [s3m]. Armoniche N: nessuna non linearità [OFFICIAL] [oos]; PQ P:
modi Character [OFFICIAL] [pq4]. Latenza s2 P: solo stampa. CPU P: cifre relative o qualitative [MANUAL] [s2w]
[gfm] [pqpm].

### 5.2 Matrice B — enhancement e aria
FA Fresh Air · AX Aphex Type III · VT SPL Vitalizer · BB BBE · IN Inflator · KC Clariphonic · MG Maag Air Band ·
OX Ozone Exciter · DA trucco Dolby A.

| Capacità | FA | AX | VT | BB | IN | KC | MG | OX | DA |
|---|---|---|---|---|---|---|---|---|---|
| Armoniche nuove | n.d. | Y | N* | N | Y | n.d. | n.d. | Y | N* |
| Lift HF dipendente dal livello | P* | Y (cresce col livello) | n.d. | Y | P (banda piena) | n.d. | N* | n.d. | Y (inverso) |
| Banda limitata prima della non linearità | n.d. | Y | n.a. | n.a. | P | n.a. | n.a. | P | n.a. |
| Antialiasing | n.d. | n.d. | n.a. | n.a. | n.d. | n.a. | n.a. | Y | n.a. |
| Dry/wet | N* | Y | n.d. | n.d. | Y | n.d. | n.d. | Y | n.d. |
| Compensazione di livello | P* | P* | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. |
| Stereo o M/S | n.d. | P | n.d. | n.d. | n.d. | n.d. | n.d. | Y | n.d. |
| Guardia del rumore di fondo | n.d. | n.d. | N* | Y | n.d. | n.d. | n.d. | n.d. | N* |
| Coordinamento con sibilanti o risonanze | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. |
| CPU documentata | P* | n.d. | n.d. | n.d. | n.d. | n.d. | n.d. | P* | n.a. |

\* VT armoniche N: così SPL (snippet) [MANUAL] [spl], ma è conteso [REVIEW] [muz] [sose]; VT rumore N: può alzarlo
[REVIEW] [sose]. DA armoniche N: secondo un venditore [OFFICIAL] [at]; DA rumore N: la legge inversa alza il
fruscio [INFERENCE]. FA lift P: dichiarato dinamico [OFFICIAL] [fa], legge ignota; FA dry/wet N e livello P:
nessun Mix fra i controlli, Trim manuale [MANUAL] [fam]; FA CPU P: recensioni (snippet) [REVIEW] [pe] [ph]. AX
livello P: livello medio quasi invariato secondo il produttore [MANUAL] [aph]. MG N: shelf statico [OFFICIAL]
[eq4], [FORUM] [k620]. OX CPU P: senza cifre [MANUAL] [oz9]. Gli exciter sono anzi documentati come causa di
sibilanti invadenti [REVIEW] [sosq] [sose].

### 5.3 Sovrapposizioni
- **Soppressione per frequenza:** soothe, Curves Equator, Smooth Operator Pro, DSEQ3, Pro-Q 4 spettrale, Stabilizer
  Cut; differiscono per latenza (soothe3 48 ms o 0 a 48 kHz, Pro-Q 4 70–209 ms a 44.1 kHz, altri n.d.), boost (Pro-Q
  4 sì, soothe2 no), curva appresa (Curves, DSEQ3), granularità (Smooth Operator Pro).
- **Bilanciamento adattivo:** Gullfoss, bloom, smart:EQ 4, Stabilizer Shape, Clarity, guidati da modello uditivo,
  target o profili. **Sibilanti:** Pro-DS, soothe, Curves. **Dinamica a bande:** Pro-Q 4, Nova, Pro-MB.
- **Alte frequenze:** Fresh Air (se vale H1), Dolby A e BBE alzano in funzione del livello; Aphex, Inflator e Ozone
  Exciter generano armoniche; Clariphonic e Maag sono boost statici; Gullfoss, bloom, Pro-Q 4 e Stabilizer alzano
  le alte solo con un EQ.

### 5.4 Capacità differenzianti e varchi
**Documentate da un solo prodotto del campione** [INFERENCE]: modello uditivo con cut e boost a loudness costante
(Gullfoss); soglia adattiva, Max Cut in dB, tilt delle costanti di tempo, 9.1.6, tabella di latenza completa
(soothe3); curva appresa dalla sidechain (Curves); gruppi con priorità (smart:EQ 4); transienti senza crossover
(spiff); dinamica spettrale con boost in un EQ (Pro-Q 4); Dynamic Phase (Pro-MB); spettrografo della riduzione
(DSEQ3); passa-alto prima del generatore (Aphex); legge inversa sulle alte (Dolby A); nessun boost sui segnali
deboli (BBE).

**Varchi: nessun prodotto analizzato documenta** [INFERENCE]:
1. soppressione coordinata con la generazione armonica, senza reiniettare l'asprezza tolta (Gullfoss accoppia
   taglio e boost, ma con un EQ) [n-comp];
2. un enhancement che eviti le sibilanti, che gli exciter rendono invadenti [REVIEW] [sosq];
3. un enhancement attento a rumore e code: c'è solo la regola BBE [REVIEW] [sose], e utenti di Gullfoss riportano
   rumore e code alzati [FORUM] [kgg];
4. un link dipendente dalla frequenza: Pro-Q 4 spettrale è collegato o separato [FORUM] [red], Smooth Operator Pro
   e Curves hanno controlli più grossolani [n-comp];
5. un tetto di riduzione inclinabile, chiesto da SOS [REVIEW] [sos3];
6. un delta separato per soppressione ed enhancement;
7. CPU in cifre assolute e misure indipendenti;
8. soppressione a bassa latenza con numeri e qualità dimostrata (soothe3 a 0 campioni perde il lookahead, Gullfoss
   Live deve prevedere, Pro-Q 4 spettrale costa 70–209 ms).

## 6. Opportunità per ZYGOTE SPECTRAIR
Ogni riga lega un problema documentato a una risposta e a un test. **Soglie: proposte delle note, da calibrare**;
nessuna superiorità prima del test. Vincoli da [`patents.md`](../decisions/patents.md): maschera reale con
overlap-add pesato (STFT), sezioni IIR RBJ (bassa latenza), picchi confrontati con i vicini escluso il picco
stesso, riduzione a soglia sull'eccesso.

| # | Opportunità (evidenza) | Risposta architetturale | Test (soglie proposte, da calibrare) |
|---|---|---|---|
| O1 | Carattere preservato (RS-1) | budget di riduzione (tetti per banda e totale), profondità relativa all'inviluppo, protezione delle parziali della f0, livello compensato | senza risonanze: riduzione media ≤ 1 dB, Δ loudness ≤ 0.5 LU, LTAS ≤ 0.5 dB RMS (100 Hz–10 kHz); con risonanze: ≥ 80 % della variazione entro ±1/3 d'ottava da quelle rilevate |
| O2 | Curva come sensibilità, rilevazione indipendente dal livello (RS-7) | la curva pesa solo la soglia; modi relativo e assoluto | rumore rosa senza risonanze: ±0.5 dB per terzo d'ottava; voce a −30/−18/−6 dBFS: riduzione entro 1 dB per banda ERB (modo relativo) |
| O3 | Tetto inclinabile, costanti di tempo per frequenza e banda (§2.4) | tetto come curva con tilt; costanti più rapide in alto, con tilt e override per banda | attenuazione mai oltre il tetto di più di 0.5 dB; attack e release 10–90 % a 100 Hz, 1 kHz e 8 kHz entro ±10 % |
| O4 | Transienti (RS-3; Curves; Gullfoss Live) | onset che allentano la riduzione; analisi multi-risoluzione | risonanza su stem di batteria: ≥ 6 dB fuori dagli onset; 0–20 ms dopo l'onset: crest factor ±0.5 dB, flusso spettrale ±10 %; ablazione |
| O5 | Latenza esplicita (soothe3; Pro-Q 4; Gullfoss) | percorso IIR senza lookahead e STFT con lookahead, latenza costante dichiarata | latenza misurata = dichiarata, al campione, 44.1–192 kHz; residuo in bassa latenza ≤ alta qualità + 1 dB; pre-eco ≤ −60 dB; bassa latenza ≤ 1–3 ms |
| O6 | Fase, Mix, bassi senza pre-ringing (DSEQ; Pro-Q 4; Aphex) | una sola maschera, dry allineato, finestra e hop contro l'aliasing circolare, rilevatore con isteresi | Mix 50 %: piatto senza riduzione, ripple ≤ 0.3 dB con riduzione statica (fase lineare); 120 Hz +10 dB su cassa: ≥ 6 dB, pre-eco ≤ −50 dB |
| O7 | Artefatti (§2.4; RS-2) | smussatura in tempo e frequenza (minimo ERB), pavimento per bin, niente notch su un solo bin | 60 Hz con burst che forza 20 dB di riduzione: THD+N e bande laterali ≤ −60 dB; Depth 0: null < −120 dBFS |
| O8 | Sibilanti senza blesità (RS-4; Pro-DS) | rilevatore di fricative, attenuazione larga con pavimento, rapporto minimo sibilante/vocale | rapporto sibilante/vocale nell'intervallo delle voci non trattate; giudizio cieco; confronto con Pro-DS |
| O9 | Aria coordinata con la soppressione (varchi 1–2; EX-1, EX-2) | niente lift né armoniche sui bin risonanti o sibilanti; auto-limitazione; de-ess prima dell'enhance | bande aspre ≤ +1 dB rispetto alla sola soppressione; 10–20 kHz al target ±1 dB a ±0.5 LU; ΔS ≤ +1 dB con ΔA ≥ +3 dB |
| O10 | Aria con guardia di rumore e code (Dolby A; Gullfoss; EX-4) | legge a tre regioni (niente lift sotto il rumore, massimo sul dettaglio debole, verso 0 dB sui picchi); rumore stimato per banda | legge ±1 dB fra −80 e 0 dBFS; rumore rosa a −60 dBFS alzato ≤ 1 dB; EDT/T20 (RT60 2 s) entro 5 % |
| O11 | Armoniche solo dove mancano (§4.1; confine ANMR [PAPER] [kah]; THD e IMD predicono male la percezione [PAPER] [tan] [ged]) | BWE solo con deficit HF; banda limitata prima della non linearità; ADAA e oversampling 2–4×; dry/wet allineati | IMD (60 Hz + 7 kHz; 7 + 8 e 11 + 12 kHz) ≤ −70 dB; ANMR < −10 dB, aliasing < −90 dBFS; pendenza ricostruita ±3 dB/oct; su banda piena ≤ 0.5 dB sopra 10 kHz |
| O12 | Stereo, link per frequenza (varco 4; RS-10) | collegato per default, link variabile in frequenza, scarto fra canali limitato | risonanza solo in L o S: ILD ≤ 0.2 dB, correlazione ≤ 0.02, mono ≤ 0.5 dB; link 0 %: R ≤ 0.1 dB |
| O13 | Spiegabilità e confronti onesti (bloom; Smooth Operator Pro; RS-7) | delta totale e per stadio, dB reali, auto-trim, A/B a loudness allineata | ingresso − uscita = delta entro −120 dBFS; delta di stadio sommati entro −100 dBFS; auto-trim ±0.5 LU; A/B ±0.1 LU |
| O14 | Ripetibilità, sidechain, CPU, compatibilità, licenza (RS-11; EX-6) | Learn deterministico, sidechain tollerante, bypass reale, stato versionato, niente iLok | Learn su 5 sezioni: ≤ 1 dB, bit-identico; sidechain sfasata ≤ 64 campioni: ≤ 0.5 dB; real-time factor pubblicato; stati precedenti caricati in CI |

[n-soothe]: research_notes/Risonanze%20spettrali%20e%20aria%20armonica/oeksound_soothe.md
[n-air]: research_notes/Risonanze%20spettrali%20e%20aria%20armonica/air_exciters.md
[n-comp]: research_notes/Risonanze%20spettrali%20e%20aria%20armonica/competitors_extended.md
[n-pain]: research_notes/Risonanze%20spettrali%20e%20aria%20armonica/user_pain_points.md
[n-sci]: research_notes/Risonanze%20spettrali%20e%20aria%20armonica/scientific_spectral_processing.md

[s2m]: https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf
[s2w]: https://www.oeksound.com/manuals/soothe2
[s3m]: https://oeksound.com/manuals/soothe3
[s3p]: https://oeksound.com/plugins/soothe3
[slm]: https://oeksound.com/manuals/soothe-live
[oos]: https://oeksound.com/support/oversampling-in-soothe
[s2c]: https://oeksound.com/changelog/soothe2
[s3c]: https://oeksound.com/changelog/soothe3
[kvs2]: https://www.kvraudio.com/product/soothe2-by-oeksound
[sosn]: https://www.soundonsound.com/news/oeksound-introduce-soothe3
[tape3]: https://tapeop.com/reviews/gear/174/oeksound-soothe3-plug-in
[mrf]: https://www.musicradar.com/music-tech/its-success-was-something-no-one-could-have-expected-how-oeksounds-soothe-became-one-of-modern-productions-most-ubiquitous-plugins
[mrs2]: https://www.musicradar.com/reviews/oeksound-soothe2
[sos2]: https://www.soundonsound.com/reviews/oeksound-soothe-2
[sos3]: https://www.soundonsound.com/reviews/oeksound-soothe-3
[wry]: https://weraveyou.com/2026/07/oeksound-soothe-3-review/
[gp1]: https://patents.google.com/patent/US10587238B2/en
[gp2]: https://patents.google.com/patent/FI131506B1/en
[bloom]: https://oeksound.com/plugins/bloom/
[spiff]: https://oeksound.com/plugins/spiff/

[k592]: https://www.kvraudio.com/forum/viewtopic.php?t=592171
[k586]: https://www.kvraudio.com/forum/viewtopic.php?t=586693&start=30
[k492]: https://www.kvraudio.com/forum/viewtopic.php?t=492974&start=15
[k610]: https://www.kvraudio.com/forum/viewtopic.php?t=610648
[k585]: https://www.kvraudio.com/forum/viewtopic.php?t=585152&start=15
[k563]: https://www.kvraudio.com/forum/viewtopic.php?t=563217&start=75
[k573]: https://www.kvraudio.com/forum/viewtopic.php?t=573676
[k620]: https://www.kvraudio.com/forum/viewtopic.php?t=620887

[fa]: https://slatedigital.com/fresh-air/
[fam]: https://docs.slatedigital.com/FreshAir/Fresh%20Air.html
[pe]: https://www.pro-tools-expert.com/production-expert-1/slate-digital-fresh-air-software-product-of-2020
[ph]: https://producerhive.com/buyer-guides/vst/slate-digital-fresh-air/
[kvfa]: https://www.kvraudio.com/product/fresh-air-by-slate-digital
[kvfr]: https://www.kvraudio.com/product/fresh-air-by-slate-digital/reviews

[gpa]: https://patents.google.com/patent/US4150253A
[aph]: https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf
[sose]: https://www.soundonsound.com/techniques/how-enhancers-work
[sosq]: https://www.soundonsound.com/sound-advice/q-would-aural-exciter-improve-my-sound
[spl]: https://files.plugin-alliance.com/products/spl_vitalizer_mk3-t/spl_vitalizer_mk3-t_manual.pdf
[muz]: https://www.muzines.co.uk/articles/spl-stereo-vitalizer/7756
[inf4]: https://www.manualsdir.com/manuals/741873/sonnox-oxford-inflator.html?page=4
[inf9]: https://www.manualsdir.com/manuals/741873/sonnox-oxford-inflator.html?page=9
[kush]: https://www.soundonsound.com/reviews/kush-audio-clariphonic
[tokush]: https://tapeop.com/reviews/gear/88/clariphonic-parallel-eq
[eq4]: https://www.kvraudio.com/product/maeag-audio-eq4-by-plugin-alliance
[oz9]: https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/exciter/index.html
[wiki]: https://en.wikipedia.org/wiki/Dolby_noise-reduction_system
[at]: https://www.audiothing.net/blog/the-dolby-a-trick/
[aps]: https://audiophilestyle.com/forums/topic/57012-dolbya-decoding-feedback-feral-examples-yesno/page/5/
[kah]: https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf
[tan]: https://www.aes.org/e-lib/browse.cfm?elib=12197
[ged]: https://www.aes.org/e-lib/browse.cfm?elib=12465

[gfm]: https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf
[kvgf]: https://www.kvraudio.com/product/gullfoss-by-soundtheory
[kgb]: https://www.kvraudio.com/forum/viewtopic.php?p=7519596
[kgg]: https://www.kvraudio.com/forum/viewtopic.php?p=8274887
[wdd]: https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression
[soscv]: https://www.soundonsound.com/reviews/waves-curves-equator
[sosbl]: https://www.soundonsound.com/reviews/oeksound-bloom
[mtbl]: https://musictech.net/reviews/plug-ins/oeksound-bloom-review-spectral-processing-plugin
[sosso]: https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro
[son]: https://www.sonible.com/smarteq4/
[pq4]: https://www.fabfilter.com/products/pro-q-4-equalizer-plug-in
[pqsd]: https://www.fabfilter.com/help/pro-q/using/spectral-dynamics
[pqpm]: https://www.fabfilter.com/help/pro-q/using/processingmode
[fflat]: https://prod.fabfilter.com/forum/topic/7940/project-wide-latency-caused-by-pro-q-4
[red]: https://www.reddit.com/r/audioengineering/comments/1ianxzx/soothe_vs_pro_q_4_spectral
[pds]: https://www.fabfilter.com/products/pro-ds-de-esser-plug-in
[pmb]: https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in
[nova]: https://www.tokyodawn.net/tdr-nova/
[dseq]: https://www.kvraudio.com/product/dseq3-by-tbproaudio/details
[izs]: https://www.izotope.com/en/products/ozone/features/stabilizer
[izc]: https://www.izotope.com/en/products/ozone/features/clarity
[oz11]: https://www.soundonsound.com/reviews/izotope-ozone-11-advanced
[oz12]: https://www.soundonsound.com/reviews/izotope-ozone-12-advanced
[n5]: https://www.soundonsound.com/reviews/izotope-neutron-5

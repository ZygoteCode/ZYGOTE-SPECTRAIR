# Validazione della v0.4 (22/12/2026)

Confronti con la v0.3.0 (renderer, strumento CPU e VST3 costruiti dal tag). Materiale sintetico generato dagli script; voci:
VocalSet (CC BY 4.0) e PTDB-TUG (ODbL 1.0), copie locali, mai distribuite. *Tarate* = persone usate per tarare (dev), *mai
usate* = persone tenute da parte per la verifica (held); il rilevatore addestrato ha imparato da **altre** otto cantanti e
dodici lettori. Decibel di cambiamento, negativi = tolto. Script: `Research/Experiments/v04_*.py`; dati grezzi:
`Research/Reports/v0.4_raw/`. Il confronto con gli altri prodotti è in [COMPETITORS_v0.4.md](COMPETITORS_v0.4.md), la CPU in
[PERF_v0.4.md](PERF_v0.4.md).

## In breve

- **Nessun cambiamento non voluto**: con le opzioni nuove spente (come si aprono le sessioni della v0.3) Eco, Balanced, High
  Quality e Ultra danno **gli stessi campioni** della v0.3.0 in 21 casi su 30; i 9 che cambiano sono quelli voluti (Low
  Latency, Zero Latency, armoniche, De-Ess).
- **Low Latency**, voci mai usate: presa −0,52 → −1,09 dB (parlato), −0,64 → −1,27 (letto), −0,22 → −0,55 (cantato dritto),
  −0,26 → −0,49 (vibrato), circa come Balanced.
- **Rilevatore addestrato**, voci mai usate: banda peggiore della voce pulita −1,69 → −1,45 dB (vibrato), −2,72 → −2,65 (dritto),
  −1,02 → −0,97 (parlato), uguale sul letto; presa più alta in tutti e quattro i gruppi. Fra 200 e 3000 Hz la voce pulita si
  muove fino a 0,08 dB in più.
- **De-Ess** al 50 %: sibilanti −2,66 → −2,64 dB, vocali −0,48 → −0,33 dB.
- **Exciter** a 44,1 kHz, Excitation 100 %: alias di un tono a 14,1 kHz −3 → −66 dB (ANMR).
- **Tonal Focus** 100 %, loop di batteria con squillo: attacchi −0,27 → −0,01 dB, squillo −1,92 → −1,76 dB.
- **Surgical Bass**: più presa alle risonanze del corpo (chitarra a 165 Hz −1,91 → −2,98 dB), ma tagli falsi più profondi
  sulle note ricorrenti (−1,41 → −2,01 dB): resta un'opzione spenta.
- **Indagati senza modifica**: canto senza profilo (7), voci sotto 700 Hz (8), nota di casa (9), risonanze su certe note
  (10), rumore musicale in Ultra (13b). Motivi e numeri al § 9.

## 1. Che cosa non cambia (`v04_identity.py`, `v02_regression.py`)

**Identità bit per bit** con la v0.3.0, 30 casi mono e stereo (ogni qualità, M/S, link, sidechain Key e Unmask, profilo del
brano, riferimento, monitor, limitatore, 44,1/48/96 kHz), con Learned voice, Tonal Focus e Surgical Bass spenti: 21 casi
identici. Cambiano, come voluto:

| Caso | max \|differenza\| | Perché |
|---|---|---|
| Low Latency mono, stereo | 0,036–0,038 | nuovo percorso a filtri (§ 2) |
| Zero Latency mono, stereo, link 40 %, profilo del brano | 0,0013–0,0015 | analisi corta solo dopo un suono nuovo (§ 3) |
| Balanced e Zero Latency con aria e armoniche | 0,30 / 1,49 | passa-basso sull'ingresso dell'exciter (§ 5) |
| Balanced, solo enhancement (con De-Ess 50 %) | 0,30 | exciter e De-Ess sul proprio percorso (§ 4) |

**Suite di regressione** (86 casi: toni, rumore, voci sintetiche e vere, chitarra, basso, batteria, archi) con i default della
v0.4 (Learned voice acceso) contro la v0.3.0: nessun caso che non sia una voce si muove di 0,05 dB o più. Sulle voci tarate la
banda peggiore della registrazione pulita migliora in 9 file su 12 (per esempio cantato male5 −2,31 → −1,63 dB, cantato
female4 −1,69 → −0,95) e non cambia negli altri 3; la voce **sintetica** peggiora di 0,09 dB (−1,11 → −1,20). Alla risonanza
aggiunta la presa cresce in 7 casi e cala in 4 (il calo maggiore: parlato female1 a 3 kHz, −1,57 → −1,15 dB).

## 2. Low Latency: filtri guidati da un'analisi fine, 6 ms in anticipo

La v0.3 usava una STFT di 256 punti: a 48 kHz un bin ogni 187,5 Hz. La v0.4 usa il percorso dello Zero Latency (analisi di 2048
punti, 23,4 Hz per bin, banco di campane a variabili di stato) e ritarda l'audio della vecchia latenza (292 campioni): l'analisi
vede 6 ms prima ciò che taglia. Latenza riportata invariata.

Voci mai usate, default (Hybrid), banda peggiore (200–3000 Hz) | presa media (400/700/1500/3000/6000 Hz):

| Gruppo | v0.3.0 Low Latency | v0.4 Low Latency | v0.3.0 Balanced |
|---|---|---|---|
| parlato | −0,79 (−0,79) \| −0,52 | −1,11 (−0,63) \| −1,09 | −1,02 (−0,65) \| −1,02 |
| letto | −0,43 (−0,39) \| −0,64 | −0,61 (−0,55) \| −1,27 | −0,70 (−0,56) \| −1,15 |
| cantato, dritto | −1,55 (−1,35) \| −0,22 | −2,68 (−1,96) \| −0,55 | −2,72 (−1,99) \| −0,56 |
| cantato, vibrato | −1,10 (−0,88) \| −0,26 | −1,70 (−0,80) \| −0,49 | −1,69 (−0,92) \| −0,54 |

La presa raddoppia e la voce pulita si muove come in Balanced: per ogni dB di cambiamento si toglie circa una volta e mezza
quanto prima. Misurato con il rilevatore addestrato spento in entrambe (`Research/Reports/v0.4_raw/ll_voices_*.txt`).

## 3. Zero Latency più leggero

L'analisi corta (1024 campioni) e il suo ponte servono solo mentre l'analisi lunga è indietro su un suono nuovo: ora girano per
sei frame (circa 30 ms) dopo una salita di 3 dB in una di sei bande (300 Hz–16 kHz); in mezzo l'analisi corta segue solo i
livelli. Con `v03_zero_latency.py` contro la v0.3.0: tempi al 50 e al 90 % del taglio nuovo entro pochi ms, taglio nei primi
10–60 ms delle note già sentite entro 0,01 dB; voci mai usate: banda peggiore 0,03–0,12 dB più piccola, presa 0,01–0,03 dB più
piccola. CPU nel caso tipico, stessa macchina e stesso carico: 7,0–7,3 % contro 7,7 % (v0.3.0); misurata alternando le due
versioni, 0,97 volte la v0.3.0 ([PERF_v0.4.md](PERF_v0.4.md)).

## 4. De-Ess sul proprio percorso

Prima il De-Ess passava dalle risonanze, con il loro rilascio di 120 ms. Ora agisce dopo la lisciatura: subito sul frame
sibilante, via 15 ms dopo, solo sui frame chiaramente sibilanti (soglia morbida 0,35–0,75 sulla probabilità di sibilante).
Dieci voci mai usate (parlate e lette), Depth 1 %:

| De-Ess | v0.3.0 sibilanti / vocali / sotto 4 kHz | v0.4 sibilanti / vocali / sotto 4 kHz |
|---|---|---|
| 25 % | −1,35 / −0,26 / −0,04 | −1,39 / −0,19 / −0,02 |
| 50 % | −2,66 / −0,48 / −0,08 | −2,64 / −0,33 / −0,06 |
| 75 % | −3,72 / −0,65 / −0,13 | −3,76 / −0,43 / −0,09 |
| 100 % | −4,25 / −0,74 / −0,16 | −4,75 / −0,51 / −0,13 |

## 5. Exciter senza ripiegamento (`v04_exciter.py`)

Passa-basso del 4° ordine a 10 kHz su ciò che entra nel generatore d'armoniche: sopra, le armoniche finirebbero comunque oltre la
banda udibile e quelle d'ordine alto, vicino a Nyquist, ripiegavano. A 44,1 kHz con Excitation 100 %, rapporto fra alias e
segnale (ANMR) di un tono:

| Tono | v0.3.0 | v0.4 |
|---|---|---|
| 14,1 kHz | −3 dB | −66 dB |
| 11,2 kHz | −27 dB | −51 dB |
| 9,4 kHz | −33 dB | −44 dB |

Seconda e terza armonica dei toni fra 3,5 e 9 kHz invariate entro 0,2 dB; su una voce sparisce il ripiegamento e
l'intermodulazione del contenuto sopra 10 kHz. Il generatore del restauro della banda non cambia.

## 6. Tonal Focus

Due mediane dello spettro di potenza (Fitzgerald 2010: 7 frame lungo il tempo per ogni bin, 17 bin lungo la frequenza per ogni
frame) danno la quota tonale m = H / (H + P) di ogni bin; il taglio diventa g' = 1 − m (1 − g), un guadagno reale per bin.

- Loop di batteria con uno squillo a 1,2 kHz (misura dello sviluppo; il test unitario controlla lo stesso comportamento): a 100 %
  gli attacchi si muovono di −0,01 dB invece di −0,27, lo squillo cala ancora di 1,76 dB (1,92 a 0 %).
- Voce: le consonanti si muovono di −0,14 dB invece di −0,48, con il 20 % di presa in meno; una nota nuova è tagliata dopo circa
  40 ms.
- Nella prova con gli altri prodotti (sei loop, squillo +14 dB, Q 30): a pari riduzione dello squillo (−2,05 dB) attacchi −0,03
  dB e banda peggiore del loop pulito −1,25 dB, contro −0,36 e −2,57 senza Tonal Focus.

## 7. Rilevatore addestrato sulle voci (`v04_learned.py`)

- **Dati**: otto cantanti di VocalSet e dodici lettori di PTDB-TUG mai usati né per tarare né per verificare, ciascun file
  pulito e con una o due risonanze aggiunte (150 Hz–9 kHz, Q 4–16, +3…+12 dB); le caratteristiche sono quelle che il motore
  calcola (15 per banda di mezzo ERB, 74 bande); la verità è nota perché il filtro è aggiunto. Validazione su due cantanti e tre
  lettori tenuti da parte; pesi dell'epoca migliore.
- **Modello**: 15 → 24 → 12 → 1 (ReLU), uscita logistica: probabilità p che la banda contenga una risonanza aggiunta. Nel motore,
  sulle voci (quanto la sorgente è una voce): taglio delle regole × 0,85 (0,5 + p). Un primo modello che stimava i dB era troppo
  timido ed è stato scartato.
- **Capacità di distinguere** una risonanza aggiunta da una banda pulita sulle persone di validazione (area ROC): rete 0,709;
  misure delle regole 0,505–0,554 (taglio delle regole, eccesso istantaneo, persistente, statico/largo).
- **Voci mai usate** (sei cantanti, quattro lettori; Hybrid, default), banda peggiore (200–3000 Hz) | presa:

| Gruppo | v0.3.0 | v0.4 |
|---|---|---|
| parlato | −1,02 (−0,65) \| −1,02 | −0,97 (−0,68) \| −1,07 |
| letto | −0,70 (−0,56) \| −1,15 | −0,70 (−0,56) \| −1,18 |
| cantato, dritto | −2,72 (−1,99) \| −0,56 | −2,65 (−2,07) \| −0,57 |
| cantato, vibrato | −1,69 (−0,92) \| −0,54 | −1,45 (−0,97) \| −0,58 |

- **Regressione**: § 1. **CPU**: entro il rumore di misura dopo la riscrittura vettoriale (§ PERF_v0.4); uscita identica bit per
  bit alla versione scalare.
- Acceso nelle istanze nuove, spento nelle sessioni della v0.3 (test del plug-in).

## 8. Surgical Bass (`v04_notes.py catch home`, test unitario)

Sotto 250 Hz i tagli li fanno campane guidate dall'analisi lunga dei bassi (5,9 Hz per bin a 48 kHz invece di 23,4), lisciate
con lo stesso attacco e rilascio; fra 250 e 400 Hz il percorso principale riprende. Linee melodiche, Mode Instrument,
Selectivity 75 %, Depth 60 %, risonanza fissa +10 dB, Q 10:

| Linea | 165 Hz (spento → acceso) | 280 Hz | 420 Hz | 900 Hz |
|---|---|---|---|---|
| chitarra | −2,07 → −2,06 | −1,58 → −1,70 | −0,20 → −0,20 | −4,25 → −4,53 |
| linea larga | −1,91 → −2,98 | −0,79 → −0,43 | −0,43 → −0,43 | −2,55 → −2,55 |
| archi | −0,00 → −0,02 | −2,03 → −2,79 | −1,56 → −1,56 | −4,17 → −4,17 |
| basso | −0,80 → −1,43 | −2,52 → −2,63 | −2,36 → −2,35 | −2,92 → −2,92 |

Sulle linee pulite il taglio falso peggiore sulle note ricorrenti passa da −1,41 a −2,01 dB (in tutto, da −2,17 a −2,67): per
questo è un'opzione spenta. Rumore bianco con una risonanza a 100 Hz (test unitario): a 100 Hz −0,74 → −1,36 dB, a 80 e 120 Hz
−0,66 / −0,74 → −0,15 / −0,20 dB.

## 9. Indagati senza modifica

- **(7) Canto senza profilo del brano.** Ablazioni sulle voci mai usate (banda peggiore | presa, cantato dritto): base −2,72 |
  −0,56; senza conferma delle risonanze fisse −1,90 | −0,45 (ma sul parlato la presa scende da −1,02 a −0,62); senza protezione
  delle formanti −3,29 | −0,80; Character 0 −3,14 | −0,83. Modo Vocal Integrity al posto di Hybrid, a pari presa: −2,77 | −0,57
  (nessun guadagno). Due varianti delle regole (peso della fondamentale nel profilo delle note; conferma solo dei picchi stretti
  sulle voci) davano risultati misti (presa sul vibrato −13 %) e sono state tolte. Il rilevatore addestrato migliora di poco. Nel
  confronto con gli altri prodotti, sul cantato dritto SPECTRAIR tocca la voce pulita più di tutti a pari presa
  ([COMPETITORS_v0.4.md](COMPETITORS_v0.4.md)): resta il limite principale.
- **(8) Voci sotto 700 Hz.** Presa a 400 / 700 Hz in Balanced: parlato −0,5 / −0,8, letto −1,1 / −0,4, dritto −0,3 / −0,3,
  vibrato −0,2 / −0,5 dB, contro −0,8…−1,9 dB a 1,5 e 3 kHz. Senza protezione delle formanti a 700 Hz sale (parlato −1,0, dritto
  −0,6) ma la voce pulita si muove molto di più (sopra). Invariato.
- **(9) Nota di casa.** 24 linee pulite su quattro registri e 9 che tornano sempre sulla stessa nota (Selectivity 75 %, Depth 60
  %): il caso peggiore (−1,97 dB) è una linea d'archi fitta a 418 Hz, non una nota ricorrente (−1,41 dB al peggio). Dare meno peso
  al parziale più basso aiutava le note ricorrenti ma costava fino a 0,3 dB alla presa di una risonanza del corpo sotto la
  fondamentale: tolto.
- **(10) Risonanze solo su certe note** (due note su otto la raggiungono): alla prima occorrenza di quelle note 0 dB, dalla seconda
  −2,98 dB, a regime −2,42 dB: il taglio è pieno dalla seconda volta (v0.3.0 identica).
- **(13b) Rumore musicale in Ultra con impostazioni forti.** L'indicatore (ln del rapporto di kurtosis, `musical_noise`) resta
  0,24 di media con impostazioni forti (voci vere 0,39–0,81; 0,02 al default); attacco più lento (8–20 ms) o lisciatura più larga
  dei guadagni deboli non lo spostano (0,235–0,241): misura tagli che seguono le note, non picchi casuali isolati. Invariato.

## 10. Surround e istanze che si parlano

Test automatici: LFE intatto e ritardato della latenza; canali di un gruppo con lo stesso taglio, gruppi indipendenti; latenza
uguale allo stereo, risultato indipendente dal blocco, nessuna allocazione; formati fino al 9.1.6 nel plug-in con i ruoli dei
canali. Istanze: gruppi e ruoli decidono chi è ascoltato, frame legati alla timeline (lettura 4 frame indietro, 80 ms); un
Background fa spazio dove suona il Lead e da nessun'altra parte; un altro gruppo non lo sente. CPU: [PERF_v0.4.md](PERF_v0.4.md).

## 11. Limiti

- Nessuna prova d'ascolto (la pagina c'è: `v04_listening.py`).
- Le risonanze sono aggiunte con un filtro; le voci sono di due dataset registrati in studio.
- Il rilevatore ha imparato da 20 persone di due dataset: su voci molto diverse (lingue, microfoni, effetti) il suo peso va
  verificato.

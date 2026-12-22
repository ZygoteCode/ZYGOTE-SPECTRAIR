# Validazione della v0.5 (22/12/2026)

Confronti con la v0.4.0 (renderer, VST3 e banco costruiti dal tag). Voci: VocalSet (CC BY 4.0) e PTDB-TUG (ODbL 1.0), copie locali,
mai distribuite; *dev* = persone usate per tarare, *tenute da parte* = persone su cui non è stata scelta nessuna costante. Queste
ultime non sono materiale mai visto: la gara della v0.4 su di loro ha mostrato i punti deboli da cui parte questa versione, e nella
v0.5 sono state misurate tre volte (prima dell'ultima correzione, decisa sulla suite di regressione; dopo; e di nuovo dopo aver reso
più leggera l'analisi, con gli stessi numeri). Sotto ci sono i valori del motore finale.
Decibel di cambiamento, negativi = tolto. Danno = banda ERB più toccata della registrazione pulita (fra parentesi 200-3000 Hz); presa =
cambiamento netto a una risonanza aggiunta di +10 dB, Q 12 (media 400/700/1500/3000/6000 Hz). Script: `Research/Experiments/` e
`v04_competitors.py`; confronto con gli altri prodotti in [COMPETITORS_v0.5.md](COMPETITORS_v0.5.md), CPU in [PERF_v0.5.md](PERF_v0.5.md).

## In breve

- **Sessioni vecchie intatte**: con Algorithm v0.4 (come si aprono le sessioni della v0.4) i 30 casi di `v04_identity.py` danno gli
  stessi campioni della v0.4.0.
- **Suite di regressione** (86 casi), v0.5 contro v0.4.0: 38 valori cambiano di almeno 0,05 dB, **tutti in meglio**; nessun caso che
  non sia una voce cambia.
- **Voci tenute da parte**, danno: cantato dritto −2,65 → −2,42 dB (200-3000 Hz: −2,07 → −1,65), vibrato −1,45 → −1,38, parlato −0,97 →
  −0,86, letto uguale; presa: dritto −0,57 → −0,66, parlato −1,07 → −1,09, letto uguale, vibrato −0,58 → −0,57.
- **De-Ess**, voci tenute da parte, a pari riduzione delle sibilanti (−2,46 dB, etichette indipendenti dal rivelatore): energia sui
  frame sonori −1,47 → −1,21 dB, zona sotto 4 kHz −0,08 → −0,01 dB; riduzione al 100 % −3,30 → −3,96 dB.
- **Aria**, voci tenute da parte, Mid + High Air 100 %: lift +1,46 → +3,28 dB (+6,36 con Ceiling 12 dB); banda 2-5 kHz +0,83 →
  −0,01 dB; per dB di lift rumore 0,80 → 0,57 dB e sibilanti −0,38 → −0,45 dB.
- **Deep Range** a Depth 100 %, voci dev: presa parlato −1,84 → −2,58 dB, letto −1,90 → −2,71, dritto −1,16 → −1,36, vibrato
  −1,00 → −1,53.

## 1. Che cosa non cambia

**Algorithm v0.4 = v0.4.0**: 30 casi mono e stereo (ogni qualità, M/S, link, sidechain Key e Unmask, profilo del brano, riferimento,
monitor, limitatore, De-Ess, armoniche, 44,1/48/96 kHz): differenza massima 0. Ogni novità del motore è legata ad Algorithm v0.5,
salvo Deep Range, che è spento di default. Il motore finale (con Mid Air Focus a 7 kHz) è a sua volta identico, sugli stessi
30 casi con Algorithm v0.5, a quello con cui sono state fatte le misure di questo rapporto e della gara.

**Suite di regressione** (`v02_regression.py`, 86 casi: toni, rumore, voci sintetiche e vere, chitarra, basso, batteria, archi),
v0.5 contro v0.4.0: 38 valori si muovono di 0,05 dB o più, tutti verso meno danno o più presa; nessun caso senza voce si muove. Una
prima versione della conferma dal rumore peggiorava 4 valori (la presa a 400 e 700 Hz su due voci): sotto un kilohertz i respiri
hanno formanti proprie e le fricative poca energia. Limitata sopra 1 kHz (rampa 800-1500 Hz), nessun valore peggiora.

## 2. Voci: conferma dal rumore

Una risonanza del microfono, della stanza o di un equalizzatore filtra tutto ciò che vi passa, anche respiri e consonanti; una
formante della voce, e soprattutto la formante del cantante, modella solo il suono intonato. L'analisi tiene la forma media dei
frame rumorosi (gobba a 1-3 ERB, un minuto di memoria, fiducia piena dopo un secondo di rumore a quella frequenza). Sulle voci, la
conferma di una risonanza fissa conta solo dove anche il rumore mostra la gobba; dove il rumore è ben conosciuto e non la mostra, il
taglio si ritira. Dove il rumore è poco, il motore lavora come la v0.4. Default (Hybrid, Depth 50 %), danno (200-3000 Hz) | presa:

| Persone | Gruppo | v0.4 | v0.5 |
|---|---|---|---|
| dev | parlato | −1,24 (−0,60) \| −1,25 | −1,09 (−0,60) \| −1,25 |
| dev | letto | −0,54 (−0,35) \| −1,15 | −0,53 (−0,35) \| −1,15 |
| dev | cantato dritto | −2,17 (−1,60) \| −0,90 | −1,63 (−1,52) \| −0,90 |
| dev | vibrato | −1,39 (−1,15) \| −0,68 | −1,20 (−1,04) \| −0,71 |
| da parte | parlato | −0,97 (−0,68) \| −1,07 | −0,86 (−0,67) \| −1,09 |
| da parte | letto | −0,70 (−0,56) \| −1,18 | −0,70 (−0,56) \| −1,18 |
| da parte | cantato dritto | −2,65 (−2,07) \| −0,57 | −2,42 (−1,65) \| −0,66 |
| da parte | vibrato | −1,45 (−0,97) \| −0,58 | −1,38 (−0,92) \| −0,57 |

Il vibrato delle persone tenute da parte perde 0,01 dB di presa (sotto la precisione della misura); tutto il resto migliora o resta uguale.
A Depth 100 % (dev) il danno scende anche lì: parlato −2,12 → −1,85, dritto −3,45 → −2,82, vibrato −2,26 → −2,09, a presa uguale
(letto −1,90 → −1,89).

**Le altre qualità**, voci dev, default, danno | presa, v0.4 → v0.5: in nessun gruppo più danno o meno presa (soglia 0,005 dB).

| Modo | parlato | letto | cantato dritto | vibrato |
|---|---|---|---|---|
| Eco | −0,79 \| −1,00 → −0,73 \| −1,00 | −0,60 \| −0,87 → −0,55 \| −0,87 | −1,97 \| −0,88 → −1,69 \| −0,88 | −1,30 \| −0,67 → −0,97 \| −0,69 |
| Low Latency | −1,16 \| −1,27 → −1,07 \| −1,28 | −0,52 \| −1,25 → −0,52 \| −1,25 | −2,24 \| −0,91 → −1,64 \| −0,93 | −1,41 \| −0,68 → −1,20 \| −0,71 |
| High Quality | −1,16 \| −1,22 → −1,02 \| −1,22 | −0,53 \| −1,14 → −0,52 \| −1,14 | −2,15 \| −0,90 → −1,62 \| −0,91 | −1,42 \| −0,67 → −1,22 \| −0,70 |
| Ultra | −1,92 \| −1,46 → −1,74 \| −1,47 | −0,81 \| −1,46 → −0,79 \| −1,46 | −2,75 \| −0,90 → −2,17 \| −0,91 | −1,72 \| −0,64 → −1,58 \| −0,66 |
| Zero Latency | −1,13 \| −1,23 → −1,05 \| −1,24 | −0,51 \| −1,19 → −0,51 \| −1,19 | −2,24 \| −0,89 → −1,64 \| −0,92 | −1,40 \| −0,66 → −1,20 \| −0,69 |

**Profilo del brano** (LEARN SONG; `v03_song_profile.py`, voci dev, profilo da altre registrazioni della stessa persona), danno |
presa, v0.4 → v0.5: parlato −0,90 \| −1,04 → −0,82 \| −1,04; cantato dritto −1,18 \| −1,06 → −0,97 \| −1,07; vibrato −0,80 \| −0,91 →
−0,67 \| −0,89 (0,02 dB di presa in meno, a 6 kHz). Sui cantanti tenuti da parte, col metodo della gara e a pari presa (−0,51 dB), il
profilo porta il cantato dritto da −2,02 a −1,47 dB, fra 200 e 3000 Hz da −1,25 a −0,49 (`v05_song_singing.py`, dati in
`v0.5_raw/song_singing.json`): aiuta, meno che sulle voci dev.

Provato e lasciato: soglie della gobba 2,5-6 dB invece di 2-5 (danno ancora minore, ma presa −0,01 dB su parlato e letto); un
giudizio "voce" dal profilo imparato sullo stesso file (più presa, ma più danno: la formante del cantante resta ferma come la
risonanza).

## 3. De-Ess (Algorithm v0.5)

Il frame conta come sibilante per la quota di 4-11 kHz nella sua potenza (una vocale con un po' di fiato non entra più), il taglio
rilascia in 6 ms invece di 15, sopra il 50 % la manopola corre 1,5 volte più in fretta. Dieci voci dev, Depth 1 %, sibilanti / vocali / sotto 4 kHz:

| De-Ess | v0.4 | v0.5 |
|---|---|---|
| 25 % | −1,10 / −0,09 / −0,02 | −1,34 / −0,03 / −0,01 |
| 50 % | −2,11 / −0,16 / −0,04 | −2,45 / −0,05 / −0,03 |
| 75 % | −3,01 / −0,21 / −0,07 | −3,62 / −0,08 / −0,05 |
| 100 % | −3,79 / −0,25 / −0,09 | −4,20 / −0,10 / −0,08 |

**Attenzione alle etichette.** Questa tabella divide vocali e sibilanti con la quota di 4-11 kHz del frame, la stessa grandezza con
cui il rivelatore della v0.5 decide: le sue "vocali" sono quasi per costruzione i frame su cui non agisce. Perciò la verifica usa
classi che non guardano quella banda: il laringografo di PTDB-TUG per i clip letti, la periodicità sotto 1,2 kHz per i parlati
(dettagli in [COMPETITORS_v0.5.md](COMPETITORS_v0.5.md)). Dieci voci tenute da parte, sibilanti / energia 5-11 kHz sui frame sonori /
media dei frame sonori / banda più toccata sotto 4 kHz:

| De-Ess | v0.4 | v0.5 |
|---|---|---|
| 25 % | −1,09 / −0,67 / +0,01 / −0,02 | −1,38 / −0,71 / +0,03 / 0,00 |
| 50 % | −2,00 / −1,21 / +0,01 / −0,06 | −2,46 / −1,21 / +0,04 / −0,01 |
| 75 % | −2,73 / −1,62 / 0,00 / −0,09 | −3,47 / −1,64 / +0,04 / −0,03 |
| 100 % | −3,30 / −1,94 / −0,02 / −0,13 | −3,96 / −1,79 / +0,03 / −0,06 |

A ogni posizione toglie più sibilanti con un effetto quasi uguale (entro 0,04 dB) o minore sui frame sonori; a pari sibilanti
(−2,46 dB) l'energia sui frame sonori scende di −1,21 invece di −1,47 dB. Scende perché comprendono le /z/, che un de-esser riduce a
ragione: il frame sonoro medio non si muove. Il miglioramento è reale ma più piccolo di quello che la prima tabella fa credere.

Provato e lasciato: un De-Ess nel dominio del tempo (rivelatore di 1,5 ms sul rapporto 4-11 kHz / 80 Hz-4 kHz, campana dinamica,
latenza come anticipo). Con la misura della gara le vocali peggioravano (−0,21 contro −0,16 al 50 %); con una misura fine (finestre
di 5 ms ad almeno 21 ms da ogni sibilante) toccava vocali (−0,03 dB) e banda sotto 4 kHz che la versione spettrale lascia stare.

## 4. Aria (Algorithm v0.5)

Mid Air è una campana a 7 kHz (0,35 ottava sotto, 0,9 sopra), High Air sale da 7 a 11 kHz; la guardia di brillantezza tiene il 40 %
(v0.4: 20 %) e si combina con quella di livello con il minimo; sui frame sibilanti il lift sparisce subito; sui bin rumorosi restano le
guardie della v0.4 (il fruscio dopo un silenzio digitale saliva di 1,46 dB, il limite del test è 0,6). Il generatore d'armoniche tiene
la sua scala della v0.4. Ventidue voci dev, Mid + High Air (Spectral Enhance), lift sulle vocali (8-16 kHz) / banda 2-5 kHz /
sibilanti meno vocali / rumore nelle pause:

| Quantità | v0.4 | v0.5 |
|---|---|---|
| 25 % | +0,46 / +0,21 / −0,16 / +0,40 | +1,07 / −0,00 / −0,49 / +0,63 |
| 50 % | +0,92 / +0,42 / −0,32 / +0,82 | +2,18 / −0,00 / −1,00 / +1,31 |
| 75 % | +1,40 / +0,63 / −0,49 / +1,26 | +3,22 / −0,01 / −1,51 / +1,97 |
| 100 % | +1,84 / +0,83 / −0,66 / +1,67 | +4,06 / −0,01 / −1,99 / +2,48 |

Per dB di lift: banda 2-5 kHz 0,45 → 0,00, sibilanti −0,36 → −0,49, rumore 0,91 → 0,61. A pari lift (+1,84 dB) la v0.5 tocca meno
tutte e tre; alla stessa posizione della manopola dà più del doppio di aria (anche più rumore in assoluto: +2,48 contro +1,67 dB al
100 %, a fronte di +4,06 contro +1,84 di lift).

Ventidue voci tenute da parte, etichette indipendenti (lift sui frame sonori / 2-5 kHz / sibilanti meno frame sonori / rumore):

| Quantità | v0.4 | v0.5 | v0.5, Ceiling 12 dB |
|---|---|---|---|
| 50 % | +0,73 / +0,41 / −0,27 / +0,57 | +1,64 / 0,00 / −0,73 / +0,95 | +3,30 / −0,01 / −1,49 / +2,03 |
| 100 % | +1,46 / +0,83 / −0,55 / +1,17 | +3,28 / −0,01 / −1,49 / +1,87 | +6,36 / −0,02 / −2,92 / +3,67 |

Per dB di lift: 2-5 kHz 0,57 → 0,00, sibilanti −0,38 → −0,45, rumore 0,80 → 0,57.

**Mid Air Focus e preset.** Con Mid Air a 7 kHz i preset che portano avanti una sorgente perdevano la presenza (4-6,3 kHz: "Presence
Lift" +1,15 → +0,43 dB, "Pop Presence" +0,90 → +0,25). Il parametro Mid Air Focus sposta la campana: a 7 kHz l'uscita è identica bit per
bit al motore misurato qui (30 casi), a 5 kHz torna la presenza. I 23 preset di presenza stanno a 5 kHz, con Mid Air ritoccata: la
differenza dalla v0.4 a 4-6,3 kHz è entro 0,03 dB (0,23 e 0,28 nei due che hanno anche il De-Ess, che toglie più sibilante).

I 96 preset con aria o De-Ess, preset e motore della v0.4.0 contro preset e motore della v0.5 (`v05_presets.py`, dati in
`v0.5_raw/presets.json`): lift a 8-16 kHz degli 84 con aria +0,1 dB in mediana, fino a +2,4 ("Air Wash"; "Max Enhancement", estremo
di proposito, +6,7); loudness entro 0,2 LU ("Max Enhancement" 0,8); i 12 con solo De-Ess tolgono da 0,2 a 0,5 dB in più a 4-6,3 kHz,
salvo "Backing Vocal Bus", che sul mix di prova non scatta più sui piatti e sulle sole voci toglie di più (−1,11 → −1,45).

## 5. Deep Range

Spento di default. Acceso, sopra il 50 % di Depth ciò che supera la soglia perde, verso il 100 %, anche la parte sotto la soglia: tutto
l'eccesso. Fino al 50 % non cambia nulla (test: uscita identica). Voci dev, Depth 100 %, danno (200-3000 Hz) | presa:

| Gruppo | v0.4 | v0.5 senza Deep Range | v0.5 con Deep Range |
|---|---|---|---|
| parlato | −2,12 (−1,02) \| −1,84 | −1,85 (−1,01) \| −1,85 | −3,18 (−1,75) \| −2,58 |
| letto | −0,98 (−0,64) \| −1,90 | −0,97 (−0,64) \| −1,89 | −1,69 (−1,26) \| −2,71 |
| cantato dritto | −3,45 (−2,80) \| −1,16 | −2,82 (−2,62) \| −1,18 | −3,93 (−3,52) \| −1,36 |
| vibrato | −2,26 (−1,99) \| −1,00 | −2,09 (−1,89) \| −1,05 | −3,52 (−3,17) \| −1,53 |

Provato e lasciato: abbassare la soglia sopra il 50 % (danno quasi doppio per poca presa in più) e far cedere le protezioni delle voci
in cima alla corsa (presa +0,1 dB, danno +0,4-0,9 dB). Nella gara, sulle 22 voci tenute da parte: presa massima −1,14 dB (v0.4) →
−1,69 dB, con la voce pulita cambiata di −2,69 dB (Stabilizer alla stessa presa −2,93, Pro-Q 4 −3,37 … −3,86); sul letto −2,47 e sul
parlato −2,21 dB. Sul cantato dritto costa caro: −1,14 dB di presa per −4,44 di danno.

## 6. smart:EQ 4 misurato

Nel banco offline smart:EQ 4 non imparava. Il banco ora ha una fase in tempo reale: audio su un thread al ritmo reale, coda dei
messaggi in funzione, editor aperto fuori schermo; dopo 16 s di apprendimento sul clip, la curva imparata è resa offline. Il
parametro Learn torna su Off da solo e l'uscita cambia (fino a +2,2 dB per banda nella prova): l'apprendimento è avvenuto. Risultati in
[COMPETITORS_v0.5.md](COMPETITORS_v0.5.md).

## 7. Test automatici

Nuovi: De-Ess v0.5 (sibilanti almeno come prima, vocali con fiato meno toccate), conferma dal rumore nell'analizzatore (una risonanza a
6,5 kHz vista nei frame rumorosi, una formante a 3 kHz no), Deep Range (uscita identica al 50 %, più profonda di almeno 1 dB al 100 %),
aria v0.5 (sopra 7 kHz, non a 2-5 kHz), Mid Air Focus (sposta il lift in Balanced e Zero Latency, nessun effetto con Algorithm v0.4),
preset salvati con la v0.4 (Mid Air a 5 kHz), Algorithm nelle sessioni (le vecchie restano v0.4). Tre test dell'aria della v0.4 restano
fissati alla v0.4 o misurano dove agisce l'aria v0.5; uno nuovo controlla che il budget scali anche l'aria v0.5.

**Un blocco trovato dai test.** Sul PC saturo un test non è mai tornato: il loader lock di Windows apparteneva a un thread che non
esisteva più. Ogni istanza teneva un `juce::ThreadPool`, il cui distruttore concede 500 ms al thread e poi lo uccide; ucciso mentre
Windows lo stacca, lascia il lucchetto preso e da lì ogni thread che nasce o finisce nel processo dell'host aspetta per sempre. C'era
dalla v0.3.0. Ora il thread esiste solo quando c'è lavoro e viene sempre atteso (`BackgroundWorker`). Prova di carico
(`v05_freeze.py`, venti copie del programma di test su un solo core logico): 18 blocchi su 283 esecuzioni prima, 0 su 967 dopo; due
test nuovi.

## 8. Limiti

- Nessuna prova d'ascolto (la pagina c'è: `v04_listening.py`).
- Le voci dev sono state usate molte volte per scegliere le costanti; quelle tenute da parte non ne hanno scelta nessuna, ma sono le
  stesse della gara della v0.4.
- Le curve dell'aria sono state disegnate conoscendo la misura (lift in 8-16 kHz, "asprezza" in 2-5 kHz).
- Da dove vengano le gobbe a 6-8 kHz di VocalSet, nei frame sonori come in quelli rumorosi, non è dimostrato: in 9 cantanti su 12
  superano i 2 dB attorno a 7,2 kHz (una causa comune, come il microfono?), ma il picco si sposta fra 6,2 e 7,8 kHz e anche una /s/
  ha lì il suo. Il motore le taglia; la misura conta il taglio come danno.
- La conferma dal rumore ha bisogno di respiri e consonanti: su note tenute senza pause il motore lavora come la v0.4.
- Le risonanze sono aggiunte con un filtro; le voci sono di due dataset registrati in studio.

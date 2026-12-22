# Confronto con altri prodotti (v0.5, 22/12/2026)

> **Che cosa è e che cosa non è.** Misure tecniche fatte da chi sviluppa ZYGOTE SPECTRAIR, sul materiale e con le metriche
> descritte qui, su una sola macchina. Non è una prova d'ascolto e non dice quale prodotto *suoni* meglio. Ogni numero è
> riproducibile con gli script indicati in fondo. I nomi dei prodotti sono marchi dei rispettivi titolari, citati solo per
> identificare ciò che è stato misurato; nessuna affiliazione né approvazione. Metodo, prodotti e licenze come nel
> [confronto della v0.4](COMPETITORS_v0.4.md); qui sotto ciò che cambia.

## 1. Che cosa è cambiato rispetto alla v0.4

- **ZYGOTE SPECTRAIR 0.5.0** al posto della 0.4.0, con i default delle istanze nuove (Algorithm v0.5), più due configurazioni:
  *Deep Range* acceso (risonanze) e *Ceiling 12 dB* (aria).
- **sonible smart:EQ 4 1.1.0** misurato: il banco ha ora una fase in tempo reale (audio al ritmo reale su un thread, coda dei
  messaggi in funzione, editor aperto fuori schermo). Profilo Universal, 16 s di apprendimento sul clip stesso, poi la curva
  imparata è resa offline. Non espone all'host un controllo di quantità: un solo punto, alla sua presa.
- **Pro-DS anche in Split Band.** Nella v0.4 era misurato solo nel suo default, Wide Band, che per progetto abbassa tutto il
  segnale sulla sibilante: il confronto sotto i 4 kHz ne era favorito. Qui ci sono i due modi.
- **Etichette indipendenti per De-Ess e aria.** La gara della v0.4 divideva vocali e fricative con la quota di 4-11 kHz del frame.
  Il rivelatore di sibilanti della v0.5 decide con la stessa grandezza, quindi quella regola favorisce SPECTRAIR: le sue "vocali"
  sono, per costruzione, i frame su cui non agisce. Ora ogni misura è presa anche su classi che non guardano quella banda: per i
  clip letti il **laringografo** di PTDB-TUG (la voce misurata alla gola), per gli altri la **periodicità sotto 1,2 kHz**, tarata
  sul laringografo delle persone dev (trova il 75 % dei frame sonori e scambia il 3 % dei sordi). Le sibilanti sono i frame sordi
  entro 15 dB dal più forte in 4-11 kHz. **Le conclusioni sono tratte da queste**; le tabelle con la regola vecchia restano per
  confronto con la v0.4.
- Gli altri prodotti sono gli stessi (stesse versioni, stessi file); rimisurati per le nuove etichette, i vecchi valori tornano
  identici.

## 2. In breve

- **Risonanze sulle voci, tutte e 22**, a pari presa (−0,73 dB): SPECTRAIR 0.5.0 cambia la voce pulita di −1,08 dB nella banda più
  toccata (v0.4: −1,15 a −0,71 dB di presa), gli altri da −1,28 a −3,18; fra 200 e 3000 Hz −0,67 contro −0,97 … −3,18; flutter
  0,20, come Pro-Q 4 con tilt. È il valore migliore dei prodotti che si possono portare a quella presa.
- **Contro smart:EQ 4**, alla sua presa (−1,27 dB) e con Deep Range acceso: voce pulita **pari** (−2,04 contro −2,10), 200-3000 Hz
  meglio (−1,31 contro −1,87), flutter peggio (0,43 contro 0,20: smart:EQ 4 è un'equalizzazione fissa). Sul cantato dritto smart:EQ 4
  tocca molto meno (−1,80 contro −3,41).
- **Parlato e letto**: distacco netto (parlato −0,63 contro −1,89 … −3,32; letto −0,50 contro −1,78 … −2,70).
- **Canto**: col vibrato SPECTRAIR è a metà (−0,99 contro −0,71 … −1,19). **Sulle note dritte resta dietro**: −2,00 contro −0,88 di
  Stabilizer e −1,14 di soothe2; nella zona 200-3000 Hz −1,23 contro −0,74 e −0,76. In quattro cantanti su sei la banda più toccata
  sta fra 7 e 11 kHz. Lì anche i frame rumorosi (respiri, consonanti) hanno una gobba: in 9 cantanti di VocalSet su 12 supera i 2 dB
  attorno a 7,2 kHz. Fa pensare a una causa comune come il microfono, ma il picco si sposta da un cantante all'altro (6,2-7,8 kHz) e
  anche una /s/ ha il suo picco in quella zona: **non sappiamo** quanta parte di quel taglio sia giusta. La misura la conta tutta come
  danno.
- **Canto dritto dopo LEARN SONG** (`v05_song_singing.py`, fuori dalla tabella perché gli altri prodotti non imparano un brano): con il
  profilo imparato da *altre* canzoni dello stesso cantante, alla stessa presa (−0,51 dB) la banda più toccata scende da −2,02 a −1,47 dB
  e quella fra 200 e 3000 Hz da −1,25 a −0,49 (Stabilizer −0,74, soothe2 −0,76). Il distacco si riduce, non si chiude: Stabilizer −0,89,
  soothe2 −1,16. Col vibrato nessuna differenza nella banda più toccata (−0,99), metà fra 200 e 3000 Hz (−0,54 → −0,23).
- **Riduzione massima**: con Deep Range −1,69 dB su tutte le voci (v0.4: −1,14), −2,47 sul letto e −2,21 sul parlato. Su tutte le voci
  Stabilizer (−2,09) e Pro-Q 4 (−2,05; con tilt −2,67) arrivano più a fondo. A −1,69 dB SPECTRAIR tocca la voce pulita di −2,69 dB,
  Stabilizer −2,93, Pro-Q 4 −3,37 … −3,86.
- **De-ess**, dieci voci parlate e lette, a pari riduzione delle sibilanti (−2,46 dB): sui frame sonori **nessuna differenza da
  Pro-DS** (energia −1,21 contro −1,08 dB, media dei frame +0,04 contro +0,03); sotto i 4 kHz SPECTRAIR cambia meno, −0,01 dB contro
  −0,20 (Wide Band) e −0,16 (Split Band). Pro-DS arriva più a fondo (−6,48 contro −3,96 dB). Con la regola vecchia SPECTRAIR
  sembrava toccare le vocali meno di Pro-DS (−0,07 contro −0,19 dB): era la regola.
- **Aria**: per dB di lift SPECTRAIR lascia la banda 2-5 kHz dov'era (0,00; Clarity +0,28, Fresh Air +0,09, Neutron Exciter +0,06) e
  alza il fondo di rumore meno di Clarity, Fresh Air e Neutron Exciter (+0,58 contro +1,12 … +1,66). Sulle sibilanti Clarity fa meglio
  (−0,65 contro −0,45). A pari lift (+1,64 dB) Ozone 12 Exciter alza meno il rumore (+0,76 contro +0,95) e le sibilanti (−1,48 contro
  −0,73), di più la banda 2-5 kHz (+0,15). Gamma: +3,28 dB al Ceiling di default (v0.4: +1,46), **+6,36 dB con Ceiling 12 dB**; Clarity
  arriva a +7,27, Neutron Exciter a +8,42, Fresh Air a +16,95.
- **Squilli dei tamburi**: invariati dalla v0.4 (il solo a togliere 2 dB di squillo; con Tonal Focus attacchi −0,03 dB).

## 3. Tabelle (generate da `v04_competitors.py report @v05`)

### Resonance control: at the catch of ZYGOTE SPECTRAIR's default (Depth 50 %)

#### all 22 voices: catch −0.73 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −1.81 | −1.81 | 0.24 | −2.05 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −1.58 | −1.58 | 0.20 | −2.67 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −3.18 | −3.18 | 1.77 | −0.82 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −1.82 | −1.14 | 0.35 | −1.43 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −1.08 | −0.67 | 0.20 | −1.16 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −1.08 | −0.67 | 0.20 | −1.69 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −1.28 | −0.97 | 0.46 | −2.09 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −1.36 | −1.30 | 0.97 | −1.05 | 21.3 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0), at its own catch −1.27 dB | −2.10 | −1.87 | 0.20 | −1.27 | 0.0 |

#### sung, straight: catch −0.51 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −1.36 | −1.36 | 0.13 | −2.18 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −1.45 | −1.45 | 0.12 | −2.80 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −1.42 | −1.42 | 1.27 | −0.85 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −1.14 | −0.76 | 0.28 | −1.29 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −2.00 | −1.23 | 0.28 | −0.84 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −2.00 | −1.23 | 0.28 | −1.14 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −0.88 | −0.74 | 0.37 | −2.16 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −0.90 | −0.90 | 0.69 | −0.96 | 21.3 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0), at its own catch −0.87 dB | −1.80 | −1.76 | 0.21 | −0.87 | 0.0 |

#### sung, vibrato: catch −0.51 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −1.01 | −1.01 | 0.14 | −2.35 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −0.94 | −0.94 | 0.10 | −2.93 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −1.19 | −1.19 | 1.07 | −0.89 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −0.84 | −0.73 | 0.22 | −1.41 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −0.99 | −0.53 | 0.23 | −0.80 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −0.99 | −0.53 | 0.23 | −1.21 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −0.71 | −0.64 | 0.35 | −2.26 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −0.74 | −0.74 | 0.56 | −0.99 | 21.3 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0), at its own catch −0.81 dB | −2.63 | −2.05 | 0.26 | −0.81 | 0.0 |

#### spoken: catch −0.95 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −2.81 | −2.81 | 0.42 | −1.80 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −2.37 | −2.37 | 0.39 | −2.52 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | — | — | — | −0.77 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −3.32 | −1.86 | 0.45 | −1.45 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −0.63 | −0.44 | 0.17 | −1.49 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −0.63 | −0.44 | 0.17 | −2.21 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −1.93 | −1.31 | 0.52 | −1.95 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −1.89 | −1.89 | 1.37 | −1.15 | 21.3 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0), at its own catch −1.70 dB | −2.29 | −2.09 | 0.18 | −1.70 | 0.0 |

#### read: catch −1.06 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −2.70 | −2.70 | 0.44 | −1.76 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −1.78 | −1.78 | 0.29 | −2.32 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | — | — | — | −0.74 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −2.60 | −1.43 | 0.43 | −1.67 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −0.50 | −0.37 | 0.09 | −1.71 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −0.50 | −0.37 | 0.09 | −2.47 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −2.07 | −1.18 | 0.55 | −1.91 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −2.54 | −2.14 | 1.46 | −1.09 | 21.3 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0), at its own catch −1.93 dB | −1.46 | −1.46 | 0.12 | −1.93 | 0.0 |

#### all 22 voices, at the catch of sonible smart:EQ 4, Universal, learned on the clip (1.1.0): −1.27 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) |
|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −3.02 | −3.02 | 0.57 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −2.63 | −2.63 | 0.45 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0) | −2.10 | −1.87 | 0.20 |
| oeksound soothe2, soft (1.1.2) | −4.67 | −3.04 | 1.02 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −2.04 | −1.31 | 0.43 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −2.22 | −1.75 | 0.78 |

Products not listed do not reach this catch.

#### all 22 voices, at the strongest catch of ZYGOTE SPECTRAIR with Deep Range (Depth 100 %): −1.69 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) |
|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −3.86 | −3.86 | 1.02 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −3.37 | −3.37 | 0.72 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −2.69 | −1.94 | 0.68 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −2.93 | −2.40 | 1.02 |

Products not listed do not reach this catch.

### De-essing, voiced frames and sibilants told apart by laryngograph or periodicity: at the reduction of ZYGOTE SPECTRAIR's De-Ess 50 % on the sibilants (−2.46 dB)

| Product (version) | voiced frames 5–11 kHz, energy (dB) | the same, mean of the frames (dB) | worst band below 4 kHz (dB) | strongest reduction in the sweep (dB) |
|---|---|---|---|---|
| FabFilter Pro-DS, Single Vocal, threshold -inf, Wide Band (1.3.1.0) | −1.08 | +0.03 | −0.20 | −6.48 |
| FabFilter Pro-DS, Single Vocal, threshold -inf, Split Band (1.3.1.0) | −1.08 | +0.03 | −0.16 | −5.98 |
| oeksound soothe2, soft, low cut 4.5 kHz (1.1.2) | −1.10 | −0.07 | −1.13 | −6.20 |
| ZYGOTE SPECTRAIR, De-Ess, Depth 1 % (0.5.0) | −1.21 | +0.04 | −0.01 | −3.96 |

### De-essing, frames told apart by the share of 4–11 kHz, the quantity SPECTRAIR's v0.5 detector decides on: favours it: at the reduction of ZYGOTE SPECTRAIR's De-Ess 50 % on the sibilants (−2.96 dB)

| Product (version) | vowels 5–11 kHz (dB) | worst band below 4 kHz (dB) | strongest reduction in the sweep (dB) |
|---|---|---|---|
| FabFilter Pro-DS, Single Vocal, threshold -inf, Wide Band (1.3.1.0) | −0.19 | −0.21 | −7.73 |
| FabFilter Pro-DS, Single Vocal, threshold -inf, Split Band (1.3.1.0) | −0.19 | −0.17 | −7.07 |
| oeksound soothe2, soft, low cut 4.5 kHz (1.1.2) | −1.40 | −1.83 | −5.65 |
| ZYGOTE SPECTRAIR, De-Ess, Depth 1 % (0.5.0) | −0.07 | −0.01 | −4.78 |

### Air, voiced frames and sibilants told apart by laryngograph or periodicity: side effects at the lift of ZYGOTE SPECTRAIR's Mid + High Air 50 % (+1.64 dB on voiced frames, 8–16 kHz), and per dB of lift over each sweep

| Product (version) | lift range in the sweep (dB) | at equal lift: harsh 2–5 kHz / sibilants / noise floor (dB) | per dB of lift: harsh / sibilants / noise floor |
|---|---|---|---|
| Ozone 12 Clarity (12.0.2) | +1.97 to +7.27 | outside the sweep | +0.28 / −0.65 / +1.13 |
| Slate Digital Fresh Air, Mid + High Air (1.1.7) | +6.31 to +16.95 | outside the sweep | +0.09 / −0.11 / +1.12 |
| Neutron 5 Exciter, band 1 drive (5.1.0) | +0.51 to +8.42 | −0.14 / +0.55 / +3.63 | +0.06 / −0.05 / +1.66 |
| Ozone 12 Exciter, band 1 (12.0.2) | −2.04 to +1.95 | +0.15 / −1.48 / +0.76 | — / — / — |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air (0.5.0) | +0.81 to +3.28 | 0.00 / −0.73 / +0.95 | 0.00 / −0.45 / +0.58 |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air, Ceiling 12 dB (0.5.0) | +1.64 to +6.36 | 0.00 / −0.73 / +0.95 | 0.00 / −0.46 / +0.59 |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air + Harmonic Density (0.5.0) | +0.85 to +3.57 | 0.00 / −0.76 / +0.89 | 0.00 / −0.48 / +0.53 |

### Air, frames told apart by the share of 4–11 kHz, as SPECTRAIR's v0.5 detector does: side effects at the lift of ZYGOTE SPECTRAIR's Mid + High Air 50 % (+1.86 dB on voiced frames, 8–16 kHz), and per dB of lift over each sweep

| Product (version) | lift range in the sweep (dB) | at equal lift: harsh 2–5 kHz / sibilants / noise floor (dB) | per dB of lift: harsh / sibilants / noise floor |
|---|---|---|---|
| Ozone 12 Clarity (12.0.2) | +2.21 to +7.98 | outside the sweep | +0.25 / −0.53 / +1.03 |
| Slate Digital Fresh Air, Mid + High Air (1.1.7) | +6.76 to +17.84 | outside the sweep | +0.09 / −0.12 / +1.06 |
| Neutron 5 Exciter, band 1 drive (5.1.0) | +0.51 to +9.04 | −0.01 / +0.45 / +3.89 | +0.10 / −0.06 / +1.55 |
| Ozone 12 Exciter, band 1 (12.0.2) | −2.08 to +1.85 | outside the sweep | — / — / — |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air (0.5.0) | +0.92 to +3.70 | 0.00 / −0.87 / +0.95 | 0.00 / −0.48 / +0.51 |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air, Ceiling 12 dB (0.5.0) | +1.86 to +7.07 | 0.00 / −0.87 / +0.95 | 0.00 / −0.49 / +0.53 |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air + Harmonic Density (0.5.0) | +0.95 to +3.96 | 0.00 / −0.92 / +0.91 | 0.00 / −0.51 / +0.47 |

### Drum rings: at a reduction of the ring of ZYGOTE SPECTRAIR's Depth 50 % (−2.05 dB)

| Product (version) | attacks (dB) | worst band of the loop without the ring (dB) | strongest reduction of the ring in the sweep (dB) |
|---|---|---|---|
| oeksound soothe2, soft (1.1.2) | — | — | −1.16 |
| ZYGOTE SPECTRAIR, Selectivity 80 % (0.5.0) | −0.36 | −2.57 | −3.24 |
| ZYGOTE SPECTRAIR, Selectivity 80 %, Tonal Focus 100 % (0.5.0) | −0.03 | −1.25 | −2.98 |
| oeksound spiff, cut (1.3.0) | — | — | 0.00 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | — | — | 0.00 |

### Drum rings: at a reduction of the ring of 1 dB, which oeksound soothe2 also reaches (−1.00 dB)

| Product (version) | attacks (dB) | worst band of the loop without the ring (dB) | strongest reduction of the ring in the sweep (dB) |
|---|---|---|---|
| oeksound soothe2, soft (1.1.2) | −0.49 | −1.21 | −1.16 |
| ZYGOTE SPECTRAIR, Selectivity 80 % (0.5.0) | — | — | −3.24 |
| ZYGOTE SPECTRAIR, Selectivity 80 %, Tonal Focus 100 % (0.5.0) | −0.01 | −0.66 | −2.98 |
| oeksound spiff, cut (1.3.0) | — | — | 0.00 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | — | — | 0.00 |

## 4. Che cosa si può affermare

Con versione, materiale e metrica, per esempio: *"Su 22 voci con una risonanza aggiunta di +10 dB, allo stesso volume e alla stessa
presa (−0,73 dB), ZYGOTE SPECTRAIR 0.5.0 (Balanced, default) ha cambiato la registrazione pulita meno di soothe2 1.1.2, Ozone 12.0.2
Stabilizer, Pro-Q 4.1.1 e Neutron 5.1.0 Sculptor"*; *"a pari riduzione delle sibilanti ha cambiato la zona sotto i 4 kHz meno di
Pro-DS 1.3.1"*; *"per dB di lift d'aria ha alzato il fondo di rumore meno di Clarity, Fresh Air e Neutron Exciter"* - sempre insieme al
limite sul canto dritto e alla riduzione massima. **Non** si può affermare che tocchi le vocali meno di Pro-DS, che batta smart:EQ 4,
che "suoni meglio" né che batta "tutta la concorrenza": mancano un ascolto, altri materiali, altri prodotti (soothe3, Gullfoss, TDR
Nova) e le versioni più recenti di soothe2, spiff e smart:EQ 4.

## 5. Limiti

- Nessuna prova d'ascolto (pagina pronta: `Research/Experiments/v04_listening.py`).
- Risonanze aggiunte con un filtro, voci di due dataset registrati in studio; un solo valore per prodotto e quantità.
- Le stesse 22 voci hanno mostrato, nella gara della v0.4, i punti deboli su cui la v0.5 ha lavorato. Nessuna costante è stata scelta
  su di loro (solo sulle persone dev), ma non sono più materiale mai visto.
- L'aria della v0.5 è stata disegnata conoscendo questa misura (lift in 8-16 kHz, "asprezza" in 2-5 kHz): altri prodotti possono
  mirare apposta ad altre bande, e quei numeri descrivono questa misura, non la qualità.
- Etichette: i frame sonori comprendono le consonanti sonore (/z/), che un de-esser riduce a ragione; per questo l'energia sui frame
  sonori scende di circa 1 dB con tutti i prodotti. Due dei dieci clip parlati non hanno abbastanza sibilanti con la regola nuova.
- smart:EQ 4 impara sul clip stesso con il profilo Universal; con altri profili o più tempo il risultato può cambiare.
- Tutto offline (salvo l'apprendimento di smart:EQ 4).

## 6. Riproduzione

```
python Research/Experiments/v04_competitors.py labels                                  (taratura delle etichette sul laringografo)
SPECTRAIR_BENCH_TAG=@v05 python Research/Experiments/v04_competitors.py run resonance spectrair spectrair_deep
python Research/Experiments/v04_competitors.py run resonance smarteq4 --parallel 2     (16 s in tempo reale per clip)
SPECTRAIR_BENCH_TAG=@v05 python Research/Experiments/v04_competitors.py run deess spectrair
python Research/Experiments/v04_competitors.py run deess prods prods_split soothe2
SPECTRAIR_BENCH_TAG=@v05 python Research/Experiments/v04_competitors.py run air spectrair spectrair_harmonics spectrair_ceiling12
python Research/Experiments/v04_competitors.py run air clarity freshair neutron_exciter ozone_exciter
SPECTRAIR_BENCH_TAG=@v05 python Research/Experiments/v04_competitors.py run rings spectrair spectrair_tonal
python Research/Experiments/v04_competitors.py report @v05
python Research/Experiments/v05_song_singing.py                                         (canto con il profilo del brano)
```
Dati grezzi: `Research/Reports/v0.4_raw/competitors/` (file `*@v05.json` per questa versione; le chiavi `_blind` sono le etichette
indipendenti).

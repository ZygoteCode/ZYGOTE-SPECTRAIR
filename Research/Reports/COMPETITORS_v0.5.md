# Confronto con altri prodotti (v0.5, 22/12/2026)

> **Che cosa è e che cosa non è.** Misure tecniche fatte da chi sviluppa ZYGOTE SPECTRAIR, sul materiale e con le metriche
> descritte qui, su una sola macchina. Non è una prova d'ascolto e non dice quale prodotto *suoni* meglio. Ogni numero è
> riproducibile con gli script indicati in fondo. I nomi dei prodotti sono marchi dei rispettivi titolari, citati solo per
> identificare ciò che è stato misurato; nessuna affiliazione né approvazione. Metodo, prodotti e licenze come nel
> [confronto della v0.4](COMPETITORS_v0.4.md): qui cambia ZYGOTE SPECTRAIR (0.5.0, Algorithm v0.5) e si aggiunge sonible
> smart:EQ 4, ora misurato.

## 1. Che cosa è cambiato rispetto alla v0.4

- **ZYGOTE SPECTRAIR 0.5.0** al posto della 0.4.0, con i default delle istanze nuove (Algorithm v0.5), più due configurazioni:
  *Deep Range* acceso (risonanze) e *Ceiling 12 dB* (aria).
- **sonible smart:EQ 4 1.1.0** misurato: il banco ha ora una fase in tempo reale (audio al ritmo reale su un thread, coda dei
  messaggi in funzione, editor aperto fuori schermo). Profilo Universal, 16 s di apprendimento sul clip stesso, poi la curva
  imparata è resa offline. Non espone all'host un controllo di quantità: un solo punto, alla sua presa.
- Gli altri prodotti e le loro misure sono quelli della v0.4 (stesse versioni, stessi file).

## 2. In breve

- **Risonanze sulle voci, tutte e 22**: a pari presa (−0,73 dB) SPECTRAIR 0.5.0 è il migliore dei prodotti misurati su tutte e tre
  le misure: voce pulita −1,08 dB (v0.4: −1,15; gli altri da −1,28 a −3,17), 200-3000 Hz −0,67 (−0,97 … −3,17), flutter 0,20
  (Pro-Q 4 con tilt 0,20). smart:EQ 4, alla sua presa di −1,27 dB, tocca la voce pulita di −2,10 dB.
- **Parlato e letto**: distacco netto (parlato −0,63 contro −1,89 … −3,31; letto −0,50 contro −1,78 … −2,70).
- **Canto**: col vibrato SPECTRAIR è a metà (−0,99 contro −0,71 … −1,19); sulle note dritte resta dietro (−2,00 contro −0,88 di
  Stabilizer, −1,14 di soothe2; nella zona 200-3000 Hz −1,23 contro −0,74). Il danno che resta sta soprattutto a 7-11 kHz, dove le
  registrazioni di VocalSet hanno gobbe della loro catena di registrazione che anche i loro frame rumorosi (respiri, consonanti)
  mostrano: su una di esse, +4,4 dB a 7 kHz e +10 dB a 11 kHz, mentre alla formante del cantante (2,86 kHz) nessuna gobba (−7 dB).
  Sono risonanze vere, e il motore le taglia di proposito; la misura le conta come danno.
- **Riduzione massima**: con Deep Range −1,69 dB su tutte le voci (v0.4: −1,14), −2,47 sul letto (Stabilizer −1,91, Pro-Q 4 con
  tilt −2,32), −2,20 sul parlato. Su tutte le voci Stabilizer (−2,09) e Pro-Q 4 (−2,67) arrivano più a fondo.
- **De-ess**: a pari riduzione delle sibilanti (−2,96 dB) SPECTRAIR tocca le vocali di −0,07 dB e la zona sotto 4 kHz di −0,01,
  contro −0,19 / −0,21 di Pro-DS: **meno su entrambe**. Pro-DS arriva più a fondo (−7,73 contro −4,78 dB).
- **Aria**: per dB di lift SPECTRAIR alza meno di tutti la banda 2-5 kHz (0,00) e il fondo di rumore (+0,51 contro +1,03 … +1,55);
  sulle sibilanti è secondo a Clarity (−0,48 contro −0,53). Gamma: +3,7 dB al Ceiling di default, **+7,07 dB con Ceiling 12 dB**
  (Clarity +7,98 al massimo, Fresh Air +17,8): a quel lift banda 2-5 kHz −0,02 dB e rumore +3,67 dB, dove Clarity a +7,98 dB alza
  2-5 kHz di +1,98 e il rumore di +8,25.
- **Squilli dei tamburi**: invariati dalla v0.4 (il solo a togliere 2 dB di squillo; con Tonal Focus attacchi −0,03 dB).

## 3. Tabelle (generate da `v04_competitors.py report @v05`)

### Resonance control: at the catch of ZYGOTE SPECTRAIR's default (Depth 50 %)

#### all 22 voices: catch −0.73 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −1.80 | −1.80 | 0.24 | −2.05 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −1.58 | −1.58 | 0.20 | −2.67 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −3.17 | −3.17 | 1.76 | −0.82 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −1.81 | −1.13 | 0.35 | −1.43 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −1.08 | −0.67 | 0.20 | −1.16 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −1.08 | −0.67 | 0.20 | −1.69 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −1.28 | −0.97 | 0.46 | −2.09 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −1.36 | −1.30 | 0.97 | −1.05 | 21.3 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0), at its own catch −1.27 dB | −2.10 | −1.87 | 0.20 | −1.27 | 0.0 |

#### sung, straight: catch −0.51 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −1.36 | −1.36 | 0.13 | −2.18 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −1.44 | −1.44 | 0.12 | −2.80 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −1.42 | −1.42 | 1.27 | −0.85 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −1.14 | −0.76 | 0.28 | −1.29 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −2.00 | −1.23 | 0.28 | −0.84 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −2.00 | −1.23 | 0.28 | −1.14 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −0.88 | −0.74 | 0.37 | −2.16 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −0.90 | −0.90 | 0.69 | −0.96 | 21.3 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0), at its own catch −0.87 dB | −1.80 | −1.76 | 0.21 | −0.87 | 0.0 |

#### sung, vibrato: catch −0.50 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −1.01 | −1.01 | 0.14 | −2.35 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −0.94 | −0.94 | 0.09 | −2.93 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −1.19 | −1.19 | 1.06 | −0.89 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −0.83 | −0.73 | 0.22 | −1.41 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −0.99 | −0.53 | 0.23 | −0.80 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −0.99 | −0.53 | 0.23 | −1.21 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −0.71 | −0.63 | 0.35 | −2.26 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −0.73 | −0.73 | 0.56 | −0.99 | 21.3 |
| sonible smart:EQ 4, Universal, learned on the clip (1.1.0), at its own catch −0.81 dB | −2.63 | −2.05 | 0.26 | −0.81 | 0.0 |

#### spoken: catch −0.95 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −2.81 | −2.81 | 0.42 | −1.80 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −2.37 | −2.37 | 0.39 | −2.52 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | — | — | — | −0.77 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −3.31 | −1.85 | 0.45 | −1.45 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.5.0) | −0.63 | −0.44 | 0.17 | −1.49 | 44.1 |
| ZYGOTE SPECTRAIR, Balanced, Deep Range (0.5.0) | −0.63 | −0.44 | 0.17 | −2.20 | 44.1 |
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

### De-essing: at the reduction of ZYGOTE SPECTRAIR's De-Ess 50 % on the sibilants (−2.96 dB)

| Product (version) | vowels 5–11 kHz (dB) | worst band below 4 kHz (dB) | strongest reduction in the sweep (dB) |
|---|---|---|---|
| FabFilter Pro-DS, Single Vocal, threshold -inf (1.3.1.0) | −0.19 | −0.21 | −7.73 |
| oeksound soothe2, soft, low cut 4.5 kHz (1.1.2) | −1.40 | −1.83 | −5.65 |
| ZYGOTE SPECTRAIR, De-Ess, Depth 1 % (0.5.0) | −0.07 | −0.01 | −4.78 |

### Air: side effects at the lift of ZYGOTE SPECTRAIR's Mid + High Air 50 % (+1.86 dB on vowels, 8–16 kHz), and per dB of lift over each sweep

| Product (version) | lift range in the sweep (dB) | at equal lift: harsh 2–5 kHz / sibilants / noise floor (dB) | per dB of lift: harsh / sibilants / noise floor |
|---|---|---|---|
| Ozone 12 Clarity (12.0.2) | +2.21 to +7.98 | outside the sweep | +0.25 / −0.53 / +1.03 |
| Slate Digital Fresh Air, Mid + High Air (1.1.7) | +6.76 to +17.84 | outside the sweep | +0.09 / −0.12 / +1.06 |
| Neutron 5 Exciter, band 1 drive (5.1.0) | +0.51 to +9.04 | −0.01 / +0.45 / +3.89 | +0.10 / −0.06 / +1.55 |
| Ozone 12 Exciter, band 1 (12.0.2) | −2.08 to +1.85 | outside the sweep | — / — / — |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air (0.5.0) | +0.92 to +3.70 | −0.00 / −0.87 / +0.95 | −0.00 / −0.48 / +0.51 |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air, Ceiling 12 dB (0.5.0) | +1.86 to +7.07 | −0.00 / −0.87 / +0.95 | −0.00 / −0.49 / +0.53 |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air + Harmonic Density (0.5.0) | +0.95 to +3.96 | +0.00 / −0.92 / +0.91 | +0.00 / −0.51 / +0.47 |

### Drum rings: at a reduction of the ring of ZYGOTE SPECTRAIR's Depth 50 % (−2.05 dB)

| Product (version) | attacks (dB) | worst band of the loop without the ring (dB) | strongest reduction of the ring in the sweep (dB) |
|---|---|---|---|
| oeksound soothe2, soft (1.1.2) | — | — | −1.16 |
| ZYGOTE SPECTRAIR, Selectivity 80 % (0.5.0) | −0.36 | −2.57 | −3.24 |
| ZYGOTE SPECTRAIR, Selectivity 80 %, Tonal Focus 100 % (0.5.0) | −0.03 | −1.25 | −2.98 |
| oeksound spiff, cut (1.3.0) | — | — | −0.00 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | — | — | −0.00 |

### Drum rings: at a reduction of the ring of 1 dB, which oeksound soothe2 also reaches (−1.00 dB)

| Product (version) | attacks (dB) | worst band of the loop without the ring (dB) | strongest reduction of the ring in the sweep (dB) |
|---|---|---|---|
| oeksound soothe2, soft (1.1.2) | −0.49 | −1.21 | −1.16 |
| ZYGOTE SPECTRAIR, Selectivity 80 % (0.5.0) | — | — | −3.24 |
| ZYGOTE SPECTRAIR, Selectivity 80 %, Tonal Focus 100 % (0.5.0) | −0.01 | −0.66 | −2.98 |
| oeksound spiff, cut (1.3.0) | — | — | −0.00 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | — | — | −0.00 |

## 4. Che cosa si può affermare

Con versione, materiale e metrica, per esempio: *"Su 22 voci con una risonanza aggiunta di +10 dB, allo stesso volume e alla stessa
presa, ZYGOTE SPECTRAIR 0.5.0 (Balanced, default) ha cambiato la registrazione pulita meno di soothe2 1.1.2, Ozone 12.0.2
Stabilizer, Pro-Q 4.1.1, Neutron 5.1.0 Sculptor e smart:EQ 4 1.1.0"*; *"a pari riduzione delle sibilanti ha toccato le vocali meno
di Pro-DS 1.3.1 (−0,07 contro −0,19 dB)"*; *"per dB di lift d'aria ha alzato il fondo di rumore meno di Clarity, Fresh Air e Neutron
Exciter"* - sempre insieme al limite sul canto dritto e alla riduzione massima. Non si può affermare che "suoni meglio" né che batta
"tutta la concorrenza": mancano un ascolto, altri materiali, altri prodotti (soothe3, Gullfoss, TDR Nova) e le versioni più recenti
di soothe2, spiff e smart:EQ 4.

## 5. Limiti

- Nessuna prova d'ascolto (pagina pronta: `Research/Experiments/v04_listening.py`).
- Risonanze aggiunte con un filtro, voci di due dataset registrati in studio; un solo valore per prodotto e quantità.
- smart:EQ 4 impara sul clip stesso con il profilo Universal; con altri profili o più tempo il risultato può cambiare.
- Tutto offline (salvo l'apprendimento di smart:EQ 4).

## 6. Riproduzione

```
SPECTRAIR_BENCH_TAG=@v05 python Research/Experiments/v04_competitors.py run resonance spectrair spectrair_deep
python Research/Experiments/v04_competitors.py run resonance smarteq4 --parallel 2     (16 s in tempo reale per clip)
SPECTRAIR_BENCH_TAG=@v05 python Research/Experiments/v04_competitors.py run deess spectrair
SPECTRAIR_BENCH_TAG=@v05 python Research/Experiments/v04_competitors.py run air spectrair spectrair_harmonics spectrair_ceiling12
SPECTRAIR_BENCH_TAG=@v05 python Research/Experiments/v04_competitors.py run rings spectrair spectrair_tonal
python Research/Experiments/v04_competitors.py report @v05
```
Dati grezzi: `Research/Reports/v0.4_raw/competitors/` (file `*@v05.json` per questa versione).

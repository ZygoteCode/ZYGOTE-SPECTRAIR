# Confronto con altri prodotti (v0.4, 22/12/2026)

> **Che cosa è e che cosa non è.** Misure tecniche fatte da chi sviluppa ZYGOTE SPECTRAIR, sul materiale e con le metriche
> descritte qui, su una sola macchina. Non è una prova d'ascolto e non dice quale prodotto *suoni* meglio. Ogni numero è
> riproducibile con gli script indicati in fondo; ogni affermazione comparativa del README rimanda a questa pagina, con le
> versioni dei prodotti. I nomi dei prodotti sono marchi dei rispettivi titolari, citati solo per identificare ciò che è stato
> misurato; nessuna affiliazione né approvazione.

## 1. Prodotti e versioni

Plug-in VST3 installati con licenza sulla macchina di sviluppo; versioni lette dal plug-in stesso. Le licenze vietano o
limitano altri usi: FabFilter vieta l'elaborazione automatica su server (le prove girano solo qui, mai in CI) e l'uso per
addestrare intelligenza artificiale, Slate quello per creare, addestrare o provare modelli: **nessuna uscita di altri prodotti
entra nei dati del rilevatore addestrato** di SPECTRAIR.

| Prodotto | Versione | Configurazione | Che cosa si varia |
|---|---|---|---|
| ZYGOTE SPECTRAIR | 0.4.0 | Balanced, default (Hybrid, Learned voice acceso) | Depth 25–100 % |
| oeksound soothe2 | 1.1.2 (l'ultima è la 1.3.3) | soft, default | depth −6…+14 |
| oeksound spiff | 1.3.0 (l'ultima è la 1.4.4) | cut | cut depth 2–10 |
| iZotope Ozone 12 Stabilizer | 12.0.2 | modo 1 (Cut) e modo 0 (Shape), da uno stato salvato | Amount 25–100 |
| iZotope Ozone 12 Clarity | 12.0.2 | default | Amount 25–100 |
| iZotope Ozone 12 Exciter | 12.0.2 | banda 1 | Amount 25–100 |
| iZotope Neutron 5 Sculptor | 5.1.0 | Vocals (canto) o Dialogue (parlato, letto) | Amount 25–100 |
| iZotope Neutron 5 Exciter | 5.1.0 | banda 1 | Drive 25–100 |
| FabFilter Pro-Q 4 | 4.1.1 | una banda larga a dinamica spettrale (1,5–2 kHz, Q 0,1–0,15, Auto), con e senza spectral tilt | range −3…−18 dB |
| FabFilter Pro-DS | 1.3.1 | Single Vocal, soglia al minimo | Range 2–12 dB |
| Slate Digital Fresh Air | 1.1.7 | Mid Air e High Air insieme | 25–100 % |
| sonible smart:EQ 4 | 1.1.0 (l'ultima è la 1.2.0) | — | **non misurato**: l'apprendimento non parte in un host offline |

soothe2 1.1.2 ha una distorsione documentata alle basse frequenze con riduzioni forti, corretta nella 1.1.3; spiff 1.3.0
precede la correzione della latenza riportata (1.3.3): le uscite sono riallineate comunque per correlazione.
Pro-Q 4 è un equalizzatore: la configurazione a una banda larga a dinamica spettrale è una scelta nostra per avvicinarlo al
compito, non un suo preset.

## 2. Metodo

- **Host**: `spectrair_bench_host` (Tools/BenchHost), lo stesso per tutti, SPECTRAIR compreso: 48 kHz, blocchi di 512, flag
  offline, uscita riallineata con la latenza riportata e controllata per correlazione.
- **Materiale**: le 22 voci mai usate per tarare (sei cantanti di VocalSet, CC BY 4.0, in tre stili, e quattro lettori di
  PTDB-TUG, ODbL 1.0; copie locali, mai distribuite), 16 s ciascuna, misurate dal 6° secondo; loop di batteria e materiale
  sintetico generati dagli script.
- **Risonanze**: a ogni voce si aggiunge una risonanza di +10 dB, Q 12, a 400, 700, 1500, 3000 o 6000 Hz. *Presa* = cambiamento
  alla risonanza **meno** quello della voce intatta nella stessa banda (tagliare la voce pulita lì non è un merito), media sulle
  cinque frequenze; *danno* = banda ERB più toccata della voce intatta (150 Hz–16 kHz); *200–3000 Hz* = lo stesso in quella zona;
  *flutter* = deviazione standard nel tempo del cambiamento di ogni banda (0 per un EQ fisso).
- **Stesso volume**: ogni uscita portata alla loudness integrata del suo ingresso (BS.1770, pesatura K) prima di misurare.
- **Stessa riduzione**: ogni prodotto è misurato lungo il proprio controllo di quantità; i suoi valori sono interpolati
  linearmente al punto in cui raggiunge la presa di SPECTRAIR al default (o la riduzione indicata). "—" = fuori da ciò che il
  prodotto raggiunge nel suo intervallo.
- **De-ess**: riduzione di 5–11 kHz sulle fricative contro il cambiamento di 5–11 kHz sulle vocali e la banda più toccata sotto 4
  kHz (dieci voci parlate e lette).
- **Aria**: lift di 8–16 kHz sulle vocali; effetti collaterali: banda aspra 2–5 kHz sulle vocali, sibilanti (5–11 kHz sulle
  fricative meno sulle vocali: negativo = le sibilanti salgono meno), fondo di rumore (6–16 kHz nelle pause).
- **Squilli**: squillo aggiunto (1,2 kHz, Q 30, +14 dB) misurato 60–250 ms dopo ogni colpo, meno il loop senza squillo; attacchi:
  picco 0–15 ms di ogni colpo.

## 3. In breve

- **Risonanze sulle voci, tutte e 22**: a pari presa (−0,71 dB) SPECTRAIR 0.4.0 tocca la voce pulita meno degli altri prodotti
  misurati: −1,15 dB contro −1,24 (Stabilizer, modo 1) … −3,05 (Sculptor); fra 200 e 3000 Hz −0,76 contro −0,94 … −3,05. Il
  flutter (0,24) è fra i più bassi; Pro-Q 4 ne ha meno (0,19–0,23).
- **Per tipo di voce**: su parlato e letto la differenza è netta (parlato −0,72 dB contro −1,85 … −3,19; letto −0,50 contro
  −1,79 … −2,71). **Sul canto no**: sulle note tenute (cantato dritto) SPECTRAIR tocca la voce pulita più di tutti (−2,11 dB
  contro −0,75 di Stabilizer, −0,89 di soothe2, −1,16 di Sculptor) e prende meno (−0,43 dB al default); col vibrato è a metà
  (−1,04 contro −0,73 … −1,23). È il limite principale della versione.
- **Riduzione massima**: a Depth 100 % SPECTRAIR toglie −1,14 dB di una risonanza aggiunta di +10 dB; Stabilizer arriva a −2,09,
  Pro-Q 4 a −2,67, soothe2 a −1,43.
- **De-ess**: a pari riduzione delle sibilanti (−2,64 dB) Pro-DS tocca meno le vocali (−0,17 contro −0,33 dB), SPECTRAIR meno
  la zona sotto 4 kHz (−0,06 contro −0,19). Pro-DS arriva più a fondo (−7,7 contro −4,75 dB).
- **Aria**: SPECTRAIR solleva poco (al massimo +1,5 dB, +2,1 con Harmonic Density, su queste voci già brillanti) contro +8 di
  Clarity e +18 di Fresh Air. Per dB di lift alza il fondo di rumore meno di Clarity, Fresh Air e Neutron Exciter (+0,80, +0,55
  con le armoniche, contro +1,03 … +1,55) ma la banda 2–5 kHz di più (+0,57 contro +0,09 … +0,25: il Mid Air è centrato a 5 kHz).
  A pari lift (+0,73 dB) Ozone 12 Exciter alza meno rumore, sibilanti e banda aspra di SPECTRAIR.
- **Squilli dei tamburi**: SPECTRAIR è il solo dei prodotti misurati che arriva a −2 dB sullo squillo; con Tonal Focus 100 % lo
  fa lasciando gli attacchi a −0,03 dB. A −1 dB (dove arriva anche soothe2) gli attacchi si muovono di −0,01 contro −0,49 dB.
  spiff e Stabilizer, in queste configurazioni, non toccano lo squillo.
- **Latenza** (48 kHz): SPECTRAIR Balanced 44 ms (Low Latency 6 ms, Zero Latency 0 ms, non in questa prova), Stabilizer e
  Sculptor 21 ms, soothe2 43 ms, Pro-Q 4 con dinamica spettrale 107 ms.

## 4. Tabelle (generate da `v04_competitors.py report`)

### Resonance control: at the catch of ZYGOTE SPECTRAIR's default (Depth 50 %)

#### all 22 voices: catch −0.71 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −1.75 | −1.75 | 0.23 | −2.05 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −1.54 | −1.54 | 0.19 | −2.67 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −3.05 | −3.05 | 1.73 | −0.82 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −1.74 | −1.09 | 0.33 | −1.43 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.4.0) | −1.15 | −0.76 | 0.24 | −1.14 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −1.24 | −0.94 | 0.44 | −2.09 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −1.31 | −1.26 | 0.94 | −1.05 | 21.3 |

#### sung, straight: catch −0.43 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | — | — | — | −2.18 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | — | — | — | −2.80 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −1.16 | −1.16 | 1.11 | −0.85 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −0.89 | −0.62 | 0.21 | −1.29 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.4.0) | −2.11 | −1.54 | 0.34 | −0.75 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −0.75 | −0.62 | 0.32 | −2.16 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −0.75 | −0.75 | 0.60 | −0.96 | 21.3 |

#### sung, vibrato: catch −0.52 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −1.03 | −1.03 | 0.15 | −2.35 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −0.96 | −0.96 | 0.10 | −2.93 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | −1.23 | −1.23 | 1.09 | −0.89 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −0.87 | −0.76 | 0.23 | −1.41 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.4.0) | −1.04 | −0.56 | 0.26 | −0.81 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −0.73 | −0.65 | 0.36 | −2.26 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −0.76 | −0.76 | 0.57 | −0.99 | 21.3 |

#### spoken: catch −0.93 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −2.75 | −2.75 | 0.41 | −1.80 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −2.33 | −2.33 | 0.37 | −2.52 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | — | — | — | −0.77 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −3.19 | −1.75 | 0.42 | −1.45 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.4.0) | −0.72 | −0.44 | 0.21 | −1.46 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −1.89 | −1.29 | 0.51 | −1.95 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −1.85 | −1.85 | 1.35 | −1.15 | 21.3 |

#### read: catch −1.06 dB

| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |
|---|---|---|---|---|---|
| FabFilter Pro-Q 4, spectral dynamics (4.1.1.0) | −2.71 | −2.71 | 0.44 | −1.76 | 106.7 |
| FabFilter Pro-Q 4, spectral dynamics with spectral tilt (4.1.1.0) | −1.79 | −1.79 | 0.30 | −2.32 | 106.7 |
| Neutron 5 Sculptor, Vocals/Dialogue (5.1.0) | — | — | — | −0.74 | 21.3 |
| oeksound soothe2, soft (1.1.2) | −2.62 | −1.44 | 0.43 | −1.67 | 42.7 |
| ZYGOTE SPECTRAIR, Balanced (0.4.0) | −0.50 | −0.36 | 0.10 | −1.72 | 44.1 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | −2.08 | −1.18 | 0.55 | −1.91 | 21.3 |
| Ozone 12 Stabilizer, mode 0 (12.0.2) | −2.56 | −2.15 | 1.47 | −1.09 | 21.3 |

### De-essing: at the reduction of ZYGOTE SPECTRAIR's De-Ess 50 % on the sibilants (−2.64 dB)

| Product (version) | vowels 5–11 kHz (dB) | worst band below 4 kHz (dB) | strongest reduction in the sweep (dB) |
|---|---|---|---|
| FabFilter Pro-DS, Single Vocal, threshold -inf (1.3.1.0) | −0.17 | −0.19 | −7.73 |
| oeksound soothe2, soft, low cut 4.5 kHz (1.1.2) | −1.15 | −1.59 | −5.65 |
| ZYGOTE SPECTRAIR, De-Ess, Depth 1 % (0.4.0) | −0.33 | −0.06 | −4.75 |

### Air: side effects at the lift of ZYGOTE SPECTRAIR's Mid + High Air 50 % (+0.73 dB on vowels, 8–16 kHz), and per dB of lift over each sweep

| Product (version) | lift range in the sweep (dB) | at equal lift: harsh 2–5 kHz / sibilants / noise floor (dB) | per dB of lift: harsh / sibilants / noise floor |
|---|---|---|---|
| Ozone 12 Clarity (12.0.2) | +2.21 to +7.98 | outside the sweep | +0.25 / −0.53 / +1.03 |
| Slate Digital Fresh Air, Mid + High Air (1.1.7) | +6.76 to +17.84 | outside the sweep | +0.09 / −0.12 / +1.06 |
| Neutron 5 Exciter, band 1 drive (5.1.0) | +0.51 to +9.04 | −0.07 / +0.54 / +2.13 | +0.10 / −0.06 / +1.55 |
| Ozone 12 Exciter, band 1 (12.0.2) | −2.08 to +1.85 | +0.09 / −1.22 / +0.02 | — / — / — |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air (0.4.0) | +0.37 to +1.47 | +0.42 / −0.20 / +0.57 | +0.57 / −0.27 / +0.80 |
| ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air + Harmonic Density (0.4.0) | +0.40 to +2.10 | +0.35 / −0.28 / +0.47 | +0.40 / −0.46 / +0.55 |

### Drum rings: at a reduction of the ring of ZYGOTE SPECTRAIR's Depth 50 % (−2.05 dB)

| Product (version) | attacks (dB) | worst band of the loop without the ring (dB) | strongest reduction of the ring in the sweep (dB) |
|---|---|---|---|
| oeksound soothe2, soft (1.1.2) | — | — | −1.16 |
| ZYGOTE SPECTRAIR, Selectivity 80 % (0.4.0) | −0.36 | −2.57 | −3.24 |
| ZYGOTE SPECTRAIR, Selectivity 80 %, Tonal Focus 100 % (0.4.0) | −0.03 | −1.25 | −2.98 |
| oeksound spiff, cut (1.3.0) | — | — | −0.00 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | — | — | −0.00 |

### Drum rings: at a reduction of the ring of 1 dB, which oeksound soothe2 also reaches (−1.00 dB)

| Product (version) | attacks (dB) | worst band of the loop without the ring (dB) | strongest reduction of the ring in the sweep (dB) |
|---|---|---|---|
| oeksound soothe2, soft (1.1.2) | −0.49 | −1.21 | −1.16 |
| ZYGOTE SPECTRAIR, Selectivity 80 % (0.4.0) | — | — | −3.24 |
| ZYGOTE SPECTRAIR, Selectivity 80 %, Tonal Focus 100 % (0.4.0) | −0.01 | −0.66 | −2.98 |
| oeksound spiff, cut (1.3.0) | — | — | −0.00 |
| Ozone 12 Stabilizer, mode 1 (12.0.2) | — | — | −0.00 |

## 5. Che cosa si può affermare

Solo con versione, materiale e metrica, per esempio: *"Su 22 voci con una risonanza aggiunta di +10 dB, allo stesso volume e
alla stessa presa, ZYGOTE SPECTRAIR 0.4.0 (Balanced, default) ha cambiato la registrazione pulita meno di soothe2 1.1.2,
Ozone 12.0.2 Stabilizer, Pro-Q 4.1.1 e Neutron 5.1.0 Sculptor (banda peggiore −1,15 dB contro −1,24…−3,05)"*, sempre insieme al
limite sul canto. Non si può affermare che "suoni meglio", né che batta "tutta la concorrenza": mancano un ascolto, altri
materiali, altri prodotti (soothe3, Gullfoss, TDR Nova, smart:EQ 4 misurato) e le versioni più recenti di soothe2 e spiff.

## 6. Limiti

- Nessuna prova d'ascolto: la pagina per farne una alla cieca è `Research/Experiments/v04_listening.py` (MUSHRA, ITU-R
  BS.1534-3, riferimento nascosto e due ancore; resta sul computer locale perché usa i dataset).
- Risonanze aggiunte con un filtro (+10 dB, Q 12), non risonanze naturali di stanza o microfono.
- Un solo valore per prodotto e quantità; impostazioni diverse dalla quantità lasciate al default del prodotto.
- Tutto offline: il comportamento in tempo reale (automazioni, cambi di preset, blocchi piccoli) non è confrontato.

## 7. Riproduzione

```
SPECTRAIR_VOCALSET=… SPECTRAIR_PTDB=…   (copie locali dei dataset)
python Research/Experiments/v04_competitors.py material
SPECTRAIR_BENCH_TAG=@v04 python Research/Experiments/v04_competitors.py run resonance spectrair
python Research/Experiments/v04_competitors.py run resonance soothe2 stabilizer_cut …
python Research/Experiments/v04_competitors.py report
```
Dati grezzi (un file per prodotto, con versione e parametri come il plug-in li mostra): `Research/Reports/v0.4_raw/competitors/`.

# Validazione della v0.3 (21/12/2026)

Confronti con la v0.2.0 (renderer costruito dal tag). Materiale sintetico generato dagli script; voci: VocalSet (CC BY 4.0) e
PTDB-TUG (ODbL 1.0), copie locali, mai distribuite; *mai usate* = persone mai usate per tarare. Decibel di cambiamento, negativi
= tolto. Script: `Research/Experiments/v03_*.py`; dati grezzi: `Research/Reports/v0.3_raw/`.

## In breve

- **Zero Latency**: una nota dopo una pausa, risonanza nota a 3 kHz, nei primi 10 ms -0,17 → -1,78 dB (a regime -3,55). Quota del taglio persa rispetto a Balanced su voci mai usate 7,5–12,3 % → 5,1–8,1 %. Sulle voci la presa sale del 4–40 %, il danno di 0,02–0,21 dB nella banda peggiore (al più 0,08 dB fra 200 e 3000 Hz).
- **Riferimento** al 100 %: distanza dal bilanciamento dello stesso brano con un EQ noto 1,78–1,80 → 0,49–0,87 dB; di un altro brano 1,61–2,58 → 1,16–1,52 dB.
- **LEARN, proposta leggera**, dev / sung, straight (6): presa -0,53 → -0,61 dB, danno -1,62 (-0,76) → -2,37 (-0,66) dB (tra parentesi 200–3000 Hz).
- **LEARN, proposta leggera**, dev / read (4): presa -0,64 → -1,41 dB, danno -0,30 (-0,18) → -0,53 (-0,24) dB (tra parentesi 200–3000 Hz).
- **LEARN, proposta leggera**, held / sung, straight (6): presa -0,35 → -0,42 dB, danno -2,96 (-1,11) → -4,37 (-0,90) dB (tra parentesi 200–3000 Hz).
- **LEARN, proposta leggera**, held / read (4): presa -0,65 → -1,54 dB, danno -0,25 (-0,24) → -1,18 (-0,94) dB (tra parentesi 200–3000 Hz).

## 1. Zero Latency

**Note dopo una pausa di 1,2 s** (risonanza fissa di +12 dB, pizzicate di altezza diversa, Depth 80 %): cambiamento alla risonanza nei primi istanti della nota.

| Risonanza | Versione | 0–10 ms | 10–30 ms | 30–60 ms | a regime |
|---|---|---|---|---|---|
| 600 Hz | v0.2.0 | 0,00 | -0,02 | -0,49 | -1,36 |
| 600 Hz | v0.3 | -0,26 | -0,33 | -0,72 | -1,36 |
| 1200 Hz | v0.2.0 | -0,00 | -0,08 | -1,14 | -2,34 |
| 1200 Hz | v0.3 | -0,72 | -0,95 | -2,10 | -2,51 |
| 3000 Hz | v0.2.0 | -0,17 | -0,58 | -2,47 | -3,54 |
| 3000 Hz | v0.3 | -1,78 | -2,28 | -3,15 | -3,55 |
| 6000 Hz | v0.2.0 | -0,22 | -1,09 | -3,34 | -4,30 |
| 6000 Hz | v0.3 | -2,48 | -3,21 | -4,22 | -4,35 |

**Quota del taglio persa rispetto a Balanced** (voci mai usate, risonanza aggiunta di +10 dB a 700, 1500, 3000 o 6000 Hz):

| | parlato | letto | cantato, dritto | cantato, vibrato |
|---|---|---|---|---|
| v0.2.0 | 7,8 % | 12,3 % | 7,5 % | 11,7 % |
| v0.3 | 5,1 % | 6,9 % | 6,0 % | 8,1 % |

**Danno e presa sulle voci** (Vocal Integrity, Zero Latency; danno: banda peggiore della registrazione pulita, tra parentesi 200–3000 Hz; presa: cambiamento netto a una risonanza aggiunta di +10 dB, media 400–6000 Hz):

| Persone | Materiale | v0.2.0 danno | v0.2.0 presa | v0.3 danno | v0.3 presa |
|---|---|---|---|---|---|
| tarate | parlato | -0,63 (-0,25) | -0,66 | -0,70 (-0,28) | -0,80 |
| tarate | letto | -0,19 (-0,12) | -0,39 | -0,21 (-0,14) | -0,55 |
| tarate | cantato, dritto | -1,74 (-1,08) | -0,65 | -1,88 (-1,11) | -0,71 |
| tarate | cantato, vibrato | -0,88 (-0,61) | -0,44 | -1,06 (-0,69) | -0,53 |
| mai usate | parlato | -0,61 (-0,29) | -0,57 | -0,70 (-0,35) | -0,73 |
| mai usate | letto | -0,17 (-0,17) | -0,45 | -0,19 (-0,19) | -0,61 |
| mai usate | cantato, dritto | -2,24 (-1,56) | -0,40 | -2,36 (-1,61) | -0,41 |
| mai usate | cantato, vibrato | -1,28 (-0,47) | -0,32 | -1,49 (-0,54) | -0,37 |

Rumore bianco e rosa: taglio medio 0,000 / 0,000 dB prima, 0,000 / 0,000 dB ora. Loop di batteria: medio 0,001 → 0,002 dB, massimo 2,30 → 2,20 dB.

## 2. Controllo delle risonanze in Balanced: nulla di cambiato

Gli 86 casi di `v02_regression.py` (toni, rumore, voci sintetiche e vere, chitarra, basso, batteria, archi): nessun valore cambia di 0,05 dB o più rispetto alla v0.2.0.
Le quattro novità agiscono solo quando sono in uso (profilo, riferimento, LEARN) o in Zero Latency.

## 3. Profilo del brano

Imparato dalle altre registrazioni della stessa persona con la stessa risonanza aggiunta (voci) o dallo stesso materiale. `v0.2 way`: l'evidenza raccolta al momento, come nella v0.2; `profile`: con il profilo.

```text
cut at the resonance after playback starts, share of the settled cut (8-15 s)
                                                       0.0-0.1 s  0.1-0.25 s  0.25-0.5 s   0.5-1.0 s   1.0-2.0 s  settled dB
gliding tone, 3.2 kHz                     v0.2 way            1%          2%          6%         34%         95%       -3.16
gliding tone, 3.2 kHz                     profile           124%        127%        122%        100%        108%       -3.46
plucked line, 900 Hz                      v0.2 way            0%          0%          0%          0%         62%       -3.61
plucked line, 900 Hz                      profile            16%         18%         38%         32%         92%       -3.78
plucked line, 165 Hz, Selectivity 75 %    v0.2 way            0%          0%          0%          0%         47%       -2.45
plucked line, 165 Hz, Selectivity 75 %    profile            79%        117%        109%         92%        108%       -2.27
bass line, 220 Hz                         v0.2 way            0%          0%          0%          3%         37%       -2.88
bass line, 220 Hz                         profile             5%          7%          5%          5%        107%       -2.91
pink noise, 3 kHz                         v0.2 way           11%         10%          9%         29%        102%       -3.07
pink noise, 3 kHz                         profile           166%        146%        108%         89%        114%       -3.07
synthetic voice, 3.5 kHz                  v0.2 way            5%         25%         28%         10%         47%       -3.19
synthetic voice, 3.5 kHz                  profile            82%        156%        122%         72%         80%       -4.02

same passage, playback started at its beginning or 5 s earlier: mean / largest difference of the cut (dB) at any frequency
                                                         0.0-0.1 s    0.1-0.25 s    0.25-0.5 s     0.5-1.0 s     1.0-2.0 s     2.0-5.0 s
gliding tone, 3.2 kHz                     v0.2 way     3.36 / 3.75   3.21 / 3.71   3.20 / 3.65   1.92 / 2.91   0.33 / 0.72   0.05 / 0.09
gliding tone, 3.2 kHz                     profile      0.87 / 1.15   0.79 / 0.87   0.59 / 0.82   0.30 / 0.41   0.12 / 0.22   0.02 / 0.11
plucked line, 900 Hz                      v0.2 way     2.95 / 3.12   2.04 / 2.93   1.39 / 2.05   0.78 / 1.26   1.12 / 1.89   0.96 / 2.34
plucked line, 900 Hz                      profile      2.22 / 2.98   0.99 / 1.63   1.26 / 1.91   0.35 / 0.79   0.07 / 0.15   0.02 / 0.05
plucked line, 165 Hz, Selectivity 75 %    v0.2 way     3.33 / 3.59   4.08 / 4.85   4.97 / 6.04   2.90 / 3.95   2.61 / 3.47   0.69 / 2.47
plucked line, 165 Hz, Selectivity 75 %    profile      1.94 / 2.72   1.06 / 1.74   1.28 / 1.77   0.44 / 0.86   0.12 / 0.26   0.02 / 0.08
bass line, 220 Hz                         v0.2 way     1.98 / 2.06   2.29 / 2.51   2.38 / 2.51   1.49 / 2.21   0.13 / 0.55   0.19 / 0.71
bass line, 220 Hz                         profile      1.11 / 1.93   0.66 / 0.84   0.46 / 0.52   0.21 / 0.37   0.04 / 0.09   0.02 / 0.07
pink noise, 3 kHz                         v0.2 way     3.57 / 3.91   2.87 / 3.69   3.44 / 3.82   2.05 / 3.23   0.39 / 0.99   0.25 / 0.73
pink noise, 3 kHz                         profile      1.24 / 3.19   0.26 / 0.38   0.22 / 0.27   0.12 / 0.17   0.07 / 0.44   0.23 / 0.72
synthetic voice, 3.5 kHz                  v0.2 way     2.13 / 2.35   1.04 / 1.40   3.64 / 4.48   3.33 / 4.11   1.80 / 3.00   0.19 / 0.75
synthetic voice, 3.5 kHz                  profile      1.63 / 2.83   0.67 / 1.29   2.22 / 2.69   1.40 / 2.44   0.54 / 0.95   0.06 / 0.38

all: harm, harm 0.2-3 kHz | net catch: mean (400/700/1500/3000/6000 Hz)
v0.2 way    -0.70 -0.35 | -0.72 (0.3/0.4/0.8/1.2/0.8)  -2.06 -1.38 | -0.56 (0.1/0.3/0.7/1.0/0.7)  -1.21 -0.66 | -0.44 (0.1/0.4/0.6/0.9/0.2)
profile     -0.55 -0.38 | -0.79 (0.5/0.6/0.6/1.1/1.2)  -1.67 -0.85 | -0.77 (0.2/0.4/0.9/1.4/0.9)  -1.09 -0.45 | -0.67 (0.3/0.5/0.6/1.6/0.4)
```

## 4. Brano di riferimento

Distanza dal bilanciamento del riferimento (terzi d'ottava 100 Hz–10 kHz lisciati a un'ottava, livelli allineati), prima e dopo.

```text
distance from the reference's balance (dB RMS, third octaves 100 Hz-10 kHz) | loudness change (dB)
                                             before   50 %  (loud)   100 % (loud)
  pink noise -> tilted pink noise             1.77   1.02 (-0.01)   0.31 (-0.02)
  straight female1 -> same song, EQ           1.79   1.01 (-0.00)   0.52 (-0.01)
  spoken male2 -> same song, EQ               1.78   1.13 (-0.00)   0.49 (-0.00)
  vibrato female8 -> same song, EQ            1.80   1.13 (-0.00)   0.87 (-0.01)
  straight female1 -> other song, EQ          1.61   1.29 (+0.00)   1.16 (+0.00)
  straight male2 -> other song, EQ            2.58   2.04 (+0.01)   1.52 (+0.03)
  vibrato female8 -> other song, EQ           2.20   1.57 (-0.00)   1.37 (-0.01)
  straight female4 -> female5                 2.52   2.30 (-0.00)   2.24 (+0.01)
  vibrato female2 -> female7                  1.69   1.48 (-0.00)   1.30 (-0.00)
  sung voice -> drum loop (unsuited)         21.92  20.90 (-0.01)  19.89 (-0.01)
hiss: 5-12 kHz in the pauses +5.06 dB, with the voice +5.19 dB (reference: +8 dB above 4 kHz)
```

## 5. LEARN: imparato su una registrazione, giudicato su un'altra

Per ogni persona LEARN lavora su 8 s della prima registrazione; le impostazioni di partenza (`current`) e le tre proposte si misurano sulla seconda. Presa e danno come sopra.

```text
LEARN on one recording, judged on another of the same person (mode vocal): worst band, worst 200-3000 Hz | net catch (mean of 400-6000 Hz)
  dev / sung, straight (6)
    current   -1.62  -0.76 |  -0.53   offered for 6 of 6   (on the first recording: removed 0.072, collateral 0.136)
    light     -2.37  -0.66 |  -0.61   offered for 6 of 6; on those: started at -1.62 -0.76 | -0.53   (on the first recording: removed 0.129, collateral 0.073)
    natural   -3.49  -1.05 |  -0.87   offered for 6 of 6; on those: started at -1.62 -0.76 | -0.53   (on the first recording: removed 0.192, collateral 0.169)
    firm      -4.34  -1.62 |  -1.02   offered for 4 of 6; on those: started at -1.60 -0.78 | -0.62   (on the first recording: removed 0.249, collateral 0.538)
  dev / read (4)
    current   -0.30  -0.18 |  -0.64   offered for 4 of 4   (on the first recording: removed 0.013, collateral 0.091)
    light     -0.53  -0.24 |  -1.41   offered for 4 of 4; on those: started at -0.30 -0.18 | -0.64   (on the first recording: removed 0.052, collateral 0.112)
    natural   -0.88  -0.38 |  -1.82   offered for 4 of 4; on those: started at -0.30 -0.18 | -0.64   (on the first recording: removed 0.080, collateral 0.208)
    firm      -1.22  -0.80 |  -1.74   offered for 3 of 4; on those: started at -0.31 -0.20 | -0.56   (on the first recording: removed 0.120, collateral 0.530)
  held / sung, straight (6)
    current   -2.96  -1.11 |  -0.35   offered for 6 of 6   (on the first recording: removed 0.070, collateral 0.145)
    light     -4.37  -0.90 |  -0.42   offered for 6 of 6; on those: started at -2.96 -1.11 | -0.35   (on the first recording: removed 0.122, collateral 0.098)
    natural   -6.20  -1.29 |  -0.56   offered for 6 of 6; on those: started at -2.96 -1.11 | -0.35   (on the first recording: removed 0.184, collateral 0.186)
    firm      -6.55  -2.61 |  -0.75   offered for 4 of 6; on those: started at -3.00 -1.18 | -0.35   (on the first recording: removed 0.252, collateral 0.556)
  held / read (4)
    current   -0.25  -0.24 |  -0.65   offered for 4 of 4   (on the first recording: removed 0.013, collateral 0.071)
    light     -1.18  -0.94 |  -1.54   offered for 4 of 4; on those: started at -0.25 -0.24 | -0.65   (on the first recording: removed 0.059, collateral 0.120)
    natural   -1.20  -1.01 |  -1.70   offered for 4 of 4; on those: started at -0.25 -0.24 | -0.65   (on the first recording: removed 0.091, collateral 0.225)
    firm      -1.31  -1.11 |  -1.82   offered for 4 of 4; on those: started at -0.25 -0.24 | -0.65   (on the first recording: removed 0.124, collateral 0.418)
```

## Limiti

- Nessuna prova d'ascolto con persone, nessuna prova in un DAW reale, nessun `pluginval`.
- Le voci VocalSet hanno gobbe a circa 7 e 11 kHz in quasi tutte le registrazioni (la catena di ripresa): parte del danno misurato sul canto è un taglio giusto.
- Il riferimento è misurato con voci e rumore; per brani interi e mix non ci sono dati propri.
- Le proposte di LEARN sono giudicate con le stesse misure con cui l'algoritmo è stato costruito, su registrazioni diverse da quelle imparate.

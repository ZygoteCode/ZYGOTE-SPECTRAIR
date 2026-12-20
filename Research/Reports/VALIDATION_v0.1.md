# Validazione ZYGOTE SPECTRAIR v0.1

Generato da `Research/Experiments/v01_validation.py` il 2026-12-21 00:28. Motore DSP 0.1.0, 48 kHz, qualità Balanced (N = 2048, latenza 2078 campioni), uscite allineate alla latenza. Materiale sintetico ed etichettato salvo dove indicato: i numeri valgono per questi segnali e non sostituiscono gli ascolti né le registrazioni reali (protocollo in `docs/validation/benchmark_strategy.md`).

## 1. Risonanze (spec. 11.2)

Modo Spectral Control. *Alla risonanza* = variazione del livello alla frequenza della risonanza; *altrove* = variazione massima (in valore assoluto) delle armoniche o bande ERB lontane più di 1,5 ERB; *pulito* = stesso segnale senza risonanza (quanto il processore tocca ciò che non deve).

| Segnale | Impostazioni | Alla risonanza (dB) | Altrove, peggior caso (dB) | Pulito, peggior caso (dB) |
|---|---|---|---|---|
| tono 200 Hz, +12 dB Q15 a 3 kHz | Depth 50 % (default) | -2.07 | +0.00 | -0.00 |
| tono 200 Hz, +12 dB Q15 a 3 kHz | Depth 100 %, Sens 60 % | -5.13 | +0.00 | -0.00 |
| tono 200 Hz, +8 dB Q3 a 2 kHz (larga) | Depth 50 % (default) | -0.00 | -0.00 | -0.00 |
| tono 200 Hz, +8 dB Q3 a 2 kHz (larga) | Depth 100 %, Sens 60 % | -0.00 | -0.00 | -0.00 |
| rumore rosa, +12 dB Q15 a 3 kHz | Depth 50 % (default) | -0.78 | -0.02 | -0.02 |
| rumore rosa, +12 dB Q15 a 3 kHz | Depth 100 %, Sens 60 % | -1.97 | -0.04 | -0.04 |
| voce sintetica (vocali), +10 dB Q12 a 3,5 kHz | Depth 50 % (default) | -1.61 | -0.51 | -0.51 |
| voce sintetica (vocali), +10 dB Q12 a 3,5 kHz | Depth 100 %, Sens 60 % | -3.30 | -1.29 | -1.44 |

Risonanza in movimento (centro da 2 a 4 kHz in 4 s, +12 dB Q12, tono 200 Hz, Depth 100 %): riduzione media lungo la traiettoria **0.63 dB** con Selectivity e Character Preservation al 50 % (statica a 3 kHz: 4.21 dB) e **3.90 dB** con entrambi a 0. Per progetto un picco che si muove viene trattato come carattere (formanti) e protetto: per inseguire risonanze mobili si abbassano i due controlli. Stabilità sulla risonanza statica: deviazione standard della riduzione nel tempo **0.41 dB**.

Risonanza larga (Q3, circa 2,5 ERB): nessuna riduzione. Il rilevatore confronta ogni picco con i vicini entro ±1,5 ERB; una risonanza più larga alza anche i vicini e non risulta in eccesso. È un limite noto della v0.1 (per queste serve un EQ o il controllo Tilt); un rilevatore multi-scala è nel piano di sviluppo.

## 2. Preservazione del carattere (11.3)

Segnali **senza** risonanze aggiunte, impostazioni di default del modo indicato. Bande ERB (150 Hz-16 kHz).

| Materiale | Modo | Mediana bande (dB) | Peggior banda (dB) | Crest factor (dB, in → out) | Riduzione media (telemetria, dB) |
|---|---|---|---|---|---|
| voce sintetica, vocali | vocal | -0.02 | -0.57 | 18.1 → 18.2 | 0.08 |
| voce sintetica, vocali | hybrid | -0.02 | -0.63 | 18.1 → 18.2 | 0.10 |
| batteria sintetica | instrument | -0.00 | -0.12 | 21.8 → 21.8 | 0.01 |
| tono armonico con vibrato | instrument | -0.00 | -0.13 | 7.1 → 7.2 | 0.11 |
| VocalSet `spoken/f1_row_spoken.wav` | vocal | -0.13 | -0.80 | 18.5 → 18.6 | 0.18 |
| VocalSet `spoken/f4_row_spoken.wav` | vocal | -0.15 | -0.97 | 20.2 → 20.1 | 0.19 |
| VocalSet `spoken/f7_row_spoken.wav` | vocal | -0.06 | -0.44 | 15.4 → 15.4 | 0.10 |
| VocalSet `spoken/m2_row_spoken.wav` | vocal | -0.07 | -0.84 | 15.2 → 15.4 | 0.19 |
| VocalSet `spoken/m5_row_spoken.wav` | vocal | -0.09 | -0.82 | 18.2 → 18.3 | 0.09 |
| VocalSet `spoken/m9_row_spoken.wav` | vocal | -0.09 | -1.38 | 15.5 → 15.5 | 0.13 |

VocalSet: Wilkins, Seetharaman, Wahl, Pardo, *VocalSet: A Singing Voice Dataset*, ISMIR 2018 (Zenodo 1442513), licenza CC BY 4.0; file letti da una copia locale, non distribuiti.

## 3. Enhancement (11.4)

Modo Spectral Enhance, Harmonic Density 100 %, Excitation 70 %, aria spenta (solo generatore armonico).

| Segnale | Armoniche generate (dB rispetto al segnale) | Non armoniche 20 Hz-20 kHz (dB) | Non armoniche 20-24 kHz (dB) | Variazione alla fondamentale (dB) |
|---|---|---|---|---|
| seno 1 kHz | -47.6 | -104.5 | -148.2 | -0.00 |
| seno 3.5 kHz | -21.2 | -110.6 | -66.8 | +0.00 |
| seno 6 kHz | -21.1 | -140.4 | -146.9 | +0.00 |
| seno 12 kHz | -39.1 | -142.0 | -150.2 | -0.01 |

Le componenti fra 20 e 24 kHz vengono dalla banda di transizione del filtro halfband (le armoniche appena sopra la Nyquist di base si ripiegano poco sotto); restano sopra la banda udibile. La variazione alla fondamentale verifica che il generatore aggiunga solo armoniche (prima della correzione: −4,1 dB a 12 kHz).


IMD SMPTE (60 Hz + 7 kHz): 0.0000 % → 0.0209 %. Coppia acuta 7 + 8 kHz: tono differenza a 1 kHz -55.4 dB rispetto alle componenti (il generatore lavora sopra 3 kHz con un passa-alto, i prodotti in basso restano trascurabili).

Sibilanti e aria (voce sintetica, Mid Air 60 %, High Air 60 %, Density 30 %, modo Spectral Enhance):

| Sibilance Protection | Vocali, banda 6-12 kHz (dB) | Fricative, banda 4-11 kHz (dB) |
|---|---|---|
| 0 % | +1.68 | +1.17 |
| 60 % | +1.66 | +0.87 |
| 100 % | +1.66 | +0.72 |

Fondo di rumore rosa a −70 dBFS con aria al massimo: banda 4-16 kHz +0.38 dB (la presenza tratta il fruscio stazionario come fondo e non lo alza).

## 4. Coordinamento (11.5): A/B/C/D

Voce sintetica con una risonanza nella regione dell'aria (+10 dB Q8 a 6 kHz) e fricative. Impostazioni comuni: Depth 80 %, Sensitivity 60 %, Mid Air 50 %, High Air 60 %, Harmonic Density 50 %. A = solo soppressione; B = solo enhancement; C = entrambi **senza** coordinamento (regole ZSCI e budget ZSB spenti); D = Z-SPECTRA completo.

| Configurazione | Vocali alla risonanza 6 kHz (dB) | Vocali, aria 9-14 kHz (dB) | Fricative 4-11 kHz (dB) | Livello complessivo (dB) |
|---|---|---|---|---|
| A solo soppressione | -0.76 | -0.04 | -0.46 | -0.39 |
| B solo enhancement | +1.14 | +1.68 | +0.87 | +0.05 |
| C serie non coordinata | +0.48 | +1.65 | +0.44 | -0.36 |
| D Z-SPECTRA | +0.03 | +1.57 | +0.16 | -0.35 |

Lettura: in C l'aria e le armoniche ricostruiscono energia proprio dove la soppressione toglie la risonanza; in D le regole ZSCI (niente lift dove si riduce, niente armoniche sopra regioni soppresse) e il budget evitano di farlo. Valori misurati su materiale sintetico: la verifica percettiva richiede i test d'ascolto (non ancora eseguiti).

## 5. Verifica oggettiva dei preset di fabbrica

Ogni preset è reso su materiale sintetico della sua famiglia **con una risonanza tipica di quella famiglia** (voce + 3,5 kHz +8 dB Q10; batteria + squillo 900 Hz +10 dB Q15 e asprezza 4,5 kHz +8 dB Q8, misurata a 4,5 kHz per Cymbals e Overheads e a 900 Hz per le altre; basso 55 Hz + rimbombo 220 Hz +9 dB Q8; mix voce + batteria + tono + 2,5 kHz +6 dB Q8 per bus e mastering; tono armonico 165 Hz + 2,8 kHz +9 dB Q10 per gli strumenti e il sound design). Si misurano la variazione nella banda ERB della risonanza, il lift massimo fra le bande (150 Hz-16 kHz), la variazione 4-16 kHz e il livello complessivo. *Bandiera*: livello oltre ±3 dB o uscita non finita. I preset Sidechain sono resi senza segnale di chiave; i preset che lavorano fuori dalla risonanza del materiale (per esempio solo sulle basse o solo sull'aria) mostrano giustamente ~0 alla risonanza.

255 preset resi.

| Categoria | Preset | Con taglio ≥ 0,5 dB alla risonanza | Taglio alla risonanza (dB, mediana / massimo) | Con lift ≥ 0,3 dB | Lift massimo (dB) | Livello (dB, min / max) |
|---|---|---|---|---|---|---|
| Bass | 7 | 0 | -0.03 / -0.05 | 0 | +0.05 | -0.01 / -0.00 |
| Brass | 7 | 1 | -0.39 / -0.59 | 1 | +0.96 | -0.00 / +0.01 |
| Creative Air | 7 | 1 | -0.14 / -1.45 | 7 | +4.46 | -0.01 / +0.08 |
| Cymbals | 7 | 1 | -0.03 / -0.53 | 0 | +0.28 | -0.10 / +0.03 |
| Drum Bus | 7 | 0 | -0.09 / -0.13 | 0 | +0.16 | -0.00 / +0.02 |
| Drums | 7 | 0 | -0.13 / -0.17 | 0 | +0.29 | -0.00 / +0.05 |
| Extreme Spectral | 7 | 6 | -2.99 / -5.15 | 2 | +8.00 | -0.08 / +0.20 |
| Guitar - Acoustic | 7 | 1 | -0.37 / -1.21 | 2 | +1.44 | -0.01 / +0.00 |
| Guitar - Amp Resonance | 7 | 0 | -0.30 / -0.41 | 0 | -0.00 | -0.00 / -0.00 |
| Guitar - Distorted | 7 | 4 | -0.52 / -1.38 | 1 | +0.44 | -0.01 / +0.00 |
| Guitar - Electric | 7 | 1 | -0.29 / -0.53 | 2 | +1.19 | -0.00 / +0.02 |
| Instrument Bus | 7 | 0 | -0.07 / -0.08 | 1 | +0.33 | -0.05 / -0.00 |
| Mastering | 7 | 0 | -0.03 / -0.09 | 0 | +0.26 | -0.04 / -0.00 |
| Mix Bus | 7 | 0 | -0.03 / -0.07 | 1 | +0.38 | -0.03 / -0.00 |
| Overheads | 7 | 1 | -0.05 / -1.24 | 1 | +0.32 | -0.34 / +0.04 |
| Percussion | 7 | 0 | -0.12 / -0.17 | 1 | +0.32 | -0.00 / +0.04 |
| Piano | 7 | 2 | -0.33 / -1.04 | 1 | +1.08 | -0.01 / +0.01 |
| Reference | 10 | 1 | -0.05 / -1.22 | 3 | +1.21 | -0.59 / +0.02 |
| Restoration Support | 7 | 3 | -0.30 / -0.77 | 0 | +0.00 | -0.04 / -0.00 |
| Sidechain | 7 | 1 | -0.35 / -0.57 | 0 | +0.00 | -0.08 / -0.05 |
| Sound Design | 7 | 5 | -0.80 / -4.58 | 2 | +4.31 | -0.04 / +0.01 |
| Strings | 7 | 1 | -0.30 / -0.91 | 3 | +1.19 | -0.01 / +0.00 |
| Synth | 7 | 1 | -0.37 / -0.51 | 2 | +1.34 | -0.00 / +0.00 |
| Vocal - Aggressive | 7 | 5 | -0.60 / -2.13 | 1 | +0.91 | -0.45 / -0.00 |
| Vocal - Air & Presence | 7 | 0 | +0.19 / -0.17 | 6 | +1.42 | -0.06 / +0.01 |
| Vocal - Bright Pop | 7 | 3 | -0.49 / -0.71 | 7 | +2.11 | -0.12 / +0.00 |
| Vocal - Broadcast | 7 | 6 | -0.77 / -1.26 | 2 | +0.70 | -0.23 / -0.04 |
| Vocal - Dark Voice | 7 | 0 | +0.15 / -0.02 | 5 | +1.68 | -0.06 / +0.02 |
| Vocal - De-Essing Support | 7 | 7 | -0.90 / -1.25 | 1 | +0.35 | -0.10 / -0.04 |
| Vocal - Harshness Control | 7 | 5 | -0.73 / -2.48 | 0 | +0.00 | -0.24 / -0.00 |
| Vocal - High Detail | 7 | 0 | -0.19 / -0.44 | 5 | +1.11 | -0.12 / +0.00 |
| Vocal - Intimate | 7 | 0 | -0.19 / -0.38 | 3 | +0.46 | -0.05 / +0.00 |
| Vocal - Natural Clarity | 7 | 1 | -0.41 / -0.87 | 2 | +0.51 | -0.12 / -0.00 |
| Vocal - Podcast | 7 | 2 | -0.28 / -2.01 | 1 | +0.60 | -0.11 / -0.01 |
| Vocal - Soft & Smooth | 7 | 3 | -0.48 / -1.06 | 1 | +0.44 | -0.12 / -0.01 |
| Vocal - Spoken Word | 7 | 2 | -0.15 / -1.20 | 2 | +0.67 | -0.15 / -0.00 |

**Bandiere:** nessuna.

Lettura. I preset che puntano alla risonanza tipica della loro famiglia la riducono e quelli d'aria alzano; tre famiglie fanno poco su questo materiale. (1) Basso: in qualità Balanced la risoluzione di 23 Hz non separa le armoniche di un basso a 55 Hz; lo stesso preset *Bass Low-Mid Mud* taglia il rimbombo a 220 Hz di -0.05 dB in Balanced e di -1.02 dB in Ultra (le note dei preset lo indicano). (2) Batteria: uno squillo che segue ogni colpo dà poca evidenza persistente; *Drum Ring Control* lo riduce di -0.14 dB con Selectivity 0,8 e di -0.35 dB con 0,3. Limite del motore per gli squilli brevi, da rivedere su registrazioni reali. (3) Bus e mastering: preset delicati per scelta su un mix denso.

I preset sono stati progettati e verificati oggettivamente; **non sono stati ascoltati** da ascoltatori umani in questa versione. Elenco completo nell'appendice A.

## 6. Latenza e CPU

Latenze esatte per modo e frequenza verificate dai test automatici; CPU in `Research/Reports/PERF_v0.1.md`.

## Appendice A. Misure per preset

| Categoria | Preset | Modo | Intensità | Alla risonanza (dB) | Lift massimo (dB) | 4-16 kHz (dB) | Livello (dB) |
|---|---|---|---|---|---|---|---|
| Bass | Bass Clank Control | Instrument | Moderate | -0.00 | -0.00 | -0.00 | -0.00 |
| Bass | Bass Definition | Hybrid Intelligence | Moderate | -0.03 | +0.05 | -0.00 | -0.01 |
| Bass | Bass Low-Mid Mud | Instrument | Strong | -0.05 | -0.00 | -0.00 | -0.01 |
| Bass | Bass Note Evener | Instrument | Moderate | -0.05 | -0.00 | -0.00 | -0.01 |
| Bass | Gentle Bass | Instrument | Gentle | -0.02 | -0.00 | -0.00 | -0.00 |
| Bass | Synth Bass Smooth | Instrument | Moderate | -0.04 | -0.00 | -0.00 | -0.01 |
| Bass | Upright Bass Body | Instrument | Moderate | -0.03 | -0.00 | -0.00 | -0.01 |
| Brass | Brass Air | Hybrid Intelligence | Moderate | -0.06 | +0.96 | +0.58 | +0.01 |
| Brass | Brass Section Control | Instrument | Moderate | -0.45 | -0.00 | -0.00 | -0.00 |
| Brass | Horn Section Glue | Instrument | Moderate | -0.39 | -0.00 | -0.00 | -0.00 |
| Brass | Muted Brass Clean | Instrument | Moderate | -0.36 | -0.00 | -0.00 | -0.00 |
| Brass | Sax Smoother | Instrument | Moderate | -0.41 | -0.00 | -0.00 | -0.00 |
| Brass | Trombone Body | Instrument | Moderate | -0.00 | -0.00 | -0.00 | -0.00 |
| Brass | Trumpet Edge Tamer | Instrument | Strong | -0.59 | -0.00 | -0.00 | -0.00 |
| Creative Air | Air and Smooth | Creative Spectral | Strong | -1.45 | +2.08 | +0.35 | -0.01 |
| Creative Air | Air Wash | Creative Spectral | Strong | -0.16 | +4.46 | +0.91 | +0.01 |
| Creative Air | Exciter Drive | Creative Spectral | Extreme | -0.09 | +1.70 | +0.66 | +0.00 |
| Creative Air | Harmonic Halo | Creative Spectral | Strong | -0.12 | +1.53 | +0.40 | +0.00 |
| Creative Air | Presence Push | Creative Spectral | Strong | +1.66 | +3.53 | +2.79 | +0.08 |
| Creative Air | Silk Air | Creative Spectral | Moderate | -0.16 | +1.52 | +0.25 | +0.00 |
| Creative Air | Vintage Exciter Feel | Creative Spectral | Strong | -0.14 | +0.88 | +0.20 | +0.00 |
| Cymbals | Crash Harshness | Instrument | Strong | -0.07 | -0.00 | -0.01 | -0.00 |
| Cymbals | Cymbal Air | Spectral Enhance | Moderate | -0.00 | +0.28 | +0.12 | +0.03 |
| Cymbals | Cymbal Wash Control | Instrument | Moderate | -0.05 | -0.00 | -0.01 | -0.00 |
| Cymbals | Cymbals Gentle | Instrument | Gentle | -0.03 | -0.00 | -0.00 | -0.00 |
| Cymbals | Gong Ring | Instrument | Moderate | -0.01 | +0.00 | -0.00 | -0.00 |
| Cymbals | Hi-Hat Smoother | Instrument | Moderate | -0.53 | -0.00 | -0.52 | -0.10 |
| Cymbals | Ride Bell Tamer | Instrument | Strong | -0.01 | -0.00 | -0.00 | -0.00 |
| Drum Bus | Drum Bus Air | Mix Bus | Moderate | -0.07 | +0.16 | +0.09 | +0.02 |
| Drum Bus | Drum Bus Glue | Mix Bus | Gentle | -0.09 | +0.00 | -0.00 | -0.00 |
| Drum Bus | Drum Bus Harshness | Mix Bus | Moderate | -0.00 | -0.00 | -0.01 | -0.00 |
| Drum Bus | Drum Bus Low-Mid | Mix Bus | Moderate | -0.00 | -0.00 | -0.00 | -0.00 |
| Drum Bus | Drum Bus Polish | Mix Bus | Moderate | -0.13 | +0.11 | +0.04 | +0.01 |
| Drum Bus | Drum Bus Punch Safe | Mix Bus | Moderate | -0.13 | +0.00 | -0.00 | -0.00 |
| Drum Bus | Drum Bus Ring Control | Mix Bus | Moderate | -0.10 | +0.00 | -0.00 | -0.00 |
| Drums | Drum Crack Air | Hybrid Intelligence | Moderate | -0.13 | +0.29 | +0.20 | +0.05 |
| Drums | Drum Ring Control | Instrument | Moderate | -0.14 | +0.00 | -0.00 | -0.00 |
| Drums | Electronic Drums Polish | Instrument | Moderate | -0.00 | -0.00 | -0.01 | -0.00 |
| Drums | Kick Boxiness | Instrument | Moderate | -0.14 | +0.00 | -0.00 | -0.00 |
| Drums | Room Drums Smooth | Instrument | Moderate | -0.13 | +0.00 | -0.00 | -0.00 |
| Drums | Snare Ring Tamer | Instrument | Strong | -0.17 | +0.00 | -0.00 | -0.00 |
| Drums | Tom Resonance Control | Instrument | Moderate | -0.00 | -0.00 | -0.00 | -0.00 |
| Extreme Spectral | Everything At Once | Creative Spectral | Extreme | -2.99 | +2.76 | +2.24 | +0.02 |
| Extreme Spectral | Hard Threshold Dynamic | Creative Spectral | Strong | -1.02 | -0.00 | -0.00 | -0.01 |
| Extreme Spectral | Max Enhancement | Creative Spectral | Extreme | +3.20 | +8.00 | +6.38 | +0.20 |
| Extreme Spectral | Max Suppression | Creative Spectral | Extreme | -4.14 | -0.00 | -0.10 | -0.03 |
| Extreme Spectral | Narrow Notch Field | Creative Spectral | Extreme | -2.13 | -0.00 | -0.01 | -0.01 |
| Extreme Spectral | Spectral Flatten | Creative Spectral | Extreme | -5.15 | -0.00 | -0.15 | -0.08 |
| Extreme Spectral | Wide Smear | Creative Spectral | Extreme | -4.20 | -0.00 | -0.05 | -0.03 |
| Guitar - Acoustic | Acoustic Guitar Clarity | Instrument | Moderate | -0.41 | -0.00 | -0.00 | -0.00 |
| Guitar - Acoustic | Acoustic in the Mix | Instrument | Moderate | -0.47 | -0.00 | -0.00 | -0.00 |
| Guitar - Acoustic | Acoustic Sparkle | Spectral Enhance | Moderate | +0.01 | +1.44 | +0.27 | +0.00 |
| Guitar - Acoustic | Boomy Acoustic Fix | Instrument | Strong | -0.00 | -0.00 | -0.00 | -0.00 |
| Guitar - Acoustic | Fingerpicked Detail | Hybrid Intelligence | Moderate | -0.24 | +1.04 | +0.16 | -0.00 |
| Guitar - Acoustic | Piezo Quack Control | Instrument | Strong | -1.21 | -0.00 | -0.00 | -0.01 |
| Guitar - Acoustic | Strummed Acoustic Smooth | Instrument | Moderate | -0.37 | -0.00 | -0.00 | -0.00 |
| Guitar - Amp Resonance | Amp Honk Fix | Instrument | Strong | -0.00 | -0.00 | -0.00 | -0.00 |
| Guitar - Amp Resonance | Amp Sim Smoother | Instrument | Strong | -0.30 | -0.00 | -0.00 | -0.00 |
| Guitar - Amp Resonance | Cabinet Resonance Control | Instrument | Strong | -0.31 | -0.00 | -0.00 | -0.00 |
| Guitar - Amp Resonance | Low Cab Boom | Instrument | Moderate | -0.00 | -0.00 | -0.00 | -0.00 |
| Guitar - Amp Resonance | Mic Placement Fixer | Instrument | Strong | -0.41 | -0.00 | -0.00 | -0.00 |
| Guitar - Amp Resonance | Room Mic Resonance | Instrument | Moderate | -0.00 | -0.00 | -0.00 | -0.00 |
| Guitar - Amp Resonance | Speaker Breakup Smoother | Instrument | Moderate | -0.41 | -0.00 | -0.00 | -0.00 |
| Guitar - Distorted | Crunch Control | Instrument | Moderate | -0.33 | -0.00 | -0.00 | -0.00 |
| Guitar - Distorted | Distorted Guitar Fizz Control | Instrument | Strong | -0.91 | -0.00 | -0.00 | -0.01 |
| Guitar - Distorted | Fuzz Tamer | Instrument | Strong | -0.96 | -0.00 | -0.00 | -0.01 |
| Guitar - Distorted | High-Gain Smoother | Instrument | Strong | -0.52 | -0.00 | -0.00 | -0.00 |
| Guitar - Distorted | Lead Guitar Smooth | Hybrid Intelligence | Moderate | -0.23 | +0.44 | +0.34 | +0.00 |
| Guitar - Distorted | Metal Guitar Precision | Instrument | Extreme | -1.38 | -0.00 | -0.00 | -0.01 |
| Guitar - Distorted | Rhythm Wall Control | Instrument | Moderate | -0.39 | -0.00 | -0.00 | -0.00 |
| Guitar - Electric | Chime Control | Instrument | Moderate | -0.29 | -0.00 | -0.00 | -0.00 |
| Guitar - Electric | Clean Electric Smooth | Instrument | Moderate | -0.37 | -0.00 | -0.00 | -0.00 |
| Guitar - Electric | Electric Air | Spectral Enhance | Moderate | -0.00 | +1.19 | +0.19 | +0.00 |
| Guitar - Electric | Electric Presence | Hybrid Intelligence | Moderate | +0.14 | +1.03 | +0.79 | +0.02 |
| Guitar - Electric | Funk Guitar Bite | Instrument | Moderate | -0.41 | -0.00 | -0.00 | -0.00 |
| Guitar - Electric | Jazz Guitar Warmth | Instrument | Gentle | -0.10 | -0.00 | -0.00 | -0.00 |
| Guitar - Electric | Single-Coil Ice Pick | Instrument | Strong | -0.53 | -0.00 | -0.00 | -0.00 |
| Instrument Bus | Backing Vocal Bus | Mix Bus | Moderate | -0.07 | +0.00 | -0.78 | -0.05 |
| Instrument Bus | Bus Air | Mix Bus | Moderate | -0.04 | +0.33 | +0.08 | -0.02 |
| Instrument Bus | Guitar Bus | Mix Bus | Moderate | -0.08 | -0.00 | -0.00 | -0.01 |
| Instrument Bus | Instrument Bus Smooth | Mix Bus | Moderate | -0.07 | +0.00 | -0.00 | -0.03 |
| Instrument Bus | Keys Bus | Mix Bus | Moderate | -0.06 | +0.00 | -0.00 | -0.03 |
| Instrument Bus | Strings Bus | Mix Bus | Moderate | -0.07 | -0.00 | -0.00 | -0.00 |
| Instrument Bus | Synth Bus | Mix Bus | Moderate | -0.08 | +0.00 | -0.00 | -0.04 |
| Mastering | Mastering Air | Mix Bus | Moderate | -0.02 | +0.26 | +0.07 | -0.01 |
| Mastering | Mastering Gentle Control | Mix Bus | Gentle | -0.01 | -0.00 | -0.00 | -0.00 |
| Mastering | Mastering Harsh Mix | Mix Bus | Moderate | -0.06 | -0.00 | -0.00 | -0.00 |
| Mastering | Mastering Loud Master | Mix Bus | Moderate | -0.09 | -0.00 | -0.00 | -0.04 |
| Mastering | Mastering Mid/Side | Mix Bus | Moderate | -0.05 | +0.00 | -0.00 | -0.02 |
| Mastering | Mastering Mud | Mix Bus | Moderate | -0.00 | +0.00 | -0.00 | -0.03 |
| Mastering | Mastering Transparent Polish | Mix Bus | Gentle | -0.03 | +0.17 | +0.04 | -0.01 |
| Mix Bus | Mix Bus Air | Mix Bus | Moderate | -0.03 | +0.38 | +0.10 | -0.01 |
| Mix Bus | Mix Bus Clarity Plus | Mix Bus | Moderate | -0.03 | +0.28 | +0.10 | -0.02 |
| Mix Bus | Mix Bus Harshness | Mix Bus | Moderate | -0.07 | -0.00 | -0.00 | -0.00 |
| Mix Bus | Mix Bus Low-Mid | Mix Bus | Moderate | -0.00 | +0.00 | -0.00 | -0.03 |
| Mix Bus | Mix Bus Mid/Side | Mix Bus | Moderate | -0.06 | +0.00 | -0.00 | -0.03 |
| Mix Bus | Mix Bus Polish | Mix Bus | Moderate | -0.00 | +0.23 | +0.12 | -0.02 |
| Mix Bus | Mix Bus Transparent | Mix Bus | Gentle | -0.00 | -0.00 | -0.00 | -0.00 |
| Overheads | Bright Overheads Tame | Instrument | Strong | -1.24 | +0.00 | -1.57 | -0.34 |
| Overheads | Overhead Air | Spectral Enhance | Moderate | -0.00 | +0.32 | +0.14 | +0.04 |
| Overheads | Overhead Balance | Instrument | Moderate | -0.05 | +0.00 | -0.01 | -0.00 |
| Overheads | Overhead Harshness | Instrument | Strong | -0.06 | -0.00 | -0.01 | -0.00 |
| Overheads | Overhead Ring | Instrument | Moderate | -0.00 | +0.00 | -0.00 | -0.00 |
| Overheads | Overheads Gentle | Instrument | Gentle | -0.01 | +0.00 | -0.00 | -0.00 |
| Overheads | Overheads Mid/Side Smooth | Instrument | Moderate | -0.05 | +0.00 | -0.01 | -0.00 |
| Percussion | Clap Smooth | Instrument | Moderate | -0.15 | +0.00 | -0.01 | -0.00 |
| Percussion | Conga Ring | Instrument | Moderate | -0.13 | +0.00 | -0.00 | -0.00 |
| Percussion | Mallet Percussion Smooth | Instrument | Moderate | -0.12 | +0.00 | -0.00 | -0.00 |
| Percussion | Percussion Air | Spectral Enhance | Moderate | -0.00 | +0.32 | +0.14 | +0.04 |
| Percussion | Percussion Clarity | Instrument | Moderate | -0.17 | +0.00 | -0.01 | -0.00 |
| Percussion | Shaker Smooth | Instrument | Moderate | -0.00 | -0.00 | -0.01 | -0.00 |
| Percussion | Tambourine Tamer | Instrument | Strong | -0.00 | -0.00 | -0.01 | -0.00 |
| Piano | Bright Piano Smooth | Instrument | Moderate | -1.04 | -0.00 | -0.03 | -0.01 |
| Piano | Concert Grand Gentle | Instrument | Gentle | -0.08 | -0.00 | -0.00 | -0.00 |
| Piano | Electric Piano Smooth | Instrument | Moderate | -0.33 | -0.00 | -0.00 | -0.00 |
| Piano | Piano Air | Spectral Enhance | Moderate | +0.15 | +1.08 | +0.38 | +0.01 |
| Piano | Piano Clarity | Instrument | Moderate | -0.35 | -0.00 | -0.00 | -0.00 |
| Piano | Piano in the Mix | Instrument | Moderate | -0.60 | -0.00 | -0.00 | -0.00 |
| Piano | Upright Piano Fix | Instrument | Strong | -0.00 | -0.00 | -0.00 | -0.00 |
| Reference | Reference - Aggressive Spectral Control | Instrument | Strong | -1.22 | -0.00 | -0.09 | -0.59 |
| Reference | Reference - De-Harsh | Vocal Integrity | Moderate | -0.20 | -0.00 | -0.00 | -0.00 |
| Reference | Reference - De-Mud | Instrument | Moderate | -0.00 | +0.00 | -0.00 | -0.18 |
| Reference | Reference - Gentle Exciter | Spectral Enhance | Moderate | +0.00 | +0.07 | +0.01 | +0.00 |
| Reference | Reference - Gentle Resonance Control | Instrument | Gentle | -0.12 | +0.00 | -0.00 | -0.10 |
| Reference | Reference - High-End Polish | Hybrid Intelligence | Moderate | -0.16 | +0.91 | +0.24 | +0.01 |
| Reference | Reference - Mix Bus Clarity | Mix Bus | Moderate | -0.05 | +0.22 | +0.06 | -0.02 |
| Reference | Reference - Natural Presence | Hybrid Intelligence | Moderate | +0.27 | +0.99 | +0.57 | -0.10 |
| Reference | Reference - Transparent Vocal | Vocal Integrity | Gentle | -0.06 | -0.00 | -0.00 | -0.07 |
| Reference | Reference - Vocal Air | Spectral Enhance | Moderate | +0.12 | +1.21 | +0.47 | +0.02 |
| Restoration Support | Codec Artefact Softener | Spectral Control | Moderate | -0.77 | -0.00 | -0.01 | -0.00 |
| Restoration Support | Field Recording Ring | Spectral Control | Moderate | -0.30 | +0.00 | -0.00 | -0.01 |
| Restoration Support | Old Recording Harshness | Spectral Control | Moderate | -0.58 | +0.00 | -0.00 | -0.00 |
| Restoration Support | Phone Audio Smoother | Spectral Control | Moderate | -0.63 | +0.00 | -0.00 | -0.04 |
| Restoration Support | Room Mode Helper | Spectral Control | Strong | -0.00 | -0.00 | -0.00 | -0.00 |
| Restoration Support | Steady Tonal Noise Helper | Spectral Control | Moderate | -0.29 | +0.00 | -0.00 | -0.00 |
| Restoration Support | Whistle Helper | Spectral Control | Strong | -0.00 | -0.00 | -0.00 | -0.00 |
| Sidechain | Dialogue Over Music | Instrument | Strong | -0.35 | +0.00 | -0.00 | -0.05 |
| Sidechain | Gentle Unmask | Instrument | Gentle | -0.35 | +0.00 | -0.00 | -0.05 |
| Sidechain | Kick Unmask Bass | Instrument | Moderate | -0.00 | +0.00 | -0.00 | -0.05 |
| Sidechain | Lead Unmask Bus | Instrument | Moderate | -0.35 | +0.00 | -0.00 | -0.05 |
| Sidechain | Snare Unmask Overheads | Instrument | Moderate | -0.35 | +0.00 | -0.00 | -0.05 |
| Sidechain | Vocal Unmask Music | Instrument | Moderate | -0.35 | +0.00 | -0.00 | -0.05 |
| Sidechain | Voice Keyed Guitar | Instrument | Moderate | -0.57 | +0.00 | -0.00 | -0.08 |
| Sound Design | Breathing Spectrum | Creative Spectral | Strong | -0.64 | -0.00 | -0.00 | -0.00 |
| Sound Design | Dark Matter | Creative Spectral | Strong | -4.58 | -0.00 | -2.57 | -0.04 |
| Sound Design | Glass Texture | Creative Spectral | Strong | -0.27 | +2.01 | +0.58 | +0.00 |
| Sound Design | Hollow Voice | Creative Spectral | Extreme | -0.80 | -0.00 | -0.00 | -0.01 |
| Sound Design | Resonance Eraser | Creative Spectral | Extreme | -3.63 | -0.00 | -0.04 | -0.02 |
| Sound Design | Robot Smooth | Creative Spectral | Extreme | -0.96 | -0.00 | -0.00 | -0.01 |
| Sound Design | Spectral Shimmer | Creative Spectral | Strong | -0.20 | +4.31 | +1.02 | +0.01 |
| Strings | Cello Warmth | Instrument | Moderate | -0.00 | -0.00 | -0.00 | -0.00 |
| Strings | Pizzicato Clarity | Instrument | Moderate | -0.37 | -0.00 | -0.00 | -0.00 |
| Strings | Solo String Detail | Hybrid Intelligence | Moderate | -0.26 | +0.74 | +0.11 | -0.00 |
| Strings | String Section Smooth | Instrument | Moderate | -0.41 | -0.00 | -0.00 | -0.00 |
| Strings | Strings Air | Spectral Enhance | Moderate | -0.00 | +1.19 | +0.19 | +0.00 |
| Strings | Synth Strings Polish | Hybrid Intelligence | Moderate | -0.30 | +0.59 | +0.09 | -0.00 |
| Strings | Violin Edge Control | Instrument | Strong | -0.91 | -0.00 | -0.00 | -0.01 |
| Synth | Analog Warmth Keeper | Instrument | Gentle | -0.22 | -0.00 | -0.00 | -0.00 |
| Synth | Pad Polish | Hybrid Intelligence | Moderate | -0.27 | +0.74 | +0.11 | -0.00 |
| Synth | Pluck Clarity | Instrument | Moderate | -0.37 | -0.00 | -0.00 | -0.00 |
| Synth | Resonant Filter Tamer | Instrument | Strong | -0.51 | -0.00 | -0.00 | -0.00 |
| Synth | Supersaw Smooth | Instrument | Moderate | -0.45 | -0.00 | -0.00 | -0.00 |
| Synth | Synth Air | Spectral Enhance | Moderate | -0.00 | +1.34 | +0.21 | +0.00 |
| Synth | Synth Lead Smooth | Instrument | Moderate | -0.39 | -0.00 | -0.00 | -0.00 |
| Vocal - Aggressive | Aggressive Presence | Hybrid Intelligence | Strong | +0.19 | +0.91 | +0.54 | -0.06 |
| Vocal - Aggressive | Gritty but Smooth | Vocal Integrity | Strong | -0.56 | +0.00 | -0.00 | -0.00 |
| Vocal - Aggressive | Metal Scream Tamer | Vocal Integrity | Extreme | -2.13 | -0.00 | -0.16 | -0.45 |
| Vocal - Aggressive | Punk Vocal | Vocal Integrity | Moderate | -0.41 | +0.00 | -0.00 | -0.08 |
| Vocal - Aggressive | Rap Vocal Clarity | Hybrid Intelligence | Moderate | -0.60 | +0.20 | -2.70 | -0.11 |
| Vocal - Aggressive | Rock Vocal Edge Control | Vocal Integrity | Strong | -0.75 | +0.00 | -0.01 | -0.17 |
| Vocal - Aggressive | Shout Peaks | Vocal Integrity | Strong | -0.77 | -0.00 | -0.02 | -0.22 |
| Vocal - Air & Presence | Air for Dark Recordings | Spectral Enhance | Strong | +0.87 | +1.42 | +0.66 | +0.01 |
| Vocal - Air & Presence | Air With Control | Hybrid Intelligence | Moderate | -0.17 | +0.53 | +0.22 | -0.06 |
| Vocal - Air & Presence | Airy Vocal | Spectral Enhance | Moderate | +0.19 | +0.58 | +0.17 | +0.00 |
| Vocal - Air & Presence | Breathy Air | Spectral Enhance | Strong | -0.00 | +0.60 | +0.06 | +0.00 |
| Vocal - Air & Presence | Harmonic Sheen | Spectral Enhance | Moderate | -0.01 | +0.60 | +0.04 | +0.00 |
| Vocal - Air & Presence | Presence Lift | Spectral Enhance | Moderate | +0.85 | +0.91 | +0.54 | +0.01 |
| Vocal - Air & Presence | Subtle Presence | Spectral Enhance | Gentle | +0.25 | +0.27 | +0.17 | +0.00 |
| Vocal - Bright Pop | Bright and Smooth | Hybrid Intelligence | Moderate | -0.49 | +0.57 | +0.06 | +0.00 |
| Vocal - Bright Pop | Glossy Pop Vocal | Hybrid Intelligence | Strong | -0.50 | +1.07 | +0.08 | -0.08 |
| Vocal - Bright Pop | Pop Air Max | Hybrid Intelligence | Extreme | +0.19 | +2.11 | +0.70 | -0.06 |
| Vocal - Bright Pop | Pop Backing Vocals | Hybrid Intelligence | Moderate | -0.58 | +0.37 | +0.04 | -0.11 |
| Vocal - Bright Pop | Pop Lead Polish | Hybrid Intelligence | Moderate | -0.23 | +0.69 | +0.28 | -0.07 |
| Vocal - Bright Pop | Pop Presence | Hybrid Intelligence | Moderate | +0.28 | +0.91 | +0.53 | -0.05 |
| Vocal - Bright Pop | Radio Ready Vocal | Hybrid Intelligence | Strong | -0.71 | +0.60 | +0.38 | -0.12 |
| Vocal - Broadcast | Broadcast Air | Hybrid Intelligence | Moderate | -0.49 | +0.37 | +0.04 | -0.08 |
| Vocal - Broadcast | Broadcast Live | Vocal Integrity | Moderate | -0.62 | +0.00 | -0.00 | -0.05 |
| Vocal - Broadcast | Broadcast Voice | Hybrid Intelligence | Strong | -0.93 | +0.12 | -2.71 | -0.14 |
| Vocal - Broadcast | News Read | Vocal Integrity | Moderate | -0.77 | +0.00 | -2.36 | -0.09 |
| Vocal - Broadcast | Phone-In Guest Helper | Vocal Integrity | Strong | -0.73 | +0.00 | -0.00 | -0.04 |
| Vocal - Broadcast | Radio Presenter | Hybrid Intelligence | Strong | -0.78 | +0.70 | +0.38 | -0.06 |
| Vocal - Broadcast | Sports Commentary | Vocal Integrity | Strong | -1.26 | -0.00 | -3.00 | -0.23 |
| Vocal - Dark Voice | Baritone Definition | Hybrid Intelligence | Moderate | +0.21 | +0.50 | +0.29 | -0.06 |
| Vocal - Dark Voice | Dark Voice Opener | Hybrid Intelligence | Strong | +0.35 | +0.92 | +0.53 | -0.04 |
| Vocal - Dark Voice | Dark Voice Sheen | Spectral Enhance | Moderate | -0.02 | +0.80 | +0.05 | +0.00 |
| Vocal - Dark Voice | Deep Voice Smoother | Vocal Integrity | Gentle | -0.00 | +0.00 | -0.00 | -0.05 |
| Vocal - Dark Voice | Dull Mic Rescue | Spectral Enhance | Strong | +1.11 | +1.68 | +0.83 | +0.02 |
| Vocal - Dark Voice | Low Voice Clarity | Vocal Integrity | Moderate | -0.00 | +0.00 | -0.00 | -0.04 |
| Vocal - Dark Voice | Warm but Clear | Hybrid Intelligence | Moderate | +0.15 | +0.60 | +0.35 | -0.03 |
| Vocal - De-Essing Support | Bright Vocal Esses | Vocal Integrity | Moderate | -1.25 | +0.00 | -3.57 | -0.07 |
| Vocal - De-Essing Support | Esses and Harshness | Vocal Integrity | Strong | -1.03 | +0.00 | -3.54 | -0.04 |
| Vocal - De-Essing Support | Lisp-Safe Sibilance | Vocal Integrity | Moderate | -0.66 | +0.00 | -3.20 | -0.05 |
| Vocal - De-Essing Support | Sibilance Before Air | Hybrid Intelligence | Moderate | -0.90 | +0.35 | -3.40 | -0.10 |
| Vocal - De-Essing Support | Sibilance Support | Vocal Integrity | Moderate | -0.81 | +0.00 | -3.32 | -0.09 |
| Vocal - De-Essing Support | Soft Esses | Vocal Integrity | Gentle | -0.59 | +0.00 | -2.36 | -0.07 |
| Vocal - De-Essing Support | Strong Sibilance Control | Vocal Integrity | Strong | -0.93 | +0.00 | -3.97 | -0.09 |
| Vocal - Harshness Control | Belting Edge Control | Vocal Integrity | Strong | -0.73 | -0.00 | -0.01 | -0.19 |
| Vocal - Harshness Control | Bright Mic Taming | Vocal Integrity | Strong | -2.48 | -0.00 | -0.75 | -0.01 |
| Vocal - Harshness Control | De-Harsh Vocal | Vocal Integrity | Moderate | -0.54 | +0.00 | -0.00 | -0.00 |
| Vocal - Harshness Control | Harshness Clamp | Vocal Integrity | Extreme | -2.40 | -0.00 | -0.08 | -0.24 |
| Vocal - Harshness Control | Nasal Honk Control | Vocal Integrity | Moderate | -0.00 | +0.00 | -0.00 | -0.00 |
| Vocal - Harshness Control | Soft Harshness Smoother | Vocal Integrity | Gentle | -0.24 | +0.00 | -0.00 | -0.00 |
| Vocal - Harshness Control | Upper-Mid Tamer | Vocal Integrity | Moderate | -1.08 | -0.00 | -0.02 | -0.00 |
| Vocal - High Detail | Crystal Vocal | Hybrid Intelligence | Strong | -0.27 | +1.11 | +0.09 | -0.02 |
| Vocal - High Detail | Detail Vocal | Hybrid Intelligence | Moderate | -0.19 | +0.38 | +0.04 | -0.05 |
| Vocal - High Detail | Detail Without Harshness | Hybrid Intelligence | Moderate | -0.44 | +0.44 | +0.04 | +0.00 |
| Vocal - High Detail | Hi-Fi Vocal | Hybrid Intelligence | Moderate | -0.22 | +0.37 | +0.04 | -0.02 |
| Vocal - High Detail | Precision Clean | Vocal Integrity | Strong | -0.13 | +0.00 | -0.00 | -0.03 |
| Vocal - High Detail | Studio Detail | Hybrid Intelligence | Moderate | +0.13 | +0.50 | +0.33 | -0.01 |
| Vocal - High Detail | Surgical Vocal Peaks | Vocal Integrity | Strong | -0.04 | +0.00 | -0.00 | -0.12 |
| Vocal - Intimate | Breath and Detail | Hybrid Intelligence | Moderate | -0.19 | +0.33 | +0.15 | -0.05 |
| Vocal - Intimate | Intimate Close Vocal | Vocal Integrity | Moderate | -0.37 | +0.00 | -0.00 | -0.03 |
| Vocal - Intimate | Intimate Sheen | Hybrid Intelligence | Moderate | -0.30 | +0.46 | +0.03 | -0.05 |
| Vocal - Intimate | Late Night Vocal | Vocal Integrity | Gentle | -0.38 | +0.00 | -0.01 | -0.04 |
| Vocal - Intimate | Proximity Smoother | Vocal Integrity | Moderate | -0.00 | +0.00 | -0.00 | -0.05 |
| Vocal - Intimate | Soft Close Mic | Vocal Integrity | Gentle | -0.14 | -0.00 | -0.00 | -0.01 |
| Vocal - Intimate | Whisper Air | Spectral Enhance | Moderate | -0.00 | +0.37 | +0.04 | +0.00 |
| Vocal - Natural Clarity | Clarity for Dense Mixes | Vocal Integrity | Strong | -0.87 | +0.00 | -0.01 | -0.12 |
| Vocal - Natural Clarity | Clarity Without Thinning | Vocal Integrity | Moderate | -0.41 | +0.00 | -0.00 | -0.02 |
| Vocal - Natural Clarity | Clear Lead Vocal | Vocal Integrity | Moderate | -0.44 | +0.00 | -0.00 | -0.07 |
| Vocal - Natural Clarity | Gentle Vocal Polish | Vocal Integrity | Gentle | -0.18 | +0.00 | -0.00 | -0.04 |
| Vocal - Natural Clarity | Natural Clarity Plus Air | Hybrid Intelligence | Moderate | -0.23 | +0.51 | +0.21 | -0.07 |
| Vocal - Natural Clarity | Open Vocal | Hybrid Intelligence | Moderate | -0.44 | +0.32 | +0.03 | -0.07 |
| Vocal - Natural Clarity | Steady Mic Resonance | Vocal Integrity | Moderate | -0.11 | -0.00 | -0.00 | -0.00 |
| Vocal - Podcast | Interview Pair | Vocal Integrity | Moderate | -0.48 | +0.00 | -0.00 | -0.07 |
| Vocal - Podcast | Podcast Guest Match | Vocal Integrity | Moderate | -0.28 | +0.00 | -0.00 | -0.02 |
| Vocal - Podcast | Podcast Host | Vocal Integrity | Moderate | -0.82 | +0.00 | -2.36 | -0.11 |
| Vocal - Podcast | Podcast Presence | Hybrid Intelligence | Moderate | -0.01 | +0.60 | +0.35 | -0.06 |
| Vocal - Podcast | Podcast Soft Touch | Vocal Integrity | Gentle | -0.18 | +0.00 | -0.00 | -0.04 |
| Vocal - Podcast | Untreated Room Help | Vocal Integrity | Strong | -0.27 | +0.00 | -0.00 | -0.01 |
| Vocal - Podcast | USB Mic Fixer | Vocal Integrity | Strong | -2.01 | -0.00 | -0.32 | -0.01 |
| Vocal - Soft & Smooth | Jazz Vocal | Vocal Integrity | Gentle | -0.16 | +0.00 | -0.00 | -0.02 |
| Vocal - Soft & Smooth | Lullaby | Vocal Integrity | Gentle | -0.20 | +0.00 | -0.00 | -0.05 |
| Vocal - Soft & Smooth | Silky Vocal | Hybrid Intelligence | Moderate | -0.60 | +0.25 | +0.02 | -0.09 |
| Vocal - Soft & Smooth | Smooth and Airy | Hybrid Intelligence | Moderate | -0.44 | +0.44 | +0.04 | -0.07 |
| Vocal - Soft & Smooth | Smooth Ballad | Vocal Integrity | Moderate | -0.48 | +0.00 | -0.00 | -0.05 |
| Vocal - Soft & Smooth | Soft Resonance Blanket | Vocal Integrity | Strong | -1.05 | +0.00 | -0.01 | -0.12 |
| Vocal - Soft & Smooth | Velvet Top | Vocal Integrity | Moderate | -1.06 | -0.00 | -0.39 | -0.01 |
| Vocal - Spoken Word | Audiobook Smooth | Vocal Integrity | Gentle | -0.56 | +0.00 | -1.98 | -0.07 |
| Vocal - Spoken Word | Narration Presence | Hybrid Intelligence | Moderate | -0.01 | +0.60 | +0.35 | -0.06 |
| Vocal - Spoken Word | Room Resonance Control | Vocal Integrity | Strong | -0.11 | +0.00 | -0.00 | -0.00 |
| Vocal - Spoken Word | Soft Spoken | Vocal Integrity | Gentle | -0.15 | +0.00 | -0.00 | -0.03 |
| Vocal - Spoken Word | Speech Intelligibility | Hybrid Intelligence | Moderate | +0.12 | +0.67 | +0.39 | -0.06 |
| Vocal - Spoken Word | Spoken Word Clarity | Vocal Integrity | Moderate | -0.44 | +0.00 | -0.00 | -0.07 |
| Vocal - Spoken Word | Voice-Over Polish | Vocal Integrity | Strong | -1.20 | +0.00 | -2.37 | -0.15 |


# Z-SPECTRA — architettura

**ZYGOTE Spectral Perception, Evaluation, Control & Transformation Architecture.** Documento di architettura di
ZYGOTE SPECTRAIR, versione 0.1. Le formule sono in [`docs/mathematics/dsp_formulation.md`](../mathematics/dsp_formulation.md),
le misure in [`docs/validation/benchmark_strategy.md`](../validation/benchmark_strategy.md) e nei report di
`Research/Reports/`, le ragioni delle scelte nelle note di ricerca (`docs/research/`) e nelle decisioni
(`docs/decisions/`).

## 1. Principi

1. **Non ogni picco è un problema, non ogni alta frequenza è un'opportunità.** Il motore stima che cosa è un
   picco (armonica che sta sull'inviluppo, picco che lo supera, rumore, formante che si muove, transitorio) e
   interviene solo sull'eccesso, con limiti espliciti.
2. **Relativo, non assoluto.** La rilevazione "soft" misura differenze di livello fra picchi vicini: è
   indipendente dal livello d'ingresso (lamentela ricorrente sulla modalità "hard" dei concorrenti).
3. **Coordinamento misurabile.** Soppressione ed enhancement non sono due processori in serie: le regole ZSCI e
   il budget ZSB sono codice verificato dai test e confrontato con la versione non coordinata (test 11.5).
4. **Sapere quando non intervenire.** Rumore di fondo, rumore senza struttura tonale, regioni fuori dal range,
   onset protetti e un budget di trasformazione limitano l'azione.
5. **Determinismo e tempo reale.** Nessuna rete neurale, nessuna allocazione, lock o I/O nel thread audio;
   risultati identici a ogni dimensione di blocco (test bit a bit).
6. **Distinto dai brevetti noti.** Maschere reali a fase zero nel dominio STFT, modello a picchi discreti con
   confronto "leave-one-out", nessun filtro a fase minima ricavato con Hilbert da un profilo, nessuna
   convoluzione con risposte ricavate dall'analisi ([`docs/decisions/patents.md`](../decisions/patents.md)).

## 2. Flusso del segnale

```
                    ┌──────────────────────────── percorso dry (ritardo = latenza) ───────────────────────────┐
ingresso ─ codifica │                                                                                          │
  L/R o M/S ────────┼─► STFT (N, H, sqrt-Hann) ─► X_c(m,k) ─┬─► ZAPE analisi (linkata, per canale, sidechain) │
                    │                                       │      │                                           │
 sidechain ─ HP/LP ─┼─► (canale di sola analisi, stesso clock) ─────┤                                           │
                    │                                       │      ▼                                           │
                    │                                       │   ZRCE/ZRCS  riduzione R_c(k)   ZHRE/ZAPEI  lift E(k)
                    │                                       │      │              ZSCI regole        │          │
                    │                                       │      └──────► ZSB budget (λ_r, λ_e) ◄──┘          │
                    │                                       │                     │                             │
                    │                                       │                ZTCE smoothing                     │
                    │                                       ▼                     ▼                             │
                    │                          Y_c = X_c · 10^((E−R)/20)   (o monitor: solo ridotto / solo aggiunto)
                    │                                       │                                                   │
                    │                                 ISTFT (WOLA)                                              │
                    │                                       │                                                   │
                    │        ZHRE generatore armonico (HP 3 kHz, ADAA, 2×, decorrelato) ─► + (solo armoniche, ritardo compensato)
                    │                                       │                                                   │
                    │                                 decodifica M/S                                            │
                    └───────────────────────────────────────┴─► mix dry/wet · gain match · output · delta ◄────┘
```

Latenza totale = `N − 1` (STFT) `+ 31` (coppia di filtri halfband del generatore armonico, sempre compensata
anche quando il generatore è spento, così la latenza non cambia con i parametri).

## 3. Sottosistemi

| Modulo | Responsabilità | Codice |
|---|---|---|
| **ZAPE** — Adaptive Perceptual Engine | spettro mediato nel tempo; modello a picchi; eccesso "leave-one-out" pesato; tonalità ERB; presenza (programma contro fondo); persistenza; onset; sibilanza; livello HF e riferimento lento; brillantezza | `Source/Engine/ZAPE/SpectralAnalyzer.*` |
| **ZRCE** — Resonance Character Engine | carattere del picco: armonica sull'inviluppo (eccesso ≈ 0), picco persistente (risonanza), picco mobile (formante), rumore (peso tonale ≈ 0), onset | nello stesso analizzatore e in `ResonanceControl` (fattori *moving*, *identity*, presenza, onset) |
| **ZRCS** — Resonance Control System | soglia soft/hard sull'eccesso, ginocchio, Depth, Detail, Selectivity, Tilt, range, Max Cut, protezioni, De-Ess | `Source/Engine/ZRCS/ResonanceControl.h` |
| **ZHRE** — Harmonic Reconstruction Engine | lift spettrale dinamico (Mid Air, High Air) e generatore armonico a banda limitata (solo armoniche) | `Source/Engine/ZHRE/SpectralAir.h`, `HarmonicExciter.*` |
| **ZAPEI** — Adaptive Perceptual Enhancement Intelligence | legge di livello (dettaglio debole sì, picchi forti meno), protezione rumore, brillantezza già presente, sibilanti | `SpectralAir::adaptiveScale` e guardie del generatore |
| **ZTCE** — Temporal Coherence Engine | smussatura in frequenza (0,25 ERB), attack/release dipendenti dalla frequenza, limite di velocità | `Source/Engine/ZTCE/*` |
| **ZSCI** — Spectral Coordination Intelligence | niente lift dove si riduce; niente armoniche sopra regioni HF soppresse; strategie dei modi | `SpectrairEngine::processFrame` |
| **ZSB** — Spectral Budget | vettore di trasformazione, costo quadratico, scala prima l'enhancement poi la riduzione | `Source/Engine/ZSB/SpectralBudget.h`, `SpectrairEngine::computeBudget` |

Interfacce: tutto il DSP è nella libreria `spectrair_dsp` (C++20, nessuna dipendenza da JUCE). Il plug-in
(`Source/Plugin`) traduce i parametri in `EngineSettings`, chiama `SpectrairEngine::process` e pubblica meter e
curve per la GUI con buffer lock-free (triple buffer). Il renderer offline (`Tools/RenderTool`) usa lo stesso
motore con le stesse impostazioni per nome, più la telemetria per frame.

## 4. Modi di qualità (latenza e costo)

| Modo | N (48 kHz) | Overlap | Latenza (campioni @ 48 kHz) | Uso |
|---|---|---|---|---|
| ECO | 1024 | 2 | 1054 (21,9 ms) | CPU minima, risoluzione 47 Hz |
| LOW LATENCY | 256 | 4 | 286 (6,0 ms) | tracking/live, risoluzione 187 Hz: solo medio-alte |
| BALANCED | 2048 | 4 | 2078 (43,3 ms) | default |
| HIGH QUALITY | 2048 | 8 | 2078 (43,3 ms) | evoluzione temporale più fine |
| ULTRA | 4096 | 8 | 4126 (86,0 ms) | massima risoluzione in frequenza (11,7 Hz) |

A 88,2/96 kHz N raddoppia, a 176,4/192 kHz quadruplica (latenza costante in millisecondi). Nessun modo è
"zero latency": il nome LOW LATENCY dichiara 6 ms. Le latenze sono esatte e verificate da test (impulso e null
in ogni modo a 44,1/48/96 kHz). Il cambio di modo ricostruisce il motore sul thread dei messaggi con
l'elaborazione sospesa e aggiorna la latenza riportata all'host (un breve silenzio è atteso).

## 5. Modi di elaborazione (strategie)

| Modo | Strategia nel motore | Impostazioni consigliate dalla GUI |
|---|---|---|
| Spectral Control | solo riduzione: lift e armoniche a zero | Depth 55 % |
| Spectral Enhance | solo enhancement: Depth a zero | Mid/High Air 35 %, Density 20 % |
| Hybrid Intelligence | entrambi, coordinati da ZSCI e ZSB | Depth 50 %, Air 25–30 %, Density 15 % |
| Vocal Integrity | Character Preservation ≥ 0,6 imposto | Character 80 %, Sibilance 80 %, De-Ess 20 % |
| Instrument | nessun vincolo aggiuntivo | Character 40 %, Selectivity 60 % |
| Mix Bus | Max Cut ≤ 6 dB, Ceiling ≤ 3 dB, budget dimezzato | Depth 30 %, Max Cut 4 dB, Budget 35 % |
| Creative Spectral | budget ignorato (interventi estremi consentiti, non trasparenti per definizione) | Depth 90 %, Density 60 %, Air 60 % |

## 6. Stereo e sidechain

- **L/R o M/S**: codifica M = (L+R)/2, S = (L−R)/2 prima della STFT, decodifica dopo; con M/S un segnale mono resta
  mono (test).
- **Link**: analisi condivisa sul massimo di potenza fra i canali; con link < 100 % ogni canale ha anche la
  propria analisi e la riduzione è la media pesata (dB) delle due.
- **Sidechain esterna** (bus stereo opzionale): somma mono filtrata HP/LP, trasformata sullo stesso clock dei
  frame come canale di sola analisi.
  - *Key*: la rilevazione usa lo spettro della sidechain e la riduzione si applica al segnale principale.
  - *Unmask*: riduzione aggiuntiva (fino a 9 dB × Amount) dove la sidechain è presente e il segnale principale le
    fa concorrenza (per esempio voce che chiede spazio a una base).

## 7. Monitoraggio

Output, **Delta** (uscita meno dry allineato: verificato esatto), **Reduction Only** (ciò che la soppressione toglie),
**Enhancement Only** (lift più armoniche), **Gain Match** (livello d'uscita allineato a quello d'ingresso su 1,5 s,
per confronti A/B onesti). In GUI: spettri d'ingresso e d'uscita, curve di riduzione e lift, range di lavoro,
attività di ogni modulo, uso del budget e scale λ, onset e sibilanti, picchi.

## 8. Tempo reale

`prepare()` alloca tutto; `process()` non alloca (test con contatore di allocazioni anche con sidechain, link
parziale, gain match), non usa lock, file o rete. Denormali azzerati (FTZ/DAZ). Le decisioni prese a ogni frame
valgono dal campione esatto del frame, indipendentemente dalla dimensione del blocco dell'host (test bit a bit
con blocchi da 1, 77 e 512 campioni).

## 9. Stato della versione 0.1 rispetto alla specifica

Implementato e misurato: tutti i sottosistemi sopra, 5 modi di qualità, 7 modi, L/R–M/S, link, sidechain Key e
Unmask, monitor, gain match, GUI, preset.
**Non ancora implementato** (dichiarato, nessun controllo decorativo): Presence/Brilliance come controlli separati
(coperti da Mid/High Air), Spectral Contrast, Adaptive Link per frequenza, analisi multirisoluzione con finestre
diverse nello stesso modo (oggi una risoluzione per modo), modo a latenza quasi zero con banco IIR, LUFS,
multicanale oltre lo stereo, macOS. Vedi [`technical_roadmap.md`](technical_roadmap.md).

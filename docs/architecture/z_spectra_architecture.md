# Z-SPECTRA — architettura

**ZYGOTE Spectral Perception, Evaluation, Control & Transformation Architecture.** Documento di architettura di
ZYGOTE SPECTRAIR, versione 0.3. Le formule sono in [`docs/mathematics/dsp_formulation.md`](../mathematics/dsp_formulation.md),
le misure in [`docs/validation/benchmark_strategy.md`](../validation/benchmark_strategy.md) e nei report di
`Research/Reports/`, le ragioni delle scelte nelle note di ricerca (`docs/research/`) e nelle decisioni
(`docs/decisions/`).

## 1. Principi

1. **Non ogni picco è un problema, non ogni alta frequenza è un'opportunità.** Il motore stima che cosa è un
   picco (armonica che sta sull'inviluppo, picco che lo supera, rumore, formante, transitorio) e interviene solo
   sull'eccesso udibile, con limiti espliciti.
2. **Relativo, non assoluto.** La rilevazione "soft" misura differenze di livello fra picchi: è indipendente dal
   livello d'ingresso.
3. **Il tempo decide.** Una risonanza sta ferma, una formante o una nota no: la persistenza e i confronti di lungo
   periodo separano le due cose dove un singolo frame non può; e un'intera canzone, imparata una volta, separa anche la formante
   di una nota tenuta (v0.3).
4. **Coordinamento misurabile.** Soppressione ed enhancement non sono due processori in serie: le regole ZSCI e
   il budget ZSB sono codice verificato dai test e confrontato con la versione non coordinata.
5. **Sapere quando non intervenire.** Rumore di fondo, risonanze coperte dal resto del suono, regioni fuori dal range,
   onset protetti e un budget di trasformazione limitano l'azione.
6. **Determinismo e tempo reale.** Nessuna rete neurale, nessuna allocazione, lock o I/O nel thread audio;
   risultati identici a ogni dimensione di blocco (test bit a bit).
7. **Distinto dai brevetti noti** ([`docs/decisions/patents.md`](../decisions/patents.md)).

## 2. Flusso del segnale

```
                    ┌──────────────────────────── percorso dry (ritardo = latenza) ───────────────────────────┐
ingresso ─ codifica │                                                                                          │
  L/R o M/S ────────┼─► STFT (N, H, sqrt-Hann) ─► X_c(m,k) ─┬─► ZAPE (linkata, per canale, sidechain)          │
                    │      │                                │      ▲  ▲  ▲                                     │
                    │      ├─► analisi lunga 8192 (basso) ──┼──────┘  │  │                                     │
                    │      ├─► frame da 43 ms: formanti ────┼─────────┘  │                                     │
                    │      └─► gobbe e note di lungo periodo┼────────────┘ ◄── profilo del brano (v0.3)        │
 sidechain ─ HP/LP ─┼─► (sola analisi, stesso clock) ───────┤      ▼                                           │
                    │                                       │   evidenza ─► udibilità (mascheramento)          │
                    │                                       │      ▼                                           │
                    │                                       │   ZRCE/ZRCS riduzione R_c(k)     ZHRE/ZAPEI lift E(k)
                    │                                       │      └────► ZSCI regole ─► ZSB budget ◄──┘       │
                    │                                       │                     │                            │
                    │                                       │                ZTCE smoothing                    │
                    │                                       ▼                     ▼                            │
                    │      modi STFT:     Y_c = X_c · 10^((E−R)/20) ─► ISTFT (WOLA)                            │
                    │      Zero Latency:  12 campane + 2 filtri d'aria a variabili di stato seguono R ed E     │
                    │                                       │                                                  │
                    │   generatore armonico (4×, ADAA, decorrelato) + Restore ─► +  (ritardo compensato)       │
                    │                                       │                                                  │
                    │                                 decodifica M/S                                           │
                    │                                       │                                                  │
                    │                 match con il riferimento (29 campane fisse, v0.3)                         │
                    └───────────────────────────────────────┴─► mix · gain match (LUFS) · output · limitatore ◄┘
```

Latenza = `N − 1` (STFT) + 69 campioni del generatore (37 in Eco e Low Latency), compensati anche quando è spento, così la
latenza non cambia con i parametri. Zero Latency: 0. Il limitatore true-peak, quando è scelto, ne aggiunge 88 a 48 kHz.

## 3. Sottosistemi

| Modulo | Responsabilità | Codice |
|---|---|---|
| **ZAPE** — Adaptive Perceptual Engine | spettro mediato; picchi; eccesso "leave-one-out"; persistenza legata agli eventi; tonalità; presenza; onset; sibilanza; brillantezza | `Source/Engine/ZAPE/SpectralAnalyzer.*` |
| — banda bassa | FFT da 8192 punti sui campioni passati; sotto 500–2500 Hz vale il maggiore fra i suoi tagli e quelli principali | stesso analizzatore, `SpectrairEngine::runLowBandAnalysis` |
| — lungo periodo | gobbe a 1–3 e 2–6 ERB (parziali con parziali, rumore con rumore), profilo delle note | `SpectralAnalyzer::updateBumps`, `updateNotes`, `noteBumps` |
| — formanti | LPC di ordine 12, F1–F3, maschera, confidenza di voce | `Source/Engine/ZAPE/FormantTracker.*` |
| — udibilità | modello di mascheramento su 0,5 Bark | `Source/Engine/ZAPE/MaskingModel.*` |
| — profilo del brano *(v0.3)* | evidenza di lungo periodo senza oblio, fondo, voce, spettro medio; giudizio sulle voci | `Source/Engine/ZAPE/LongTermEvidence.*`, `Source/Engine/SongProfile.h` |
| **ZRCE** — Resonance Character Engine | carattere del picco: armonica, risonanza, picco mobile, formante, rumore; conferma delle risonanze ferme, diversa sulle voci | fattori in `ResonanceControl` |
| **ZRCS** — Resonance Control System | soglia, ginocchio, Depth, Detail, Selectivity, Tilt, range, Max Cut con pendenza, bande, protezioni, De-Ess | `Source/Engine/ZRCS/ResonanceControl.h`, `BandCurves.h` |
| — banco a latenza zero | campane e shelf che seguono la curva | `Source/Engine/ZRCS/DynamicBank.*` |
| — Zero Latency veloce *(v0.3)* | tagli noti in attesa fra le note, analisi corta che fa da ponte, campane pronte al primo campione | `SpectrairEngine::analyseMoment`, `bridge`, `primeKnown` |
| **ZHRE** — Harmonic Reconstruction Engine | lift dinamico, generatore armonico con Timbre, restauro della banda (v0.6: soffio e armoniche, livello stimato per terzo d'ottava) | `Source/Engine/ZHRE/SpectralAir.h`, `HarmonicExciter.*`, `BandRestorer.*`, `LostBand.*` |
| **ZAPEI** — Adaptive Perceptual Enhancement Intelligence | dettaglio debole sì, picchi forti meno; protezione di rumore, sibilanti, sorgenti brillanti | `SpectralAir::adaptiveScale` e guardie del generatore |
| **ZTCE** — Temporal Coherence Engine | smussatura in frequenza (0,25 ERB), attack/release per frequenza e per banda, limite di velocità | `Source/Engine/ZTCE/*` |
| **ZSCI** — Spectral Coordination Intelligence | niente lift dove si riduce né sulle risonanze confermate; niente armoniche sopra regioni soppresse; strategie dei modi | `SpectrairEngine` |
| **ZSB** — Spectral Budget | vettore di trasformazione, costo quadratico, scala prima l'enhancement poi la riduzione | `Source/Engine/ZSB/SpectralBudget.h`, `computeBudget` |
| **ZRM** — Reference Match *(v0.3)* | spettro medio di brano e riferimento, curva calcolata una volta, filtri fissi sull'uscita | `Source/Engine/ZRM/*` |
| **ZLS** — Learn Search *(v0.3; rifatto nella v0.6)* | un orecchio che conta i suoni diversi dice che cosa sporge e non è della sorgente, con quanto dubbio; poi decine di impostazioni e le bande libere provate sul motore; tre proposte | `Source/Engine/ZLS/SoundEvidence.*`, `SettingsSearch.*` |
| **ZLD** — Learned Detector *(v0.4)* | rete 15 → 24 → 12 → 1 per banda di mezzo ERB, addestrata su voci con risonanze aggiunte: probabilità di una risonanza aggiunta, che sulle voci pesa il taglio delle regole | `Source/Engine/ZLD/*` |
| **ZLINK** — istanze che si parlano *(v0.4)* | bacheca lock-free nel processo dell'host: spettri delle istanze su frame di 20 ms della timeline, gruppi A–H, ruoli; la regola Unmask fa spazio ai ruoli più alti | `Source/Engine/ZLINK/LinkBoard.*`, `SpectrairEngine::setLinkKey` |
| — Tonal Focus *(v0.4)* | mediane di Fitzgerald (7 frame × 17 bin), quota tonale per bin che pesa il taglio | `Source/Engine/ZTCE/TonalMask.h` |
| — conferma dal rumore *(v0.5)* | forma media dei frame rumorosi (respiri, fricative): sulle voci conferma le risonanze che si vedono anche lì e ritira il taglio su ciò che mostra solo la voce | `SpectralAnalyzer::updateNoiseEvidence`, `ResonanceControl` |
| — Algorithm *(v0.5)* | v0.4 o v0.5 del motore; le sessioni vecchie restano sulla v0.4 campione per campione | `EngineSettings::algorithm`, `ParameterLayout` |
| — canali *(v0.4)* | fino a 16 canali: gruppi che condividono analisi e taglio, LFE non elaborato, pesi BS.1770 | `Source/Engine/Channels.h`, `Source/Plugin/ChannelLayout.*` |

Interfacce: tutto il DSP è nella libreria `spectrair_dsp` (C++20, nessuna dipendenza da JUCE). Il plug-in (`Source/Plugin`)
traduce i parametri in `EngineSettings`, chiama `SpectrairEngine::process` e pubblica meter e curve per la GUI con buffer
lock-free. Il renderer offline (`Tools/RenderTool`) usa lo stesso motore, più la telemetria per frame.

## 4. Modi di qualità (latenza e costo)

| Modo | N (48 kHz) | Overlap | Latenza (campioni @ 48 kHz) | Uso |
|---|---|---|---|---|
| ECO | 1024 | 2 | 1060 (22,1 ms) | CPU minima: un'analisi ogni due frame, più gli attacchi |
| LOW LATENCY | 2048 (solo analisi, come Zero Latency) | 8 | 292 (6,1 ms) | tracking: dalla v0.4 i filtri dello Zero Latency con l'audio ritardato di 6 ms (l'analisi è in anticipo); nella v0.3 STFT di 256 punti, 187 Hz per bin |
| BALANCED | 2048 | 4 | 2116 (44,1 ms) | default |
| HIGH QUALITY | 2048 | 8 | 2116 (44,1 ms) | evoluzione temporale più fine |
| ULTRA | 4096 | 8 | 4164 (86,8 ms) | massima risoluzione in frequenza (11,7 Hz) |
| ZERO LATENCY | 2048 (solo analisi; più una da 1024 per i primi istanti, v0.3) | 8 | **0** | dal vivo: filtri IIR guidati dall'analisi |

A 88,2/96 kHz N raddoppia, a 176,4/192 kHz quadruplica (latenza costante in millisecondi). *Zero Latency* si chiama così perché non
trattiene nessun campione (verificato: ogni campione d'uscita contiene quello d'ingresso dello stesso istante); ciò che arriva
tardi è il guadagno. Le latenze sono esatte e verificate dai test in ogni modo a 44,1/48/96 kHz. Il cambio di modo ricostruisce il
motore sul thread dei messaggi con l'elaborazione sospesa e aggiorna la latenza riportata all'host (breve silenzio).

## 5. Modi di elaborazione (strategie)

| Modo | Strategia nel motore | Impostazioni consigliate dalla GUI |
|---|---|---|
| Spectral Control | solo riduzione: lift, armoniche e restauro a zero | Depth 55 % |
| Spectral Enhance | solo enhancement: Depth a zero | Mid/High Air 35 %, Density 20 % |
| Hybrid Intelligence | entrambi, coordinati; quanto più riconosce una voce, tanto più lavora come Vocal Integrity | Depth 50 %, Air 25–30 %, Density 15 % |
| Vocal Integrity | formanti seguite, Character ≥ 0,6, soglia 1,1 dB più alta e taglio più ripido sulle risonanze confermate, memoria di 10 s, niente profilo delle note | Character 80 %, Sibilance 80 %, De-Ess 20 % |
| Instrument | nessun vincolo aggiuntivo | Character 40 %, Selectivity 60 % |
| Mix Bus | Max Cut ≤ 6 dB senza pendenza positiva, Ceiling ≤ 3 dB, budget dimezzato | Depth 30 %, Max Cut 4 dB, Budget 35 % |
| Creative Spectral | budget ignorato (non trasparente per definizione) | Depth 90 %, Density 60 %, Air 60 % |

## 6. Stereo e sidechain

- **L/R o M/S**: codifica M = (L+R)/2, S = (L−R)/2 prima dell'elaborazione, decodifica dopo; un segnale mono resta mono (test).
  In M/S i tagli e l'aria si possono spostare verso il centro o i lati, separatamente.
- **Link**: analisi condivisa sul massimo di potenza fra i canali; con link < 100 % ogni canale ha anche la propria analisi e la
  riduzione è la media pesata (dB) delle due. **Link adattivo**: dove i canali sono coerenti il link sale verso 1.
- **Sidechain esterna** (bus stereo opzionale): somma mono filtrata HP/LP, trasformata sullo stesso clock dei frame.
  *Key*: la rilevazione usa la sidechain e la riduzione si applica al segnale principale. *Unmask*: riduzione aggiuntiva (fino a
  9 dB × Amount) dove la sidechain è presente e il segnale principale le fa concorrenza.

## 7. Monitoraggio

Output, **Delta** (uscita meno dry allineato: verificato esatto), **Reduction Only**, **Enhancement Only**, ascolto di una banda: una
seconda versione sintetizzata accanto a quella principale, che resta sempre il segnale elaborato, così ascoltare non cambia
l'elaborazione (ingresso − tolto + aggiunto = uscita, test). **Gain Match** a loudness uguale. In GUI: spettri, curve, risonanze con
nota, cronologia di 8 s, attività dei moduli, budget, LUFS M/S/I.

## 8. Tempo reale, thread e CPU

*(v0.3)* Tre lavori stanno fuori dal thread audio. **Profilo del brano**: il thread audio lo impara e ogni mezzo secondo ne consegna una copia
(triplo buffer); quello dei messaggi tiene quello della sessione e lo rimanda al motore. Da file: un secondo motore in un thread di sottofondo.
**Riferimento**: file letto e misurato in sottofondo, curva calcolata sul thread dei messaggi, consegnata al motore, che la raggiunge in 2 s.
**LEARN**: il thread audio copia 8 s di ingresso (pause escluse) in un buffer già allocato; la ricerca usa fino a sei thread a priorità bassa.
Con un profilo in uso, ogni ripartenza (reset dell'host o inizio della riproduzione) riparte dallo stesso stato: bounce identici bit a bit (test).


`prepare()` alloca tutto; `process()` non alloca (test con contatore di allocazioni), non usa lock, file o rete. Denormali azzerati.
Le decisioni prese a ogni frame valgono dal campione esatto del frame, qualunque sia il blocco dell'host (test bit a bit con blocchi
da 1, 77 e 512 campioni). I cicli interni stanno in una tabella di kernel (AVX2 + FMA o portabile, scelta all'avvio); generatore,
silenzio, canali collegati ed Eco evitano il lavoro inutile (§10 della formulazione). CPU misurata in
`Research/Reports/PERF_v0.3.md`: Balanced circa 4 % di un core a 48 kHz nel caso tipico, 10 % nel peggiore (con il match); Zero Latency circa 5 % e 14 %.

## 9. Plug-in e interfaccia

- 94 parametri (i 37 della v0.1 con gli stessi identificatori e ordine, 12 della v0.2, 6 bande × 7, 3 della v0.3). Ascolto, bypass, qualità,
  gain match, limitatore, uso del profilo e match non fanno parte di preset e A/B.
- La sessione contiene anche il profilo del brano e lo spettro del riferimento (`Source/Engine/SessionData.*`: blocchi con etichetta, leggibili
  da versioni più vecchie e più nuove).
- `Source/Presets`: gestore dei preset con ricerca e tag, slot A/B con morphing (`SettingsSlots`) che vivono nel processore e
  sopravvivono alla chiusura della finestra (nella v0.2 l'editor ne teneva una copia: persi alla chiusura, corretto nella v0.3).
- `Source/UI`: display modificabile (`SpectrumDisplay`), browser (`PresetBrowser`), preferenze d'interfaccia comuni a tutte le sessioni.

## 10. Stato rispetto alla specifica

Implementato e misurato: tutti i sottosistemi sopra. **Non ancora implementato** (dichiarato, nessun controllo decorativo): Presence e
Brilliance come controlli separati (coperti da Mid/High Air), Spectral Contrast, Ambisonics, macOS. Vedi
[`technical_roadmap.md`](technical_roadmap.md).

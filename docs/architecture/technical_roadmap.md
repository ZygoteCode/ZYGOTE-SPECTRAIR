# Roadmap tecnica (milestone e criteri di accettazione)

Stato al 2026-12-20, versione 0.1.0. Ogni milestone ha criteri verificabili; non si passa alla successiva con
errori critici aperti.

| Milestone | Contenuto | Criteri di accettazione | Stato |
|---|---|---|---|
| **M0** Audit | repository, toolchain, dipendenze, vincoli | build pulita, licenze chiarite | **fatto** (DEVELOPMENT_LOG, `docs/decisions/licensing.md`) |
| **M1** Ricerca | concorrenti, letteratura, psicoacustica, lamentele, brevetti | 3 documenti di ricerca con fonti etichettate | **fatto** (`docs/research/`, `docs/decisions/patents.md`) |
| **M2** Fondamenta DSP | FFT, STFT/WOLA, scale ERB, buffer, parametri | ricostruzione < 2·10⁻⁵, latenza esatta, zero allocazioni | **fatto** (test) |
| **M3** Analisi | modello a picchi, tonalità, presenza, persistenza, onset, sibilanti | selettività su armoniche, falsi positivi bassi su rumore e voce pulita | **fatto** (E01–E04, test) |
| **M4** Controllo risonanze | soglia soft/hard, Depth, Detail, Selectivity, Max Cut, Tilt, range, protezioni | ≥ 3 dB sulla risonanza, < 0,3 dB sulle altre armoniche, Max Cut mai superato, indipendenza dal livello | **fatto** (test) |
| **M5** Ricostruzione armonica | lift dinamico, generatore armonico ADAA + 2× | componenti non armoniche < −60 dB, nessuna armonica dalla banda bassa | **fatto** (test, misure) |
| **M6** Coerenza temporale | smussatura frequenza/tempo, limiti di velocità | nessun bin isolato, invarianza a blocchi | **fatto**; rumore musicale da misurare con indicatore validato |
| **M7** Coordinamento | ZSCI, ZSB | test A/B/C/D; budget che scala prima l'enhancement | **fatto** per il budget (test); report A/B/C/D in `Research/Reports/` |
| **M8** Stereo e sidechain | L/R, M/S, link, Key, Unmask | mono resta mono, sidechain efficace | **fatto** (test); Adaptive Link per frequenza **da fare** |
| **M9** GUI | display spettrale, attività, pagine, preset, A/B, undo | snapshot, nessun lavoro nel thread audio | **fatto** |
| **M10** Preset | libreria per categorie con descrizioni | validazione automatica di tutti i file | prima libreria nella v0.1 (vedi CHANGELOG); obiettivo 250+ |
| **M11** Validazione | benchmark sintetici, voce reale, ascolti | report riproducibili | sintetici e VocalSet in corso; **ascolti da fare** |
| **M12** Ottimizzazione | CPU, memoria | CPU misurata per modo | misura nella v0.1; SIMD **da fare** |
| **M13** Compatibilità | DAW principali | prove reali | **da fare** (serve il proprietario) |
| **M14** Release candidate | stabilità, installazione, recall | checklist | **da fare** |

## Prossimi passi tecnici (in ordine)
1. Indicatore oggettivo di rumore musicale (curtosi spettrale, Torcoli 2019) nella regressione.
2. Analisi multirisoluzione nello stesso modo (finestra corta per gli onset, lunga per le basse) con un unico
   percorso di applicazione.
3. Modo a latenza quasi zero con banco di sezioni IIR parametriche guidate dall'analisi (dynamic EQ classico).
4. Adaptive Link per frequenza; Max Cut con curva per frequenza (richiesta documentata nelle recensioni).
5. Taratura delle soglie su registrazioni reali e test d'ascolto a loudness allineata.
6. Revisione brevettuale professionale prima di qualunque distribuzione commerciale.

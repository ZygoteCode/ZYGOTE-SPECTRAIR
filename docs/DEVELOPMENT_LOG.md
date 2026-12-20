# ZYGOTE SPECTRAIR — Diario di sviluppo

Registro cronologico delle decisioni, degli errori trovati e delle misure. Le date sono assolute.

## 2026-12-20 · M0 · Audit del repository e dell'ambiente
**Richiesta del proprietario**: nuovo progetto separato da ZYGOTE COMP, specifica "ZYGOTE SPECTRAIR — Master
Engineering & Research Specification"; README in inglese; ricerca con agenti in parallelo; stesso stile grafico di
ZYGOTE COMP; commit + push a ogni blocco; a ogni aggiornamento importante una release completa (non pre-release)
con changelog in inglese e VST3.

**Audit**: nessun codice esistente (cartella e repository nuovi). Toolchain verificata: Visual Studio con MSVC,
CMake 4.3 e Ninja inclusi, Git, GitHub CLI autenticata, Python 3.11. Dipendenze: JUCE 9.0.7 e Catch2 3.16.1 alle
stesse versioni fissate dei progetti fratelli (copiate dalla cartella di ZYGOTE COMP, sola lettura; lo script
`scripts/fetch_dependencies.ps1` le riscarica dalle sorgenti ufficiali). Codici del plug-in: produttore `Zygt`,
plug-in `ZgSa` (nessuna collisione con i progetti fratelli).

**Vincoli**: progetto distinto da ZYGOTE COMP (i file di COMP si leggono soltanto, per riusare script e stile
grafico); licenza AGPL-3.0 per via di JUCE (docs/decisions/licensing.md); nessuna dipendenza oltre lo stack
dichiarato senza approvazione; nessun materiale audio protetto nel repository.

## 2026-12-20 · M1 (in corso) · Ricerca
Sei filoni in parallelo, note con fonti etichettate in `docs/research/research_notes/Risonanze spettrali e aria
armonica/`: soothe2/soothe3; Fresh Air ed exciter; concorrenza estesa (dynamic EQ e resonance tamer); letteratura
scientifica sull'elaborazione STFT e sugli artefatti; psicoacustica; lamentele degli utilizzatori.

## 2026-12-20 · M2 (prima parte) · Fondamenta DSP
FFT reale propria (verificata contro una DFT diretta fino a N = 4096), STFT in streaming con overlap-add pesato
(finestre sqrt-Hann in analisi e sintesi, normalizzazione 2H/N), scale ERB/Bark/Mel. Misure: ricostruzione con
errore massimo < 2·10⁻⁵ (float) per N = 256…4096, overlap 2/4/8, blocchi da 1, 37 e 512 campioni; latenza
costante **N − 1 campioni** (dimostrazione: un campione è completo quando arriva l'ultimo frame che lo contiene,
al più N − 1 campioni dopo); nessuna allocazione durante l'elaborazione. Un valore atteso del test ERB era
calcolato male (40,2 invece di 40,88 ERB fra 20 Hz e 20 kHz): corretto il test, non il codice.

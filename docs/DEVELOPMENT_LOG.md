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

## 2026-12-20 · M1 · Ricerca
Sei filoni in parallelo (agenti), note con fonti etichettate in `docs/research/research_notes/Risonanze spettrali e
aria armonica/`: soothe2/soothe3; Fresh Air ed exciter; concorrenza estesa (dynamic EQ e resonance tamer);
letteratura scientifica sull'elaborazione STFT e sugli artefatti; psicoacustica; lamentele degli utilizzatori.
Sintesi: `docs/research/reports/`, `competitive_analysis.md`, `scientific_literature.md`, `user_pain_points.md`.
Risultati che hanno cambiato il progetto: due brevetti oeksound (US10587238B2, FI131506B1) → regole di progetto
in `docs/decisions/patents.md` (maschere STFT a fase zero, modello a picchi "leave-one-out", niente filtri a fase
minima ricavati con Hilbert, niente rilevatore "spettro meno spettro smussato" nel motore); nessun concorrente
coordina soppressione e generazione armonica (spazio di differenziazione); le lamentele più ripetute sono il
suono spento per eccesso di intervento e la profondità difficile da impostare (→ Gain Match, Delta, budget,
protezioni).

## 2026-12-20 · M2 (prima parte) · Fondamenta DSP
FFT reale propria (verificata contro una DFT diretta fino a N = 4096), STFT in streaming con overlap-add pesato
(finestre sqrt-Hann in analisi e sintesi, normalizzazione 2H/N), scale ERB/Bark/Mel. Misure: ricostruzione con
errore massimo < 2·10⁻⁵ (float) per N = 256…4096, overlap 2/4/8, blocchi da 1, 37 e 512 campioni; latenza
costante **N − 1 campioni** (dimostrazione: un campione è completo quando arriva l'ultimo frame che lo contiene,
al più N − 1 campioni dopo); nessuna allocazione durante l'elaborazione. Un valore atteso del test ERB era
calcolato male (40,2 invece di 40,88 ERB fra 20 Hz e 20 kHz): corretto il test, non il codice.

## 2026-12-20 · M3–M8 · Motore Z-SPECTRA
**Implementazione** (`docs/architecture/z_spectra_architecture.md`, `docs/mathematics/dsp_formulation.md`):
ZAPE (spettro mediato, picchi con qualità morbida, eccesso "leave-one-out" pesato per tipo e livello, tonalità,
presenza, persistenza, onset, sibilanza, livello HF, brillantezza), ZRCS, ZTCE, ZHRE (lift dinamico e generatore
armonico ADAA + 2×), ZAPEI, ZSCI, ZSB; 5 modi di qualità, 7 modi, L/R e M/S, link, sidechain Key/Unmask,
monitor, gain match.

**Esperimenti prima del codice**: E01 (la media locale dello spettro dà falsi positivi di 27–48 dB sulle
armoniche; l'inviluppo dei picchi informato da f0 funziona sui toni gravi ma non su toni acuti e voce), E02
(eccesso di ogni picco rispetto ai vicini escluso sé stesso: contrasto 10,9 dB contro 0,5 sul tono, ma sulla voce
le formanti hanno la stessa firma di una risonanza → persistenza e protezione del carattere).

**Errori trovati e corretti** (in ordine; ognuno trovato da una misura o da un test):
1. *Guardia sul rumore per bin*: un minimo lento per bin segue il livello di un tono stazionario e bloccava la
   riduzione (−2 dB invece dei 6 attesi). Sostituita dalla "presenza" (soglia assoluta + minimo solo nelle zone
   rumorose).
2. *Danno collaterale sulla voce*: la prima misura (bin lineari) era dominata dalle fricative; misura per bande
   ERB e per segmento; De-Ess separato da Sibilance Protection.
3. *Exciter applicato dall'inizio del blocco*: l'intensità decisa a ogni frame valeva dal primo campione del
   blocco, quindi l'uscita dipendeva dalla dimensione del blocco (test bit a bit fallito); elaborazione spezzata
   ai confini dei frame.
4. *Test del budget non significativo*: il segnale non trasformava abbastanza; diviso in due casi (enhancement
   ceduto per primo; riduzione scalata quando non c'è enhancement da cedere).
5. *Picchi casuali del rumore presi per risonanze* (snapshot della GUI: −8 dB a 14 kHz dopo le sibilanti):
   eccesso istantaneo pesato per la tonalità.
6. *Falso eccesso di 27 dB in cima a una serie armonica*: il rumore in decadimento 50 dB sotto gli ultimi parziali
   (e reso "tonale" dalla finestra della tonalità) trascinava giù la retta dei vicini. Due ipotesi sbagliate prima
   della diagnosi con la telemetria dell'analizzatore; correzione: vicini pesati per livello simile (18–30 dB) e
   per tipo (tonalità simile).
7. *Risonanza nel rumore non più vista* dopo la correzione 5: i vicini venivano pesati per tonalità assoluta;
   ora per somiglianza di tipo, e nel rumore conta solo l'evidenza persistente.
8. *CPU*: oltre il 25 % di un core in Balanced (oltre il tempo reale a 96 kHz in High Quality). Profilo dal codice:
   `exp()` per bin per picco, kernel gaussiano largo per la tonalità, `pow()` nel budget, modulo intero nel FIR.
   Ottimizzazioni: gaussiana tabulata, somme prefisse, budget linearizzato, FIR a buffer doppio, log/exp veloci.
9. *Log veloce sbagliato*: i miei primi coefficienti avevano 0,3 unità di errore (0,9 dB); l'analisi dipendeva dal
   livello d'ingresso. L'ha preso il test di indipendenza dal livello; nuovi coefficienti (errore 2·10⁻⁶) e test
   di accuratezza dedicato.
10. *Soglia assoluta per bin*: le valli fra i parziali commutavano la soglia; ora sul livello dell'intorno ERB.

## 2026-12-20 · M9–M10 · Plug-in, GUI, preset
Plug-in JUCE con 37 parametri, bus sidechain stereo opzionale, cambio di qualità sul thread dei messaggi,
bypass senza clic con latenza mantenuta. GUI con la stessa identità di ZYGOTE COMP (tema, manopole, font):
display spettrale, pannello di attività, pagine, A/B, undo/redo, copy/paste, finestra scalabile; strumento di
snapshot offline. 255 preset in 36 categorie, generati da uno script con un obiettivo per preset e validati dai
test (schema, campi, valori finiti in elaborazione) e dalla verifica oggettiva del report di validazione.

## 2026-12-21 · M11 · Validazione v0.1 (`Research/Reports/VALIDATION_v0.1.md`)
La prima esecuzione della suite di validazione ha trovato due errori, uno nel motore e uno nella misura.

11. *Harmonic Density abbassava gli acuti.* Il test di coordinamento A/B/C/D mostrava −1,05 dB nella banda dell'aria
    con il solo enhancement (B). Ipotesi: il saturatore tanh meno la sua pendenza per piccoli segnali contiene ancora
    una componente in fase con l'ingresso (termine cubico: alla fondamentale tre volte la terza armonica), che sommata
    in parallelo taglia la banda d'ingresso. Verifica: calo alla fondamentale proporzionale ad A² e a Density (seno a
    12 kHz: −0,04 dB ad ampiezza 0,03, −0,40 a 0,1, −4,1 a 0,3). Test scritto prima della correzione (falliva: −4,12 dB
    da solo, −6,24 dB per un tono debole accanto a uno forte, +1,84 dB sul tono forte ruotato in fase dai filtri
    d'uscita). Correzione in quattro passi, ognuno misurato: regressione a due bande (residuo −1,72 dB: la divisione
    IIR ruota la fase e due guadagni diversi lasciano un errore in quadratura); quattro regressori in cascata (−0,19 dB);
    i coefficienti aggiornati a gradini ogni 8 campioni creavano componenti non armoniche a −70 dB (prima −152);
    interpolazione lineare −77 dB; correlazioni mediate a due poli (l'ondulazione a 2f andava in aliasing alla
    frequenza di soluzione) −111 dB. CPU invariata entro il rumore di misura (la cache di F(u_{n−1}) dimezza le chiamate
    trascendenti). Effetto sulle vocali sintetiche, 9–14 kHz, Density 0,5: da −1,94 a +0,50 dB.
12. *Valli riempite dalla misura.* Il tono con vibrato mostrava +9,9 dB in una valle fra le armoniche (−54 dB rispetto
    alla banda più forte); identico con Depth 0 e senza vibrato, quindi non era il processore (null test −131 dB).
    Causa: l'uscita allineata alla latenza aveva gli ultimi campioni a zero e i frame di analisi a cavallo del gradino
    spargevano energia nelle valli. Correzione nel banco di prova (`zsp/render.py`): silenzio aggiunto in coda prima
    del rendering, uscita allineata completa, telemetria troncata alla fine originale. Con la misura corretta il caso
    dà −0,000 dB con Depth 0 e −0,13 dB di peggior banda con le impostazioni di default. Le cifre "peggior banda"
    degli esperimenti E03/E04 riportate più sopra erano gonfiate da questo errore; valgono quelle del report di
    validazione.
13. *Coordinamento debole.* Con l'exciter corretto il test A/B/C/D mostrava D appena migliore di C (banda della
    risonanza +0,30 contro +0,48 dB). Misura sulle curve applicate: dove il motore tagliava più di 1 dB l'aria
    aggiungeva ancora 0,81 dB (1,32 senza coordinamento). Cause: i tagli del rilevamento soft sono piccoli (mediana
    0,48 dB, 90° percentile 1,41 dB) mentre la regola ZSCI bloccava il lift solo fra 0,5 e 3 dB (un taglio di 1 dB
    toglieva il 10 % del lift); e la regola agiva sui bersagli, prima dello smussamento che riporta il lift dai bin
    vicini. Correzione: soglie 0,2–1,5 dB, regola applicata anche ai guadagni smussati. Risultato: lift dove si taglia
    più di 1 dB 0,05 dB; banda della risonanza +0,03 dB (C: +0,48); aria 9–14 kHz +1,57 dB (C: +1,65); fricative
    +0,16 dB (C: +0,44).

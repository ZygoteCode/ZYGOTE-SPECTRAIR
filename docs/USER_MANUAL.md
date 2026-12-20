# ZYGOTE SPECTRAIR — Manuale utente (v0.1)

## 1. Che cos'è
ZYGOTE SPECTRAIR è un processore spettrale che unisce tre cose in un solo motore coordinato:
- **controllo delle risonanze**: trova i picchi che sporgono rispetto ai picchi vicini (risonanze di microfono,
  stanza, strumento, asprezze) e li riduce dinamicamente, solo quanto serve;
- **aria e presenza**: un lift dinamico della presenza (Mid Air) e dell'aria (High Air) che segue il livello
  (il dettaglio debole sale più dei picchi forti) e non tocca rumore di fondo e sibilanti;
- **armoniche**: un generatore armonico a banda limitata sopra 3 kHz che aggiunge solo armoniche nuove (la sua
  uscita è resa ortogonale all'ingresso, quindi non abbassa né alza le frequenze già presenti).

Il coordinamento (ZSCI) evita che l'aria ricrei ciò che la soppressione ha tolto, e il **budget spettrale**
(ZSB) limita la trasformazione totale: quando si chiede troppo, il motore riduce prima l'enhancement e poi la
soppressione.

## 2. Installazione (Windows 10/11, 64 bit)
1. Scarica `ZYGOTE-SPECTRAIR-v0.1.0-windows-x64-VST3.zip` dalla pagina Releases del repository.
2. Copia l'intera cartella **`ZYGOTE SPECTRAIR.vst3`** in `C:\Program Files\Common Files\VST3\`
   (servono i diritti di amministratore).
3. Fai rileggere i plug-in all'host: compare come **ZYGOTE SPECTRAIR** di **ZygoteCode** (Fx | EQ). È disponibile
   anche un'applicazione standalone.

## 3. Avvio rapido
1. Scegli un preset della categoria della sorgente (per esempio *Vocal – Natural Clarity*).
2. Regola **Depth** ascoltando con **Gain Match** attivo (pagina OUTPUT & MONITOR), così il confronto non è
   falsato dal volume.
3. Ascolta **Delta** o **Reduction Only** per sentire che cosa viene tolto.
4. Aggiungi **Mid Air**/**High Air** se la sorgente lo chiede; se diventa troppo brillante, abbassa lo
  **Spectral Budget**.

## 4. Modi
| Modo | Che cosa fa |
|---|---|
| Spectral Control | solo controllo delle risonanze |
| Spectral Enhance | solo aria e armoniche |
| Hybrid Intelligence | entrambi, coordinati (default) |
| Vocal Integrity | ottimizzato per la voce: protezione del carattere almeno al 60 % |
| Instrument | strumenti |
| Mix Bus | interventi limitati (Max Cut ≤ 6 dB, Ceiling ≤ 3 dB, budget dimezzato) |
| Creative Spectral | interventi estremi consentiti (budget ignorato): non trasparente per scelta |

Clic su un modo: carica anche le impostazioni consigliate. Ctrl+clic: cambia solo la strategia.

## 5. Controlli
**Fila principale.** Depth (quanto dell'eccesso viene tolto), Sensitivity (quanto piccolo può essere un eccesso
per contare come risonanza), Detail (larghezza della correzione attorno a ogni risonanza: più larga ↔ più stretta;
il rilevamento confronta sempre ogni picco con i vicini entro ±1,5 ERB), Selectivity (solo risonanze persistenti ↔
anche picchi brevi), Mid Air, High Air, Harmonic Density, Spectral Budget, Mix, Output.

**RESONANCE.** Attack e Release (a 1 kHz; più veloci in alto, più lenti in basso), Max Cut (la riduzione non lo
supera mai), Tilt (sensibilità inclinata attorno a 1 kHz), Low/High Limit (gamma di lavoro), De-Ess (riduzione
delle sibilanti forti), Detection **Soft** (relativa, indipendente dal livello) o **Hard** (soglia assoluta,
come un dynamic EQ).

**AIR.** Excitation (spinta del generatore armonico), Ceiling (lift massimo), Dynamic (quanto il lift favorisce
il dettaglio debole rispetto ai picchi forti).

**INTELLIGENCE.** Character Preservation (protegge picchi che si muovono, come le formanti, e la regione delle
formanti vocaliche), Transient Protection (sospende la riduzione sugli attacchi), Sibilance Protection (niente
aria e armoniche sulle sibilanti), Processing Amount (quantità globale).

**SIDECHAIN & STEREO.** Sidechain **Key** (le risonanze si cercano nel segnale di sidechain e si tolgono dal
segnale principale) o **Unmask** (riduce il segnale principale dove la sidechain è presente e gli fa
concorrenza, per esempio per fare spazio alla voce in una base), SC Amount, SC High-Pass/Low-Pass; Stereo
Mode L/R o M/S, Stereo Link (analisi condivisa fra i canali).

**OUTPUT & MONITOR.** Monitor (Output, Delta, Reduction Only, Enhancement Only), Gain Match, Detector Drive
(alza solo il livello visto dall'analisi), Copy/Paste delle impostazioni.

**Intestazione.** Preset (categorie, preferiti, salvataggio), A/B, Undo/Redo, Quality, Bypass (senza clic, la
latenza resta riportata).

## 6. Qualità e latenza
| Modo | Latenza a 48 kHz | Note |
|---|---|---|
| Eco | 1054 campioni (22 ms) | CPU minima |
| Low Latency | 286 campioni (6 ms) | risoluzione grossolana alle basse frequenze |
| Balanced | 2078 campioni (43 ms) | default |
| High Quality | 2078 campioni (43 ms) | evoluzione temporale più fine |
| Ultra | 4126 campioni (86 ms) | massima risoluzione in frequenza |

A 88,2/96 kHz i campioni raddoppiano, a 176,4/192 kHz quadruplicano (stessi millisecondi). La latenza è
riportata all'host; cambiando modo durante la riproduzione c'è un breve silenzio.

## 7. Display
Spettro d'ingresso (area), d'uscita (linea), sotto la striscia con la riduzione (corallo, verso il basso) e il
lift (ciano, verso l'alto); le zone fuori da Low/High Limit sono scurite. Passando il mouse si leggono frequenza,
livello e variazione. Il pannello ENGINE ACTIVITY mostra riduzione, aria, armoniche, uso del budget e quanto il
motore sta scalando enhancement e riduzione, oltre a onset, sibilanti e picchi.

## 8. Limiti noti (v0.1)
- Tutte le tarature vengono da materiale sintetico e da poche voci cantate reali: niente test d'ascolto ancora.
- Le formanti stabili (per esempio la regione 2,5–3,5 kHz della voce) somigliano a risonanze: Character
  Preservation e Selectivity servono a proteggerle; un Depth alto le riduce.
- Risonanze larghe (più di circa 1,5 ERB, per esempio Q 3 a 2 kHz) non vengono rilevate: alzano anche i picchi
  vicini con cui il rilevatore le confronta. Per quelle serve un EQ o Tilt.
- Picchi che si muovono sono trattati come carattere: con Selectivity e Character Preservation al 50 % una
  risonanza che scorre (per esempio un wah) viene ridotta poco; abbassare i due controlli per inseguirla.
- Low Latency ha una risoluzione in frequenza di circa 187 Hz: agisce soprattutto sopra 1 kHz. Balanced e High
  Quality (23 Hz) non separano le armoniche delle note basse: per basso e risonanze medio-basse usare **Ultra**
  (stesso preset sul rimbombo a 220 Hz di un basso a 55 Hz: −0,05 dB in Balanced, −1,0 dB in Ultra).
- Gli squilli brevi dopo ogni colpo di batteria vengono ridotti poco (il rilevatore privilegia le risonanze
  sostenute); abbassare Selectivity aiuta un po'.
- CPU: circa 8–9 % di un core in Balanced a 48 kHz nel caso tipico, di più con link parziale e sidechain
  (`Research/Reports/PERF_v0.1.md`).
- Solo Windows x64, VST3 e standalone; binari non firmati.

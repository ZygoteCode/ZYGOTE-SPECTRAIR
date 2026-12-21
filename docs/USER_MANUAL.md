# ZYGOTE SPECTRAIR — Manuale utente (v0.3)

## 1. Che cos'è
ZYGOTE SPECTRAIR è un processore spettrale che unisce tre cose in un solo motore coordinato:
- **controllo delle risonanze**: trova i picchi che sporgono rispetto a ciò che li circonda (risonanze di microfono,
  stanza, cassa, strumento; asprezze; squilli) e li riduce dinamicamente, solo quanto serve;
- **aria e presenza**: un lift dinamico (Mid Air, High Air) che segue il livello (il dettaglio debole sale più dei
  picchi forti) e non tocca rumore di fondo e sibilanti;
- **armoniche e restauro**: un generatore a banda limitata che aggiunge solo armoniche nuove, e Restore, che
  ricostruisce la parte alta delle registrazioni tagliate.

Dalla v0.3 può anche **imparare la canzone intera** (le risonanze fisse si tagliano dalla prima nota, uguali in ogni bounce) e
**avvicinare il bilanciamento a quello di un brano che ti piace**.

Il coordinamento (ZSCI) evita che l'aria ricrei ciò che la soppressione ha tolto; il **budget spettrale** (ZSB) limita la
trasformazione totale: quando si chiede troppo, il motore riduce prima l'enhancement e poi la soppressione.

## 2. Installazione (Windows 10/11, 64 bit)
1. Scarica `ZYGOTE-SPECTRAIR-v0.3.0-windows-x64-VST3.zip` dalla pagina Releases del repository.
2. Copia l'intera cartella **`ZYGOTE SPECTRAIR.vst3`** in `C:\Program Files\Common Files\VST3\` (servono i diritti di
   amministratore); se c'è una versione precedente, sostituiscila.
3. Fai rileggere i plug-in all'host: compare come **ZYGOTE SPECTRAIR** di **ZygoteCode** (Fx | EQ). È disponibile anche
   un'applicazione standalone.

**Sessioni della v0.2.** Si aprono normalmente e suonano come prima (tranne Zero Latency, che ora taglia prima); il profilo del
brano e il riferimento partono vuoti.
**Sessioni della v0.1.** Si aprono normalmente. In Hybrid Intelligence e sugli strumenti, con le stesse manopole, la v0.2 e la v0.3
tagliano circa il doppio: per ritrovare l'effetto di prima abbassa **Depth**. In Vocal Integrity la quantità è circa la stessa.

## 3. Avvio rapido
1. Clic sul nome del preset: si apre il **browser**. Scrivi che cosa stai trattando («vocal harsh», «snare ring») e
   scorri i risultati con le frecce: ogni preset si sente subito. Invio lo tiene, Esc torna a com'era.
2. In alternativa premi **LEARN** (pagina INTELLIGENCE) su un passaggio tipico: prova decine di impostazioni su 8 secondi e ne propone tre
   (**LIGHT**, **NATURAL**, **FIRM**); un clic la applica, Undo torna indietro.
3. Regola **Depth** con **Gain Match** attivo (pagina OUTPUT & MONITOR): il confronto non è falsato dal volume.
4. Ascolta **Delta** o **Reduction Only** per sentire che cosa viene tolto.
5. Il display segna le risonanze che sta tagliando, con frequenza e nota. **Doppio clic** su una frequenza per mettere lì
   una banda.
6. Aggiungi **Mid Air**/**High Air** se la sorgente lo chiede; se diventa troppo brillante, abbassa lo **Spectral Budget**.
7. Per una canzone finita: pagina **SONG & REFERENCE**, **LEARN SONG** e riproduci il brano una volta (o **FROM FILE** con il file del
   brano): da lì in poi le risonanze fisse si tagliano dalla prima nota. Se vuoi, **LOAD REFERENCE** con un brano dal bilanciamento
   che ti piace.

## 4. Modi
| Modo | Che cosa fa |
|---|---|
| Spectral Control | solo controllo delle risonanze |
| Spectral Enhance | solo aria, armoniche e restauro |
| Hybrid Intelligence | tutto, coordinato (default); quanto più riconosce una voce, tanto più lavora come Vocal Integrity |
| Vocal Integrity | per la voce: formanti seguite e protette, Character almeno al 60 %, soglia un po' più alta e taglio più deciso su ciò che la supera |
| Instrument | strumenti |
| Mix Bus | interventi limitati (Max Cut ≤ 6 dB, Ceiling ≤ 3 dB, budget dimezzato) |
| Creative Spectral | interventi estremi consentiti (budget ignorato): non trasparente per scelta |

Clic su un modo: carica anche le impostazioni consigliate. Ctrl+clic: cambia solo la strategia.

## 5. Controlli
**Fila principale.**
- **Depth**: quanto di ogni risonanza trovata viene tolto. **Sensitivity**: quanto piccolo può essere un eccesso per contare.
- **Detail**: correzioni strette (alto) o larghe (basso). **Sotto il 50 %** vengono cercate anche le risonanze larghe (da circa
  un terzo d'ottava in su), che un confronto fra picchi vicini non vede.
- **Selectivity**: alto = solo risonanze che restano alla stessa frequenza; basso = anche picchi brevi. **Sopra il 50 %** (in
  pieno dal 75 %) il motore cerca anche gli **squilli** dei tamburi e confronta fra loro le note di una melodia per trovare le
  risonanze del corpo, della cassa o della stanza (gli servono alcune battute). Sulle voci questi due confronti sono spenti.
- **Mid Air**, **High Air**, **Harmonic Density**, **Spectral Budget**, **Mix**, **Output**.

**RESONANCE.** Attack e Release (a 1 kHz; più veloci in alto, più lenti in basso), Max Cut (la riduzione non lo supera mai) e
**Max Cut Tilt** (positivo: tagli più profondi concessi agli acuti), Tilt (sensibilità inclinata), Low/High Limit, De-Ess
(sibilanti forti), Detection **Soft** (relativa, indipendente dal livello) o **Hard** (soglia assoluta, come un EQ dinamico).

**BANDS.** Sei bande che cambiano il comportamento attorno a una frequenza: Sensitivity (più o meno attento qui), Depth (0 % =
lascia stare questa zona, 200 % = taglia il doppio), Focus (larghezza in ottave), Attack e Release (moltiplicano quelli
globali). **LISTEN** fa sentire solo ciò che quella banda toglie. Usi tipici: proteggere il corpo di una voce (200 Hz, Depth
0 %), stringere l'attenzione dove un microfono è aspro (3 kHz, Sensitivity +4 dB), accelerare solo su uno squillo.

**AIR & RESTORE.** Excitation (spinta del generatore), **Timbre** (0 % armoniche dispari, più taglienti; 100 % quasi solo pari,
più rotonde; 25 % è il suono della v0.1), Ceiling (lift massimo), Dynamic (quanto il lift favorisce il dettaglio debole).
**Restore** genera contenuto nuovo sopra il punto in cui la registrazione finisce (MP3, AAC, nastri, radio): con **Auto** il
punto viene trovato da solo e mostrato nella pagina, altrimenti lo decide **Restore From** (4-19,5 kHz). È contenuto
plausibile, non quello perso.

**INTELLIGENCE.** Character (protegge i picchi che si muovono e, sulle voci, le formanti seguite), Transients (sospende la
riduzione sugli attacchi), Sibilance (niente aria e armoniche sulle sibilanti), **Audible Only** (lascia stare le risonanze che il
resto del suono copre; abbassalo se dopo c'è un compressore o un EQ che le farà emergere), Amount (quantità globale).
**LEARN** cattura 8 secondi (le pause non contano), poi prova in sottofondo decine di impostazioni del controllo delle risonanze su quel
pezzo, mentre continui a lavorare, e ne propone fino a tre: **LIGHT** (la più delicata), **NATURAL** (la più efficace che tocca poco il resto), **FIRM**
(solo se toglie davvero di più). Per ciascuna mostra quanto toglie e quanto tocca altrove; nei suggerimenti, i valori. Un clic la applica, con De-Ess e aria
dalle regole fisse della v0.2; Undo torna indietro. Se una non c'è, il pulsante è spento.

**SONG & REFERENCE.** *Profilo del brano*: **LEARN SONG** ascolta la canzone mentre la riproduci (premi di nuovo alla fine), oppure **FROM FILE** la impara dal
suo file (WAV, AIFF, FLAC, OGG, MP3); puoi anche trascinare il file sulla metà sinistra della finestra. Il profilo resta nella sessione e, con **Use** acceso,
le risonanze fisse si tagliano già dalla prima nota e ogni riproduzione riparte dallo stesso punto: due bounce sono identici. Sulle voci aiuta anche a
distinguere una risonanza dalla formante di una nota tenuta. Se cambi molto il brano (altro strumento, altro microfono), imparalo di nuovo. **CLEAR** lo cancella.
*Riferimento*: **LOAD REFERENCE** (o il file trascinato sulla metà destra) misura lo spettro medio di una registrazione; il plug-in confronta con quello del
brano, imparato come sopra, e sposta l'uscita verso quel bilanciamento. **Match Amount**: quanta parte della differenza correggere (50 % è un buon
inizio). **Match Range**: quanto al massimo in ogni punto (due terzi sotto 100 Hz). La curva tratteggiata nel display è ciò che fa. Scegli un riferimento
simile (voce con voce, genere con genere): dove servirebbero più di 12 dB non interviene e lo segnala. È un EQ fisso: non segue le note, e alza anche il
fruscio che sta in quelle frequenze. Il profilo del brano e il riferimento non fanno parte di preset e A/B.

**SIDECHAIN & STEREO.** Sidechain **Key** (le risonanze si cercano nella sidechain e si tolgono dal segnale principale) o
**Unmask** (fa spazio alla sidechain dove le fa concorrenza), quantità e filtri; Left/Right o Mid/Side; Stereo Link; **Adaptive
link** (dove i due canali portano lo stesso segnale li tratta insieme, così l'immagine stereo non si sposta); **M/S Depth** e **M/S
Air** (solo in Mid/Side: tutto a sinistra lavora sul centro, tutto a destra sui lati; per esempio aria solo sui lati).

**OUTPUT & MONITOR.** Listen (Output, Delta, Reduction Only, Enhancement Only: ascoltare non cambia l'elaborazione), **Limiter**
(Off; Soft Clip, senza latenza, controlla i picchi dei campioni; True Peak, aggiunge 1,8 ms, tiene il picco reale entro 0,1 dB dal
soffitto), Gain Match (a loudness uguale, BS.1770), Detector Drive (alza solo il livello visto dall'analisi), **morphing A ↔ B**,
Copy/Paste, **Colour-blind safe** (colori distinguibili con il daltonismo, vale per tutte le sessioni), RESET LUFS.

**Intestazione.** Preset, preferiti, SAVE, A/B, Undo/Redo, qualità, Bypass (senza clic, la latenza resta riportata).

## 6. Confrontare: A/B, COMPARE e morphing
- **A/B** passa fra due impostazioni; la prima volta l'altra parte da una copia. Restano anche se chiudi la finestra. Qualità,
  bypass, ascolto e limitatore non fanno parte del confronto.
- Nel browser, **COMPARE AS B** mette il preset scelto in B e ciò che avevi in A.
- Il cursore **Morph** passa gradualmente da A a B muovendo le manopole vere: il risultato si può registrare come automazione.
  Gli interruttori cambiano a metà corsa. Da una posizione intermedia il tasto A/B va all'estremo opposto senza salvare la miscela.

## 7. Display
Spettro d'ingresso (area) e d'uscita (linea); sotto, la striscia con la riduzione (verso il basso) e il lift (verso l'alto).
Le etichette sopra la striscia sono le risonanze più forti in quel momento: frequenza, nota, taglio.

| Gesto | Effetto |
|---|---|
| trascinare un nodo | frequenza e sensibilità della banda |
| rotella su un nodo | larghezza |
| doppio clic | aggiunge una banda, o spegne quella sotto il cursore |
| clic destro su un nodo | menu: acceso, ascolta, profondità, reset |
| trascinare le linee ai lati | Low / High Limit |
| Ctrl + rotella, Shift + rotella | zoom attorno al cursore, spostamento |
| doppio clic sull'asse delle frequenze | vista intera |
| **HISTORY** | gli ultimi 8 secondi di riduzione e lift |

Da tastiera (display selezionato): 1-6 scelgono la banda, Spazio la accende, le frecce la muovono, + e − ne cambiano la larghezza,
L la ascolta, H mostra la cronologia, 0 azzera lo zoom. Il pannello a destra mostra attività, onset, sibilanti, voce riconosciuta,
picchi e LUFS (M = 0,4 s, S = 3 s, I = integrata).

## 8. Qualità e latenza
| Modo | Latenza a 48 kHz | Note |
|---|---|---|
| **Zero Latency** | 0 campioni | filtri guidati dall'analisi: per suonare e per il palco. Una risonanza già sentita resta pronta fra una nota e l'altra; una nuova e forte è tagliata dopo circa 20 ms (prima 50), le altre un po' dopo; i transienti passano |
| Low Latency | 292 campioni (6 ms) | risoluzione grossolana sopra 2,5 kHz |
| Eco | 1060 campioni (22 ms) | CPU minima: analizza un fotogramma sì e uno no, più ogni attacco |
| Balanced | 2116 campioni (44 ms) | default |
| High Quality | 2116 campioni (44 ms) | evoluzione temporale più fine |
| Ultra | 4164 campioni (87 ms) | massima risoluzione in frequenza |

Il basso non richiede più Ultra: l'analisi lunga delle basse frequenze lavora in tutti i modi. A 88,2/96 kHz i campioni raddoppiano,
a 176,4/192 kHz quadruplicano (stessi millisecondi). Il limitatore true-peak aggiunge 88 campioni. Cambiando qualità durante la
riproduzione c'è un breve silenzio.

## 9. Preset
271 preset in 36 categorie, con ricerca per nome, sorgente, risultato e tag (per esempio *steady*, *mud*, *harshness*, *wide*,
*restore*, *mid/side*, *bands*). Sono tarati con le misure sul materiale della loro famiglia, **non con l'ascolto**: considerali punti di
partenza. I tuoi vengono salvati in `Documenti\ZYGOTE SPECTRAIR\Presets\User`.

## 10. Limiti noti
- Niente test d'ascolto, niente confronti con altri prodotti: le tarature vengono da misure su materiale sintetico, canto e parlato.
- Un picco stabile e naturale somiglia a una risonanza. Il caso più difficile sono le formanti alte di chi canta (3-8 kHz): sulle note
  tenute la banda più toccata di una registrazione intatta si muove di circa 2 dB al default, come nella v0.1. Una zona così si
  esclude con Character, con i limiti o con una banda a Depth 0 %.
- Sulle voci le risonanze sotto 700 Hz vengono prese solo in parte: lì ci sono le prime formanti.
- Con Selectivity alta il tono di un rullante può essere scambiato per uno squillo (alza Low Limit sopra il suo tono) e una nota su cui la
  melodia torna sempre per una risonanza.
- Il profilo del brano serve soprattutto alle risonanze sempre presenti: dove una risonanza si sente solo su certe note, all'inizio della nota il
  taglio arriva ancora dopo mezzo secondo circa.
- Il riferimento è stato verificato con voci e rumore, non con mix interi.
- Senza un processore con AVX2 (prima del 2013 circa) serve da 1,5 a 2,5 volte la CPU.
- Solo Windows x64, VST3 e standalone; binari non firmati.

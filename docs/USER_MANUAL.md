# ZYGOTE SPECTRAIR — Manuale utente (v0.6)

## 1. Che cos'è
ZYGOTE SPECTRAIR è un processore spettrale che unisce tre cose in un solo motore coordinato:
- **controllo delle risonanze**: trova i picchi che sporgono rispetto a ciò che li circonda (risonanze di microfono,
  stanza, cassa, strumento; asprezze; squilli) e li riduce dinamicamente, solo quanto serve;
- **aria e presenza**: un lift dinamico (Mid Air, High Air) che segue il livello (il dettaglio debole sale più dei
  picchi forti) e non tocca rumore di fondo e sibilanti;
- **armoniche e restauro**: un generatore a banda limitata che aggiunge solo armoniche nuove, e Restore, che
  ricostruisce la parte alta delle registrazioni tagliate.

Dalla v0.3 può anche **imparare la canzone intera** (le risonanze fisse si tagliano dalla prima nota, uguali in ogni bounce) e
**avvicinare il bilanciamento a quello di un brano che ti piace**. Dalla v0.4 lavora anche in **surround fino al 9.1.6** e più
istanze **si parlano**: ciascuna fa spazio alle tracce più importanti del suo gruppo. La v0.5 tocca un po' meno le voci (il motore
confronta ciò che trova con i respiri e le consonanti, che una risonanza colora e una formante no), toglie più sibilante con meno
effetto attorno, dà più aria senza alzare la banda 2-5 kHz e, con **Deep Range**, arriva a riduzioni più profonde. Nella v0.6 sono nuovi
**Restore** (gli acuti perduti sono fatti di soffio e armoniche, ogni banda al livello giusto per quel momento: poco sulle vocali, molto
sulle «s») e **LEARN** (sente che cosa aggiungono microfono, stanza o EQ, dice quanto ne è sicuro e, quando non c'è niente da correggere, lo
dice); tutto il resto suona come nella v0.5.

Il coordinamento (ZSCI) evita che l'aria ricrei ciò che la soppressione ha tolto; il **budget spettrale** (ZSB) limita la
trasformazione totale: quando si chiede troppo, il motore riduce prima l'enhancement e poi la soppressione.

## 2. Installazione (Windows 10/11, 64 bit)
1. Scarica `ZYGOTE-SPECTRAIR-v0.6.1-windows-x64-VST3.zip` dalla pagina Releases del repository.
2. Copia l'intera cartella **`ZYGOTE SPECTRAIR.vst3`** in `C:\Program Files\Common Files\VST3\` (servono i diritti di
   amministratore); se c'è una versione precedente, sostituiscila.
3. Fai rileggere i plug-in all'host: compare come **ZYGOTE SPECTRAIR** di **ZygoteCode** (Fx | EQ). È disponibile anche
   un'applicazione standalone.

**Sessioni della v0.5.** Si aprono con **Algorithm** su v0.5, lo stesso motore campione per campione: suonano come prima. Fra v0.5 e v0.6 cambia
solo Restore: se non lo usi non c'è differenza; se lo usi, passa a v0.6 quando vuoi (pagina OUTPUT & MONITOR).
**Sessioni della v0.3 e della v0.4.** Si aprono con **Algorithm** su v0.4, anche questo campione per campione.
**Sessioni della v0.2.** Si aprono normalmente e suonano come prima (tranne Zero Latency, che ora taglia prima); il profilo del
brano e il riferimento partono vuoti.
**Sessioni della v0.1.** Si aprono normalmente. In Hybrid Intelligence e sugli strumenti, con le stesse manopole, la v0.2 e la v0.3
tagliano circa il doppio: per ritrovare l'effetto di prima abbassa **Depth**. In Vocal Integrity la quantità è circa la stessa.

## 3. Avvio rapido
1. Clic sul nome del preset: si apre il **browser**. Scrivi che cosa stai trattando («vocal harsh», «snare ring») e
   scorri i risultati con le frecce: ogni preset si sente subito. Invio lo tiene, Esc torna a com'era.
2. In alternativa apri la pagina **LEARN** e premi **LEARN** su un passaggio tipico: ascolta da 8 a 20 secondi, dice che cosa sporge e quanto ne è
   sicuro, e propone fino a tre impostazioni (**LIGHT**, **NATURAL**, **FIRM**); un clic ne applica una, Undo torna indietro.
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
(sibilanti forti: dalla v0.5 decide quanto è sibilante un frame dalla quota di energia fra 4 e 11 kHz, rilascia in 6 ms invece
di 15 e sopra il 50 % arriva più a fondo; la zona sotto i 4 kHz resta quasi ferma),
Detection **Soft** (relativa, indipendente dal livello) o **Hard** (soglia assoluta, come un EQ dinamico). **Deep Range** (spento di
default): sopra il 50 % Depth va più a fondo, togliendo tutto l'eccesso di ciò che supera la soglia; fino al 50 % non cambia nulla. Serve
per le risonanze forti su parlato, letto e strumenti; tocca di più anche il resto, e sulle note tenute cantate costa più di quanto prende. **Surgical Bass** (spento
di default): sotto 250 Hz i tagli li fanno filtri stretti pochi hertz, guidati dall'analisi lunga dei bassi; prende di più le
risonanze del corpo di chitarre, bassi e archi, ma taglia anche più a fondo una nota su cui la linea torna spesso.

**BANDS.** Sei bande che cambiano il comportamento attorno a una frequenza: Sensitivity (più o meno attento qui), Depth (0 % =
lascia stare questa zona, 200 % = taglia il doppio), Focus (larghezza in ottave), Attack e Release (moltiplicano quelli
globali). **LISTEN** fa sentire solo ciò che quella banda toglie. Usi tipici: proteggere il corpo di una voce (200 Hz, Depth
0 %), stringere l'attenzione dove un microfono è aspro (3 kHz, Sensitivity +4 dB), accelerare solo su uno squillo.

**AIR & RESTORE.** **Mid Air Focus** (3-10 kHz): dove lavora Mid Air. A 7 kHz (default) è aria che lascia ferma la banda 2-5 kHz; a
5 kHz è presenza, porta avanti una voce o una chitarra, come faceva Mid Air fino alla v0.4. Excitation (spinta del generatore), **Timbre** (0 % armoniche dispari, più taglienti; 100 % quasi solo pari,
più rotonde; 25 % è il suono della v0.1), Ceiling (lift massimo), Dynamic (quanto il lift favorisce il dettaglio debole).
**Restore** genera contenuto nuovo sopra il punto in cui la registrazione finisce (MP3 e altri file compressi, telefonate, messaggi vocali,
nastri, radio): con **Auto** il punto viene trovato da solo in un paio di secondi e mostrato nella pagina, altrimenti lo decide **Restore From** (4-19,5 kHz).
Con Algorithm v0.6 gli acuti nuovi sono fatti di **soffio** (rumore che segue la voce, pulsazione compresa) e di **armoniche** (sempre meno, più si
sale), e ogni terzo d'ottava riceve il livello che una registrazione intera avrebbe in quel momento: basso sulle vocali, alto su «s», «t» e
piatti. A **100 %** è forte quanto l'originale in media; per una voce da telefono comincia da lì, per un MP3 di solito basta 80-90 %. È contenuto **plausibile,
non quello perso**: più in basso finisce la registrazione, più è inventato. Se il file arriva davvero in alto, Restore non fa nulla.

**INTELLIGENCE.** Character (protegge i picchi che si muovono e, sulle voci, le formanti seguite), Transients (sospende la
riduzione sugli attacchi), Sibilance (niente aria e armoniche sulle sibilanti), **Audible Only** (lascia stare le risonanze che il
resto del suono copre; abbassalo se dopo c'è un compressore o un EQ che le farà emergere), Amount (quantità globale).
**Tonal Focus** (0 % di default): i tagli toccano solo la parte che suona tenuta; attacchi, consonanti e rumore restano al loro livello
(a 100 % su una batteria gli attacchi non si muovono e lo squillo cala quasi come prima; su una voce le consonanti restano intatte ma si
prende un po' meno). **Learned voice** (acceso nelle istanze nuove, spento nelle sessioni della v0.3): sulle voci un rilevatore
addestrato su cantanti e lettori pesa ogni taglio delle regole, meno dove la voce è naturale e più dove la risonanza è aggiunta.

**LEARN** (una pagina sua, l'ultima a destra). Premi **LEARN** e fai suonare un passaggio tipico (premi di nuovo per annullare).
- *Ascolta* finché ha sentito abbastanza **suoni diversi**, fra 8 e 20 secondi (le pause non contano): note, parole, respiri. Una nota tenuta per dieci
  secondi vale uno. I quadratini verdi sono i suoni intonati, quelli viola respiri e consonanti: questi aiutano molto, perché un microfono li colora
  come colora la voce, una formante no.
- *Dice che cosa sporge* e non è della sorgente: frequenza, quanti dB, e quanto ne è sicuro (*doubtful*, *possible*, *likely*, *sure*, con la percentuale). Le stesse cose
  sono disegnate sul display. Se potrebbe esserne più sicuro, scrive che cosa gli manca: altre note o parole, un respiro o una «s».
  Molti cantanti hanno una formante alta propria fra 6,5 e 12 kHz: lì è più prudente apposta.
- *Se non c'è niente da correggere, lo dice.*
- *Prova* in sottofondo decine di impostazioni sul motore vero, mentre continui a lavorare, e ne propone fino a tre: **LIGHT** (corregge solo ciò che è *likely* o
  *sure* e non tocca quasi altro), **NATURAL** (anche ciò che è *possible*: equilibrio), **FIRM** (anche ciò che è *doubtful*). Sotto ciascuna: quanto toglie, quanto tocca il resto, quante bande
  usa. Una *band* rende il taglio più deciso proprio lì; uno *shield* (scudo) lo alleggerisce dove il motore taglierebbe la sorgente. Nei suggerimenti
  ci sono i valori di ogni manopola e, per confronto, quelli che hai adesso.
- *Un clic la applica* (un solo Undo): sei manopole del controllo delle risonanze, le bande libere (mai quelle che usi già tu) e, solo quando servono, **De-Ess**
  (consonanti più forti che in tre voci da studio su quattro), **Mid/High Air** (sorgente scura; non se gli acuti sono soprattutto fruscio) e **Restore**
  (la registrazione finisce sotto i 17 kHz). Se avevi acceso De-Ess e la voce non ne ha bisogno, lo riporta a 0, e la pagina lo scrive prima. Non riconosce generi e non sceglie preset: misura.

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

**LINK & SURROUND.** *Istanze che si parlano*: metti nello stesso **Link Group** (A-H) le istanze che devono convivere (voce, chitarre,
synth) e dai a ciascuna un **Role**: **Lead** (la più importante, non fa spazio a nessuno), **Support**, **Background**. Ogni istanza fa
spazio, dove suonano le istanze di ruolo più alto, quanto dice **Make Room**, e solo dove il loro spettro conta; la forma tratteggiata nel
display mostra a che cosa sta facendo spazio. Lo scambio avviene in memoria dentro il programma host, legato alla timeline: due bounce
danno lo stesso risultato. Le istanze devono girare nello stesso processo (se l'host isola ogni plug-in, non si vedono). *Surround*:
su tracce 5.1, 7.1, 7.1.4, 9.1.6 e altri formati discreti fino a 16 canali, **Surround Link** decide chi condivide analisi e taglio:
**Pairs** (default: coppie speculari, il centro da solo), **All** (tutti insieme) o **Each** (ogni canale per sé). L'LFE non viene mai
elaborato. Queste impostazioni restano nella sessione, non nei preset.

**Algorithm** (OUTPUT & MONITOR): **v0.6** è il motore attuale; **v0.5** e **v0.4** sono esattamente quelli di allora, campione per campione. Ogni
sessione si apre con quello con cui è stata fatta e suona come prima; puoi cambiare quando vuoi. Fra v0.5 e v0.6 è diverso solo Restore. Dalla v0.5, sulle voci, il
motore guarda anche i frame rumorosi (respiri, consonanti): una risonanza del microfono, della stanza o di un EQ li colora come colora la
voce, una formante della voce no. Dove i rumori non mostrano la gobba, il taglio sulla voce si ritira; dove i rumori sono troppo pochi
per giudicare, lavora come prima. L'aria della v0.5 sta più in alto (7-16 kHz), sale di più (circa il doppio con le stesse manopole) e
lascia ferma la banda 2-5 kHz (se vuoi presenza, porta **Mid Air Focus** a 5 kHz); sui frame sibilanti sparisce subito. I **preset** di
presenza hanno già Mid Air Focus a 5 kHz e sollevano la zona 4-6 kHz quanto prima; quelli di aria danno un po' più aria di prima nelle
istanze nuove. I preset salvati da te con la v0.4 o prima si aprono con Mid Air Focus a 5 kHz.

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
| Low Latency | 292 campioni (6 ms) | dalla v0.4 gli stessi filtri dello Zero Latency, con l'analisi 6 ms in anticipo su ciò che tagliano: tagli fini come in Balanced |
| Eco | 1060 campioni (22 ms) | CPU minima: analizza un fotogramma sì e uno no, più ogni attacco |
| Balanced | 2116 campioni (44 ms) | default |
| High Quality | 2116 campioni (44 ms) | evoluzione temporale più fine |
| Ultra | 4164 campioni (87 ms) | massima risoluzione in frequenza |

Il basso non richiede più Ultra: l'analisi lunga delle basse frequenze lavora in tutti i modi. A 88,2/96 kHz i campioni raddoppiano,
a 176,4/192 kHz quadruplicano (stessi millisecondi). Il limitatore true-peak aggiunge 88 campioni. Cambiando qualità durante la
riproduzione c'è un breve silenzio. In surround la CPU cresce con il numero di gruppi (con Pairs: circa uno ogni due canali; vedi
`Research/Reports/PERF_v0.4.md`; il motore v0.5 costa da 0 a 7 % in più del v0.4, `PERF_v0.5.md`; la CPU della v0.6 non è stata misurata: il motore è quello
della v0.5, tranne quando Restore è acceso).

## 9. Preset
274 preset in 36 categorie, con ricerca per nome, sorgente, risultato e tag (per esempio *steady*, *mud*, *harshness*, *wide*,
*restore*, *mid/side*, *bands*). Sono tarati con le misure sul materiale della loro famiglia, **non con l'ascolto**: considerali punti di
partenza. I tuoi vengono salvati in `Documenti\ZYGOTE SPECTRAIR\Presets\User`.

## 10. Limiti noti
- Nessun test d'ascolto ancora svolto: le tarature vengono da misure su materiale sintetico, canto e parlato. La pagina per un ascolto
  alla cieca c'è (`Research/Experiments/v04_listening.py`). I confronti misurati con altri prodotti sono in
  `Research/Reports/COMPETITORS_v0.5.md`, con versioni e limiti.
- **Restore inventa**: indovina il livello degli acuti da ciò che c'è sotto il taglio e sbaglia in media di 3-5 dB quando la registrazione finisce a 8 kHz, di 7-10 dB
  quando finisce a 4 kHz (telefono). Sulle canzoni resta in media circa 3 dB più scuro dell'originale: se serve, aggiungi un po' di High Air. Fra 6,5 e 12 kHz le note cantate hanno armoniche più nitide di quelle che genera. File AAC e Opus riempiono da soli i loro
  acuti: lì non c'è un taglio da trovare.
- **LEARN** giudica con le misure, non con l'orecchio: con pochi suoni, o con una risonanza di pochi decibel, può non vederla; una gobba propria della voce o dello
  strumento può ancora sembrargli aggiunta (la percentuale serve a questo). Se non sei d'accordo, Undo.
- Un picco stabile e naturale somiglia a una risonanza. Il caso più difficile sono le formanti alte di chi canta (3-8 kHz): sulle note
  tenute la banda più toccata di una registrazione intatta si muove di circa 2,4 dB al default, più che con altri prodotti alla stessa
  presa. Il confronto con i respiri aiuta solo sopra circa 1 kHz e solo se nella registrazione ce ne sono. Per una voce che canta note
  lunghe fai prima **LEARN SONG**: a pari risultato tocca la voce circa un quarto di meno, e molto meno sotto i 3 kHz. Una zona che
  resta sbagliata si esclude con Character, con i limiti o con una banda a Depth 0 %.
- La riduzione più forte su una voce resta sotto quella di altri prodotti, anche con Deep Range; lo stesso vale per il De-Ess al massimo.
- Sulle voci le risonanze sotto 700 Hz vengono prese solo in parte: lì ci sono le prime formanti.
- Con Selectivity alta il tono di un rullante può essere scambiato per uno squillo (alza Low Limit sopra il suo tono) e una nota su cui la
  melodia torna sempre per una risonanza (fino a circa 1,4 dB; con Surgical Bass, sotto 250 Hz, fino a 2 dB).
- Dove una risonanza si sente solo su certe note, la prima volta che una di quelle note suona il taglio non c'è ancora; con Selectivity
  sopra il 50 % arriva pieno dalla seconda. Il profilo del brano non cambia questo caso.
- Le istanze si parlano solo dentro lo stesso processo dell'host; il surround non accetta formati Ambisonics.
- Il riferimento è stato verificato con voci e rumore, non con mix interi.
- Senza un processore con AVX2 (prima del 2013 circa) serve da 1,5 a 2,5 volte la CPU.
- Solo Windows x64, VST3 e standalone; binari non firmati.

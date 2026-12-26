# Stima cieca della catena di ripresa dalla voce: che cosa può fare una rete piccola

Nota di sola ricerca, 26/12/2026: nessun codice, addestramento o misura. **Etichette:** [V] letto sulla pagina primaria («abstract» se ho letto solo quello; le pagine arXiv sono state lette con uno strumento che ne estrae il testo); [S] visto solo nei risultati di ricerca; [I] mia deduzione o conto a mano; [N] già in una nota del progetto, non riletto qui. Gli abstract di JASA, J Voice e simili vengono da PubMed, con DOI. Do per lette `singing_held_notes.md`, `vocal_detection.md` e `tsn_and_ml.md`.

## In dieci righe

1. **Verdetto.** Da 4 s di parlato, il miglior dato in dB trovato per una rete piccola è un errore medio di 3,4 dB su bande larghe un'ottava [V]. Per risonanze strette o per il canto non ho trovato nessun numero.
2. Con una registrazione di riferimento, l'errore sul guadagno scende a 2,5 dB fra 2 e 4 kHz e a 0,8 dB sopra 4 kHz. Sotto 2 kHz resta a 4 dB, poco meglio di chi risponde sempre «zero» [V, I].
3. In teoria basta per accorgersi di una risonanza di +10 dB, non per misurarla [I].
4. **Nota tenuta dritta su una sola vocale: senza ipotesi sulla voce è impossibile.** Lo stesso picco si può attribuire tutto alla voce o tutto alla catena [I].
5. Lì una rete può dare solo una probabilità a priori («su voci così un picco del genere è raro»), non una misura [I].
6. Il problema si apre con contesti diversi: altre altezze, altre vocali, respiri, consonanti. Contano i contesti, non i secondi [I].
7. Attesa mia, non misurata: 2-3 dB fra 2 e 5 kHz dopo almeno tre contesti e qualche respiro [I].
8. L'idea «inviluppo = punto sul modello della voce + canale fisso» esiste dal 1996 [S]; nel 2024 è stata applicata al canto con un modello a diffusione [V]. Non va chiamata originale.
9. Risposte di microfoni veri ci sono: 25 microfoni in CC BY 4.0 e 66 file in CC BY-SA 4.0 [V].
10. Conviene una rete che dichiari quanto è incerta, e che sulla nota dritta isolata non tagli o tagli poco [I].

## 1. Quanto bene si stima la catena

| Fonte | Ingresso | Errore | Modello e grandezza | Dati | Catena |
|---|---|---|---|---|---|
| [EUSIPCO 2011](https://zenodo.org/records/42466), classi di spettro | parlato, durata non trovata | 3-4 dB di distanza spettrale pesata [S] | GMM su MFCC filtrati RASTA + dizionario di spettri medi [S] | rumore bianco, auto, brusio [S] | risposte varie [S] |
| [IEEE TASLP 2013](https://doi.org/10.1109/TASL.2013.2270406), versione estesa ([abstract](https://manuscript.isc.ac/Inventory/49/3392.htm)) | parlato, durata non trovata | distanza di Itakura ≤ 0,5 con SNR ≥ 10 dB [V, abstract]; non si traduce in dB per banda [I] | come sopra [S] | stessi rumori [V, abstract] | non letto |
| [Interspeech 2019](https://doi.org/10.21437/Interspeech.2019-2956), attacchi replay | non dichiarato | nessuno in dB; EER 6,87 % e 11,28 % [V, abstract] | stessa idea, GMM [V, abstract] | TIMIT, ASVspoof 2017 | riproduzioni registrate |
| [arXiv 2204.02841](https://ar5iv.labs.arxiv.org/html/2204.02841), riconoscere il telefono | 4,1 s a 16 kHz | nessuno in dB; telefono giusto 99,2 % su audio pulito, 41,8 % a 25 dB di SNR [V] | GMM da 1024 miscele, circa 1 h di parlato [V] | 24 parlatori | 21 telefoni veri [V] |
| [arXiv 1911.06245](https://ar5iv.labs.arxiv.org/html/1911.06245), EQ della stanza | 4 s a 16 kHz | **3,42 dB medi** (4,72 senza EQ casuali in addestramento), 6 ottave fino a 4 kHz, rispetto a 1 kHz [V] | CNN a 6 strati, circa 18 000 pesi [V] | 4,5 h, 20 parlatori [V] | 271 risposte di stanza vere [V] |
| [ICASSP 2020](https://njb.github.io/research/icassp2020_style_transfer.pdf), EQ da un riferimento | 3 s + riferimento | guadagno: 4,1 dB (85-255 Hz), 4,2 (0,26-2 kHz), **2,5 (2-4 kHz)**, 0,8 (4-16 kHz) [V] | rete siamese, 1,2 M pesi [V] | parlato, 44,1 kHz [V] | EQ simulato, ±10 dB [V] |
| [arXiv 2607.23846](https://arxiv.org/html/2607.23846v1), 2026 | circa 7 s a 48 kHz | solo in figura [V] | encoder congelato + 0,34 M pesi, 32 bande mel [V] | circa 200 parlatori, più musica [V] | EQ casuale, 26 bande, ±20 dB [V] |
| [arXiv 2310.11781](https://ar5iv.labs.arxiv.org/html/2310.11781) | 10 s di musica | distanza mel da 0,64 a 0,32, nessun dB [V] | encoder da 2,8 a 88 M pesi [V] | MUSDB18 | EQ simulato, 5 bande [V] |
| [MicAugment](https://ar5iv.labs.arxiv.org/html/2010.09658) | 15 s (ne bastano circa 9) [V] | nessuno in dB [V] | rete di pulizia + modello di microfono adattato in 1000 iterazioni [V] | VCTK, MicIRP | 20 telefoni veri [V] |
| [BABE](https://arxiv.org/html/2306.01433v2) | 8,35 s di piano | errore relativo circa −3,2 dB, valore approssimato [V] | diffusione, circa 45 M pesi, circa 1 min di GPU [V] | piano | passa-basso simulato [V] |
| [BABE-2](https://arxiv.org/html/2403.18636v2) | 1 min di **canto** o piano | la catena vera è ignota: nessun errore [V] | diffusione, circa 40 M pesi, filtro a 9 parametri [V] | canto, rifinito su VocalSet [V] | incisioni storiche [V] |

**Come leggerla.**
- Nella riga ICASSP chi risponde sempre 0 dB sbaglia in media di 5,2 dB (21 valori equiprobabili da −10 a +10) [I]. Sotto 2 kHz la rete ha quindi imparato poco. Con 12 s invece di 3 il guadagno resta simile [V].
- La stessa rete sbaglia la frequenza centrale di 440 e 516 Hz nelle due bande medie [V]: sa che c'è qualcosa, non dove. Il «dove» deve restare al DSP [I].
- Un errore medio di 3,42 dB, se gaussiano, equivale a σ ≈ 4,3 dB. L'area ROC sarebbe circa 0,95 per +10 dB, 0,84 per +6 dB e 0,69 per +3 dB [I]. È ottimista: l'errore è misurato su ottave, non su mezza ERB.
- Il rumore pesa molto: vedi il crollo da 99,2 a 41,8 % a 25 dB di SNR.

## 2. Che cosa è identificabile

**Il limite matematico.** In dB, osservato = sorgente + tratto vocale + catena. Se si aggiunge una curva qualunque al tratto vocale e la si toglie alla catena, l'osservato non cambia [I]. Solo un modello di quali forme può avere una voce rompe la parità. Una nota perfettamente periodica contiene un solo numero complesso per armonica: fra 2,4 e 3,4 kHz sono cinque o sei con f0 = 200 Hz, uno o due con f0 = 800 Hz [I].

**Quanti contesti servono.** Nel modello lineare senza rumore «canale fisso × combinazione di m forme su n bande», la soluzione è unica, a meno di una scala, se le osservazioni sono almeno (n−1)/(n−m) [V, [arXiv 1512.07293](https://ar5iv.labs.arxiv.org/html/1512.07293)]. Con le 74 bande di SPECTRAIR ne bastano 3 se la voce ha 40 gradi di libertà, 19 se ne ha 70 [I]. Una nota tenuta vale una sola osservazione, per quanto duri [I]. Il teorema chiede inoltre valori generici: un formante del cantante uguale in tutte le vocali non lo è [I].

**Gli indizi fisici.**
- *Vibrato.* Le variazioni d'ampiezza delle armoniche spostate dal vibrato sono già state usate per stimare frequenza e larghezza di F1 e F2 nel canto [V, abstract, [J Voice 1995](https://doi.org/10.1016/s0892-1997(05)80236-x)]. Misurano però voce × catena, non di chi è il picco [I].
- *Articolazione.* Le formanti si spostano, il formante del cantante quasi no [N]. Dipende dallo stile: cinque cantanti country non lo avevano [V, abstract, [J Voice 2001](https://doi.org/10.1016/S0892-1997(01)00006-6)]; la maggior parte delle cantanti popolari studiate non mostrava la prominenza a 2,5-3,5 kHz delle classiche [V, abstract, [J Voice 2019](https://doi.org/10.1016/j.jvoice.2017.11.006)]. Nel pop un picco stretto e fermo a 3 kHz è quindi più sospetto [I].
- *Zona alta.* Le voci educate concentrano energia anche a 7,5-8,4 kHz [V, abstract, [CEO 2008](https://doi.org/10.3342/ceo.2008.1.2.92)]. Le gobbe di VocalSet intorno a 7-8 kHz, attribuite alla catena in una nota precedente, possono essere in parte voce [I].
- *Respiri.* Le inspirazioni hanno spettro in discesa e diversi picchi deboli sotto 3 kHz, sovrapposti alle risonanze del tratto vocale [S, [JSLHR](https://doi.org/10.1044/2023_JSLHR-23-00112)]. Come sonda della catena sono quindi più pulite sopra 3 kHz che sotto [I].
- *Stacchi.* La campana di prova a 3 kHz ha poli larghi 141 Hz [N]: si spegne con costante di 2,3 ms, −60 dB in circa 16 ms [I]. Nella finestra di 43 ms non si vede. Gli stacchi servono solo per i modi di stanza [I].
- *Larghezza.* Le risonanze vocali R3-R4 sono larghe 85-95 Hz, la campana 153 Hz [N]: da sola la larghezza non separa.

## 3. Inviluppo da armoniche rade (300-1000 Hz)

- Una CNN addestrata su vocali sintetiche trova 6 risonanze con errore medio di 23 Hz, stabile da 100 a 1000 Hz di f0 e migliore dell'LPC di Praat. Soffio, vibrato e distanza fra le risonanze contano molto; l'autrice consiglia di aggiungere registrazioni vere [V, abstract, [tesi TU Wien](https://repositum.tuwien.at/handle/20.500.12708/19264)]. È un errore in frequenza: del livello in dB la pagina non parla.
- Senza reti: predizione lineare pesata, errore su F1 di [a] da 11 a 3 % su vocali sintetiche acute [V, abstract, [JASA 2013](https://doi.org/10.1121/1.4812756)]; spettrogramma riassegnato, preciso fino a 300 Hz di f0 e poi un po' meno [V, abstract, [JASA 2024](https://doi.org/10.1121/10.0024548)].
- L'errore dovuto a f0 è grande e sistematico, e non sparisce con molti campioni (470 000 vocali sintetiche) [V, abstract, [JASA 2019](https://doi.org/10.1121/1.5103195)]. Mediare tanti frame alla stessa altezza non serve: servono altezze diverse [I]. Sfruttare il movimento dell'altezza migliora la stima sulle voci acute, ma la pagina non dà numeri [V, abstract, [IEEE TASLP 2010](https://www.ll.mit.edu/r-d/publications/high-pitch-formant-estimation-exploiting-temporal-change-pitch)].

## 4. Reti che trovano o tolgono risonanze

- Il lavoro del 2019 ([arXiv 1807.08636](https://arxiv.org/abs/1807.08636)) predice un solo fattore di attenuazione ogni 0,5 s, non le bande [N]. Non ho trovato seguiti pubblicati.
- Il parente più vicino è il riconoscimento dell'innesco: una rete da 121 kB dichiara 89,46 % di rilevazioni e 0,40 % di falsi allarmi [S, [ICASSP 2022](https://rc.signalprocessingsociety.org/conferences/icassp-2022/spsicassp22vid0284)]. L'innesco però cresce nel tempo, una risonanza della catena no [N].

## 5. Modello della voce + canale fisso: che cosa esiste già

- **1996, codebook + scostamento fisso** nel cepstro, stimato a massima verosimiglianza e per iterazioni, per il parlato telefonico [S, [US5590242](https://patents.google.com/patent/US5590242)]. È la forma più antica della nostra idea.
- **2011-2013**, dizionario di spettri medi: la prima parte della tabella.
- **2013, esemplari + filtro di canale** stimati insieme al rumore [S, [ICASSP 2013](https://researchportal.tuni.fi/en/publications/exemplar-based-joint-channel-and-noise-compensation/)].
- **2023, autoencoder variazionale** come modello del parlato asciutto, più un filtro per banda costante nel tempo: 7,0 M pesi, 100 iterazioni. L'ambiguità fra filtro e voce non è discussa [V, [arXiv 2309.08157](https://ar5iv.labs.arxiv.org/html/2309.08157)].
- **2024, diffusione sul canto + EQ statico** (BABE-2): il più vicino. Il filtro ha solo 9 parametri e una penalità che ne tiene separati i punti [V]. Con 40 M pesi non è da tempo reale [I].

Resta forse libero [I]: la decisione per banda in tempo reale, la risonanza stretta come componente rada invece che filtro liscio, uno stato «indeterminato» esplicito, il confronto fra frame sonori e respiri. Non l'ho trovato, ma l'assenza non è provata.

## 6. Microfoni e stanze veri

- **25 microfoni**, tre distanze (0,5, 1,25 e 5 m), angoli ogni 5°, 48 kHz, metodo quasi anecoico, **CC BY 4.0** [V, [Zenodo](https://zenodo.org/records/4633508)]. È la base migliore.
- **MicIRP**: 66 file di microfoni d'epoca, **CC BY-SA 4.0** [V, [scheda](https://audeering.github.io/datasets/datasets/micirp.html)]. Misurati a 20-30 cm in una piccola cabina: dentro c'è anche la cabina [V, [autore](https://micirp.blogspot.com/p/about-micirp.html)]. Usarli in addestramento ha portato una rete da 61,3 a 65,6 % sui dispositivi mai visti [V, [arXiv 2305.07499](https://arxiv.org/html/2305.07499v2)].
- **Stanza.** In campo riverberante il livello ha deviazione standard teorica di 5,57 dB, misurata 5,1-5,6 su 14 risposte, con massimi ogni 4/T Hz circa [V, [Akutek](https://www.akutek.info/articles_files/stochastics_2.htm)]. Vicino al microfono domina il suono diretto: circa 1,9 dB con rapporto diretto/riverbero di 10 dB e 0,6 dB con 20 dB [I]. Una riflessione di ampiezza 0,3 dà +2,3/−3,1 dB, ogni 343 Hz se il percorso è più lungo di 1 m [I].
- Una catena reale somiglia quindi a molte irregolarità di 1-3 dB, più che a una sola campana di +10 dB [I].

## Che cosa ne segue per SPECTRAIR

Proposte mie [I], in ordine di importanza.

1. **Uscita: eccesso della catena in dB e sua incertezza, per banda.** Il taglio usa la stima ristretta verso zero, con fattore σ²(catena) / (σ²(catena) + σ²(errore)). Con 3 dB di dispersione attesa della catena e 4,3 dB di errore vale 0,33: un eccesso di 10 dB diventa un taglio di 3,3 dB, vicino al limite del 30 % già proposto [N]. Con 1,5 dB di errore vale 0,8. Più contesti, taglio più deciso.
2. **Caratteristiche nuove, in ordine:**
   - numero di contesti diversi (altezza, vocale, livello) che hanno colpito la banda, al posto dei frame;
   - eccesso nei frame rumorosi, separato sopra e sotto 3 kHz;
   - f0 e distanza dell'armonica più vicina, cioè quanto la banda è stata davvero campionata;
   - larghezza della gobba ed eccesso delle bande vicine (±3 ERB);
   - presenza stabile di un gruppo a 2,4-3,4 kHz in tutto il brano, come indizio di stile.
3. **Forma.** Convoluzioni lungo le bande con pesi condivisi, kernel 5, canali 20 → 24 → 24 → 16, poi 2 uscite: 7 298 pesi e circa 0,54 M moltiplicazioni per frame, cioè 50 M al secondo, o 12,5 M decidendo ogni quattro frame. I 18 000 pesi della tabella suggeriscono che la grandezza non è il collo di bottiglia. La memoria dei contesti resta nel DSP.
4. **Simulazione.**
   - Risposte vere, con microfoni di prova mai visti in addestramento; per MicIRP va controllata la clausola «stessa licenza».
   - Da una a tre riflessioni e un'ondulazione di 0,6-2 dB.
   - Da zero a tre campane, Q 4-20, da +3 a +12 dB, a valori continui.
   - EQ larghi e inclinazioni etichettati a zero: l'inclinazione non si distingue dalla sorgente [N].
   - Voci di partenza riprese con più microfoni. Con il solo VocalSet (un microfono, una cabina [N]) la rete impara quella catena come «voce».
5. **Valutazione.**
   - Sempre a confronto con chi risponde 0 dB.
   - Errore in dB per banda, separato per una nota, tre altezze, tre vocali, con e senza respiri. Se su una nota sola la rete non batte il modello a priori, il limite è confermato.
   - Calibrazione: quando dichiara il 90 %, deve avere ragione 9 volte su 10.
   - Banda peggiore sul pulito a parità di riduzione, obiettivo ≤ 0,75 dB [N].
   - Una prova vera: la stessa voce ripresa con due microfoni, uno dei quali misurato.
   - **Condizione prima di ogni addestramento:** una regressione lineare con le caratteristiche nuove deve superare l'area 0,71 su persone mai viste. Se non ci riesce, il problema è nei dati, non nella rete.

## Non trovato

- **Il «3-4 dB» del 2011** l'ho visto solo nei risultati di ricerca: la scheda aperta non contiene l'abstract e il PDF non è stato letto. Per i lavori 2009-2013 mancano durata d'ingresso ed errore al variare dei secondi (server senza risposta).
- Nessun errore in dB su canto, su risonanze strette o per banda ERB.
- I valori di arXiv 2607.23846 sono solo in figura; quello di BABE viene da una tabella letta male.
- Nessuna statistica su Q, altezza e numero delle risonanze di microfoni e cabine: i dati grezzi del punto 6 la permetterebbero, ma non li ho scaricati.
- Dispersione per banda dello spettro medio fra parlatori o cantanti, che darebbe il pavimento di ogni metodo: pagine bloccate.
- Distribuzione misurata del numero di picchi di una voce fra 2 e 5 kHz, utile per dire quando un picco in più è implausibile.
- Larghezze in Hz ricavate dal vibrato e numeri completi sui respiri: letto solo l'abstract o il risultato di ricerca.
- Brevetti: la pagina di US5590242 non si è aperta (stato e rivendicazioni non letti). Da leggere anche US11611800 e US12081833, EQ con rete addestrata su curve di fonici [S]. Nessuna ricerca su Espacenet, nessun parere legale.

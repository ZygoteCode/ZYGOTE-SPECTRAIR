# Selettività del de-esser: ridurre le sibilanti di una quantità data toccando il meno possibile le vocali

Note di ricerca per SPECTRAIR v0.5, stato a dicembre 2026, solo fonti pubbliche. Problema misurato: a parità di riduzione delle sibilanti (−2,64 dB in 5–11 kHz) SPECTRAIR toglie −0,33 dB alle vocali in 5–11 kHz contro −0,17 dB di Pro-DS 1.3.1 (Single Vocal, soglia al minimo), ma sotto 4 kHz tocca meno (−0,06 contro −0,19 dB).
Etichette: [PAPER] articolo scientifico, [OFFICIAL] manuale o pagina del produttore, [PATENT] brevetto, [FORUM] fonte terza non ufficiale (recensioni, forum), [CODE] codice pubblico, [INFERENCE] deduzione mia, da verificare con misure.

## 1. Come decidono "questa è una sibilante, non una vocale" i migliori de-esser

### Takeaway
I prodotti migliori separano due cose: rilevare la sibilante senza dipendere dal livello (classificatore fonetico, oppure soglia che segue il livello generale) e applicare la riduzione solo dove e quando serve (banda alta a fase lineare, lookahead 10–15 ms, tempi automatici o "il più corti possibile"). Nessun produttore pubblica come funziona dentro Pro-DS Single Vocal o Waves Sibilance: si sa che cosa fanno, non come.

### Cited Findings
**FabFilter Pro-DS**
- [OFFICIAL] Due modi di rilevazione. *Single Vocal* attiva un algoritmo di rilevazione "altamente intelligente" che separa sibilanza e non-sibilanza, da usare su una voce sola. *Allround* è la rilevazione "classica": l'innesco dipende solo dalla banda scelta con i filtri HP/LP del side-chain e dalla soglia. È pensato per mix interi e per limitare le alte su qualunque materiale — [Pro-DS help, Basic controls](https://www.fabfilter.com/help/pro-ds/using/basiccontrols)
- [OFFICIAL] In Single Vocal la soglia scende fino a −INF dB. Così si riduce la gamma dinamica della riduzione: tutte le sibilanti vengono abbassate "più o meno della stessa quantità", fissata da Range. È la configurazione usata nel nostro confronto — [Pro-DS help, Basic controls](https://www.fabfilter.com/help/pro-ds/using/basiccontrols)
- [OFFICIAL] I filtri HP/LP del side-chain vanno da 2 a 20 kHz, con analizzatore in tempo reale e ascolto del side-chain e dell'innesco. La pagina indica la sibilanza vocale tipica intorno a 8–10 kHz — [Pro-DS help, Basic controls](https://www.fabfilter.com/help/pro-ds/using/basiccontrols)
- [OFFICIAL] Il lookahead arriva a 15 ms, circa 10 ms è il valore tipico per la voce. Con lookahead attivo la latenza è 15 ms, più un poco con oversampling o split band. Senza lookahead, in Wide Band e senza oversampling, la latenza è zero. Senza lookahead l'oversampling è spento — [Pro-DS help, Advanced controls](https://www.fabfilter.com/help/pro-ds/using/advancedcontrols)
- [OFFICIAL] Wide (Full) Band abbassa il guadagno di tutto il segnale. Split Band attenua solo le alte, con il punto di split impostato automaticamente dal filtro HP del side-chain. Per una voce singola Wide Band "spesso suona più naturale" — [Pro-DS help, Advanced controls](https://www.fabfilter.com/help/pro-ds/using/advancedcontrols)
- [OFFICIAL] Split band a fase lineare, oversampling lineare fino a 4×, lookahead massimo 15 ms, compressione "program-dependent". La pagina prodotto non spiega il metodo di rilevazione — [Pro-DS, pagina prodotto](https://www.fabfilter.com/products/pro-ds-de-esser-plug-in)
- [FORUM] Recensione Sound On Sound: Pro-DS rileva le sibilanti indipendentemente dal livello d'ingresso e non espone costanti di tempo. Il recensore le ha trovate inutili. Su una voce femminile ha dato il risultato più naturale fra i plug-in che aveva — [SOS, FabFilter Pro-DS](https://www.soundonsound.com/reviews/fabfilter-pro-ds)

**Waves Sibilance e Waves DeEsser**
- [OFFICIAL] Sibilance usa "Organic ReSynthesis": scompone il suono in elementi (pitch, formanti, ampiezza, carrier) e per rilevare e modificare usa l'elemento "Formant Weight". È consigliato su singole voci o strumenti — [Waves Sibilance User Guide (copia)](https://images.equipboard.com/uploads/item/manual/71554/waves-sibilance-manual.pdf)
- [OFFICIAL] Controlli di Sibilance:
  - Detection Width 0–100, default 50: stretta per S, larga per Sh. Se è troppo larga rileva anche suoni non sibilanti.
  - Lookahead: "migliora la rilevazione" e aggiunge 12 ms di latenza (529 campioni a 44,1/48 kHz, 1152 a 88,2/96 kHz). Default Off; le versioni Live non lo hanno.
  - Threshold −80…0 dB, default −12,5 dB. Range 0…−48 dB, default −14 dB.
  - Mode da 0 (Wide: tutta la banda) a 100 (Split: solo sopra 4 kHz), default 50. Valori bassi vanno meglio per Sh, alti per S.
  - [Waves Sibilance User Guide (copia)](https://images.equipboard.com/uploads/item/manual/71554/waves-sibilance-manual.pdf)
- [OFFICIAL] Il DeEsser classico è un compressore hard-knee comandato dall'energia di un side-chain HighPass o BandPass con filtri "molto ripidi". L'audio passa in Split (attenuazione solo sulla parte alta) o in Wideband.
  - Default 5506 Hz, HighPass, Split: "attenua fino a ~3 kHz, soprattutto sopra 5 kHz".
  - Esempi su voce maschile: la "s" di "Sweat" sta intorno a 6 kHz, "Sugar" (sh) intorno a 4 kHz. Il preset Male Shh a 3385 Hz arriva fino a ~1,7 kHz; le sibilanti femminili salgono fino a ~9 kHz.
  - HighPass aumenta il rischio di comprimere altri suoni acuti.
  - Wideband serve per un de-essing gentile su voce sola, Split per un de-essing più forte e preciso e sui mix.
  - Il manuale non descrive controlli di attack o release.
  - [Waves DeEsser manual (copia)](https://images.equipboard.com/uploads/item/manual/4729/waves-deesser-manual.pdf)

**iZotope RX De-ess (Nectar non verificato a parte)**
- [OFFICIAL] I due modi:
  - *Classic*: rileva le sibilanti e le attenua con un inviluppo di guadagno broadband, quindi meno mirato.
  - *Spectral*: compressore multibanda "con decine di bande" che riduce solo le alte dove la sibilanza è più forte. Le bande possono essere indipendenti o legate alle vicine; le soglie seguono un profilo (Spectral Tilt: 0 = rosa, negativo più scuro, positivo più chiaro). Cerca di non modulare il rumore ambientale.
  - [RX 9 Help, De-ess](https://s3.amazonaws.com/izotopedownloads/docs/rx9/en/de-ess/index.html)
- [OFFICIAL] Altri controlli:
  - Threshold *Relative* (default, in dB rispetto al livello del parlato) oppure *Absolute* in dBFS.
  - Cutoff: crossover tra il parlato da preservare e la sibilanza da ridurre, e limite inferiore della rilevazione.
  - Speed Fast/Slow, con attack program-dependent. Troppo veloce riduce i transitori e liscia il dettaglio acuto. Troppo lento recupera tardi: pumping e troppa attenuazione delle alte.
  - [RX 9 Help, De-ess](https://s3.amazonaws.com/izotopedownloads/docs/rx9/en/de-ess/index.html)

**oeksound soothe2 usato come de-esser**
- [OFFICIAL] Attack e release:
  - Attack e release sono costanti "di riferimento": la risposta reale dipende dalla frequenza e l'attack è "sempre relativamente più veloce sulle alte".
  - Alzare il release riduce la distorsione di fase dei filtri che si muovono in fretta con tagli forti.
  - [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- [OFFICIAL] Altri controlli:
  - Selectivity bassa per esse larghe e rumorose, alta per esse fischianti o blese. Sharpness rende i tagli più profondi e stretti.
  - Il modo Soft dipende meno dal livello.
  - Resolution è la frequenza di aggiornamento della rilevazione e dei filtri. Eco dimezza la CPU ma crea artefatti quando il contenuto cambia in fretta.
  - La sensibilità si modella per frequenza con bande dedicate, e c'è l'ascolto delta.
  - [soothe2 manual](https://oeksound.com/manuals/soothe2/)

**Sonnox (Oxford) SuprEsser DS**
- [OFFICIAL] Filtri e modi:
  - De-essa solo la banda scelta, per non ottenere una voce "blesa".
  - Il crossover è a fase lineare (filtri della Oxford EQ), fino a 72 dB/ottava con coppie R3.
  - Trigger e audio si scelgono indipendentemente tra Band e Wide (quattro combinazioni). Il default è banda/banda.
  - [Oxford SuprEsser DS manual (copia UAD)](https://media.uaudio.com/support/manuals/dd/Oxford%20SuprEsser%20DS%20Manual.pdf)
- [OFFICIAL] Auto Level Tracking, attivo per default:
  - La soglia segue il livello generale wide-band.
  - La finestra di lavoro è di 24 dB: i campioni fuori finestra non entrano nella stima. Nelle pause la soglia resta ferma; in un fade lento la segue, e si arrende dopo 36 dB.
  - Sale più in fretta di quanto scenda, così riduce meno le consonanti che "saltano fuori dal silenzio".
  - Damping è la costante di tempo della stima.
  - [stesso manuale](https://media.uaudio.com/support/manuals/dd/Oxford%20SuprEsser%20DS%20Manual.pdf)

**sonible smart:deess (per completezza)**
- [OFFICIAL] Rileva i fonemi con IA (SS, SH, CH, P, T, ciascuno trattato a modo suo) invece di misurare l'energia in banda, ed elabora in "migliaia di bande". Critica i de-esser a soglia: qualunque suono forte nella banda li fa scattare a sproposito — [sonible blog](https://www.sonible.com/blog/beyond-traditional-deessers/)

### Inferences
- [INFERENCE] Pro-DS in Single Vocal con soglia −INF è un "classificatore → profondità fissa", cioè la stessa architettura di SPECTRAIR (gate morbido → taglio). Il suo vantaggio sulle vocali quindi non viene dal livello. Viene dalla qualità della decisione e dalla precisione nel tempo dell'inviluppo (guadagno a campione con lookahead).
- [INFERENCE] I numeri del confronto sono coerenti con Pro-DS in Wide Band. Sulle vocali toglie −0,17 dB in 5–11 kHz e −0,19 dB sotto 4 kHz, quasi uguali: è il "trabocco" nel tempo di un guadagno a banda intera. Questo trabocco è circa la metà di quello di SPECTRAIR in 5–11 kHz. SPECTRAIR non sbaglia "dove" (la frequenza: ha già il vantaggio sotto 4 kHz) ma "quando" (bordi temporali) e/o "su cosa" (falsi positivi sulle vocali).
- [INFERENCE] Le regole di selettività che si ripetono nei prodotti:
  - soglia relativa o indipendente dal livello (Pro-DS −INF, RX Relative, SuprEsser Auto);
  - banda di rilevazione stretta con pendenze ripide (DeEsser, SuprEsser);
  - lookahead 10–15 ms (Pro-DS, Sibilance);
  - attack più veloce sulle alte (soothe2);
  - release non lento (RX, SuprEsser);
  - classificazione fonetica o formantica (Pro-DS Single Vocal, Sibilance "Formant Weight", smart:deess);
  - taglio solo in banda alta come default (SuprEsser, DeEsser Split, RX Spectral).

### Gaps
- Gli algoritmi interni di Pro-DS Single Vocal e di Waves Sibilance non sono pubblicati. Pro-DS non documenta né il release né le feature usate.
- iZotope Nectar non è stato verificato a parte (è plausibile, ma non verificato, che il de-ess sia lo stesso di RX).
- Dal manuale SuprEsser non ho estratto i range numerici di Attack, Hold, Release e Damping. soothe2 non dà valori in ms.
- Waves DeEsser e Sibilance: ho letto copie del manuale ospitate su equipboard, non la pagina waves.com.

## 2. Feature che separano fricative e vocali frame per frame (valori tipici, regole, fricative sonore, vocali soffiate)

### Takeaway
Le feature più robuste sono rapporti indipendenti dal livello:
- l'equilibrio spettrale alto/basso (spectral balance);
- una misura di rumorosità o aperiodicità (ZCR, piattezza, periodicità);
- il centroide.

Fricative sonore (z, v) e vocali soffiate vanno trattate separando la banda bassa (sonorità periodica) dalla banda alta (rumore), perché entrambe hanno rumore in alto e periodicità in basso. Solo il rapporto alto/basso le distingue in modo affidabile.

### Cited Findings
- [PATENT] Dolby US10867620B2. Feature basate su come l'energia si distribuisce nella banda vocale:
  - SB1 = potenza della banda sibilante / potenza totale, abilitata da un VAD;
  - SB2 = banda sibilante / banda non sibilante;
  - SB3 = rapporto fra gli SNR delle due bande;
  - centroide spettrale e flusso spettrale nella banda sibilante.
  - La banda sibilante tipica va da ~4 a ~10 kHz (β = 4000 Hz).
  - "Eccessiva" si decide con SRLR (livello sibilante / livello non-sibilante di lungo periodo; la media si congela durante la sibilanza) e con SSPM = 1 − GM/AM delle energie per banda: più alto vuol dire spettro più piccato, cioè più fastidioso.
  - [Google Patents US10867620](https://patents.google.com/patent/US10867620)
- [PATENT] Dolby US12462826B2, valori d'esempio:
  - Soglie sullo spectral balance: Th_normal −5 dB, Th_tight −1 dB.
  - Non-sibilanza di lungo periodo se il balance smussato sta sotto −12 dB, oppure con una rampa −15…−12 dB. Lo smoothing è 0,2 s con sibilanza e 1 s senza.
  - Fricative "piatte" (f, v, th, t): SSFM = GM/AM nella banda ~4–12 kHz oltre una soglia (valore non dato), su feature di ~5 ms.
  - Suoni impulsivi (piatti, spari): flusso di potenza > 10 dB rispetto a 1–3 frame prima, in entrambe le bande. Attack 0, release 1 s, hold ~1 s.
  - Bande: sibilante ~4–12 kHz secondo il parlatore; non sibilante sotto 4 kHz e ~12–16 kHz.
  - La convenzione di segno della soglia combinata è ambigua nel testo.
  - [Google Patents US12462826](https://patents.google.com/patent/US12462826B2/en)
- [PATENT] Dolby US11322170B2:
  - La ZCR nel dominio del tempo serve da secondo criterio: "aiuta a distinguere le sibilanti da altri suoni nella stessa banda". Soglia d'esempio 0,3 con sigmoide da 0,25 a 0,35.
  - L'energia della banda sibilante (filtro 5–10 kHz o 6–16 kHz, rampe di ~1/3 d'ottava) si confronta con l'inviluppo d'energia del buffer precedente; Th1 d'esempio "70 percent", unità ambigua.
  - Esempi: buffer di 2048 campioni con overlap del 50 %, FFT, 44,1 o 192 kHz.
  - [Google Patents US11322170](https://patents.google.com/patent/US11322170B2/en)
- [PAPER] Atal & Rabiner 1976: la classificazione sonoro/sordo/silenzio usa blocchi di 10 ms (100 campioni a 10 kHz) e cinque misure, fra cui il conteggio degli zero crossing. È affidabile su segmenti fino a 10 ms. Le medie per classe non le ho lette: il PDF è scansionato — [Atal & Rabiner, IEEE TASSP 1976](https://www.cs.princeton.edu/~ken/voicedunvoiced76.pdf)
- [OFFICIAL] MathWorks `zerocrossrate`: l'esempio usa una soglia di 0,1 sulla ZCR normalizzata per separare sonoro da sordo. Lo so solo da uno snippet di ricerca, pagina non aperta — [MathWorks zerocrossrate](https://au.mathworks.com/help/signal/ref/zerocrossrate.html)
- [OFFICIAL] Praat, Sound: To Pitch (ac):
  - voicing threshold 0,45 (picco dell'autocorrelazione normalizzata);
  - silence threshold 0,03;
  - octave cost 0,01 per ottava, octave-jump cost 0,35, voiced/unvoiced cost 0,14;
  - pitch floor 75 Hz.
  - [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Pitch__ac____.html)
- [PAPER] Jongman, Wayland & Wong 2000 (JASA 108:1252–1263): picco spettrale, momenti spettrali e ampiezza normalizzata e relativa distinguono tutti e quattro i luoghi d'articolazione delle fricative inglesi. Le tabelle numeriche non le ho lette (PDF negato, 403) — [KU ScholarWorks](https://kuscholarworks.ku.edu/entities/publication/15c12015-5a45-4520-bdc5-784782e34b2a)
- [PAPER] Centroide (M1) di /s/ negli adulti, dato che ho solo da snippet (pagine PMC bloccate da reCAPTCHA):
  - donne ~8680 Hz, uomini ~7261 Hz; /ʃ/ ~5,4 kHz nelle donne e ~4,5 kHz negli uomini, con audio ricampionato a 24 kHz — [PMC7242990, tab. 2](https://pmc.ncbi.nlm.nih.gov/articles/PMC7242990/table/T2)
  - in un altro studio, center of gravity di /s/ 8079 Hz (DS 1120) nelle donne cis e 6649 Hz (DS 1234) negli uomini cis — [PMC10651311](https://pmc.ncbi.nlm.nih.gov/articles/PMC10651311)
- [PAPER] Fricative sonore:
  - Nella /z/ il rumore di frizione è modulato in ampiezza alla f0. La modulazione cresce con la forza della sonorità e poi satura (indice ~0,5 sotto ~66 dB SPL di sonorità). La [z] alveolare è più modulata delle altre fricative.
  - Nei test percettivi la presenza di modulazione aumenta di circa il 30 % le risposte "sonora".
  - Fonti: [Pincas & Jackson, Interspeech 2005](https://www.isca-archive.org/interspeech_2005/pincas05_interspeech.html); [eprint Southampton](https://eprints.soton.ac.uk/253960/); [Jackson & Shadle 2000, preprint](https://personalpages.surrey.ac.uk/p.jackson/pub/jasa00/JacksonShadle_JASA00_preprint.pdf)
- [PAPER] Vocali soffiate: nella fonazione soffiata le armoniche acute si indeboliscono e lasciano il posto al rumore di aspirazione. Nei test d'ascolto il rumore di aspirazione è risultato l'indizio più importante della soffiatura — [Klatt & Klatt 1990, JASA 87:820–857](https://www.fon.hum.uva.nl/david/ma_ssp/doc/Klatt-1990-JAS000820.pdf)
- [CODE] de-ess (SourceForge, GPLv3, C, ultimo aggiornamento 2017), "Temporal Sibilance Processing":
  - separa fricative e parlato sonoro contando gli zero crossing nel tempo;
  - filtra solo le fricative abbastanza lunghe e forti, classificate per durezza (RMS) e durata;
  - tutto il resto viene copiato campione per campione;
  - non dà soglie numeriche.
  - [sourceforge.net/projects/de-ess](https://sourceforge.net/projects/de-ess/)
- [PATENT] US4001505 "Speech signal presence detector": la densità di zero crossing cattura le fricative che i rivelatori d'ampiezza perdono, in OR con questi. Lo so solo da snippet — [USPTO 4001505](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/4001505)

### Inferences
- [INFERENCE] Regola proposta per SPECTRAIR: tre condizioni più un veto, tutte relative e quindi indipendenti dal livello. Le soglie vanno calibrate su dati etichettati, non copiate.
  1. **Spectral balance su finestra corta (≤10 ms)**: R = 10·log10(E 4–12 kHz / E 80 Hz–4 kHz), con rampa d'ingresso intorno a −8…0 dB. Riferimenti Dolby: −5 dB "normale", −1 dB "stretta", e sotto −12/−15 dB (smussato) "sicuramente non sibilante".
  2. **Rumorosità della banda alta**: ZCR ≥ ~0,28 a 48 kHz, cioè lo 0,3 a 44,1 kHz del brevetto scalato per fs. Per un segnale a banda stretta la ZCR per campione vale circa 2·f_dominante/fs, quindi 0,3 a 44,1 kHz corrisponde a una frequenza dominante di ~6,6 kHz. Una vocale con F1 ~500 Hz dà ~0,02 a 48 kHz. In alternativa, piattezza fine (per bin) alta in 4–12 kHz.
  3. **Centroide** sopra ~4 kHz, per restare sotto la /ʃ/ maschile (~4,5 kHz).
  4. **Veto "vocale"**: periodicità > 0,45 (soglia Praat) misurata in banda bassa, insieme a R sotto la rampa.
- [INFERENCE] Fricative sonore (z, v):
  - Periodicità in basso, rumore in alto e R alto: non sono vocali. Conviene ridurle con profondità ridotta (per esempio 50–70 %) invece di proteggerle del tutto.
  - La ZCR full-band crolla con la sonorità, perché gli attraversamenti li decide la bassa frequenza. Da sola salterebbe le /z/ dure. Meglio calcolare ZCR o piattezza dopo un passa-alto a ~3 kHz.
  - In alternativa, la modulazione alla f0 dell'inviluppo HF (Pincas & Jackson) indica "sonora".
- [INFERENCE] Vocali soffiate, compreso il canto a note tenute e l'"aria" (l'altro punto debole):
  - La banda alta è rumorosa come una fricativa, ma R resta basso perché fondamentale e prime armoniche dominano. Piattezza e ZCR quindi non devono mai bastare da sole: R è la condizione necessaria.
  - Anche il rumore d'aspirazione segue il ciclo glottico: un inviluppo HF periodico alla f0 è un indizio "vocale".
  - Tagliare l'aspirazione cambia la soffiatura percepita (Klatt & Klatt): il trabocco sulle vocali è udibile come "voce meno ariosa".
- [INFERENCE] Fricative piatte (f, θ) e scoppi /t/: piattezza alta in 4–12 kHz e livello più basso. Di solito non serve ridurle, meglio una profondità bassa. Attenzione: un "rivelatore di fricative piatte o impulsi che stringe la soglia del rivelatore di sibilanze" è proprio l'oggetto di US12462826 (vedi sezione 5).
- [INFERENCE] La piattezza va letta su due scale. Quella fine, per bin (23,4 Hz a 2048 punti e 48 kHz), separa armoniche (vocale) e rumore (fricativa). Quella grossa, a bande di 1/3 d'ottava, separa la /s/ piccata dalla /f/ piatta. È l'idea di SSPM, ma usata come classificatore, non come criterio di "eccesso".
- [INFERENCE] La banda del taglio può seguire la classe. /s/ (M1 sopra ~6 kHz): taglio da ~4,5 kHz. /ʃ/ (M1 ~4,5–5,4 kHz): da ~3 kHz. Lo fanno i preset del DeEsser (Male Shh a 3,4 kHz) e la Detection Width di Sibilance. Così si conserva il vantaggio sotto 4 kHz anche sulle /s/.

### Gaps
- Non ho letto le tabelle di Jongman 2000 (403) né le medie per classe di Atal & Rabiner 1976 (PDF scansionato). Non ho verificato i valori classici "14 e 49 attraversamenti per 10 ms" di Rabiner e Schafer.
- Dolby non dà il valore della soglia SSFM.
- Non ho trovato valori pubblicati di R (alto/basso) per vocali e sibilanti cantate.
- I valori di M1 vengono da snippet di ricerca, non dalle tabelle aperte.

## 3. Costanti di tempo (attack con lookahead, hold, release) e guadagno per-bin contro broadband

### Takeaway
Nei prodotti di riferimento: lookahead 10–15 ms, attack rapidissimo, hold minimo, release "il più corto possibile senza distorsione". Il release è la leva che più sporca la vocale successiva. Per SPECTRAIR una simulazione indica, in ordine, tre cause probabili del trabocco:
1. la finestra di rilevazione lunga (42,7 ms), che "vede" la sibilante prima e dopo;
2. il release di 15 ms applicato per hop;
3. il lisciamento intrinseco della sovrapposizione-somma, che vale ~19 ms.

### Cited Findings
- [OFFICIAL] Pro-DS: lookahead fino a 15 ms, ~10 ms per la voce, nessun release documentato — [Advanced controls](https://www.fabfilter.com/help/pro-ds/using/advancedcontrols). Waves Sibilance: il lookahead di 12 ms "migliora la rilevazione" — [User Guide](https://images.equipboard.com/uploads/item/manual/71554/waves-sibilance-manual.pdf)
- [OFFICIAL] SuprEsser, tempi:
  - Attack "il più veloce possibile senza distorsione": se è lento non prende i fronti duri di consonanti come le T.
  - Hold "il più piccolo possibile".
  - Release sopra il minimo, perché con attack e soprattutto release troppo veloci l'inviluppo segue la forma d'onda e distorce. Sui suoni bassi servono attacchi più lenti.
  - [manuale](https://media.uaudio.com/support/manuals/dd/Oxford%20SuprEsser%20DS%20Manual.pdf)
- [OFFICIAL] RX: troppo veloce riduce i transitori e liscia il dettaglio acuto; troppo lento recupera tardi e attenua troppo le alte (pumping) — [RX 9 De-ess](https://s3.amazonaws.com/izotopedownloads/docs/rx9/en/de-ess/index.html). soothe2: attack più veloce sulle alte; un release più lento riduce la distorsione di fase — [manuale](https://oeksound.com/manuals/soothe2/)
- [PATENT] Tempi nei brevetti Dolby:
  - US12462826: feature brevi ~5 ms, feature lunghe ~200 ms, smoothing 0,2/1 s; impulsivi con attack 0, release 1 s, hold 1 s — [Google Patents](https://patents.google.com/patent/US12462826B2/en)
  - US11322170: inviluppo con passa-basso del primo ordine e costanti di attack e release distinte, valori non dati — [Google Patents](https://patents.google.com/patent/US11322170B2/en)
- [PAPER] Howell & Rosen 1983 (JASA 73:976–984): le affricate hanno tempi di salita significativamente più brevi delle fricative. Nessun valore unico separa le due categorie, e il confine percepito si sposta con la gamma di tempi di salita presentata — [scilit](https://scilit.com/publications/c199a3a40c0eb8467ae6733ce52096d0)
- [OFFICIAL] Per-bin contro broadband:
  - RX: Classic broadband "meno mirato", Spectral "decine di bande".
  - Sibilance: Mode Wide→Split (>4 kHz).
  - DeEsser: Split per un de-essing preciso e forte, Wideband per uno gentile.
  - Pro-DS: Wide spesso più naturale su voce singola, Split a fase lineare.
  - SuprEsser: solo la banda, per non rendere la voce blesa.
  - smart:deess: "migliaia di bande".
  - [fonti come sopra]
- [PAPER] FitzGerald 2010, DAFx (pp. 246–253): un filtro mediano sullo spettrogramma lungo il tempo esalta le componenti armoniche, lungo la frequenza quelle percussive o rumorose. Le due versioni filtrate danno maschere da applicare allo spettrogramma — [DAFx archive](https://dafx.de/paper-archive/details/DsmIVcydPX66AuaqEmKyTQ); [PDF](https://www.audiolabs-erlangen.com/resources/aps-w23/papers/2010_FitzGerald_HarmonicPercussiveSep_DAFx.pdf)

### Inferences
- [INFERENCE] **Simulazione giocattolo**, fatta da me in Python e non nel repo. È idealizzata: rilevazione senza rumore, guadagno uniforme in banda, segnale stazionario. Vale per l'ordine delle leve, non per i valori assoluti.
  - **Impostazione**: WOLA con finestre radice-Hann 2048/512 a 48 kHz. Una sibilante di 150 ms tra due vocali. La profondità è calibrata perché la sibilante perda in media −2,64 dB. Si misura la perdita media nei 100 ms di vocale prima e dopo la sibilante.
  - **Rilevazione ideale** (centro del frame dentro la sibilante):
    - release 15 ms per hop: −0,06 dB prima, −0,32 dB dopo;
    - release 5 ms: −0,06 prima, −0,10 dopo.
  - **Effetto della sola WOLA**: la transizione di guadagno 10–90 % dura ~19 ms e il taglio parte ~13 ms prima del primo frame "attivo".
  - **Rilevazione che scatta quando ≥25 % della finestra contiene sibilante** (tipico di un rapporto d'energia su finestra lunga), con release 15 ms: −0,25 prima, −0,55 dB dopo.
  - **Guadagno nel dominio del tempo** con attack di 1 ms anticipato di 1 ms e release τ 5 ms: −0,01 prima, −0,13 dopo.
  - Attenzione: il −0,33 dB misurato è una media su tutti i frame vocalici, non solo sui 100 ms vicini.
- [INFERENCE] Leve in ordine di resa attesa:
  1. **Decisione su finestra corta o centrata.** Una FFT da 256–512 punti con hop 64–128, oppure inviluppi IIR di banda per R e ZCR. Il gate finale è p_frame (classificatore attuale, ricco di contesto) moltiplicato per la condizione istantanea su R, così la finestra lunga non "accende" la vocale vicina. Quattro FFT da 512 per hop costano circa quanto una FFT da 2048.
  2. **Release per hop ≤5 ms, oppure dipendente dalla confidenza** (τ ~3 ms se p_vocale > 0,8, altrimenti ~10–15 ms). La WOLA liscia già ~19 ms, quindi un release lungo per hop è in gran parte ridondante e non serve contro gli artefatti.
  3. **Applicare il taglio nel tempo, su una banda alta con inviluppo a campione.** Crossover complementare a ~3,2–4 kHz, a fase lineare entro la latenza o Linkwitz-Riley, oppure uno shelf dinamico dopo l'ISTFT. Il rivelatore fine lavora sull'ingresso non ritardato: la latenza di 44 ms già esistente diventa lookahead gratuito (Pro-DS spende 15 ms, Sibilance 12). Nei modi a latenza più bassa il lookahead si riduce: il rivelatore fine deve funzionare anche con 0–5 ms.
- [INFERENCE] **Perché un de-esser in banda alta può essere veloce e uno broadband no.** La distorsione da modulazione dipende dal periodo della frequenza più bassa su cui agisce il guadagno: il SuprEsser dice che con tempi troppo veloci l'inviluppo segue la forma d'onda, e che sulle basse servono tempi più lenti.
  - Un taglio solo sopra 3,2 kHz (periodo ≤0,31 ms) tollera attack ~0,5–1 ms e release ~3–5 ms.
  - Un taglio wide band che tocca la f0 (100–250 Hz, periodi di 4–10 ms) no.
  - È un vantaggio strutturale di SPECTRAIR su Pro-DS Wide Band che oggi non sfruttiamo.
- [INFERENCE] **Asimmetria e hold.** Entrare con prova forte, uscire subito. Hold 0–3 ms. Una durata minima di ~10–20 ms, come in de-ess SourceForge, è possibile senza latenza aggiuntiva solo se la decisione fine usa l'ingresso non ritardato.
- [INFERENCE] **Rischio percettivo (Howell & Rosen).** Un guadagno che entra *dopo* l'inizio della fricativa lascia passare il fronte: la salita sembra più ripida e la "s" tende a "ts". Un taglio costante con lookahead conserva la forma dell'inviluppo. Allo stesso modo, un release che entra nella vocale ne cambia l'attacco percepito.
- [INFERENCE] **Per-bin.** Pesare il taglio per bin con una maschera di "rumorosità" (HPSS: mediana lungo la frequenza contro mediana lungo il tempo) protegge le armoniche delle vocali nei frame di transizione.
  - Rischi: rumore musicale; timbro "bleso" se il picco della /s/ (6–9 kHz) viene schiacciato; meno riduzione sulla /ʃ/ (4–5 kHz).
  - Conviene usarlo come peso (0,5–1) sopra il taglio a banda unica attuale, non come sostituto.
- [INFERENCE] **Diagnosi da fare prima di cambiare qualcosa:**
  - perdita delle vocali in funzione della distanza dal confine più vicino, a passi di 10 ms, separando prima e dopo la sibilante;
  - numero di frame vocalici con p tra 0,35 e 0,75 (gate parziale) e con p > 0,75 (falso positivo pieno).
  - Se la perdita sta nei 10–40 ms dopo la sibilante, la causa è il release. Se sta prima, finestra e anticipo. Se è uniforme, la classificazione.
  - Verificare anche che la misura compensi la latenza allo stesso modo per Pro-DS e per SPECTRAIR.

### Gaps
- Nessun valore pubblico di release per Pro-DS, Sibilance o RX. Dal SuprEsser non ho estratto i range numerici.
- Non ho trovato studi pubblicati che misurino il trabocco sulle vocali dei de-esser in funzione dei tempi.
- Non conosco con certezza come SPECTRAIR applica oggi il release di 15 ms (dB per hop? lineare?). Nella simulazione l'ho assunto in dB per hop.

## 4. Letteratura su rilevazione automatica delle sibilanti e de-essing, e studi d'ascolto

### Takeaway
La letteratura specifica è scarsa: due paper AES storici (1981, 1998) e un paper del 2020 con una CNN e un giudizio di professionisti. Il resto utile viene dalla fonetica (feature delle fricative, sonorità, soffiatura). Non ho trovato nessuno studio d'ascolto pubblico che misuri il danno dei de-esser alle vocali.

### Cited Findings
- [PAPER] Lemanski 1981, "A New Vocal De-Esser" (dbx), AES 69ª Convention, paper 1775: una tecnica di rilevazione spettrale "unica", con usi anche non vocali. Ho letto solo l'abstract — [AES e-lib 11978](https://www.aes.org/e-lib/browse.cfm?elib=11978)
- [PAPER] Wolters, Sapp & Becker-Schweitzer 1998, "Adaptive Algorithm for Detecting and Reducing Sibilants in Recorded Speech", AES 104ª, paper 4677 (TELOS Systems / RWTH Aachen): misure psicoacustiche e fisiche rilevano la sibilanza e adattano un passa-banda tempo-variante. Testo a pagamento — [AES e-lib 8503](https://www.aes.org/e-lib/browse.cfm?elib=8503)
- [PAPER] Hestermann & Deffner 2020, "Enhanced De-Essing via Neural Networks" (Springer CCIS, workshop ECML PKDD, pp. 537–542):
  - prototipo di de-esser con CNN ("Cytrus") per il mastering;
  - motivazione: i de-esser convenzionali confondono la sibilanza con altri suoni acuti;
  - dati: 8296 occorrenze annotate in 51 mix pop;
  - risultato: meglio dei plug-in esistenti sull'"attenuazione erronea" e giudizio favorevole dei professionisti.
  - Metadati da Crossref; abstract solo da snippet — [Springer](https://link.springer.com/chapter/10.1007/978-3-030-43887-6_49); [Crossref](https://api.crossref.org/works/10.1007/978-3-030-43887-6_49)
- [PAPER] Studi d'ascolto collegati:
  - modulazione della frizione e +30 % di risposte "sonora" — [Pincas & Jackson](https://www.isca-archive.org/interspeech_2005/pincas05_interspeech.html);
  - il rumore d'aspirazione è l'indizio principale della soffiatura — [Klatt & Klatt 1990](https://www.fon.hum.uva.nl/david/ma_ssp/doc/Klatt-1990-JAS000820.pdf);
  - tempo di salita fricativa/affricata — [Howell & Rosen 1983](https://scilit.com/publications/c199a3a40c0eb8467ae6733ce52096d0).
- [PAPER] Jongman et al. 2000 sulle feature statiche e dinamiche delle fricative — [KU](https://kuscholarworks.ku.edu/entities/publication/15c12015-5a45-4520-bdc5-784782e34b2a). FitzGerald 2010 su HPSS — [DAFx](https://dafx.de/paper-archive/details/DsmIVcydPX66AuaqEmKyTQ)
- [PATENT] Arte nota citata da Dolby US10867620: CA1157953A "De-esser" (1981), US5574791A (de-esser combinato con enhancer delle alte), US6373953B1, Lemanski 1981, Wolters 1998 — [Google Patents US10867620](https://patents.google.com/patent/US10867620)

### Inferences
- [INFERENCE] Per validare servono due test ciechi separati, uno sulle sibilanti e uno sulle vocali adiacenti (le prime 100 ms), perché un test globale nasconde il trabocco. Il materiale deve comprendere voci soffiate e note tenute: è lì che un taglio sulle vocali diventa "meno aria" (Klatt & Klatt).
- [INFERENCE] La metrica "attenuazione erronea" di Hestermann & Deffner coincide con il nostro "vocali −0,33 dB": conviene adottarla esplicitamente e misurarla per contesto (prima e dopo la sibilante, vocale soffiata o modale).

### Gaps
- Non ho letto i testi completi di Lemanski, Wolters e Hestermann & Deffner (a pagamento o non raggiungibili). Non conosco protocollo, numero di partecipanti e punteggi del test d'ascolto del 2020.
- Non ho trovato paper DAFx o ICASSP dedicati al de-essing. La ricerca non è esaustiva.
- Non ho trovato studi d'ascolto pubblici che confrontino de-esser commerciali sugli effetti sulle vocali.

## 5. Brevetti sulla rilevazione per de-essing

### Takeaway
I brevetti attivi rilevanti sono tre famiglie Dolby, con scadenze stimate da Google tra il 2037 e il 2041. Gibson US6373953 è scaduto. SPECTRAIR resta distinto se evita le combinazioni rivendicate:
- **[170]**: rapporto tra energia sibilante e inviluppo del buffer precedente sopra una soglia, **e** ZCR sopra una soglia, con riduzione proporzionale;
- **[620]**: sibilanza "eccessiva" decisa confrontando il livello sibilante con il livello non-sibilante di lungo periodo, con VAD;
- **[826]**: adattare i parametri del rivelatore quando si rilevano suoni impulsivi o fricative piatte, o una feature di lungo periodo.

Quanto segue non è un parere legale.

### Cited Findings
- [PATENT] **US10867620B2, "Sibilance detection and mitigation"** (Dolby Laboratories Licensing; Kai Li, David Gunawan). Priorità 2016-06-22, deposito 2017-06-19, concessione 2020-12-15. Stato per Google: attivo, scadenza aggiustata 2037-08-10 (presunta). Pubblicazione US20170372719A1; equivalente europeo EP3261089B1, concesso 2019-04-17.
  - Rivendicazione 1, in sintesi:
    - estrae una feature spettrale della distribuzione d'energia nella banda vocale;
    - con VAD = 1 identifica la sibilanza;
    - decide se è eccessiva confrontando il livello sibilante del frame con un livello non-sibilante di lungo periodo;
    - se lo è, la riduce.
  - Dipendenti:
    - classificazione sibilante, non sibilante o rumore, dopo un AGC;
    - SRLR e grado di "picco" (GM/AM, varianza, crest, entropia);
    - curva a S con due soglie;
    - modo aggressivo.
  - [Google Patents](https://patents.google.com/patent/US10867620); [EP3261089B1](https://data.epo.org/gpi/EP3261089B1)
- [PATENT] **US11322170B2, "Audio de-esser independent of absolute signal level"** (Dolby International AB e Dolby Laboratories Licensing; Cengarle, Mateos Sole, Crockett). Priorità ES P201731174 del 2017-10-02, concessione 2022-05-03. Stato per Google: attivo, scadenza aggiustata 2039-05-12. Famiglia: continuazione US12051435B2 (2024-07-30, attiva), EP3692530B1 (concesso 2021-09-08), CN111164683B; il PCT WO2019070725A1 risulta "ceased" su Google.
  - Rivendicazione 1:
    - buffer nel tempo trasformati in frequenza;
    - per ogni buffer, inviluppo d'energia, energia sibilante e ZCR;
    - riduzione della banda sibilante quando il rapporto tra energia sibilante e inviluppo del buffer precedente supera Th1 **e** la ZCR supera Th2.
  - Dipendenti: overlap dei buffer, filtro con rampe, inviluppo del primo ordine attack/release, riduzione proporzionale all'eccesso, sigmoide sulla ZCR, multicanale.
  - [Google Patents](https://patents.google.com/patent/US11322170B2/en); [EP3692530B1](https://data.epo.org/gpi/EP3692530B1); [US12051435](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/12051435)
- [PATENT] **US12462826B2, "Adapting sibilance detection based on detecting specific sounds in an audio signal"** (Dolby Laboratories Licensing; Yuanxing Ma, Kai Li, Qianqian Fang). Priorità 2019-07-17, PCT del 2020-07-16, concessione 2025-11-04. Stato per Google: attivo, scadenza aggiustata 2041-12-29. Famiglia: EP4000064B1 (concesso, secondo la ricerca nell'aprile 2024) e US20220383889A1.
  - Sostanza, dall'abstract (il testo delle rivendicazioni non l'ho letto):
    - estrae feature tempo-frequenza;
    - decide se ci sono feature brevi (suoni impulsivi, fricative piatte) o lunghe (spectral balance smussato);
    - adatta i parametri del rivelatore di sibilanze;
    - poi rileva e sopprime con soglie di compressore per banda.
  - [Google Patents](https://patents.google.com/patent/US12462826B2/en); [EP4000064B1](https://data.epo.org/gpi/EP4000064B1); [US20220383889](https://patents.justia.com/patent/20220383889)
- [PATENT] **US6373953B1, "Apparatus and method for De-esser using adaptive filtering algorithms"** (Gibson Guitar Corp.; Jason S. Flaks). Priorità 1999-09-27. Stato per Google: "Expired – Lifetime", 2019-10-29. Equivalente europeo EP1216527B1.
  - Rivendicazione 1: confronta l'ingresso con un esempio di sibilante preso da un database (una "sibilante liscia" media di 200 parlatori). Ne ricava una similarità e la confronta con una soglia (esempio 0,07, circa −23 dB) per ridurre la banda 4–10 kHz.
  - Rilevazione: filtro di rilevazione adattivo inverso più una stima di Wiener.
  - [Google Patents](https://patents.google.com/patent/US6373953); [EP1216527B1](https://data.epo.org/gpi/EP1216527B1)
- [PATENT] **US4001505, "Speech signal presence detector"**: densità di zero crossing per le fricative. Brevetto degli anni '70, quindi presumibilmente scaduto per età; stato non verificato — [USPTO](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/4001505)

### Inferences
- [INFERENCE] Come restare distinti (da far verificare a un consulente se serve):
  1. **[170]** Non combinare "rapporto tra energia sibilante e inviluppo del buffer precedente" **e** "soglia sulla ZCR" per comandare la riduzione. Usare la periodicità in banda bassa, il balance alto/basso sullo stesso frame (non rispetto al buffer precedente) e il classificatore appreso. La ZCR, se serve, va solo come feature d'ingresso del classificatore e non come soglia a sé.
  2. **[620]** Non decidere l'"eccesso" confrontando con un livello non-sibilante di lungo periodo. L'approccio "ogni sibilante rilevata viene ridotta della quantità scelta" (come Pro-DS a −INF e come SPECTRAIR oggi) è più lontano da quella rivendicazione.
  3. **[826]** Non "stringere" la soglia del rivelatore quando si rilevano fricative piatte o impulsi. Ridurre invece la *profondità* per classe fonetica, all'interno di un unico classificatore, e controllare comunque la rivendicazione completa.
- [INFERENCE] Le idee di Gibson (confronto con un modello di sibilante media) e del de-esser con zero crossing degli anni '70 e '80 sono di pubblico dominio per scadenza, in base a date e stato riportati da Google.

### Gaps
- Gli stati legali sono quelli presunti da Google, che non è una conclusione legale. Non ho controllato l'EP Register (opposizioni, decadenze nazionali).
- Non ho letto il testo integrale delle rivendicazioni di US12462826 ed EP4000064.
- Non ho cercato in modo esaustivo eventuali brevetti di FabFilter, Waves ("Organic ReSynthesis"), iZotope, oeksound o sonible sulla rilevazione delle sibilanti, quindi non posso escluderli.
- Non ho verificato lo stato di CA1157953A e US5574791A: per età sono probabilmente scaduti.

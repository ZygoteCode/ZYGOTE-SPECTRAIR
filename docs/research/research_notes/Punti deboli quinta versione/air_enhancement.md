# Aria ad alta frequenza: come gli enhancer danno molti dB puliti senza alzare 2–5 kHz, sibilanti e soffio (note per ZYGOTE SPECTRAIR v0.5)

Ambito: solo fonti pubbliche, stato al 2026-12-22. Circa 45 ricerche e letture in questa sessione. Nessun eseguibile scaricato o avviato; due manuali PDF pubblici (SPL Vitalizer Mk3-T, Waves Vitamin) letti solo come testo.
Scopo: capire perché SPECTRAIR v0.4 alza l'aria delle vocali (8–16 kHz) di +1,5 dB al massimo (+2,1 con armoniche) mentre Ozone 12 Clarity arriva a +8 dB e Fresh Air a +18 dB, e perché per ogni dB di alzata SPECTRAIR alza 2–5 kHz di +0,57 dB contro +0,09…+0,25 dei concorrenti. Poi proporre come aggiungere gamma senza cambiare le sessioni esistenti.
Etichette:
- [OFFICIAL] pagina, manuale o norma del produttore o dell'ente;
- [PAPER] articolo o libro scientifico, anche solo l'abstract;
- [PATENT] brevetto; stato e scadenza sono quelli mostrati da Google Patents, che li dichiara presunti;
- [FORUM] fonte secondaria non ufficiale: forum, riviste e recensioni, wiki, rivenditori;
- [CODE] codice pubblico;
- [INFERENCE] mio ragionamento o mio calcolo.
Convenzioni:
- "(nota precedente)": fatto già verificato nelle note dei giri "Risonanze spettrali e aria armonica" o "Gara concorrenti e quarta versione", qui riportato con il suo link originale;
- "(riassunto di ricerca)": visto solo nell'estratto del motore di ricerca, pagina non letta;
- "(dato del brief)": misura interna di SPECTRAIR riportata nell'incarico, non verificata qui.
I testi sono parafrasati. I dati di Monson et al. e di Moore e Tan sono stati recuperati da PubMed, con DOI.

## Q1. Come funzionano Fresh Air, Ozone Clarity ed Exciter, Maag EQ4 AIR, Aphex, BBE, SPL Vitalizer, Waves Vitamin e MaxxBass, secondo manuali e pagine ufficiali?

### Takeaway
Nessun produttore pubblica curve, tempi o leggi di livello complete. Le fonti però mostrano tre ricette ricorrenti per ottenere molti dB d'aria:
1. **Percorso parallelo passa-alto compresso verso l'alto** (Dolby-A modificato, da cui dichiara di discendere Fresh Air; BBE in parte). Alza molto il dettaglio debole e poco i picchi forti.
2. **Adattamento verso un bersaglio spettrale** (Ozone Clarity: sopra 300 Hz, verso un rumore rosa inclinabile fino al bianco). Su una voce dà alzate grandi, perché la voce cade molto più ripida del bersaglio.
3. **Armoniche generate in un percorso separato e sommate al diretto** (Aphex, Ozone Exciter, Waves Vitamin), con filtri prima del generatore.

Le curve EQ classiche per l'aria sono scaffali larghissimi con angolo alto o regolabile fino a molto in alto (Maag 10–40 kHz, Vitalizer da 1,1 a 22 kHz) oppure campane a 10–16 kHz (Pultec). Tre fonti indipendenti collocano l'inizio dell'"aria" tra 7 e 10 kHz: Dolby A con il passa-alto a 9 kHz, Vitamin con la banda HI a 9,31 kHz di default, Aphex che consiglia Tune vicino a 7 kHz sui mix.

### Cited Findings
**Slate Digital Fresh Air**
- [OFFICIAL] Processore dinamico delle alte con due manopole: Mid Air (medio-alte, presenza, consigliato sulle voci) e High Air (alte, "aria"), più Link, Trim e Bypass. È fatto di più processi paralleli, è ispirato a exciter d'epoca modificati da unità Dolby-A ed è sviluppato dal team Kilohearts. Non pubblica frequenze, pendenze, rapporti, tempi, latenza o sovracampionamento (nota precedente). — [Fresh Air manual](https://docs.slatedigital.com/FreshAir/Fresh%20Air.html); [pagina prodotto](https://slatedigital.com/fresh-air/)
- [OFFICIAL] Il manuale avverte che l'uscita sale quando si alzano le manopole, e offre Trim per riallineare il livello (nota precedente). — [Fresh Air manual](https://docs.slatedigital.com/FreshAir/Fresh%20Air.html)
- [FORUM] Opinioni di recensori, viste solo in estratto (riassunto di ricerca): per uno è in sostanza uno scaffale alto; per un altro aggiunge eccitazione in alto ma con un po' di clipping. — [Dubspot](https://blog.dubspot.com/plugins/fresh-air); [EDM Reviewer](https://edmreviewer.com/?p=6956)

**Il "trucco Dolby A" (l'antenato dichiarato di Fresh Air)**
- [FORUM] Dolby A divide il segnale in quattro bande con filtri a 12 dB/ottava: passa-basso 80 Hz, passa-banda 80 Hz–3 kHz, passa-alto 3 kHz, passa-alto 9 kHz. In codifica somma al segnale una copia compressa di ogni banda: circa +10 dB sul materiale debole, fino a circa +15 dB verso 15 kHz, dove le due bande alte si sommano. La soglia è circa −40 dB, il rapporto 2:1 (nota precedente; in parte da estratto). — [Wikipedia, Dolby noise-reduction system](https://en.wikipedia.org/wiki/Dolby_noise-reduction_system)
- [OFFICIAL] Il trucco usa la sola codifica con le bande basse spente: alza molto le alte deboli e poco i suoni forti. Il venditore, che ne vende un'emulazione, sostiene che non aggiunge armoniche (nota precedente). — [AudioThing, The Dolby A Trick](https://www.audiothing.net/blog/the-dolby-a-trick/)

**iZotope Ozone Clarity (Ozone 11 e 12)**
- [OFFICIAL] La pagina prodotto elenca: regioni in cui Clarity lavora, un controllo Amount per la quantità di modellazione, un Tilt EQ e Attack/Release per forma e reattività; il modulo è incluso in Ozone Advanced (riassunto di ricerca: la pagina ha risposto HTTP 429 a tre tentativi). — [iZotope Clarity](https://www.izotope.com/en/products/ozone/features/clarity)
- [FORUM] Sound On Sound (Ozone 11 Advanced, letto per intero):
  - Clarity regola in tempo reale il bilanciamento tonale, doma le risonanze e sposta la risposta media verso un bersaglio di rumore rosa.
  - Agisce solo sopra 300 Hz; l'intervallo si restringe con maniglie sul display.
  - Tilt negativo mira al rumore marrone (più scuro), positivo al bianco (più chiaro).
  - Ha Amount, attacco e rilascio, e preset come Mud Removal e Tame Harshness.
  - È pensato per migliorare materiale opaco o troppo chiaro senza un risultato aspro; un mix già equilibrato riceve solo un tocco. — [Sound On Sound, Ozone 11 Advanced](https://www.soundonsound.com/reviews/izotope-ozone-11-advanced)
- [FORUM] Una lezione su Ozone 11 dice che Tilt sposta il bersaglio piatto verso il chiaro (valori positivi) o verso lo scuro (negativi) (riassunto di ricerca). — [CreativeLive](https://site.creativelive.com/class/mastering-music-with-izotope-ozone-11-tomas-george/lessons/the-clarity-module-and-low-end-focus-module)

**iZotope Ozone Exciter**
- [OFFICIAL] Manuale Ozone 9 (le pagine di Ozone 12 non erano raggiungibili; nota precedente):
  - fino a 4 bande con crossover trascinabili e Learn che li sposta sui minimi spettrali;
  - Amount per banda, Mix, modo Stereo o Mid/Side;
  - sovracampionamento globale contro l'aliasing;
  - Post Filter, uno scaffale alto sul solo segnale bagnato;
  - modi Analog, Retro, Tape, Tube, Warm (solo armoniche pari), Triode, Dual Triode. — [Ozone 9 Exciter help](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/exciter/index.html)

**Maag EQ4, banda AIR**
- [OFFICIAL] Il manuale UA elenca le frequenze 2,5, 5, 10, 20 e 40 kHz. Dice che la banda aggiunge alte "lucenti", e che più alta è la frequenza scelta, più liscio è il risultato in alto. — [UA Maag EQ4 manual, p. 2 (mirror)](https://www.manualsdir.com/manuals/293287/universal-audio-maag-eq4.html?page=2)
- [FORUM] Lo scaffale è solo in aumento: fino a +15 dB nel plug-in; l'EQ4M aggiunge 15 kHz; il modulo 500 arriva a +20 dB secondo alcuni rivenditori. Le frequenze sotto il punto scelto sono toccate dalla pendenza di transizione (nota precedente). — [KVR](https://www.kvraudio.com/product/maeag-audio-eq4-by-plugin-alliance); [Sweetwater EQ4M](https://www.sweetwater.com/store/detail/EQ4M); [Thomann](https://www.thomann.co.uk/maeag_eq4_500.htm)
- [FORUM] Una wiki lo descrive come uno scaffale molto largo che comincia già a 1–2 kHz e sale dolcemente. Una nota d'utente dice che si imita con uno scaffale alto vicino a 30 kHz e Q sotto 0,1 (riassunto di ricerca, non verificato). — [LWMR wiki, Maag EQ4](https://tuttopassastudios.github.io/LWMR-wiki/Gear/EQs/Maag-EQ4)

**Pultec EQP-1A (riferimento classico per l'aria)**
- [FORUM] La sezione alta ha una campana in aumento a 3, 4, 5, 8, 10, 12 o 16 kHz, fino a circa 18 dB, con un controllo di banda da stretta a larga. L'attenuazione è a scaffale, a 5, 10 o 20 kHz, fino a circa 16 dB (riassunto di ricerca da fonti secondarie; manuale originale non letto). — [Vintage King](https://vintageking.com/blogs/presets/presets-pultec-eqp-1a-program-equalizer); [MusicRadar](https://www.musicradar.com/news/producers-guide-pultec-eqp-1a); [UA Pultec manual](https://help.uaudio.com/hc/en-us/articles/7183176266260-Pultec-Passive-EQ-Collection-Manual)

**Aphex Aural Exciter e Big Bottom**
- [PATENT] Brevetto originale US 4,150,253 (scaduto; nota precedente): una catena laterale passa-alto (esempi a circa 1 e 4 kHz, 12 dB/ottava) alimenta un generatore di armoniche di ordine basso. Il segnale eccitato è sommato al 20–70 % dell'ampiezza del diretto. — [Google Patents US4150253A](https://patents.google.com/patent/US4150253A)
- [OFFICIAL] Guida del plug-in Type III (nota precedente):
  - Tune regola il passa-alto laterale (2° ordine) da 700 Hz a 7 kHz.
  - Mix arriva a circa +6 dB con Drive su Normal, a circa +18 dB con Drive su High.
  - Density espande i livelli bassi e comprime i picchi.
  - Il ritardo laterale scava un buco vicino a Tune ("phase pulling").
  - Su mix già eccitati consiglia di partire con Tune vicino a 7 kHz. — [Aphex Type III guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- [PATENT] US 5,424,488 "Transient discriminate harmonics generator" (Werrbach; Aphex Systems; depositato 1993-06-07, concesso 1995-06-13; scaduto, fine presunta 2013-06-07):
  - Un raddrizzatore a diodo con polarizzazione RC produce molte armoniche all'attacco di un suono e poche a regime.
  - Valori di esempio: R3 4,7 kΩ e C1 0,1 µF per la carica, R1 270 kΩ per la scarica.
  - Una variante usa un moltiplicatore con un AGC che attacca in circa 20 ms; il suo overshoot dà più prodotto all'attacco. — [Google Patents US5424488A](https://patents.google.com/patent/US5424488A/en)
- [PATENT] Big Bottom: risulta collegato a US 5,359,665 (enhancement dei bassi; letto solo il titolo, nota precedente). — [Google Patents US4150253A, elenco "cited by"](https://patents.google.com/patent/US4150253A)

**BBE Sonic Maximizer**
- [FORUM] Sound On Sound 1995 (nota precedente):
  - Il BBE non genera armoniche.
  - Ritarda i bassi sotto 150 Hz di circa 2,5 ms e la banda 150 Hz–1,2 kHz di circa 0,5 ms; sopra 1,2 kHz nessun ritardo, ma un controllo dinamico del livello.
  - Alza poco o nulla i segnali deboli, per proteggere il rapporto segnale/rumore.
  - Migliora il buon materiale senza asprezza, ma ravviva meno quello opaco. — [Sound On Sound, How Enhancers Work](https://www.soundonsound.com/techniques/how-enhancers-work)
- [FORUM] Un articolo del 1991: la banda alta passa da un VCA e fa da riferimento per correzioni dinamiche sia in più sia in meno. Rilevatori RMS confrontano il contenuto delle bande medie e alte e regolano le alte in uscita (riassunto di ricerca). — [muzines, BBE Sonic Maximizer](https://www.muzines.co.uk/articles/bbe-sonic-maximizer/7404)
- [PATENT] US 4,638,258 "Reference load amplifier correction system" (Robert C. Crooks). Titolare originale Barcus-Berry Electronics, con cambio di nome in BBE Sound registrato nel 1990. Un filtro passa-alto passivo con sfasatore anticipa la fase delle alte (riassunto di ricerca; date non lette). — [Google Patents US4638258A](https://patents.google.com/patent/US4638258A/en)
- [PATENT] US 5,510,752 "Low input signal bandwidth compressor and amplifier control circuit" (Paul R. Gagon; BBE Sound; depositato 1995-01-24, concesso 1996-04-23; scaduto, fine presunta 2015-01-24):
  - Un preamplificatore con AGC bilancia alte (2,5–20 kHz), medie (200–2500 Hz) e basse (30–200 Hz).
  - Quando il livello scende, scende anche la frequenza di taglio del filtro, che attenua le alte e quindi il soffio. Esempio: pendenza di 6 dB/ottava sopra 1 kHz con 10 mV in ingresso; filtro aperto su 20 Hz–20 kHz con 40 mV.
  - THRESHOLD è il compromesso dell'utente tra dettaglio alto e soffio.
  - Costanti di tempo non date. — [Google Patents US5510752A](https://patents.google.com/patent/US5510752A/en)

**SPL Vitalizer Mk3-T (plug-in Brainworx; manuale letto per intero)**
- [OFFICIAL] Controlli:
  - È un "program equalizer" con tecniche psicoacustiche. Drive va da −20 a +6 dB.
  - **Mid-Hi Tune** fissa la frequenza d'inizio di un filtro a scaffale a banda larga, da 1,1 kHz a 22 kHz; tutto ciò che sta sopra viene elaborato, in proporzione a Process.
  - **Process** fissa il rapporto tra segnali elaborati (bassi e Mid-Hi) e originale, e attenua le medie dominanti.
  - **LC-EQ** è uno stadio passivo bobina-condensatore regolabile da circa 2 a circa 20 kHz. Secondo il produttore la bobina ha rumore molto basso in alto e, saturando, dà armoniche gradevoli.
  - **Intensity** regola il livello del LC-EQ. — [SPL Vitalizer Mk3-T manual](https://files.plugin-alliance.com/products/spl_vitalizer_mk3-t/spl_vitalizer_mk3-t_manual.pdf)
- [OFFICIAL] Affermazioni del produttore, senza misure:
  - Intensity sposta il "tempo di percezione", così le componenti alte deboli non sono mascherate da quelle forti, e la brillantezza sale senza suono tagliente.
  - Il "de-masking" ritarda di pochissimo le frequenze forti, rendendo udibili le componenti deboli che esse coprivano.
  - Lo spettro è adattato alle curve isofoniche (ISO 226:2003).
  - La tecnologia è "brevettata", ma il numero non è dato. — [SPL Vitalizer Mk3-T manual](https://files.plugin-alliance.com/products/spl_vitalizer_mk3-t/spl_vitalizer_mk3-t_manual.pdf)
- [FORUM] Sound On Sound 1995: il Vitalizer può alzare il rumore del programma; troppo intervento in alto aggrava le sibilanti e mette in luce la distorsione già presente (nota precedente). — [Sound On Sound, How Enhancers Work](https://www.soundonsound.com/techniques/how-enhancers-work)

**Waves Vitamin (manuale letto per intero)**
- [OFFICIAL] È un enhancer armonico multibanda che mescola una versione "arricchita" del segnale con l'originale. Controlli:
  - 5 bande (LO, LOMID, MID, HIMID, HI); crossover 20–18000 Hz, con default 90, 500, 2594 e 9310 Hz.
  - Guadagno di banda 0–48 dB, che agisce solo sul segnale elaborato; Direct Gain da −44 a 0 dB, oppure Off.
  - Input e Output ±18 dB; Punch 0–5 (default 3) dà più o meno presenza ai transienti.
  - Larghezza stereo per banda 0–3 (1 = neutro), su diretto ed elaborato.
  - Le armoniche aggiunte escono dai limiti della banda; l'uscita è in virgola mobile e non viene tagliata a 0 dBFS. — [Waves Vitamin user guide (copia)](https://images.equipboard.com/uploads/item/manual/10140/waves-vitamin-sonic-enhancer-manual.pdf)
- [FORUM] Secondo le recensioni, nel percorso non diretto un clipper genera armoniche dispari (soprattutto la terza), sommate all'originale (riassunto di ricerca). — [MusicRadar](https://www.musicradar.com/reviews/tech/waves-vitamin-sonic-enhancer-605167); [Sound On Sound](https://www.soundonsound.com/reviews/waves-vitamin)

**Waves MaxxBass (logica "armoniche al posto di una banda")**
- [PATENT] US 5,930,373 (Shashoua, Glotter; K S Waves; depositato 1997-04-04, concesso 1999-07-27; scaduto, fine presunta 2017-04-04). Separa una banda bassa e genera, per ogni fondamentale, un segnale residuo di almeno tre armoniche consecutive senza la fondamentale. Ne adatta la sonorità a quella della banda originale e lo somma al resto (dall'abstract; rivendicazioni non lette). — [Google Patents US5930373A](https://patents.google.com/patent/US5930373A/en)

**Kush Clariphonic**
- [FORUM] Bande parallele solo in aumento (Presence, Sheen, Shimmer, Silk), sommate al segnale non elaborato. Un recensore ha misurato che combinando i motori l'estremo alto scende di qualche dB invece di salire (nota precedente). — [Sound On Sound, Kush Clariphonic](https://www.soundonsound.com/reviews/kush-audio-clariphonic)

### Inferences
- [INFERENCE] Le fonti mostrano tre leggi di livello opposte:
  - Dolby A e, per dichiarata discendenza, Fresh Air: più alzata sul dettaglio debole.
  - BBE: meno alzata sul debole, per non alzare il soffio; US 5,510,752 arriva a chiudere le alte ai bassi livelli.
  - Aphex: armoniche che crescono con il livello (Type III), oppure concentrate sugli attacchi (US 5,424,488).
- [INFERENCE] I +18 dB di Fresh Air (dato del brief) sono compatibili con un compressore verso l'alto su due bande sovrapposte, come Dolby A (circa 10 dB per banda, circa 15 dB in cima). Non è verificato.
- [INFERENCE] Perché Clarity dà +8 dB anche su voci già chiare:
  - Su un display a banda proporzionale il rumore rosa è piatto e il bianco sale di 3 dB/ottava.
  - Lo spettro di una vocale cantata cade molto più ripido sopra qualche kHz, quindi a 8–16 kHz lo scarto dal bersaglio è grande e il vero limite è Amount.
  - In SPECTRAIR, invece, il limite dipende dalla chiarezza assoluta della sorgente (fattore fino al 20 %).
- [INFERENCE] Costanti di tempo del diodo Aphex calcolate dai valori del brevetto: carica 4,7 kΩ × 0,1 µF ≈ 0,47 ms; scarica 270 kΩ × 0,1 µF ≈ 27 ms. Le armoniche si concentrano quindi nelle prime decine di millisecondi di ogni attacco.
- [INFERENCE] Sommare solo il ramo bagnato (Vitamin "solo elaborato", Mix di Ozone Exciter, Aphex) dà molti dB percepiti senza alzare il diretto. Se però il bagnato contiene la banda originale amplificata, il soffio sale come con un EQ. Un ramo che contiene solo prodotti armonici, invece, sale poco sul rumore (vedi Q3).

### Gaps
- Fresh Air: curve, leggi, tempi e presenza di armoniche non pubblicati. Ricerche mirate (Plugin Doctor, Gearspace, KVR, Reddit, via motore) non hanno trovato misure pubbliche né discussioni sul soffio.
- Ozone 12 Clarity ed Exciter: pagine ufficiali e manuale Ozone 12 irraggiungibili (HTTP 429 e 403). Mancano gli intervalli di Amount e Tilt, i tempi e le latenze.
- Maag: la forma numerica dello scaffale (pendenza, Q) non è pubblicata ufficialmente; ho visto solo frammenti del manuale.
- BBE US 4,638,258: date non lette. I "42 brevetti" della pubblicità BBE non sono verificati.
- SPL: numero di brevetto non trovato.
- Big Bottom e MaxxBass sono enhancer dei bassi; li ho guardati solo per la logica dei brevetti.

## Q2. Quali regioni danno "aria" percettivamente senza asprezza? Con quali frequenze d'angolo e pendenze?

### Takeaway
L'orecchio è più sensibile tra 2 e 5 kHz. Nella voce, invece, le variazioni di livello dell'energia alta si notano solo da circa 5 dB nell'ottava di 8 kHz (5,6–11,3 kHz) e da 8–10 dB nell'ottava di 16 kHz (11,3–22 kHz). La naturalezza del parlato dipende soprattutto dai medi; le inclinazioni spettrali su un intervallo ampio la peggiorano più di quelle limitate a una sottobanda.

Ne segue una regola: l'aria va data sopra circa 6–7 kHz, con alzate di 5–10 dB perché si sentano, e quasi niente sotto 5 kHz. La sharpness DIN 45692 pesa l'aria più della presenza, quindi non è un indicatore di asprezza.

### Cited Findings
- [PAPER] Dati recuperati da PubMed: Monson, Lotto e Ternström (2011), JASA 129(4):2263–8.
  - Metodo: hanno attenuato una alla volta le ottave di 8 e 16 kHz in vocali tenute di cantanti.
  - Risultato: anche variazioni piccole dell'energia alta sono rilevabili; la rilevazione è migliore nell'ottava di 8 kHz che in quella di 16 kHz e varia con il livello di energia della banda. — [DOI](https://doi.org/10.1121/1.3557033)
- [PAPER] Dati recuperati da PubMed: Monson e coautori (2014), "Detection of high-frequency energy level changes in speech and singing", JASA.
  - Le soglie differenziali medie per le variazioni di livello dell'energia alta sono di circa 5 dB nell'ottava di 8 kHz (5,6–11,3 kHz) e di 8–10 dB nell'ottava di 16 kHz (11,3–22 kHz).
  - La rilevazione è migliore nel canto che nel parlato, mentre voce femminile e maschile non differiscono.
  - Sono soglie migliori di quelle misurate prima su vocali isolate. — [DOI](https://doi.org/10.1121/1.4829525)
- [PAPER] Monson et al. 2014 (Frontiers): l'energia sopra circa 5,7 kHz conta per la qualità della voce, la localizzazione e l'intelligibilità (nota precedente). — [PMC4059169](https://pmc.ncbi.nlm.nih.gov/articles/PMC4059169)
- [PAPER] Dati recuperati da PubMed: Moore e Tan (2003), "Perceived naturalness of spectrally distorted speech and music", JASA 114(1):408–19. Il test comprende 168 condizioni, con sonorità pareggiata e un giudizio di naturalezza da 1 a 10.
  - Le inclinazioni spettrali peggiorano la qualità in modo simile sia in positivo sia in negativo.
  - Ondulazioni e inclinazioni nuocciono di più quando coprono un intervallo largo (87–6981 Hz) che quando coprono una sottobanda.
  - Per il parlato contano soprattutto i medi; per la musica basse e medie contano circa allo stesso modo.
  - La musica suona meglio a banda intera (55–16 854 Hz) e peggiora chiaramente abbassando il limite superiore da circa 16,8 kHz.
  - Il parlato peggiora sensibilmente quando il limite superiore scende sotto 10 869 Hz. — [DOI](https://doi.org/10.1121/1.1577552)
- [PAPER] Il modello successivo di Moore e Tan (AES, 2004) assume che la naturalezza cambi poco per variazioni della risposta alle frequenze molto basse e molto alte (riassunto di ricerca; pagina AES irraggiungibile, HTTP 403; l'associazione tra questo link e l'estratto non è verificata). — [AES E-Library](https://aes2.org/publications/elibrary-page/?id=13018)
- [OFFICIAL] ECMA-418-1: la soglia del 1° percentile ha il minimo, circa −17,4 dB SPL, vicino a 3,3 kHz. Vale circa −1,1 dB a 8 kHz e ha un secondo avvallamento di circa −6 dB a 12–14 kHz (nota precedente, valori calcolati dalla tabella). — [ECMA-418-1:2024](https://ecma-international.org/wp-content/uploads/ECMA-418-1_3rd_edition_december_2024.pdf)
- [OFFICIAL] Sharpness DIN 45692: S = k ∫ N'(z) g(z) z dz / ∫ N'(z) dz, con g(z) = 1 fino a 15,8 Bark e g(z) = 0,15·e^{0,42(z−15,8)} + 0,85 oltre (nota precedente). — [MathWorks acousticSharpness](https://www.mathworks.com/help/audio/ref/acousticsharpness.html)
- [PAPER] Schubert e Wolfe (2006): la brillantezza percepita correla con il centroide spettrale (r = 0,513) (nota precedente). — [UNSW reprint](https://www.phys.unsw.edu.au/jw/reprints/SchubertWolfe06.pdf)
- [PAPER] Ascolto ad alte frequenze ed età (nota precedente): la mediana degli uomini di 45–54 anni è 45/60/55 dB HL a 12,5/14/16 kHz; a 16 kHz risponde solo circa la metà dei 55–64enni. — [DOI](https://doi.org/10.1007/s00405-022-07498-1)
- [PAPER] Schultz, Hahn e Spors, "Shelving Filter Cascade with Adjustable Transition Slope and Bandwidth" (AES 148, 2020, paper 10339, open access): una cascata di scaffali biquad del 2° ordine. Si scelgono liberamente due fra livello, pendenza della transizione e larghezza di banda. L'accuratezza dipende dal numero di biquad per ottava: se sono troppo pochi, livello e banda deviano e la pendenza ondula. — [AES E-Library 20756](https://www.aes.org/e-lib/browse.cfm?elib=20756); [Chalmers](https://research.chalmers.se/en/publication/519520)
- [CODE] pyfar implementa questi filtri come "High-Schultz" e "Low-Schultz" citando l'articolo: guadagno, pendenza e banda sono legati, quindi due fissano il terzo (riassunto di ricerca). — [pyfar audiofilter](https://pyfar.readthedocs.io/en/latest/_modules/pyfar/dsp/filter/audiofilter.html)
- [OFFICIAL] Angoli usati dai prodotti (dettagli e fonti in Q1): Maag 10, 20 e 40 kHz ("più alto, più liscio"); Vitalizer da 1,1 a 22 kHz; banda HI di Vitamin da 9,31 kHz; Dolby A con passa-alto a 9 kHz e 12 dB/ottava; Aphex Tune vicino a 7 kHz sui mix. — [UA Maag EQ4 manual](https://www.manualsdir.com/manuals/293287/universal-audio-maag-eq4.html?page=2); [SPL manual](https://files.plugin-alliance.com/products/spl_vitalizer_mk3-t/spl_vitalizer_mk3-t_manual.pdf); [Vitamin guide](https://images.equipboard.com/uploads/item/manual/10140/waves-vitamin-sonic-enhancer-manual.pdf)

### Inferences
- [INFERENCE] Calcolo del peso g(z) di DIN 45692 ai bordi di Zwicker:

  | Bark | ~kHz | g(z) | g(z)·z |
  |---|---|---|---|
  | 17 | 3,7 | 1,10 | 18,7 |
  | 18 | 4,4 | 1,23 | 22,1 |
  | 20 | 6,4 | 1,73 | 34,5 |
  | 22 | 9,5 | 2,88 | 63,3 |
  | 23 | 12 | 3,94 | 90,5 |
  | 24 | 15,5 | 5,55 | 133 |

  A pari sonorità specifica, a 12 kHz il contributo alla sharpness vale circa 4 volte quello a 4,4 kHz. La sharpness DIN premia quindi la presenza e penalizza l'aria: non è una buona guardia contro l'asprezza. Come guardia usare la quota di energia a 2–5 kHz (più la rugosità); la sharpness resta utile come lettura della brillantezza.
- [INFERENCE] Confronto con le soglie di Monson:
  - I +1,5 dB di SPECTRAIR (dato del brief) sono circa un terzo della soglia differenziale dell'ottava di 8 kHz: probabilmente non si sentono come "più aria".
  - I +8 dB di Clarity superano la soglia di circa 3 dB; i +18 dB di Fresh Air la superano di molto.
  - Obiettivo ragionevole per v0.5: al massimo della gamma, almeno +6 dB nell'ottava 5,6–11,3 kHz e 9–10 dB possibili in 11,3–16 kHz.
- [INFERENCE] Lo spettro delle vocali cade ripido, quindi l'energia della banda 8–16 kHz si concentra nella sua mezza ottava più bassa. Con una pendenza ipotetica di −12 dB/ottava, da misurare sul corpus, la mezza ottava 8–11,3 kHz contiene circa l'80 % dell'energia della banda (1/(1 + 10^−0,6)).
  - Una metrica "alzata a 8–16 kHz" misura quindi soprattutto il guadagno a 8–11 kHz.
  - Lì High Air di v0.4 (smoothstep 8→14 kHz) vale solo 0–40 %, e agisce soprattutto la coda di Mid Air, che trascina con sé 2–5 kHz. Vedi Q6.
- [INFERENCE] Moore e Tan mostrano che le inclinazioni larghe nuociono più di quelle limitate, e che per il parlato contano i medi. Per la voce, quindi:
  - il bordo inferiore della curva d'aria va tenuto sopra circa 5–6 kHz, con una salita ripida e un plateau fino a 18–20 kHz;
  - uno scaffale tipo Maag a 40 kHz, che comincia a salire già a 1–2 kHz, è un'inclinazione che tocca la presenza: va bene sui mix, meno sulla voce.
- [INFERENCE] Un'opzione "seta" separata a 12–16 kHz, simile a Pultec, conviene solo con avvisi. Le soglie a 16 kHz sono alte, l'udito di molti tecnici sopra i 40 anni è ridotto lì, e a quelle frequenze conta soprattutto il soffio.

### Gaps
- Nessuna definizione operativa e validata di "asprezza" per la voce. Nessuno studio trovato lega direttamente l'asprezza all'energia a 2–5 kHz (nota precedente, confermato in questa sessione).
- Moore e Tan 2003 e Monson 2014 letti solo come abstract: mancano le soglie numeriche di inclinazione in dB/ottava, le soglie per vocale e livello, e l'elenco completo degli autori del 2014.
- I testi originali di Zwicker e Fastl, Aures e DIN 45692 non sono stati letti.
- Le pendenze numeriche che i prodotti commerciali usano per l'aria (Maag, Fresh Air, Clarity) non sono pubblicate.

## Q3. Come alzare il programma ma non il soffio e le sibilanti? Quanto dall'EQ e quanto dalle armoniche? Come adattarsi a sorgenti chiare e opache?

### Takeaway
Le fonti mostrano cinque meccanismi che tengono pulito un enhancer:
1. una soglia di rumore in basso (BBE chiude le alte ai bassi livelli; il brevetto SBR stima il pavimento di rumore con inseguitori di picchi e di valli e limita i guadagni);
2. una legge inversa sul livello, che risparmia i picchi (Dolby A);
3. un generatore alimentato solo dalla banda delle parziali vocaliche e limitato sopra circa 8 kHz, per non eccitare il soffio (brevetto Packard);
4. la normalizzazione del livello prima della non linearità e il ripristino dopo (Packard: AVC e AVC inverso; Arboretum: limitatore, distorsione, expander), così la quantità di armoniche non dipende dal livello;
5. un controllo sui transienti (Aphex US 5,424,488; Packard a 50 ms; Punch di Vitamin).

Nessuna fonte indica quale quota dell'alzata debba venire dall'EQ e quale dalle armoniche: i prodotti lasciano il dosaggio all'utente. Le leggi adattive pubblicate (BBE che confronta RMS di medie e alte; Clarity con il bersaglio; un brevetto di estensione di banda con guadagno legato al tilt) scalano l'alzata con il **deficit** della sorgente, non con la sua chiarezza assoluta.

### Cited Findings
- [PATENT] EP 1 157 374 B1 (Liljeryd, Kjörling, Ekstrand, Henn; Coding Technologies, oggi Dolby International; priorità 1999-01-27, concesso 2004-09-15; scaduto, fine presunta 2020-01-26):
  - Il pavimento di rumore è la differenza tra un inviluppo interpolato sui minimi locali e uno interpolato sui massimi locali di uno spettro fine (inseguitori di valli e di picchi), lisciata nel tempo e/o in frequenza.
  - Si può fare anche un'analisi a risoluzione minore, tenendo la stima più alta.
  - Nel decoder si aggiunge rumore sagomato. Il "noise substitution limiting" limita i guadagni di adattamento dell'inviluppo rispetto al guadagno medio, per non riempire i buchi spettrali con guadagno eccessivo, anche attorno alle armoniche; i guadagni sono lisciati in tempo e frequenza. — [Google Patents EP1157374B1](https://patents.google.com/patent/EP1157374B1/en)
- [PAPER] Martin 2001, "Noise power spectral density estimation based on optimal smoothing and minimum statistics" (IEEE TSAP 9(5):504–512): stima il rumore dal minimo di un periodogramma lisciato in modo ottimo, senza rilevatore di attività vocale, ed è adatto al tempo reale (nota precedente). — [dblp](https://dblp.org/rec/journals/taslp/Martin01)
- [PATENT] US 5,510,752 (BBE) abbassa il taglio delle alte quando il livello scende, per ridurre il soffio (dettagli in Q1). — [Google Patents US5510752A](https://patents.google.com/patent/US5510752A/en)
- [FORUM] Sound On Sound: il BBE alza poco o nulla i segnali deboli per proteggere il rapporto segnale/rumore; il Vitalizer può alzare il rumore e aggravare le sibilanti (nota precedente). — [Sound On Sound, How Enhancers Work](https://www.soundonsound.com/techniques/how-enhancers-work)
- [PAPER] Garcia (AES, 2002) tratta il tipico aumento del soffio ("breathing") dei compressori con rapporti alti, un problema che riguarda anche ogni compressione verso l'alto (riassunto di ricerca; titolo non verificato). — [AES E-Library 11238](https://www.aes.org/e-lib/browse.cfm?elib=11238)
- [PATENT] US 7,248,702 B2 "Sound enhancement system" (Thomas N. Packard, privato; depositato 2003-01-06, concesso 2007-07-24; scaduto, fine adattata presunta 2024-07-21):
  - Il passa-alto sta a circa 1 kHz. Un "filtro radice quadrata" (derivatore, poi esponente ½, poi integratore) crea armoniche senza alzare l'ampiezza.
  - Un AVC tiene costante il livello all'ingresso del filtro e un AVC inverso lo ripristina, così le armoniche in banda hanno ampiezza costante.
  - Una rete RC di circa 50 ms dà un'alzata momentanea sugli attacchi e ignora i transienti più corti di circa 2 ms.
  - Il derivatore enfatizza il soffio. Il rimedio è un passa-banda con angolo superiore vicino a 8 kHz, oppure un polo vicino a 8 kHz nel derivatore; il testo dice che così le sibilanti non sono enfatizzate troppo.
  - La fase netta è zero, quindi le armoniche restano in fase con l'ingresso.
  - Esiste una continuazione, US 7,957,539 B2, con stato non verificato. — [Google Patents US7248702B2](https://patents.google.com/patent/US7248702B2/en)
- [PATENT] US 6,606,388 B1 (Townsend, Lindahl; Arboretum Systems; depositato 2000-02-17, concesso 2003-08-12; scaduto per mancato pagamento delle tasse, fine presunta 2020-02-17):
  - L'"Harmonic Exciter" è una catena: crossover, limitatore che comprime la dinamica, guadagno, sovracampionamento, funzione di distorsione, sottocampionamento (dichiarato contro l'aliasing), expander per la chiarezza degli acuti, filtro DC, miscelatore con i bassi non alterati.
  - Le bande restano allineate nel tempo con ritardi compensativi.
  - Frequenze, curve e soglie non sono specificate. — [Google Patents US6606388B1](https://patents.google.com/patent/US6606388B1/en)
- [PATENT] US 4,150,253 (Aphex) somma il ramo eccitato al 20–70 % dell'ampiezza del diretto (nota precedente). — [Google Patents US4150253A](https://patents.google.com/patent/US4150253A)
- [OFFICIAL] Il Mix di Aphex Type III arriva a circa +6 o +18 dB secondo il Drive (nota precedente). Vitamin dà 0–48 dB al solo ramo elaborato e regola il diretto tra −44 e 0 dB. Nessuno dei due indica una quota consigliata. — [Aphex Type III guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf); [Vitamin guide](https://images.equipboard.com/uploads/item/manual/10140/waves-vitamin-sonic-enhancer-manual.pdf)
- [OFFICIAL] Il Post Filter di Ozone Exciter è uno scaffale alto sul solo bagnato, per domare le alte aggiunte; il sovracampionamento combatte l'aliasing (nota precedente). — [Ozone 9 Exciter help](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/exciter/index.html)
- [PATENT] US 2016/0133273 A1, estensione di banda in un decoder: stima l'inclinazione spettrale del segnale decodificato e ne ricava il livello della banda alta, abbassandolo quando l'energia cala con la frequenza (riassunto di ricerca; titolare e stato non verificati). — [Google Patents US20160133273](https://patents.google.com/patent/US20160133273)
- [FORUM] Il BBE confronta con rilevatori RMS le bande medie e alte e regola le alte di conseguenza; Clarity insegue un bersaglio inclinabile e su un mix equilibrato fa poco (Q1). — [muzines](https://www.muzines.co.uk/articles/bbe-sonic-maximizer/7404); [Sound On Sound](https://www.soundonsound.com/reviews/izotope-ozone-11-advanced)
- [PAPER] Glasberg e Moore: la sonorità a breve termine ha un attacco di circa 22 ms e un rilascio di circa 50 ms; quella a lungo termine un attacco di circa 100 ms e un rilascio di circa 2 s (nota precedente, costanti calcolate dai coefficienti pubblicati). — [Moore 2014, DOI](https://doi.org/10.1177/2331216514550620)

### Inferences
- [INFERENCE] **Soglia di rumore per banda.** Stimare il pavimento per banda ERB con minimum statistics (Martin) o con la differenza tra inviluppo dei picchi e inviluppo delle valli (metodo di EP '374, scaduto). Pesare l'alzata con w_snr = smoothstep(SNR; 3 dB, 12 dB): nessuna alzata entro 3 dB dal pavimento, alzata piena da 12 dB in su. Le due soglie sono proposte da calibrare.
- [INFERENCE] **Alzata pesata sui picchi**, l'analogo del noise substitution limiting:
  - alzare del tutto i picchi armonici delle vocali e le valli tra le armoniche al massimo al 50 % (in dB);
  - limitare l'alzata di ogni bin a "media della banda + 3 dB".
  Così sale il programma (le parziali) e non il rumore tra le parziali o nei silenzi.
- [INFERENCE] **Le armoniche sono di per sé quasi sicure sul rumore**, perché un termine polinomiale di ordine n scala come A^n. Un soffio a −60 dBFS dà prodotti di 2° ordine attorno a −120 dBFS e di 3° ordine attorno a −180 dBFS, con coefficiente unitario.
  - Questo spiega bene perché Ozone Exciter, a pari alzata, alza meno il rumore (dato del brief). È un'ipotesi: la sua architettura interna non è pubblicata.
  - La normalizzazione AVC di Packard e Arboretum annulla questa proprietà, perché il generatore vede sempre lo stesso livello. Se si normalizza, la normalizzazione va condizionata dalla soglia di rumore e dalla sonorità (voicing).
- [INFERENCE] **Sibilanti.** Tre accorgimenti:
  - alimentare il generatore solo con la banda delle parziali vocaliche, circa 2,5–8 kHz (cfr. l'angolo a 8 kHz di Packard), e solo sui frame sonori: s, sh, f e respiro, che non sono armonici, non lo pilotano;
  - filtrare con un passa-alto il ramo bagnato a 7–8 kHz, per togliere i prodotti che cadrebbero a 2–7 kHz: le seconde armoniche delle parziali a 2–3,5 kHz e i toni differenza dell'intermodulazione tra alte;
  - mantenere il blocco dell'alzata sui frame sibilanti già presente in SPECTRAIR.
- [INFERENCE] **Quota EQ/armoniche (proposta, nessuna fonte la fissa).**
  - Se l'energia alta c'è (voci chiare), la maggior parte dell'alzata deve venire dall'EQ dinamico, che non crea intermodulazione; le armoniche aggiungono densità, fino a circa il 25–35 % dell'alzata.
  - Se l'analisi trova un taglio di banda o un forte deficit sopra 10–12 kHz (sorgente opaca o filtrata), sopra il taglio le armoniche o l'estensione di banda forniscono quasi tutto il contenuto (Larsen e Aarts; Moore e Tan sull'importanza del limite superiore).
- [INFERENCE] **Sorgenti chiare e opache.** Sostituire la chiarezza assoluta con il deficit rispetto a un bersaglio, misurato solo sui frame vocalici non sibilanti e sopra il pavimento: tipo BBE (confronto alte/medie), tipo Clarity (bersaglio con Tilt), tipo US 2016/0133273 (guadagno legato al tilt). Una voce chiara per sibilanti o per rumore, ma con vocali povere d'aria, riceverebbe comunque alzata (formula in Q6).
- [INFERENCE] **Costanti di tempo** proposte, con riferimenti:

  | Funzione | Valore proposto | Riferimento |
  |---|---|---|
  | Salita del guadagno d'aria | 20–50 ms | Glasberg e Moore circa 22 ms; AGC Aphex circa 20 ms |
  | Discesa all'inizio di una sibilante | 1–5 ms, con il lookahead esistente | Packard ignora transienti < 2 ms |
  | Eccesso di armoniche sugli attacchi (opzione) | circa 27–50 ms | Aphex circa 27 ms calcolato; Packard circa 50 ms |
  | Inviluppo di deficit e brillantezza | 1–3 s | sonorità a lungo termine, rilascio circa 2 s |
  | Finestra del pavimento di rumore | ordine 1–2 s, da calibrare | parametri di Martin non letti |

### Gaps
- Non esistono misure pubbliche dell'aumento di rumore o di sibilanti per nessun enhancer commerciale; ci sono solo le nostre (dato del brief).
- Nessuna fonte quantifica la quota ottimale tra EQ e armoniche.
- Non ho letto i parametri di Martin 2001 né il testo di Garcia 2002.
- Come Clarity tratta il rumore non è documentato.
- Il rischio che un'alzata a 5–8 kHz faccia "friggere" le transizioni vocale→sibilante è dedotto, non misurato da fonti.

## Q4. Che cosa dice la letteratura (AES, DAFx, ICASSP, JASA) su enhancement delle alte, estensione di banda usata come enhancer e preferenze d'ascolto?

### Takeaway
La letteratura tratta l'"enhancement" delle alte quasi solo come estensione di banda (BWE):
- generazione non lineare di un'ottava in più per i codec (Larsen e Aarts, Philips);
- SBR con controllo del pavimento di rumore (Coding Technologies);
- di recente, BWE neurale (BEHM-GAN, BABE, AudioSR, modello armoniche più rumore), valutata con test MUSHRA, ma pesante e non in tempo reale.

Sulle preferenze: Moore e Tan mostrano che la banda fino a circa 16,8 kHz conta per la musica e fino a circa 10,9 kHz per il parlato; Monson mostra soglie di 5 e di 8–10 dB. Non ho trovato nessuno studio d'ascolto pubblicato sui processori d'aria da studio (Fresh Air, Clarity, Exciter, Vitalizer).

### Cited Findings
- [PAPER] Larsen, Aarts e Danessis, "Efficient High-frequency Bandwidth Extension of Music and Speech", AES 112th Convention (2002), paper 5627, Philips Research e University of Salford. Aggiunge un'ottava in cima allo spettro con una non linearità, per musica e parlato; il punto di partenza sono i codec, che a compressione alta perdono le alte (abstract). — [AES E-Library 11432](https://www.aes.org/e-lib/browse.cfm?elib=11432)
- [PAPER] Aarts, Larsen e Ouweltjes, "A Unified Approach to Low- and High-frequency Bandwidth Extension", AES 115th (2003) (solo abstract). — [AES E-Library 12344](https://www.aes.org/e-lib/browse.cfm?elib=12344)
- [PAPER] Larsen e Aarts, *Audio Bandwidth Extension* (Wiley 2004). Contiene i capitoli sulla BWE delle alte (dispositivi non lineari, filtraggio, SBR) e una rassegna dei brevetti (nota precedente; capitoli non letti). — [Book homepage](https://www.sps.tue.nl/rmaarts/BWE_Book/bwebook.html)
- [PAPER] AES E-Library 15140: estensione di banda cieca per audio a banda limitata, con le alte generate per distorsione (waveshaping) della banda media, più un test d'ascolto (riassunto di ricerca; titolo, autori e risultati non visti). — [AES E-Library 15140](https://www.aes.org/e-lib/browse.cfm?elib=15140)
- [PAPER] Moliner e Välimäki, BEHM-GAN (2022): GAN per estendere la banda di musica storica, con un test d'ascolto cieco formale (13 ascoltatori secondo l'estratto). — [arXiv 2204.06478](https://arxiv.org/pdf/2204.06478)
- [PAPER] Moliner, Elvander e Välimäki, BABE (2023): BWE cieca zero-shot a diffusione. Il MUSHRA ha due sessioni da 4 estratti di 8,35 s (MAESTRO). BABE supera di molto BEHM-GAN con taglio a 3 kHz; con taglio a 1 kHz non ci sono differenze forti e significative rispetto ad AERO. — [arXiv 2306.01433](https://arxiv.org/abs/2306.01433v1)
- [PAPER] Liu, Chen, Tian, Wang e Plumbley, "AudioSR: Versatile Audio Super-resolution at Scale" (ICASSP 2024, pp. 1076–1080):
  - diffusione latente su mel-spettrogrammi più un vocoder;
  - porta ingressi con banda tra 2 e 16 kHz a 24 kHz di banda, a 48 kHz di campionamento;
  - una post-elaborazione per sostituzione conserva la banda bassa originale;
  - secondo il repository, il risultato dipende molto dal tipo di taglio dell'ingresso. — [arXiv 2309.07314](https://arxiv.org/abs/2309.07314v1); [codice](https://github.com/haoheliu/versatile_audio_super_resolution)
- [PAPER] "Efficient bandwidth extension of musical signals using a differentiable harmonic plus noise model": un MUSHRA con 42 soggetti trova le alte del modello monofonico percettivamente migliori (riassunto di ricerca; autori non visti). — [arXiv 2311.07363](https://arxiv.org/pdf/2311.07363)
- [PAPER] Pestana, Ma, Reiss, Barbosa e Black, AES 135 (2013): gli spettri a lungo termine delle registrazioni commerciali tendono a una curva bersaglio coerente, nata dalla pratica dell'industria e simile agli spettri acustici naturali di un ensemble (abstract; i numeri sulle alte non sono stati letti). — [AES E-Library 17010](https://www.aes.org/e-lib/browse.cfm?elib=17010)
- [PAPER] Tan, Moore e Zacharov (JAES 2003): il clipping duro abbassa molto la qualità percepita, quello morbido poco (nota precedente). — [AES E-Library 12197](https://www.aes.org/e-lib/browse.cfm?elib=12197)
- [PAPER] Kahles, Esqueda e Välimäki (JAES 2019): guida ai filtri di sovracampionamento per le non linearità; il confine di udibilità dell'aliasing è circa −10 dB di ANMR; 2× o 4× possono bastare per curve morbide (nota precedente). Per l'antialiasing ADAA vedi Parker et al. (DAFx-16) e Bilbao et al. (2017), sempre nella nota precedente. — [Kahles et al. 2019, PDF](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- [PAPER] SocialEQ (Cartwright e Pardo, ISMIR 2013) impara una curva a 40 bande per ogni descrittore: 324 parole in 731 sessioni. La stessa parola significa cose diverse per persone diverse (riassunto di ricerca; nessuna curva "airy" trovata). — [ISMIR 2013](https://archives.ismir.net/ismir2013/paper/000173.pdf)
- [PAPER] Monson 2011 e 2014, Moore e Tan 2003: vedi Q2 (dati recuperati da PubMed). — [DOI 10.1121/1.4829525](https://doi.org/10.1121/1.4829525); [DOI 10.1121/1.1577552](https://doi.org/10.1121/1.1577552)

### Inferences
- [INFERENCE] Per un plug-in in tempo reale a latenza minima, la BWE neurale (AudioSR, BABE) è un riferimento di qualità, non una strada praticabile. La strada praticabile resta la generazione non lineare (Larsen e Aarts), più la sagomatura sull'inviluppo spettrale e il controllo del pavimento di rumore (SBR).
- [INFERENCE] La validazione dovrebbe unire il MUSHRA usato dalla letteratura BWE alle nostre metriche "per dB di alzata" (rumore, 2–5 kHz, sibilanti), sempre a sonorità pareggiata.

### Gaps
- Nessun test d'ascolto pubblicato e revisionato su processori d'aria da studio.
- Non ho trovato lavori ICASSP o DAFx sull'esaltazione di alte già presenti, cioè non BWE.
- I testi completi degli articoli AES (a pagamento) non sono stati letti.

## Q5. Quali brevetti coprono l'enhancement dinamico delle alte e gli exciter, e come restare distinti?

### Takeaway
Quasi tutti i brevetti fondativi risultano scaduti: Aphex '253 e '488, BBE '258 e '752, Waves MaxxBass '373, Arboretum '388, SBR EP '374, Packard '702. Tra quelli trovati, l'unico attivo e rilevante è US 8,290,169 B1 (Aphex, oggi Freedman Electronics; "time shifted harmonics generator"; fine adattata presunta 2031-03-09). Per restare distinti: non ritardare il diretto e il ramo passa-alto in modo che le armoniche generate arrivino prima di loro. Gli stati sono quelli presunti da Google Patents; queste note non sono un parere legale.

### Cited Findings

| Brevetto | Titolare (inventore) | Date | Stato secondo Google | Sostanza |
|---|---|---|---|---|
| US 4,150,253 | Aphex (Knoppel) | priorità 1976, concesso 1979 | scaduto | passa-alto, poi generatore di armoniche, sommato al 20–70 % |
| US 5,424,488 | Aphex (Werrbach) | dep. 1993-06-07, conc. 1995-06-13 | scaduto (2013) | armoniche alte all'attacco, poi in calo, con costante RC |
| US 8,290,169 B1 | Aphex, ora Freedman (Caesar) | priorità 2009-12-09, conc. 2012-10-16 | **attivo, fine adattata 2031-03-09** | armoniche che precedono i rami ritardati |
| US 4,638,258 | Barcus-Berry/BBE (Crooks) | date non lette | presunto scaduto | passa-alto e anticipo di fase delle alte |
| US 5,510,752 | BBE (Gagon) | dep. 1995-01-24, conc. 1996-04-23 | scaduto (2015) | taglio delle alte che scende con il livello, contro il soffio |
| US 5,930,373 | K S Waves (Shashoua, Glotter) | dep. 1997-04-04, conc. 1999-07-27 | scaduto (2017) | armoniche residue e sonorità adattata (MaxxBass) |
| US 6,606,388 B1 | Arboretum (Townsend, Lindahl) | dep. 2000-02-17, conc. 2003-08-12 | scaduto (2020) | limitatore, sovracampionamento, distorsione, expander |
| US 7,248,702 B2 | Packard (privato) | dep. 2003-01-06, conc. 2007-07-24 | scaduto (fine adattata 2024-07-21) | filtro radice quadrata, AVC e AVC inverso, limite a circa 8 kHz |
| EP 1 157 374 B1 | Coding Technologies, ora Dolby Intl. | priorità 1999-01-27, conc. 2004-09-15 | scaduto (2020) | pavimento di rumore da picchi e valli; limite ai guadagni |

- [PATENT] US 8,290,169 B1 "Time shifted harmonics generator" (Marvin W. Caesar; titolare originale Aphex LLC, attuale Freedman Electronics):
  - Rivendicazioni 1, 12 e 17: il segnale si divide; un ramo passa da un passa-alto, poi una parte filtrata viene ritardata e l'altra passa da un generatore di armoniche; anche il ramo non filtrato viene ritardato; tutto si somma in modo che le armoniche precedano i segnali ritardati, riducendo il mascheramento da parte delle frequenze più basse.
  - Parametri: ritardi da 20 µs a 3 ms; attenuazione del ramo armonico da 0 a 20 dB; armoniche anche dipendenti dall'ampiezza o dai transienti; uso multibanda possibile. — [Google Patents US8290169B1](https://patents.google.com/patent/US8290169B1/en)
- [PATENT] Gli altri brevetti della tabella sono descritti in Q1 e Q3. — [US4150253A](https://patents.google.com/patent/US4150253A); [US5424488A](https://patents.google.com/patent/US5424488A/en); [US4638258A](https://patents.google.com/patent/US4638258A/en); [US5510752A](https://patents.google.com/patent/US5510752A/en); [US5930373A](https://patents.google.com/patent/US5930373A/en); [US6606388B1](https://patents.google.com/patent/US6606388B1/en); [US7248702B2](https://patents.google.com/patent/US7248702B2/en); [EP1157374B1](https://patents.google.com/patent/EP1157374B1/en)
- [PATENT] Altri brevetti vicini, visti solo in estratto (riassunto di ricerca; stato non verificato):
  - US 5,736,897 (BBE, Gagon): preamplificatore a variabili di stato con sfasamento delle alte fino a 360°.
  - US 2006/0089836 A1: compensazione adattiva dell'inclinazione spettrale prima dell'equalizzazione.
  - WO 2012/097016 A1: alzata delle alte in cuffia quando sale il rumore ambientale.
  - US 9,503,813 B2: sagomatura dinamica del rumore residuo con un pavimento di attenuazione per il soffio in alto. — [US5736897A](https://patents.google.com/patent/US5736897A/en); [US20060089836](https://patents.google.com/patent/US20060089836); [WO2012097016A1](https://patents.google.com/patent/WO2012097016A1/en); [US9503813B2](https://patents.google.com/patent/US9503813B2/en)

### Inferences
- [INFERENCE] Disegno distinto da US 8,290,169: tutti i rami (diretto, EQ dinamico, armoniche) restano allineati nel tempo, con la latenza compensata al campione. Nessun ritardo deliberato del diretto o del passa-alto rispetto alle armoniche. Tutte le rivendicazioni indipendenti lette (1, 12, 17) richiedono invece quel ritardo.
- [INFERENCE] Idee utilizzabili perché i brevetti risultano scaduti:
  - passa-alto, poi waveshaper, poi somma (Aphex '253);
  - armoniche più forti sugli attacchi (Aphex '488);
  - riduzione della banda ai bassi livelli (BBE '752);
  - compressione, distorsione sovracampionata, espansione (Arboretum '388);
  - AVC e AVC inverso più limite a 8 kHz (Packard '702), salvo la continuazione da verificare;
  - pavimento di rumore da picchi e valli e limite dei guadagni (EP '374);
  - armoniche con sonorità adattata (Waves '373).
- [INFERENCE] Prima di una release da controllare: lo stato della continuazione US 7,957,539 B2 (Packard), dei membri di famiglia di EP '374 (EP1408484B1, EP1914729A1, HK1082093B) e di US 2016/0133273 A1.

### Gaps
- Brevetti SPL sul Vitalizer: nessun numero trovato.
- Brevetti Slate/Kilohearts (Fresh Air) e iZotope (Clarity): nessuno trovato con ricerche generiche; non ho fatto ricerche mirate per titolare.
- Nessun brevetto trovato che combini un blocco sulle sibilanti con un exciter. Una ricerca non prova l'assenza.

## Q6. Quale progetto concreto ne deriva per dare più gamma a SPECTRAIR v0.5 senza cambiare le sessioni esistenti?

### Takeaway
La causa più probabile dei due difetti misurati è nella forma e nelle regole attuali, non nel motore spettrale:
1. **La campana di Mid Air** (5 kHz, σ 0,7 ottava) dà a 2–5 kHz in media più del doppio del guadagno che dà a 8–16 kHz (0,62 contro 0,28 in log-frequenza).
2. **High Air** (8→14 kHz) è quasi nullo proprio a 8–11 kHz, dove sta l'energia della banda misurata.
3. **Fattori di sicurezza moltiplicati tra loro** (livello, presenza, brillantezza fino al 20 %, sibilanti) si sommano fino a lasciare circa un ottavo del tetto.

La soluzione proposta ha cinque parti:
- un nuovo motore d'aria, accanto a quello v0.4 che resta identico;
- una curva spostata sopra 6–7 kHz;
- una legge a deficit su frame vocalici, con i fattori combinati per minimo invece che per prodotto;
- una soglia di rumore e un'alzata pesata sui picchi;
- armoniche alimentate solo dalle parziali vocaliche, con passa-alto dopo il generatore e rami allineati.

Obiettivo: almeno +6 dB sulle vocali (sopra la soglia di Monson), con al massimo 0,1 dB di aumento a 2–5 kHz per dB di alzata.

### Cited Findings
- [PAPER] Soglie differenziali dell'energia alta: circa 5 dB nell'ottava di 8 kHz, 8–10 dB in quella di 16 kHz (dati recuperati da PubMed). — [DOI](https://doi.org/10.1121/1.4829525)
- [PAPER] Le inclinazioni larghe nuocciono alla naturalezza più di quelle in sottobanda, e il parlato dipende soprattutto dai medi (dati recuperati da PubMed). — [DOI](https://doi.org/10.1121/1.1577552)
- [FORUM] Clarity agisce sopra 300 Hz verso un bersaglio rosa, con Tilt dal marrone al bianco. — [Sound On Sound](https://www.soundonsound.com/reviews/izotope-ozone-11-advanced)
- [PATENT] Packard limita a circa 8 kHz l'ingresso del generatore contro il soffio. — [US7248702B2](https://patents.google.com/patent/US7248702B2/en)
- [PATENT] EP '374: pavimento di rumore da picchi e valli e limite dei guadagni rispetto alla media. — [EP1157374B1](https://patents.google.com/patent/EP1157374B1/en)
- [PATENT] Aphex '169: da evitare il ritardo che fa precedere le armoniche. — [US8290169B1](https://patents.google.com/patent/US8290169B1/en)
- [PAPER] ADAA e sovracampionamento 2× come antialiasing del generatore (nota precedente). — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf); [CCRMA ADAA notebook](https://ccrma.stanford.edu/~jatin/Notebooks/adaa.html)

### Inferences
1. **[INFERENCE] Compatibilità totale con le sessioni esistenti.**
   - Aggiungere un parametro enumerato nuovo, ad esempio "Air Engine" = Classic (v0.4) / Open (v0.5), con un ID nuovo. Una sessione salvata senza quel parametro si carica come Classic.
   - Aggiungere "Air Range" (moltiplicatore del tetto, ad esempio 1,0–2,0) e "Air Tilt" (bersaglio, ad esempio da −6 a +6 dB), attivi solo in Open.
   - Non cambiare mai l'intervallo o la mappatura normalizzata dei parametri esistenti, perché un tetto massimo portato da 12 a 18 dB sposterebbe l'automazione salvata.
   - Il default delle istanze nuove (Classic oppure Open) è una scelta di prodotto.
   - Test d'accettazione: in Classic l'uscita resta identica a v0.4.0 su tutto il corpus (bit-exact, o una differenza nulla sotto −120 dBFS).
2. **[INFERENCE] Diagnosi numerica della curva v0.4.** Calcolo: peso in dB per ogni dB di manopola, campana in log-frequenza.

   | kHz | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 10 | 12 | 16 |
   |---|---|---|---|---|---|---|---|---|---|---|
   | Mid Air v0.4 (5 kHz, σ 0,7 ott) | 0,17 | 0,57 | 0,90 | 1,00 | 0,93 | 0,79 | 0,63 | 0,36 | 0,20 | 0,06 |
   | High Air v0.4 (smoothstep log 8→14) | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0,35 | 0,81 | 1,00 |

   - Medie in log-frequenza: Mid Air vale 0,62 su 2–5 kHz e 0,28 su 8–16 kHz (rapporto 2,25); High Air vale 0 e 0,60.
   - Pesando con un'energia che cade di −12 dB/ottava (ipotesi), Mid Air vale circa 0,38 su 2–5 kHz e 0,40 su 8–16 kHz; High Air vale 0,33 su 8–16 kHz (valori verificati con uno script numerico).
   - Risultato: per ogni dB misurato a 8–16 kHz, l'EQ da solo alza 2–5 kHz di circa 0,95 dB (solo Mid Air) o di circa 0,5 dB (Mid uguale a High). È coerente con il +0,57 misurato (dato del brief): la campana di Mid Air basta a spiegarlo, senza invocare armoniche o intermodulazione.
   - Le stime sono approssimate: guadagni piccoli, variazione di banda come media pesata dei dB, pendenza del corpus ipotetica.
3. **[INFERENCE] Curve proposte per Open.**
   - Mid Air: campana asimmetrica centrata a 7 kHz, con σ 0,35 ottava sotto il centro e σ 0,9 sopra.
   - High Air: smoothstep in log-frequenza da 7 a 11 kHz, poi plateau fino a circa 20 kHz. Si può aggiungere un dolce calo sopra 18 kHz per non sollevare il soffio estremo; è un'opzione da ascoltare.

   | kHz | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 12 | 16 |
   |---|---|---|---|---|---|---|---|---|---|---|---|
   | Mid Air Open | 0,00 | 0,00 | 0,07 | 0,38 | 0,82 | 1,00 | 0,98 | 0,92 | 0,85 | 0,69 | 0,42 |
   | High Air Open | 0 | 0 | 0 | 0 | 0 | 0 | 0,21 | 0,58 | 0,89 | 1,00 | 1,00 |

   - Medie in log-frequenza: Mid Air Open vale 0,055 su 2–5 kHz e 0,73 su 8–16 kHz; High Air Open vale 0 e 0,85.
   - Pesate con −12 dB/ottava: Mid Air vale circa 0,01 su 2–5 kHz e 0,85 su 8–16 kHz; High Air vale 0,68 su 8–16 kHz.
   - Il contributo dell'EQ a 2–5 kHz scende così da circa 0,5–0,95 a circa 0,01 dB per dB. Quello che resta a 2–5 kHz verrebbe dalla dispersione della STFT, dalla modulazione dei guadagni e dall'intermodulazione del generatore, da misurare a parte.
   - Prezzo da pagare: più guadagno a 5–8 kHz, dove stanno anche le sibilanti. Le alzate restano quindi solo sui frame vocalici; vanno controllati il de-ess sulle vocali (oggi −0,33 dB contro −0,17 di Pro-DS, dato del brief) e le transizioni.
   - Variante: Mid Air Open resta un controllo di "presenza alta" separato, come in Clarity, dove regioni e Tilt sono separati dalla quantità. In alternativa, nell'interfaccia lo si chiama diversamente.
4. **[INFERENCE] Legge di gamma: deficit invece di brillantezza assoluta, e minimo invece di prodotto.**
   - Sui frame vocalici, non sibilanti e sopra il pavimento, misurare R_v = L(8–16 kHz) − L(1–4 kHz), con un inviluppo di 1–3 s.
   - Bersaglio T = T0 + Air Tilt, con T0 calibrato su voci di riferimento "ariose".
   - Deficit D = T − R_v. Tetto efficace = clamp(k·D, 0, Ceiling·Range), con k circa 0,5–1.
   - Una protezione dolce resta solo quando le vocali superano già il bersaglio: 1 − 0,5·S(R_v − T; 0, 6 dB).
   - I fattori livello, rumore, sibilanti e brillantezza si combinano con il minimo, o con la media geometrica, non con il prodotto. Esempio di compounding: 0,2 × 0,7 × 0,9 ≈ 0,13, cioè circa +1,5 dB su un tetto di 12 dB; è un'ipotesi, perché non so a quale tetto è stato misurato il +1,5.
   - Legge di livello relativa: alzata piena quando la banda alta sta sotto la propria mediana recente; scende al 50 % a +10 dB sopra la mediana (spirito Dolby A, ma con la soglia relativa alla sorgente invece che in dBFS assoluti). Così le vocali restano alzate e i picchi meno.
   - Range: con Range 2,0 e tetto 12 dB il massimo arriva a 24 dB. Un massimo efficace di circa 18 dB basta per raggiungere Fresh Air; il default resta 6 dB, come oggi.
5. **[INFERENCE] Rumore.**
   - w_snr = smoothstep(SNR; 3, 12 dB) per banda ERB, con il pavimento stimato da minimum statistics o dalla differenza picchi/valli.
   - Picchi alzati al 100 %, valli al massimo al 50 % (in dB); ogni bin al massimo a "media della banda + 3 dB".
   - Obiettivo di banco: rumore al massimo +0,6 dB per dB di alzata (oggi +0,8; concorrenti +1,03…+1,55, dato del brief).
6. **[INFERENCE] Sibilanti e tempi.**
   - Il blocco attuale sui frame sibilanti resta.
   - Il guadagno d'aria sale in 20–50 ms e scende in 1–5 ms all'inizio di una sibilante, usando il lookahead esistente, senza latenza nuova. Dopo la fine della sibilante si tiene il guadagno basso per 20–40 ms, per non alzare la coda soffiata; è un valore da calibrare.
7. **[INFERENCE] Armoniche in Open.**
   - Sorgente del generatore: la banda 2,5–8 kHz, solo sui frame sonori.
   - Normalizzazione AVC, poi waveshaper polinomiale di 2° e 3° ordine (il rapporto pari/dispari è un parametro da decidere con test d'ascolto), poi ripristino del livello, il tutto condizionato da w_snr.
   - ADAA di primo ordine più sovracampionamento 2×; passa-alto sul bagnato a 7–8 kHz (almeno 24 dB/ottava, oppure una maschera spettrale).
   - Bagnato limitato all'inviluppo estrapolato con la pendenza misurata delle vocali, analogo dell'adattamento di sonorità di MaxxBass.
   - Quota: circa il 25–35 % dell'alzata quando l'energia alta c'è; fino al 100 % sopra un taglio di banda rilevato.
   - Rami allineati, senza precedenza delle armoniche (US 8,290,169).
8. **[INFERENCE] Interazione con la soppressione delle risonanze.** Il rilevatore delle risonanze deve vedere il segnale prima dell'aria, oppure escludere il guadagno d'aria dalla sua analisi. Altrimenti l'aria alzata viene letta come asprezza e tagliata, e i due processi si combattono. Clarity fa entrambe le cose in un solo processo a bersaglio.
9. **[INFERENCE] Bersagli di banco per v0.5**, sugli stessi 22 file e sulle stesse metriche del confronto v0.4. In Open, al massimo:

   | Metrica | Bersaglio |
   |---|---|
   | Alzata sulle vocali, 8–16 kHz | almeno +6 dB (meglio da +8 a +10) |
   | Aumento a 2–5 kHz | al massimo 0,1 dB per dB di alzata |
   | Aumento del rumore | al massimo 0,6 dB per dB |
   | Aumento della banda sibilante | al massimo 0,2 dB per dB |
   | True peak | al massimo +0,5 dB |
   | Classic | identico a v0.4.0 |

   In più, un MUSHRA a sonorità pareggiata contro Clarity, Fresh Air ed Exciter.

### Gaps
- Tutti i numeri di Q6 sono proposte da calibrare. Non ho letto il codice di SPECTRAIR: come sono misurati brillantezza, presenza e livello, a quale tetto è stato misurato il +1,5 dB e come la STFT disperde energia sono da verificare nel sorgente.
- La pendenza delle vocali a 8–16 kHz e a 2–5 kHz va misurata sui 22 file: le stime pesate usano −12 dB/ottava come ipotesi.
- Non sono provate da fonti né la sicurezza delle alzate a 5–8 kHz sulle transizioni vocale→sibilante, né la scelta tra minimo e media geometrica: servono test d'ascolto.
- Il comportamento interno di Fresh Air e Clarity resta sconosciuto. L'ipotesi "compressore verso l'alto a due bande" per Fresh Air va verificata con il protocollo a scatola nera della nota precedente: sweep a livelli scalati, toni singoli e burst.

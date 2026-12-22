# Uso e confronto equo dei concorrenti installati (soothe2, spiff, Pro-Q 4, Pro-DS, Ozone 12 Stabilizer e Clarity, smart:EQ 4, Fresh Air, Neutron 5) per la gara cieca di ZYGOTE SPECTRAIR, stato al 2026-12-22

Etichette: [OFFICIAL] sito, changelog o comunicato del produttore; [MANUAL] manuale o help ufficiale; [REVIEW] recensione o stampa di settore; [FORUM] forum, blog, utente; [PAPER] articolo scientifico; [STANDARD] norma ITU o documentazione SDK; [LEGAL] contratto o testo normativo; [INFERENCE] deduzione mia. [LOCALE] indica un'osservazione fatta su questo PC (metadati dei file, senza URL). "(nota precedente)" indica un fatto ripreso, con la sua fonte, da una nota di ricerca già presente nel progetto (`Risonanze spettrali e aria armonica/oeksound_soothe.md` o `competitors_extended.md`) e non riscaricato in questo passaggio. Le citazioni sono brevi frammenti in lingua originale; il resto è parafrasi.

## Q1. Come pilotare ogni concorrente da un host VST3 headless: controlli, range e default, controllo di "quantità", dipendenza dal livello, impostazioni consigliate, latenza, fasi di apprendimento

### Takeaway
Nessun produttore pubblica una tabella completa di parametri con range e default. L'unica fonte affidabile per nomi, unità, numero di passi e default è l'elenco `ParameterInfo` che ogni VST3 espone all'host: va estratto e archiviato per ogni plug-in e versione. Le fasi "intelligenti" (learn di smart:EQ 4, scelta del target in Stabilizer e Sculptor, EQ Match di Pro-Q 4) si fanno una volta in un host con GUI, si congelano nello stato del plug-in (`.vstpreset` o raw state) e si ricaricano headless, verificando con un null test che lo stato sia stato davvero ripristinato. Tre installazioni sono più vecchie dell'ultima versione (soothe2 1.1.2 contro 1.3.3, spiff 1.3.0 contro 1.4.4, smart:EQ 4 1.1.0 contro 1.2.0). Per soothe2 e spiff le correzioni successive riguardano proprio l'audio e la latenza riportata, quindi toccano direttamente l'equità della gara.

### Cited Findings

#### Versioni installate su questo PC e versioni correnti
- [LOCALE] Versioni lette dai metadati FileVersion/ProductVersion dei file in `C:\Program Files\Common Files\VST3`: soothe2 1.1.2 (`oeksound\soothe2_x64.vst3`), spiff 1.3.0, FabFilter Pro-Q 4 4.11 (file 4.1.1.12), Pro-DS 1.31 (file 1.3.1.34), Ozone 12 12.0.2.1331 (shell e moduli separati Stabilizer, Clarity, Exciter, Match EQ, Spectral Shaper, Dynamic EQ, Master Rebalance e altri), Neutron 5 5.1.0.1254 (shell e moduli separati Sculptor, Unmask, Exciter, Transient Shaper e altri), smart:EQ 4 1.1.0 (`Sonible\smartEQ4.vst3`), Fresh Air ProductVersion 1.1.7 (FileVersion 0.0.0). Sono presenti anche Pro-Q, Pro-Q 2 e Pro-Q 3, Accentize SpectralBalance 1.1.7, IK Master Match X 6.3.0 e RX 12 Spectral De-noise, fuori dall'elenco della gara.
- [OFFICIAL] soothe2: l'ultima versione è la 1.3.3 (15 maggio 2025). Dopo la 1.1.2 installata sono uscite queste correzioni rilevanti per il test: 1.1.3 (2 marzo 2021) corregge una distorsione di basso livello con riduzioni forti a frequenze molto basse e con trim diverso da zero, e un difetto nel batch processing con RX; 1.2.2 corregge un glitch nel render di regioni in Reaper e aggiunge il blocco dei parametri di qualità e del delta al cambio di preset; 1.3.2 elimina i glitch audio quando si usa il bypass della DAW. Nessuna voce parla di latenza. — [oeksound changelog soothe2](https://oeksound.com/changelog/soothe2)
- [OFFICIAL] spiff: l'ultima versione è la 1.4.4 (15 maggio 2025). La 1.3.3 (8 novembre 2021) corregge la latenza riportata alla DAW all'apertura della sessione e i bounce di Reaper con tracce a più regioni; la 1.4.3 corregge un breve fade-in quando audio ed elaborazione partono insieme. Dalla 1.1.0 il preset di default di fabbrica imposta boost mode e minimum phase. — [oeksound changelog spiff](https://oeksound.com/changelog/spiff)
- [OFFICIAL] smart:EQ 4: l'ultima versione è la 1.2.0 (28 ottobre 2026: attivazione iLok per macchina e rete, stabilità); la 1.1.1 (11 settembre 2025) avvisa se esiste già un gruppo con lo stesso nome. — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- [OFFICIAL] Il prodotto di punta attuale di oeksound è soothe3 (uscito il 19 maggio 2026, versione 1.0.3); soothe2 è la generazione precedente (nota precedente). — [oeksound changelog soothe3](https://oeksound.com/changelog/soothe3)

#### Meccanica comune dell'host headless
- [STANDARD] Ogni parametro VST3 dichiara `id`, `title`, `shortTitle`, `units`, `stepCount` (0 = continuo, 1 = interruttore), `defaultNormalizedValue` in [0,1], `unitId` e dei flag: `kCanAutomate`, `kIsReadOnly` (non modificabile dall'esterno), `kIsHidden` (da non mostrare né modificare dall'esterno), `kIsList`, `kIsProgramChange`, `kIsBypass` (al massimo uno, gestito dal plug-in). — [VST3 SDK, ParameterInfo](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/structSteinberg_1_1Vst_1_1ParameterInfo.html)
- [OFFICIAL] In Spotify pedalboard i parametri di un VST3 diventano attributi Python. Range e unità sono stimati all'istanziazione e la documentazione avverte che la stima può essere sbagliata; `raw_value` è sempre in [0,1] e va diretto al plug-in. — [pedalboard reference](https://spotify.github.io/pedalboard/reference/pedalboard.html)
- [OFFICIAL] pedalboard espone lo stato completo in due forme: `raw_state` (per i VST3 di solito XML con un'intestazione di 8 byte e un byte nullo finale) e `preset_data` (byte in formato `.vstpreset`). `load_preset()` carica file `.vstpreset`. Dati non validi possono far crashare l'intero processo Python. `show_editor()` apre la GUI nativa, gira sul thread principale e blocca finché la finestra non si chiude. — [pedalboard reference](https://spotify.github.io/pedalboard/reference/pedalboard.html)
- [OFFICIAL] pedalboard compensa automaticamente la latenza riportata, ma la documentazione avverte che non tutti i plug-in la riportano correttamente. L'uscita può essere più corta dell'ingresso: il resto si recupera richiamando `process` con `reset=False`. Alcuni plug-in sbagliano o crashano se chiamati da thread in background; `initialization_timeout` vale 10 s perché certi plug-in caricano risorse in modo asincrono. — [pedalboard reference](https://spotify.github.io/pedalboard/reference/pedalboard.html)
- [MANUAL] soothe2 ha impostazioni di qualità separate per il render offline: di default "same as real-time", con un'opzione per copiarle a tutte le istanze. Ha anche un trim d'ingresso nascosto, raggiungibile solo via automazione e salvato nei preset (nota precedente). — [manuale soothe2 (PDF)](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [REVIEW] Ozone 12 Advanced rende disponibile ogni modulo come plug-in separato; Standard non lo fa. — [Sound On Sound, Ozone 12 Advanced, dicembre 2025](https://www.soundonsound.com/reviews/izotope-ozone-12-advanced)

#### oeksound soothe2 (installato 1.1.2)
- [MANUAL] Modalità: soft è il default, più autonoma e trasparente, preserva meglio i transienti, è meno dipendente dal livello ed evita mosse drastiche. Hard è più attiva e potente, ma più facile da esagerare. Lo stesso valore di depth non si comporta allo stesso modo nelle due modalità; mode, depth, sharpness e selectivity sono fortemente interdipendenti (nota precedente). — [manuale soothe2 (PDF)](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [MANUAL] depth è il controllo di quantità: è la sensibilità o il drive del processo e va regolata sul livello d'ingresso anche quando si parte da un preset. È mostrata in dB da −18 a +18, ma è un valore di riferimento, non la riduzione assoluta; al massimo produce notch fino a 60 dB. Il manuale suggerisce di spingerla e poi dosare con mix (nota precedente). — [manuale soothe2 (PDF)](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [MANUAL] sharpness (0–10) regola la larghezza (Q) dei tagli; valori troppo alti lasciano un residuo di rumore. selectivity (0–10): 10 tratta solo le risonanze più evidenti, 0 fa un bilanciamento generale. attack e release sono costanti di riferimento che dipendono dalla frequenza, senza valori in ms (nota precedente). — [manuale soothe2 (PDF)](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [MANUAL] Curva di sensibilità: low cut e high cut più quattro bande (peaking, shelf, band reject, tilt), con freq, sens, Q, balance e band listen; la stima in dB mostrata non è una riduzione accurata. Stereo L/R o M/S con link e balance; sidechain esterno, con l'allineamento temporale a carico della DAW. Qualità: spectral oversample (indispensabile alle basse, costoso in CPU) e resolution eco/high/ultra (eco circa dimezza la CPU, con più artefatti). Uscita: mix 0–100 %, trim solo sul segnale processato, delta, soft bypass (nota precedente). — [manuale web soothe2](https://www.oeksound.com/manuals/soothe2); [manuale soothe2 (PDF)](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [REVIEW] I filtri di taglio hanno pendenze di 6, 12, 24 e 48 dB (nota precedente). — [MusicRadar, soothe2](https://www.musicradar.com/reviews/oeksound-soothe2)
- [MANUAL] Impostazioni consigliate: per il de-essing selectivity bassa per esse larghe e rumorose, più alta per esse fischianti; hard mode con sharpness moderata e selectivity bassa aiuta sulle sibilanti; per un livellamento dolce attack e release lenti, sharpness e selectivity basse (nota precedente). — [manuale soothe2 (PDF)](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [MANUAL] Il manuale non dà default numerici per depth, sharpness, selectivity, attack, release, Q o sens (nota precedente). — [manuale web soothe2](https://www.oeksound.com/manuals/soothe2)
- [REVIEW] Latenza: circa 45 ms, la metà di soothe v1 (nota precedente). — [Sound On Sound, soothe2](https://www.soundonsound.com/reviews/oeksound-soothe-2). [FORUM] Un utente riporta 2048 campioni costanti a 48 kHz con qualunque impostazione, anche in bypass; dato non verificato, visto solo nello snippet di ricerca (nota precedente). — [Gearspace](https://gearspace.com/threads/make-soothe2-attack-faster.1433670/)
- [INFERENCE] Nel manuale, per come è riassunto nella nota precedente, non compare alcuna fase di apprendimento: soothe2 reagisce di continuo al segnale secondo depth e curva. — [manuale web soothe2](https://www.oeksound.com/manuals/soothe2)

#### oeksound spiff (installato 1.3.0)
- [MANUAL] Mode Cut o Boost: taglia o enfatizza solo dove ci sono transienti. Depth è il controllo di quantità. Il manuale dichiara spiff indipendente dal livello d'ingresso, quindi utilizzabile in qualunque punto della catena. — [manuale spiff](https://oeksound.com/manuals/spiff)
- [MANUAL] Sensitivity (quanti transienti vengono rilevati), Sharpness (Q dei tagli: bassa per materiale percussivo, alta per materiale armonico come il pianoforte), Decay (0 = solo l'attacco; sotto 5 suona più naturale), Decay lf/hf (bilancia il decay tra basse e alte). Curva a cinque bande più lo cut e hi cut, che pesa il rilevamento come un EQ sul sidechain, con band listen sul delta di banda. Stereo L/R o M/S, link e balance. Mix, Trim solo sul wet, Delta, soft Bypass (non risparmia CPU). — [manuale spiff](https://oeksound.com/manuals/spiff)
- [MANUAL] Advanced: Oversample e Resolution (entrambi possono pesare molto sulla CPU), Window short/medium/long (short: poco ringing, adatto ai click, debole sulle basse; long: più ringing ma più morbido, per pianoforte e polifonia), Phase linear (precisa, ma con possibile pre-ring sulle basse) o minimum (niente pre-ring, più naturale nei boost, meno precisa, più CPU). — [manuale spiff](https://oeksound.com/manuals/spiff)
- [MANUAL] Il manuale non pubblica range, default né latenza. Uso consigliato: spiff nasce per i click di bocca sulle voci; in cut va messo come ultimo insert, in boost prima di compressori e saturatori; per rimuovere i click si consiglia la finestra short. — [manuale spiff](https://oeksound.com/manuals/spiff)

#### FabFilter Pro-Q 4 in modalità dinamica e spettrale (installato 4.11)
- [MANUAL] Dynamic range: è l'anello attorno al Gain, da −30 a +30 dB (valori negativi = compressione, positivi = espansione), disponibile solo per i filtri Bell, Shelving e Flat Tilt. Threshold: nella posizione più alta dello slider è automatico (indicato con "A") e si adatta di continuo al segnale di trigger filtrato sulla banda; con una soglia manuale c'è comunque un soft knee interno. Attack e Release: al 50 % equivalgono al comportamento automatico. Auto è il default; il pulsante "expand >>" passa ai controlli manuali e chiudere il pannello torna ad Auto. Triggering Band (default) o Free con filtri di taglio propri; sidechain esterno disponibile. — [Pro-Q 4 help, Dynamic EQ](https://fabfilter.com/help/pro-q/using/dynamic-eq)
- [MANUAL] Spectral: si attiva con l'icona Spectral sull'anello del range, con Alt+Shift+clic o con "Make Spectral". Di default threshold, attack e release sono automatici. Spectral Density regola la selettività (valori bassi = zone attivate larghe, alti = strette); Spectral Tilt applica 3 dB/ottava allo spettro di trigger, così le alte attivano un po' di più, ed è attivo di default sulle nuove bande spettrali. Le bande spettrali richiedono la fase lineare; compare un controllo Processing Resolution; Low o Medium bastano quasi sempre, soprattutto sopra 1 kHz; Very High e Maximum non sono disponibili per bande dinamiche o spettrali. FabFilter indica lo spectral dynamics per la durezza di chitarre e voci. — [Pro-Q 4 help, Spectral dynamics](https://www.fabfilter.com/help/pro-q/using/spectral-dynamics)
- [MANUAL] Latenza in fase lineare a 44,1 kHz: Low 3072 campioni (~70 ms), Medium 5120 (~116 ms), High 9216 (~209 ms); i campioni possono cambiare con la frequenza di campionamento; la CPU è molto bassa (nota precedente). — [Pro-Q 4 help, Processing mode](https://www.fabfilter.com/help/pro-q/using/processingmode)
- [FORUM] Gli utenti misurano circa 100–128 ms per istanza con bande spettrali; più bande spettrali non aggiungono latenza, a meno di mescolare bande L/R e M/S (nota precedente, da snippet). — [forum FabFilter](https://prod.fabfilter.com/forum/topic/7940/project-wide-latency-caused-by-pro-q-4)
- [MANUAL] Le pagine lette non danno range numerici né default per Threshold, Attack, Release e Spectral Density, e non rimandano a nessuna pagina sull'automazione dei parametri (solo a MIDI learn). — [Pro-Q 4 help, Dynamic EQ](https://fabfilter.com/help/pro-q/using/dynamic-eq)

#### FabFilter Pro-DS (installato 1.31)
- [MANUAL] Mode: Single Vocal usa un rilevatore che separa la sibilanza dal resto; Allround si attiva solo in base alla banda HP/LP e alla soglia, ed è pensato per i mix. Threshold è la soglia del livello di sidechain. Range scala la riduzione rilevata ed è il controllo di quantità. I filtri HP/LP del sidechain vanno da 2 a 20 kHz; le esse tipiche stanno intorno a 8–10 kHz. Per le voci si consiglia Single Vocal. — [Pro-DS help, controlli base](https://www.fabfilter.com/help/pro-ds/using/basiccontrols)
- [MANUAL] In Single Vocal la soglia si può abbassare fino a −INF dB: così si riduce la dinamica della riduzione e tutte le sibilanti vengono attenuate di circa la stessa quantità, fissata da Range (snippet della ricerca sull'help ufficiale). — [Pro-DS help](https://www.fabfilter.com/help/pro-ds/using/basiccontrols)
- [MANUAL] Elaborazione Wide Band (riduce tutto il segnale; il riassunto della pagina la indica come consigliata per le voci singole) o Split Band (attenua solo le alte, con il punto di split dato dal filtro HP del sidechain). Stereo Link da 0 % (canali indipendenti) a 100 %; oltre 100 % si passa a mid-only o side-only. Lookahead fino a 15 ms, circa 10 ms consigliati per la voce. Senza lookahead la latenza è zero e l'elaborazione passa a Wide Band senza oversampling; con lookahead la latenza è 15 ms, più un piccolo extra con oversampling o Split Band. — [Pro-DS help, controlli avanzati](https://www.fabfilter.com/help/pro-ds/using/advancedcontrols)
- [OFFICIAL] Oversampling fino a 4× in fase lineare (nota precedente). — [FabFilter Pro-DS](https://www.fabfilter.com/products/pro-ds-de-esser-plug-in)
- [MANUAL] Le pagine non danno range numerici né default per Threshold e Range. — [Pro-DS help, controlli base](https://www.fabfilter.com/help/pro-ds/using/basiccontrols)

#### iZotope Ozone 12 Stabilizer (modulo separato, installato 12.0.2)
- [OFFICIAL] Shape = bilanciamento tonale adattivo; Cut = soppressione automatica delle risonanze (riassunto del motore di ricerca; la pagina ufficiale ha risposto HTTP 429, la documentazione di Ozone 10, 11 e 12 su S3 HTTP 403). — [iZotope, Stabilizer](https://www.izotope.com/en/products/ozone/features/stabilizer)
- [REVIEW] La novità di Ozone 12 per Stabilizer è un insieme di target di genere aggiuntivi; i controlli non sono descritti. — [Sound On Sound, Ozone 12 Advanced](https://www.soundonsound.com/reviews/izotope-ozone-12-advanced)
- [OFFICIAL] Un articolo iZotope su Ozone 12 Elements descrive Amount come controllo di un processo spettrale per domare le risonanze; il Target Meter confronta l'audio con un target tonale verso cui spingere con gli slider di EQ e Stabilizer (riassunto del motore di ricerca). — [iZotope Learn, Ozone 12 Elements](https://izotope.com/en/learn/mastering-with-essential-tools-in-ozone-elements); [iZotope Learn, Master Assistant](https://izotope.com/en/learn/how-to-use-master-assistant-in-ozone)
- [REVIEW] In Ozone 10 i controlli di Stabilizer erano Amount, Speed, Smoothing, Sensitivity e quantità separate per basse, medie e alte (solo snippet; la recensione ha risposto HTTP 403; versione vecchia). — [MusicTech, Ozone 10 Advanced](https://musictech.com/reviews/plug-ins/izotope-ozone-10-advanced-review/)
- [FORUM] Un ingegnere suggerisce in Cut mode Amount intorno a 40–70, riduzione massima 3–6 dB e Sensitivity alta: preferenza personale, non indicazione ufficiale. — [blog mastrng](https://mastrng.substack.com/p/ozone-stabilizer)

#### iZotope Ozone 12 Clarity (e altri moduli Ozone)
- [REVIEW] Clarity (nuovo in Ozone 11) agisce solo sopra 300 Hz, con un intervallo restringibile tramite maniglie sul display. Ha una quantità globale, attack e release e un Tilt che sposta il target da un rumore scuro, simile al marrone, a uno chiaro, simile al bianco. Doma le risonanze e porta la risposta media verso il rumore rosa. Preset: Mud Removal, Tame Harshness. Si usa anche come plug-in separato. L'assistente IA può configurarlo, ma non è obbligatorio. La latenza non è indicata. — [Sound On Sound, Ozone 11 Advanced, gennaio 2024](https://www.soundonsound.com/reviews/izotope-ozone-11-advanced)
- [REVIEW] Clarity estende le funzioni di Stabilizer e Spectral Shaper. — [Sound On Sound, Ozone 11 Advanced](https://www.soundonsound.com/reviews/izotope-ozone-11-advanced)
- [REVIEW] Spectral Shaper è descritto come un attenuatore di durezza transitoria e spettrale con controlli di threshold e sensitivity (riassunto del motore di ricerca, fonte debole). — [weraveyou, Ozone 12](https://weraveyou.com/2025/09/izotope-ozone-12-review/)

#### iZotope Neutron 5 Sculptor ed Exciter (installato 5.1.0)
- [MANUAL, Neutron 4.0.2] Sculptor: Amount (quanta elaborazione serve per raggiungere il target scelto), Target Curve (curva idealizzata dello strumento), Tone, Speed (balistica della compressione), Range Selectors (stretti per lavoro chirurgico, larghi come un EQ), Solo, Reset. È descritto come compressione multibanda portata all'estremo, fino a 32 bande, con soglie spinte verso la forma desiderata o adattive, e progettato per non aggiungere distorsione. Nessuna latenza generale dichiarata. — [Neutron 4 help, Sculptor](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/sculptor/index.html)
- [OFFICIAL] Neutron presenta Sculptor per togliere risonanze e aggiungere brillantezza (nota precedente, da snippet). — [iZotope Neutron features](https://www.izotope.com/en/products/neutron/features)
- [REVIEW] Neutron aggiunge un po' di latenza; i plug-in dei singoli moduli offrono un'opzione a latenza zero con elaborazione adattata (nota precedente). — [Sound On Sound, Neutron 5, febbraio 2025](https://www.soundonsound.com/reviews/izotope-neutron-5)

#### sonible smart:EQ 4 (installato 1.1.0)
- [OFFICIAL] Apprendimento: servono almeno 6 s di audio attivo; per default il filtro si calcola alla fine del tempo minimo. Nelle impostazioni si può fissare un tempo massimo più lungo e premere "Get result" dopo il minimo; l'apprendimento si può mettere in pausa e riprendere da un'altra sezione. — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- [MANUAL] L'apprendimento richiede un segnale in ingresso, quindi la riproduzione deve essere attiva; il manuale inglese parla anche di circa 10 s prima del risultato (snippet di ricerca di una copia del manuale su un rivenditore). — [manuale smart:EQ 4 (copia gear4music)](https://r2.gear4music.com/media/102/1029854/download_1029854.pdf)
- [OFFICIAL] Modalità del smart:filter: Track (solo gli squilibri della traccia), Group (solo il mascheramento con il gruppo, senza correggere la traccia), Track + Group (default). Opzioni: Smoothing (filtraggio più dolce), Adaptive (per segnali molto dinamici) e una curva di pesatura divisibile per limitare il campo di lavoro. Le bande EQ standard hanno un comportamento dinamico tramite un widget simile a un compressore. "Minimal latency mode" senza cifre; 44,1–192 kHz. — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- [OFFICIAL] I profili coprono strumenti, voce e generi, oppure una traccia di riferimento (nota precedente). — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- [MANUAL] Il manuale prevede di salvare come preset tutte le impostazioni, compresi tutti gli stati (snippet di ricerca). — [manuale smart:EQ 4 (copia gear4music)](https://r2.gear4music.com/media/102/1029854/download_1029854.pdf). [FORUM] Un utente WaveLab riporta che richiamando un preset della Master Section in un Montage smart:EQ 4 perde i dati dell'EQ. — [forum Steinberg](https://forums.steinberg.net/t/sonible-smart-eq-4-resetting-when-recalling-montage-master-section-presets/976039)

#### Slate Digital Fresh Air (installato 1.1.7)
- [MANUAL] Controlli: Mid Air (alza le medio-alte, utile per la presenza, adatto alle voci), High Air (alza le alte, l'"aria" su mix e tracce), Link (muove insieme i due knob), Trim (compensa l'aumento di uscita e serve ad allineare ingresso e uscita), Bypass (true bypass), VU digitale con peak e RMS. Fresh Air è un processo dinamico ispirato a un exciter ricavato da un Dolby-A modificato, con più processi paralleli interni. Non sono indicati range, default, frequenze in Hz, latenza né oversampling. — [Fresh Air user guide](https://docs.slatedigital.com/FreshAir/Fresh%20Air.html)
- [OFFICIAL] Tutta l'elaborazione passa da due knob; Fresh Air è un processore dinamico delle alte e fa parte della Slate Digital Free Collection. — [Slate Digital Fresh Air](https://slatedigital.com/fresh-air/)

### Inferences
- [INFERENCE] Protocollo di pilotaggio consigliato:
  1. Per ogni plug-in e versione, salvare l'elenco completo di `ParameterInfo` (titolo, unità, `stepCount`, default normalizzato, flag) e la stringa mostrata per alcuni valori campione. Questo sostituisce i range e i default che i produttori non pubblicano.
  2. Le scelte che esistono solo nella GUI (learn di smart:EQ 4, target di Stabilizer e Sculptor, eventuale EQ Match di Pro-Q 4) si fanno con `show_editor()` di pedalboard o in un host con GUI. Poi si salva `preset_data` o `raw_state` e lo si ricarica headless.
  3. Si verifica il ripristino con un null test tra il render headless e il render fatto in GUI (vedi la segnalazione del forum Steinberg su smart:EQ 4).
- [INFERENCE] Non fidarsi della latenza riportata. spiff 1.3.0 precede la correzione della 1.3.3 sulla latenza riportata, e pedalboard stesso avverte che non tutti i plug-in la riportano bene. Ogni uscita va riallineata al campione con la cross-correlazione rispetto al segnale non processato prima di qualunque misura o ascolto.
- [INFERENCE] Per i processori adattivi (Stabilizer, Clarity, Sculptor, smart:EQ 4 con Adaptive, Pro-Q 4 in Auto) serve un pre-roll di assestamento da scartare. La sua durata va misurata con un test a gradino, perché nessun produttore la pubblica.
- [INFERENCE] Impostazioni fisse per tutti: 48 kHz, stessa dimensione di blocco, rendering offline coerente. Per soothe2 la qualità offline deve restare "same as real-time" o essere dichiarata, perché il manuale prevede impostazioni offline separate. Ogni render va eseguito due volte per verificare che sia deterministico.
- [INFERENCE] Prima della gara ufficiale conviene aggiornare soothe2 (1.1.2 → 1.3.3), spiff (1.3.0 → 1.4.4) e smart:EQ 4 (1.1.0 → 1.2.0), oppure dichiarare apertamente le versioni usate. soothe2 1.1.2 ha una distorsione documentata alle basse con riduzioni forti, corretta solo nella 1.1.3.
- [INFERENCE] Per spiff bisogna impostare esplicitamente Mode = Cut: dalla 1.1.0 il preset di default è boost più minimum phase.
- [INFERENCE] Dipendenza dal livello. Dipendono dal livello: soothe2 (dichiarato, soprattutto in hard mode), Pro-DS (soglia assoluta, salvo Single Vocal con soglia a −INF) e probabilmente Fresh Air, visto che è un processo dinamico. spiff si dichiara indipendente dal livello. Pro-Q 4 in Auto dovrebbe esserlo di fatto, perché la soglia insegue il segnale di trigger. Quindi la calibrazione va fatta al livello reale di ogni clip, non con un segnale di prova normalizzato.
- [INFERENCE] Conviene usare i moduli separati (Ozone 12 Stabilizer.vst3, Clarity.vst3, Neutron 5 Sculptor.vst3) invece degli shell Ozone 12 e Neutron 5. Hanno meno parametri, uno stato più semplice e nessuna catena nascosta di altri moduli.

### Gaps
- Range e default numerici ufficiali mancano per quasi tutti i controlli: soothe2, spiff, Threshold e Range di Pro-DS, Threshold e Density di Pro-Q 4, Stabilizer, Clarity, Sculptor, smart:EQ 4 e Fresh Air. Vanno ricavati dal dump `ParameterInfo`.
- La documentazione ufficiale di Ozone 12 e Neutron 5 non è stata letta (S3 HTTP 403, pagine prodotto HTTP 429). Stabilizer è descritto solo da riassunti e da recensioni di Ozone 10/12; Sculptor dalla documentazione di Neutron 4.0.2. Non è verificato se in Ozone 12 Stabilizer abbia ancora Speed, Smoothing e Sensitivity.
- Ozone 12 Exciter, Match EQ e Spectral Shaper e Neutron 5 Exciter non sono documentati in questo passaggio.
- Latenze non pubblicate: spiff, Stabilizer, Clarity, Sculptor (modulo), smart:EQ 4 e Fresh Air.
- Non è documentato se smart:EQ 4 esponga un parametro automatizzabile che avvii l'apprendimento, né se il smart:filter appreso venga ripristinato in modo affidabile dallo stato VST3 in ogni host.
- Non è documentato come ciascun plug-in reagisca alla modalità offline del VST3 (`ProcessModes`; la pagina SDK letta non ne elenca i valori), né se pedalboard la imposti.
- Il supporto di pedalboard al sidechain esterno (necessario per Unmask e per il sidechain di Pro-DS e soothe2) non compare nell'estratto letto.
- I default numerici di soothe2 non sono pubblicati e non sono stati estratti.

## Q2. Modalità e impostazioni che rendono ogni prodotto più confrontabile con un soppressore di risonanze, a parità di riduzione e di loudness

### Takeaway
Solo soothe2, Pro-Q 4 in modalità Spectral, Stabilizer in Cut mode e in parte Clarity sono soppressori adattivi per frequenza. Sculptor e smart:EQ 4 sono bilanciatori tonali verso un target, Pro-DS è un de-esser, spiff un processore di transienti, Fresh Air un exciter dinamico delle alte. Una gara onesta va divisa per compito (risonanze, de-essing, aria, transienti, bilanciamento tonale): ogni prova MUSHRA deve restare entro 12 segnali, e "stessa riduzione" va misurata sull'audio (riduzione media nelle bande ERB del compito), non letta dalle manopole, perché i controlli di quantità non sono in dB assoluti e non sono equivalenti tra prodotti.

### Cited Findings
- [MANUAL] In soothe2 soft mode è più trasparente e meno dipendente dal livello, mentre hard mode è più potente e più facile da esagerare; lo stesso depth non equivale tra le due modalità (nota precedente). — [manuale soothe2 (PDF)](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [MANUAL] In Pro-Q 4 Spectral la banda si attiva solo sulle frequenze specifiche che superano la soglia dentro la banda; Spectral Density regola quanto sono strette; FabFilter lo indica per la durezza di voci e chitarre. — [Pro-Q 4 help, Spectral dynamics](https://www.fabfilter.com/help/pro-q/using/spectral-dynamics)
- [FORUM] Uno sviluppatore FabFilter dice che il processo spettrale di soothe si basa sullo stesso principio, mentre quello di Pro-Q funziona come un EQ dinamico ristretto alla banda. Pro-Q 4 può tagliare ed enfatizzare nella stessa banda, soothe2 no (nota precedente, da snippet). — [forum FabFilter, Pro-Q4 vs Soothe](https://prod.fabfilter.com/forum/topic/7849/pro-q4-vs-soothe)
- [FORUM] Su r/audioengineering: soothe2 dà più controllo su sharpness e sullo sganciamento dei canali; lo spectral di Pro-Q 4 è o collegato o del tutto separato; la fase lineare può dare pre-ring sulle basse con densità alte (nota precedente, da snippet). — [Reddit](https://www.reddit.com/r/audioengineering/comments/1ianxzx/soothe_vs_pro_q_4_spectral)
- [OFFICIAL] Stabilizer: Cut è la modalità di soppressione delle risonanze, Shape quella di bilanciamento tonale (riassunto del motore di ricerca). — [iZotope, Stabilizer](https://www.izotope.com/en/products/ozone/features/stabilizer)
- [REVIEW] Clarity agisce sopra 300 Hz, spinge verso il rosa e doma le risonanze. — [Sound On Sound, Ozone 11 Advanced](https://www.soundonsound.com/reviews/izotope-ozone-11-advanced)
- [MANUAL, Neutron 4.0.2] Sculptor è compressione multibanda fino a 32 bande verso una curva target. — [Neutron 4 help, Sculptor](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/sculptor/index.html)
- [OFFICIAL] smart:EQ 4 applica un smart:filter appreso, con l'opzione Adaptive per segnali molto dinamici. — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- [MANUAL] In Pro-DS Single Vocal con soglia a −INF tutte le sibilanti sono ridotte di circa la quantità fissata da Range. — [Pro-DS help](https://www.fabfilter.com/help/pro-ds/using/basiccontrols)
- [MANUAL] spiff agisce solo sui transienti, in cut o in boost. — [manuale spiff](https://oeksound.com/manuals/spiff)
- [MANUAL] Fresh Air è un processo dinamico sulle medio-alte e sulle alte, con Trim per allineare il livello. — [Fresh Air user guide](https://docs.slatedigital.com/FreshAir/Fresh%20Air.html)
- [STANDARD] BS.1534-3 raccomanda al massimo 12 segnali per prova (per esempio 9 sistemi, 2 ancore nascoste e il riferimento nascosto); con più segnali serve un disegno a blocchi da documentare. — [ITU-R BS.1534-3 (PDF)](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1534-3-201510-I!!PDF-E.pdf)

### Inferences
- [INFERENCE] I 9 concorrenti più SPECTRAIR fanno 10 sistemi; con riferimento e 2 ancore si arriva a 13 segnali, oltre il limite di 12. Quindi le categorie vanno separate.
  - **A. Risonanze** (voce, chitarra acustica, mix):
    - SPECTRAIR;
    - soothe2 in soft mode, con curva e sharpness/selectivity del preset di default, qualità massima dichiarata, mix 100 %, trim 0;
    - Pro-Q 4 con una banda Bell larga o un Shelf in Spectral, gain 0, dynamic range negativo usato come tetto di taglio, Auto, Density di default, Tilt attivo, resolution Medium;
    - Stabilizer in Cut;
    - Clarity;
    - opzionalmente Sculptor.
    
    Il totale arriva al massimo a 9 segnali con riferimento e ancore. soothe2 in hard mode va in una prova a parte, per i casi estremi ("18 dB" di eccesso indicati dal manuale).
  - **B. De-essing:**
    - SPECTRAIR in modalità de-ess;
    - Pro-DS in Single Vocal con lookahead 10 ms, provato sia in Wide Band (la scelta suggerita da FabFilter per la voce) sia in Split Band (la più vicina a un de-esser spettrale), dichiarando quale delle due va in gara;
    - soothe2 (hard mode e selectivity bassa per esse larghe);
    - Pro-Q 4 con una banda Spectral sulle alte.
  - **C. Aria e armoniche:**
    - SPECTRAIR air/harmonics;
    - Fresh Air (Mid Air e High Air con Link);
    - Ozone 12 Exciter;
    - Neutron 5 Exciter;
    - Clarity con Tilt chiaro.
    
    Qui "stessa quantità" significa "stesso aumento di energia sopra una frequenza fissata", per esempio nelle bande ERB sopra 8 kHz, poi riportato a pari loudness.
  - **D. Transienti e consonanti** (corrisponde al punto 14): SPECTRAIR contro spiff in Cut, eventualmente con Neutron 5 Transient Shaper come riferimento non spettrale.
  - **E. Bilanciamento tonale** (profilo del brano e reference match di SPECTRAIR): smart:EQ 4, Stabilizer in Shape, Sculptor.
- [INFERENCE] Calibrazione a pari riduzione:
  1. Per ogni clip si calcola la differenza di livello a lungo termine tra segnale non processato e processato in bande ERB, ristretta alla zona del compito (per esempio 1–10 kHz per la durezza, 4–12 kHz per le esse).
  2. Si fissa un obiettivo comune, per esempio 3 dB medi, oppure l'energia del segnale delta.
  3. Si cerca per bisezione il valore del controllo principale di ogni prodotto: soothe2 depth, Pro-Q 4 dynamic range (o la soglia in manuale), Pro-DS Range, Stabilizer e Clarity Amount, Sculptor Amount, spiff Depth. La tolleranza è ±0,25 dB.
  4. Solo dopo si allinea la loudness (Q5).
  
  Il mix (soothe2, spiff) va lasciato al 100 % e non usato come scorciatoia, perché cambia la forma del taglio oltre alla sua quantità. I danni collaterali (riduzione fuori zona, perdita sui transienti) non si pareggiano: si misurano e si riportano.
- [INFERENCE] Per ogni categoria conviene un'ancora "ingenua" aggiuntiva, ammessa da BS.1534-3: un EQ statico con la stessa riduzione media per A e B, uno shelf statico con lo stesso aumento di alte per C. Mostra se l'adattività di ciascun prodotto porta un vantaggio reale.
- [INFERENCE] Pro-Q 4 in Spectral ha latenze di 70–209 ms a 44,1 kHz contro i ~45 ms di soothe2 e la latenza zero possibile di Pro-DS. La gara offline le neutralizza, ma il confronto di usabilità live va riportato a parte e non mescolato alla qualità sonora.

### Gaps
- Nessun produttore pubblica la relazione tra il controllo di quantità e la riduzione in dB: depth di soothe2 è dichiarata "referenziale", Amount di Stabilizer e Clarity non è documentato. La calibrazione deve quindi essere empirica.
- Non è documentato se il smart:filter di smart:EQ 4 abbia un controllo di intensità (Amount o Limit): non è emerso nelle fonti lette.
- Non è documentato un modo per far solo tagliare Stabilizer in Shape mode, né per limitare Sculptor alla sola riduzione.

## Q3. Funzioni tra istanze: gruppi e priorità di smart:EQ 4, instance list di Pro-Q 4, Unmask di Neutron (sintesi)

### Takeaway
Le tre funzioni si appoggiano a meccanismi diversi. smart:EQ 4 usa la comunicazione tra istanze nello stesso processo, Pro-Q 4 le informazioni su tracce e ordine fornite dall'host, Unmask (nella documentazione v4) un sidechain. Tutte e tre dipendono da host e formato, e nessuna è pensata per un host headless.

### Cited Findings
- [OFFICIAL] smart:EQ 4 riunisce fino a 10 tracce in un gruppo, assegna a ogni traccia una priorità (davanti, in mezzo, dietro) e permette di comandare qualunque istanza del gruppo da qualunque altra; l'analizzatore mostra tutte le istanze del gruppo. Non si possono mescolare formati (per esempio AU e VST3) nello stesso gruppo, e per ora non funziona nelle DAW completamente sandboxate, perché la comunicazione tra istanze usa processi condivisi. — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- [MANUAL] L'instance list di Pro-Q 4 mostra tutte le istanze di Pro-Q 4, Pro-C 3, Pro-DS e Pro-G della sessione, raggruppate per traccia nell'ordine della DAW. Da qualunque istanza si possono aggiungere e modificare curve di Pro-Q 4, compresa la modalità dinamica o spettrale. Mostra le collisioni spettrali rispetto a una traccia di riferimento. Dipende da funzioni specifiche di host e formato: in Pro Tools le posizioni delle tracce richiedono la 2025.12 o successive; in AU l'ordine è alfabetico; in FL Studio l'ordine può sbagliare con istanze che aggiungono latenza; CLAP non fornisce nome e posizione della traccia. — [Pro-Q 4 help, Instance list](https://fabfilter.com/help/pro-q/using/instance-list)
- [MANUAL, Neutron 4.0.2] Unmask applica un'attenuazione spettrale dinamica all'ingresso in base a un segnale di sidechain, su 32 bande, solo quando c'è mascheramento. Controlli: Amount, Sensitivity, Attack, Release e Range Selectors. Senza sidechain non elabora nulla. — [Neutron 4 help, Unmask](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/unmask/index.html)
- [REVIEW] Per Neutron 5, Unmask riduce la competizione di frequenze tra strumenti tramite la comunicazione tra plug-in. Rispetto alla documentazione v4, basata su sidechain, il meccanismo potrebbe essere cambiato (nota precedente). — [Sound On Sound, Neutron 5](https://www.soundonsound.com/reviews/izotope-neutron-5)

### Inferences
- [INFERENCE] Per il punto 16 ("istanze che si parlano"), la lezione è che sonible accetta di non funzionare nelle DAW sandboxate e di non mescolare formati, mentre FabFilter accetta un comportamento diverso da host a host. Le dipendenze vanno dichiarate fin dall'inizio.
- [INFERENCE] In una gara headless queste funzioni non sono confrontabili in modo equo. Una prova multitraccia andrebbe fatta in una DAW vera, con la stessa sessione per tutti, e trattata come prova separata dalla gara a traccia singola.

### Gaps
- Non è stato letto il dettaglio tecnico (protocollo, sincronizzazione, latenza della comunicazione), che è compito di un altro ricercatore.
- Non è chiaro se in Neutron 5 Unmask usi la comunicazione tra plug-in, il sidechain o entrambi: la documentazione v5 non era accessibile.

## Q4. Licenze (EULA) e quadro legale: cosa si può fare con i plug-in e cosa si può pubblicare

### Takeaway
In nessuno dei testi trovati per i cinque produttori c'è una clausola che vieti di fare benchmark o di pubblicare risultati comparativi. Tutti vietano il reverse engineering, ma nell'UE chi ha il diritto di usare un programma può osservarne, studiarne e testarne il funzionamento mentre lo esegue, e le clausole contrarie sono nulle. Questo copre una gara a scatola chiusa sul proprio PC.

I vincoli concreti sono tre:
- FabFilter vieta l'elaborazione automatizzata su server senza permesso: il benchmark va fatto sulla workstation con licenza, non su CI o cloud.
- FabFilter e Slate vietano di usare il loro software per addestrare (Slate anche per "testare") sistemi di machine learning: è rilevante per il rilevatore addestrato del punto 15.
- Le affermazioni pubblicate devono rispettare le condizioni dell'art. 4 della direttiva 2006/114/CE: oggettive, verificabili, rappresentative, non denigratorie, senza confusione.

Un claim come "batte tutta la concorrenza mondiale" non soddisfa la verificabilità né la rappresentatività.

### Cited Findings

#### FabFilter (Pro-Q 4, Pro-DS)
- [LEGAL] Il software è concesso in licenza, non venduto. I diritti non concessi espressamente restano a FabFilter, incluso quello di alterare, fare reverse engineering, decompilare, disassemblare o modificare. La licenza Personal vale per 3 dispositivi. Le licenze NFR sono pensate per i giornalisti che vogliono recensire il software. Nessuna clausola su benchmark, recensioni o pubblicazione di confronti. Diritto olandese, foro di Amsterdam; aggiornato al 26 ottobre 2026. — [FabFilter License Agreement](https://www.fabfilter.com/license-agreement)
- [LEGAL] Senza permesso preventivo e un contratto di licenza su misura non si può usare una licenza Personal o Site su un server per "any form of automated processing" (l'esempio sono i servizi di mastering automatico online). Non si possono nemmeno rendere disponibili i controlli agli utenti finali: è ammesso solo il processing "black box". — [FabFilter License Agreement](https://www.fabfilter.com/license-agreement)
- [LEGAL] È vietato usare l'IP concesso, anche in parte, per alimentare o addestrare sistemi di IA, LLM, modelli di machine learning, agenti, reti neurali o simili. Ogni uso di questo tipo è una violazione che porta alla risoluzione della licenza. — [FabFilter License Agreement](https://www.fabfilter.com/license-agreement)
- [LEGAL] FabFilter si dichiara titolare di tutta la proprietà intellettuale delle proprie opere, logo e interfaccia compresi. — [FabFilter License Agreement](https://www.fabfilter.com/license-agreement)

#### iZotope (Ozone 12, Neutron 5), oggi Boris FX
- [OFFICIAL] Boris FX ha acquisito iZotope a inizio luglio 2026, insieme all'acquisto di Native Instruments da parte di inMusic (completato il 30 giugno 2026). Le licenze esistenti restano valide. — [comunicato Boris FX](https://borisfx.com/press/boris-fx-acquires-izotope-the-award-winning-leader-in-intelligent-audio-technology/); [REVIEW] [MusicTech](https://musictech.com/news/izotope-joins-boris-fx-exits-native-instruments/)
- [LEGAL] L'EULA iZotope versione 1.8.0 (13 agosto 2026) ha come controparte Boris FX, Inc. ed è regolata dalla legge del Massachusetts, con rinuncia al processo con giuria. Vieta di modificare, adattare, decompilare, disassemblare o fare altro reverse engineering, "except to the extent this restriction is expressly prohibited by applicable law". Vieta le opere derivate, il noleggio, l'uso come service bureau o application service provider e il timesharing commerciale. L'uso è su un computer alla volta, e il software è "in uso" quando è caricato in RAM. Non ci sono clausole su benchmark, recensioni o confronti, e l'uso con IA non è trattato espressamente. — [iZotope EULA](https://www.izotope.com/en/license-agreement)
- [LEGAL] Una copia precedente della stessa EULA nominava come controparte Native Instruments USA, Inc., formerly known as iZotope, Inc. (snippet di ricerca). — [iZotope EULA](https://www.izotope.com/en/license-agreement)

#### sonible (smart:EQ 4)
- [LEGAL] Le condizioni generali (GTC, file "GTC_en_sonible_1223", ospitato a novembre 2026) sono di sonible GmbH, Graz, regolate dalla legge austriaca senza la Convenzione di Vienna, con foro della sede di sonible. Al § 7 ("Copyright and use") la Single License vale per due computer e calcola un System-ID al primo avvio. Il cliente non può modificare il software, trasferirlo, "connect it to other programmes" né decompilarlo. Non può rimuovere o aggirare protezioni, DRM o marchi, né usare il software oltre gli scopi concordati. Una ricerca per parole chiave sul testo estratto non trova clausole su benchmark, recensioni, confronti o IA. — [sonible GTC (PDF)](https://www.sonible.com/app/uploads/2026/11/GTC_en_sonible_1223.pdf); [pagina EULA sonible](https://www.sonible.com/eula/)

#### Slate Digital (Fresh Air)
- [LEGAL] I Terms of Service generali concedono una licenza non esclusiva, limitata e revocabile, per una sola persona. Vietano di modificare o tradurre il software e di decompilarlo, disassemblarlo o tentare di scoprirne il codice; vietano l'accesso con mezzi diversi dall'interfaccia fornita o autorizzata, il data mining e l'uso in un servizio ospitato o per conto di terzi. Vietano anche di usare il software per "create, train, test, or otherwise improve" algoritmi di machine learning o sistemi di IA. — [Slate Digital Terms of Service](https://slatedigital.com/terms-of-service/)
- [LEGAL] Marchi e nomi di Slate non si possono usare in prodotti o servizi estranei né in modo da creare confusione. Chi pubblica una recensione deve dichiarare eventuali sponsorizzazioni. Non ci sono clausole su benchmark o confronti. Per gli utenti fuori dal Nord America e dal Regno Unito la controparte è Klang Technologies GmbH, con legge tedesca. Data di vigenza non rilevata; la pagina Legal rimanda anche a un PDF di condizioni aggiornate al 1 novembre 2023 e alle policy del gruppo Audiotonix. — [Slate Digital Terms of Service](https://slatedigital.com/terms-of-service/); [Slate Digital Legal](https://slatedigital.com/legal/)

#### oeksound (soothe2, spiff)
- [LEGAL] La copia dell'EULA oeksound di giugno 2020 pubblicata dal distributore giapponese Crypton (fetch fallito con HTTP 503; contenuto noto solo da snippet di ricerca) dice che il software è proprietà di oeksound Ltd, protetto da copyright. Ammette l'installazione su al massimo due computer per persona, con uno in uso alla volta, e vieta il trasferimento senza consenso scritto. Vieta reverse engineering, decompilazione, disassemblaggio, modifica e traduzione. — [EULA oeksound (copia Crypton, PDF)](https://ec.crypton.co.jp/download/pdf/eula_oeksound.pdf)
- [OFFICIAL] oeksound Ltd è una società finlandese con sede a Helsinki (snippet della privacy policy). — [oeksound privacy policy](https://oeksound.com/privacy-policy)

#### Diritto UE: test a scatola chiusa, pubblicità comparativa, uso dei marchi
- [LEGAL] Direttiva 2009/24/CE, art. 5(3): chi ha diritto di usare una copia di un programma può, senza autorizzazione, osservarne, studiarne o testarne il funzionamento per capire idee e principi alla base di qualunque elemento, purché lo faccia mentre carica, visualizza, esegue, trasmette o memorizza il programma come ha diritto di fare. — [Direttiva 2009/24/CE, art. 5](https://www.legislation.gov.uk/eudr/2009/24/article/5)
- [LEGAL] Direttiva 2009/24/CE, art. 8(2): le clausole contrattuali contrarie all'art. 6 o alle eccezioni dell'art. 5(2) e 5(3) sono nulle. — [Direttiva 2009/24/CE, art. 8](https://www.legislation.gov.uk/eudr/2009/24/article/8)
- [LEGAL] Nella causa C-406/10 (SAS Institute contro World Programming, 2012) la Corte di giustizia ha ritenuto che il licenziatario possa osservare, studiare e testare il funzionamento del programma, e che la tutela d'autore non si estenda alle funzionalità (secondo la sintesi di Wikipedia). Secondo un commento di Fieldfisher, nemmeno una licenza limitata a scopi non commerciali comprime questo diritto. — [Wikipedia, SAS v WPL](https://www.wikipedia.org/wiki/SAS_Institute_Inc_v_World_Programming_Ltd); [Fieldfisher](https://fieldfisher.com/en/insights/english-high-court-applies-european-software-ruling-in-sas-v-wpl)
- [LEGAL] Direttiva 2006/114/CE, art. 4: la pubblicità comparativa è lecita se:
  - (a) non è ingannevole;
  - (b) confronta beni che soddisfano gli stessi bisogni;
  - (c) confronta oggettivamente caratteristiche essenziali, pertinenti, verificabili e rappresentative;
  - (d) non screditare né denigra marchi, beni o attività del concorrente;
  - (e) riguarda prodotti con la stessa denominazione d'origine, se ne hanno una;
  - (f) non trae indebito vantaggio dalla notorietà del marchio altrui;
  - (g) non presenta i prodotti come imitazioni;
  - (h) non crea confusione tra operatori.
  
  — [Direttiva 2006/114/CE, art. 4](https://www.legislation.gov.uk/eudr/2006/114/article/4)
- [LEGAL] Direttiva 2006/114/CE, considerando 6, 8, 9, 14 e 15: la pubblicità comparativa che confronta caratteristiche essenziali, pertinenti, verificabili e rappresentative stimola la concorrenza. Può essere indispensabile identificare i prodotti del concorrente. Usare marchio o nome altrui non viola il diritto esclusivo se si rispettano le condizioni della direttiva e lo scopo è solo distinguere ed evidenziare le differenze in modo oggettivo. — [Direttiva 2006/114/CE, considerando](https://www.legislation.gov.uk/eudr/2006/114/introduction)
- [LEGAL] In Italia l'art. 4 del D.Lgs. 145/2007 recepisce le stesse condizioni: il confronto è lecito se, tra l'altro, non è ingannevole (anche ai sensi degli artt. 21–23 del Codice del consumo) e riguarda beni che soddisfano gli stessi bisogni. Le lettere successive non sono state lette. — [Normattiva, D.Lgs. 145/2007](https://www.normattiva.it/eli/id/2007/09/06/007G0160/CONSOLIDATED)
- [LEGAL] Direttiva (UE) 2015/2436, art. 14(1)(c) e 14(2): il titolare di un marchio non può vietare a terzi di usarlo per identificare o richiamare prodotti o servizi come suoi, purché l'uso sia conforme alle consuetudini di lealtà in campo industriale o commerciale. — [Direttiva (UE) 2015/2436, art. 14](https://www.legislation.gov.uk/eudr/2015/2436/article/14)

### Inferences
- [INFERENCE] Il benchmark a scatola chiusa (caricare il plug-in, dargli audio, misurare e ascoltare l'uscita) rientra nell'esecuzione e osservazione protetta dall'art. 5(3), e nessuna EULA trovata vieta di pubblicarne i risultati. Il rischio legale vero non è il test, ma il modo in cui si comunicano i risultati.
- [INFERENCE] Il benchmark va eseguito sulla workstation con licenza, non su un runner CI o un server cloud. La clausola server di FabFilter è ampia e non distingue tra servizi a terzi e uso interno; anche l'EULA iZotope ragiona per singolo computer.
- [INFERENCE] Per il punto 15 (rilevatore addestrato) non si devono usare uscite di Pro-Q 4 o Pro-DS (clausola IA di FabFilter) né di Fresh Air come dati di addestramento, etichette o target. Per Slate, il divieto di usare il software per "test" un sistema di ML suggerisce di tenere Fresh Air fuori da qualunque valutazione del rilevatore addestrato. La gara sull'aria va tenuta separata e non deve servire a ottimizzare il modello. Per oeksound e iZotope il tema non è trattato nei testi letti: la scelta prudente è la stessa.
- [INFERENCE] Il divieto sonible di "connect it to other programmes", letto alla lettera, potrebbe toccare un host scritto apposta. In un normale host VST3 il plug-in fa esattamente l'uso previsto, quindi il rischio sembra basso, ma non c'è un'interpretazione ufficiale.
- [INFERENCE] Una pubblicazione conforme all'art. 4 della 2006/114:
  - nomina le versioni esatte;
  - dà le impostazioni (preset o stati salvati), il metodo, la calibrazione e i punteggi grezzi;
  - limita i claim alle condizioni provate (per esempio "nella prova A, a parità di riduzione e di loudness, preferito in N casi su M");
  - non generalizza a "tutta la concorrenza mondiale";
  - non usa termini denigratori.
  
  Confrontare soothe2 1.1.2, che ha un difetto audio corretto nel 2021, o presentare soothe2 come "soothe" mentre il prodotto attuale è soothe3, rischierebbe di rendere il confronto ingannevole.
- [INFERENCE] I nomi dei prodotti vanno usati come testo, con una nota del tipo "marchi dei rispettivi titolari, nessuna affiliazione". Niente loghi né schermate delle interfacce: FabFilter rivendica logo e interfaccia come sua proprietà intellettuale, e il marketing non deve suggerire un'approvazione da parte dei produttori.
- [INFERENCE] L'audio processato dai concorrenti si può usare nelle pagine di ascolto: le EULA lette non limitano l'uso dell'uscita, salvo i limiti IA. I diritti sul materiale di partenza (brani, voci) sono una questione separata: servono registrazioni proprie o dataset con licenza compatibile.

### Gaps
- Il testo integrale e attuale dell'EULA oeksound non è stato letto: la copia Crypton ha risposto HTTP 503 e su oeksound.com non è stata trovata una pagina EULA. Legge applicabile e clausole su benchmark restano non documentate.
- La EULA che Slate mostra durante l'installazione dei plug-in (se diversa dai Terms of Service) non è stata trovata; la data di vigenza dei Terms of Service non è stata rilevata.
- Le Subscription Terms di iZotope e la EULA Native Instruments non sono state lette (la seconda probabilmente non è più pertinente dopo il passaggio a Boris FX).
- Non è stato verificato se la direttiva 2006/114 (che definisce la pubblicità come comunicazione legata a un'attività commerciale) si applichi al README di un progetto AGPL gratuito. Né se una scelta di legge del Massachusetts, olandese o tedesca possa limitare le tutele inderogabili UE per un licenziatario italiano. Serve un parere legale.
- Non è stato letto il testo della sentenza C-406/10 sulla nullità delle clausole contrattuali: la nullità poggia sull'art. 8(2) della direttiva.

## Q5. Metodi consolidati per un confronto equo: MUSHRA, ABX, loudness BS.1770, riferimento nascosto e ancore, numero di prove per un solo ascoltatore, proxy oggettivi

### Takeaway
MUSHRA (ITU-R BS.1534-3) è adatto quando esiste un vero riferimento, per esempio materiale pulito a cui si iniettano risonanze o sibilanze note. Si usano le ancore passa-basso a 3,5 kHz e 7 kHz, al massimo 12 segnali per prova, estratti di circa 10 s, dissolvenze da 5 ms e post-screening sul riferimento nascosto. Sul materiale reale, dove non esiste un "originale ideale", servono confronti a coppie a scelta forzata con molte prove.

Un ascoltatore singolo ottiene un risultato significativo solo con decine di prove per coppia: con 16 prove la potenza statistica è appena del 45 % se l'ascoltatore distingue davvero il 70 % delle volte.

La loudness va allineata con BS.1770 dopo la calibrazione della riduzione. Sul piano oggettivo:
- la distanza log-spettrale su bande ERB, con normalizzazione energetica, serve per calibrare e misurare i danni collaterali;
- PEAQ e ViSQOL sono metriche a riferimento completo nate per degradazioni di tipo codec, quindi penalizzano proprio la modifica voluta e vanno usate solo come indicatori secondari con un riferimento vero.

### Cited Findings
- [STANDARD] BS.1534-3 (ottobre 2015), post-screening (§4.1.2):
  - si esclude chi valuta il riferimento nascosto sotto 90 in più del 15 % degli item;
  - si esclude chi valuta l'ancora media sopra 90 in più del 15 % degli item;
  - se oltre il 25 % degli ascoltatori dà più di 90 all'ancora media, l'item probabilmente non è degradato a sufficienza dall'ancora e non si esclude nessuno per quell'item;
  - gli outlier si individuano con il criterio 1,5 × IQR.
  
  — [ITU-R BS.1534-3 (PDF)](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1534-3-201510-I!!PDF-E.pdf)
- [STANDARD] BS.1534-3, §4.2: con un controllo tecnico e comportamentale rigoroso, l'esperienza mostra che spesso bastano i dati di non più di 20 ascoltatori; senza un controllo rigoroso ne servono di più. — [ITU-R BS.1534-3 (PDF)](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1534-3-201510-I!!PDF-E.pdf)
- [STANDARD] BS.1534-3, §5.1: sequenze di circa 10 s, preferibilmente non oltre 12 s. Almeno due ancore: quella standard è un passa-basso a 3,5 kHz (ripple massimo 0,1 dB in banda, almeno 25 dB di attenuazione a 4 kHz e 50 dB a 4,5 kHz), quella media un passa-basso a 7 kHz. Sono ammesse ancore aggiuntive, descritte nel rapporto e progettate secondo l'Attachment 5. — [ITU-R BS.1534-3 (PDF)](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1534-3-201510-I!!PDF-E.pdf)
- [STANDARD] BS.1534-3, §5.3–5.4:
  - test doppio cieco multi-stimolo con riferimento e ancore nascosti, pensato per degradazioni medie e grandi; BS.1116 resta il metodo per quelle piccole;
  - al massimo 12 segnali per prova;
  - commutazione libera tra i segnali, con fade-in e fade-out da 5 ms a coseno rialzato e mai crossfade tra sistemi;
  - scala continua 0–100 a cinque intervalli: Excellent, Good, Fair, Poor, Bad.
  
  — [ITU-R BS.1534-3 (PDF)](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1534-3-201510-I!!PDF-E.pdf)
- [STANDARD] BS.1534-3: la loudness di ogni estratto va regolata in anticipo da un gruppo di ascoltatori esperti, così da poter riprodurre a guadagno fisso; non sono ammesse regolazioni di livello all'interno di un item. L'analisi (§9) parte dalla visualizzazione dei dati, usa mediana e IQR come misure robuste e, nell'analisi non parametrica, medie e intervalli di confidenza al 95 % con bootstrap. — [ITU-R BS.1534-3 (PDF)](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1534-3-201510-I!!PDF-E.pdf)
- [REVIEW] Wikipedia riassume: MUSHRA è raccomandato per la qualità audio "intermedia", BS.1116-3 (ABC/HR) per le degradazioni piccole. Le ancore servono a calibrare la scala, così che artefatti minori non vengano penalizzati troppo. Come alternativa di pre-screening cita eGauge (accordo, ripetibilità, discriminabilità). — [Wikipedia, MUSHRA](https://en.wikipedia.org/wiki/MUSHRA)
- [REVIEW] ABX: il campione X è A o B a caso, quindi tirando a indovinare si ha il 50 % di probabilità per prova. Con 16 prove al 95 % ne servono almeno 12 corrette. Il manuale del comparatore QSC raccomandava almeno 10 prove per sessione e non più di 25, per la fatica. Con differenze piccole il metodo tende a dare esiti negativi se il protocollo non lo previene. — [Wikipedia, ABX test](https://en.wikipedia.org/wiki/ABX_test)
- [PAPER] Leventhal (JAES 34(6):437–453, giugno 1986) mostra che applicare la soglia 0,05 a test d'ascolto con poche prove o pochi ascoltatori comporta un rischio alto di dichiarare inudibili differenze udibili (errore di tipo 2). Propone una misura di "equità" del test e tabelle di rischio (abstract, da snippet di ricerca). — [AES E-Library](https://www.aes.org/e-lib/browse.cfm?elib=5265)
- [STANDARD] La loudness integrata va misurata con ITU-R BS.1770-5 (novembre 2023), con gating su blocchi da 400 ms, soglia assoluta −70 LKFS e soglia relativa −10 dB (nota precedente). — [ITU-R BS.1770-5 (PDF)](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
- [PAPER] Scala ERB: ERB_N = 24,7 (0,00437 f + 1) Hz; numero ERB (Cam) = 21,4 log10(0,00437 f + 1) (nota precedente). — [Moore 2014, Trends in Hearing](https://doi.org/10.1177/2331216514550620)
- [REVIEW] PEAQ (ITU-R BS.1387) nasce dalla valutazione dei codec. Restituisce l'ODG da 0 (impercettibile) a −4 (molto fastidioso), in versione Basic (FFT) e Advanced (FFT più banco di filtri). Delgado e Herre (2020) lo trovano meno accurato di altri metodi oggettivi, salvo riaddestrarne lo stadio finale; alcune implementazioni open source non rispettano le tolleranze della norma. — [Wikipedia, PEAQ](https://en.wikipedia.org/wiki/Perceptual_Evaluation_of_Audio_Quality)
- [PAPER] Välimäki, Pekonen e Nam (2012) hanno scartato PEAQ perché non concordava con l'analisi di mascheramento dell'aliasing, e hanno usato l'NMR (nota precedente). — [Välimäki et al., JASA 2012 (PDF)](https://mac.kaist.ac.kr/pubs/ValimakiPeknenNam-jasa2012.pdf)
- [PAPER] ViSQOL v3 (Chinen et al., QoMEX 2020) unisce ViSQOL per il parlato e ViSQOLAudio per la musica in una libreria C++ open source per uso in produzione, convalidata su dati reali. L'abstract non dice per quali degradazioni è stata convalidata. — [arXiv 2004.09584](https://arxiv.org/abs/2004.09584)
- [FORUM] La distanza log-spettrale (LSD) dipende dalla scala energetica dei segnali: il repository AudioSR mostra questo errore tipico nel calcolo (nota precedente, da snippet). — [AudioSR, GitHub](https://github.com/haoheliu/versatile_audio_super_resolution)

### Inferences
- [INFERENCE] Calcolo binomiale (una coda, α = 0,05) per un ascoltatore singolo in prove ABX o a scelta forzata a due alternative. "Corrette minime" è il numero di risposte esatte necessario; la potenza è la probabilità di ottenere un risultato significativo se l'ascoltatore indovina davvero il 60, 70 o 80 % delle volte.

  | Prove | Corrette minime | α effettivo | Potenza al 60 % | Potenza al 70 % | Potenza all'80 % |
  |---|---|---|---|---|---|
  | 16 | 12 | 0,038 | 0,17 | 0,45 | 0,80 |
  | 20 | 15 | 0,021 | 0,13 | 0,42 | 0,80 |
  | 25 | 18 | 0,022 | 0,15 | 0,51 | 0,89 |
  | 30 | 20 | 0,049 | 0,29 | 0,73 | 0,97 |
  | 40 | 26 | 0,040 | 0,32 | 0,81 | 0,99 |
  | 60 | 37 | 0,046 | 0,45 | 0,94 | 1,00 |
  | 100 | 59 | 0,044 | 0,62 | 0,99 | 1,00 |

  Per differenze moderate (70 % di risposte giuste) servono circa 40 prove per coppia, divise in sessioni da 20–25 per la fatica. Per differenze grandi (80 %) ne bastano 16–25. Differenze sottili (60 %) non si possono dimostrare con un solo ascoltatore in tempi ragionevoli.
- [INFERENCE] Disegno per un ascoltatore singolo:
  - Per ogni categoria della Q2, 6–8 item di 10–12 s, ognuno presentato almeno 2 volte in ordine casuale, in sessioni separate.
  - Si analizzano mediane e intervalli bootstrap come indica BS.1534-3 §9, e la ripetibilità dell'ascoltatore (stesso item, stesso punteggio).
  - Il riferimento nascosto e l'ancora a 3,5 kHz servono come controllo: se il riferimento nascosto finisce sotto 90 in oltre il 15 % degli item, la sessione non è affidabile.
  - Il risultato va riportato come caso singolo, non come preferenza della popolazione: BS.1534-3 parla di pannelli fino a circa 20 persone.
- [INFERENCE] Nei compiti di miglioramento (togliere risonanze, aggiungere aria) l'originale non è il "meglio", e MUSHRA con l'originale come riferimento valuterebbe la fedeltà, non la qualità. Le soluzioni sono due:
  1. creare un riferimento vero, partendo da registrazioni pulite e aggiungendo risonanze, sibilanze o opacità note, così che il riferimento sia l'audio pulito;
  2. sul materiale reale, usare confronti a coppie di preferenza con scelta forzata e analisi binomiale o Bradley-Terry.
- [INFERENCE] Ordine operativo per ogni clip e ogni sistema:
  1. render offline a 48 kHz;
  2. riallineamento al campione con la cross-correlazione;
  3. calibrazione della riduzione (Q2);
  4. allineamento della loudness integrata BS.1770 al segnale non processato entro ±0,1 LU (tolleranza proposta da me, già usata nelle note precedenti del progetto per gli A/B interni);
  5. controllo del true-peak per evitare clipping;
  6. taglio dello stesso estratto con fade da 5 ms a coseno rialzato.
  
  Randomizzazione, nomi in cieco e registrazione delle risposte vanno affidati a uno script, così che chi ascolta non conosca la corrispondenza.
- [INFERENCE] Proxy oggettivi da calcolare e pubblicare insieme agli ascolti:
  - (a) riduzione nella zona del compito: differenza in dB per banda ERB tra segnale non processato e processato, su frame di 20–50 ms. Serve per la calibrazione;
  - (b) danno collaterale: LSD sulle bande ERB fuori dalla zona del compito, dopo la normalizzazione della loudness;
  - (c) preservazione dei transienti: rapporto di energia ERB nei primi millisecondi degli attacchi rilevati;
  - (d) instabilità del guadagno (proxy del rumore musicale): varianza temporale del guadagno per banda, come nelle misure della nota sul rumore musicale;
  - (e) solo per gli exciter: energia aggiunta sopra la soglia di frequenza scelta, più una misura di aliasing o di energia inarmonica, come proposto nella nota sugli exciter.
  
  PEAQ e ViSQOL vanno usati solo nel disegno con riferimento pulito e solo come conferma, perché misurano la distanza dal riferimento e non la qualità percepita del miglioramento.

### Gaps
- BS.1534-3 non dà indicazioni per un ascoltatore singolo né per processori che migliorano il segnale invece di degradarlo; non è stato trovato uno standard specifico per questa situazione.
- Il testo completo di Leventhal (1986) non è stato letto (paywall AES); la tabella di potenza qui sopra è calcolata da me e non ripresa dal paper.
- Non è stata trovata una metrica convalidata per la qualità della soppressione delle risonanze. L'applicabilità di PEAQ e ViSQOL a EQ dinamici e soppressori non risulta convalidata nelle fonti lette.
- L'abstract di ViSQOL v3 non indica frequenza di campionamento, scala d'uscita né i tipi di degradazione su cui è convalidato: per questi dettagli serve il paper completo.
- Nessuna fonte letta fissa una tolleranza di loudness per l'ABX (per esempio 0,1 dB): il valore di ±0,1 LU resta una scelta di progetto.

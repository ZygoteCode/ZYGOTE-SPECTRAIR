# Istanze che si parlano e surround/Atmos fino a 9.1.6 per ZYGOTE SPECTRAIR

Ricerca chiusa il 2026-12-22.

Etichette:
- [OFFICIAL]: pagina o blog del produttore.
- [MANUAL]: manuale, guida o FAQ del produttore.
- [PATENT]: scheda brevettuale.
- [PAPER]: articolo scientifico.
- [FORUM]: forum, o blog di utenti o sviluppatori.
- [CODE]: codice o header, anche di questo progetto.
- [PRESS]: rivista, recensione o negozio. L'ho aggiunta perché alcune fonti non rientrano nelle altre.
- [INFERENCE]: deduzione mia dalle fonti citate.

"Estratto" vuol dire che ho visto la fonte solo nel riassunto del motore di ricerca, senza aprire la pagina. I testi dei
manuali sono parafrasati; nomi e identificatori restano in originale. Nulla qui è un parere legale.

Nota di metodo sui brevetti: a metà ricerca alcuni siti hanno bloccato l'accesso automatico, e non ho aggirato i
controlli:
- Google Patents: errore 503 e pagina "Sorry";
- Espacenet: verifica anti-bot;
- Justia, FreePatentsOnline, uspto.report e il registro canadese: errori 403 e 429.

I quattro brevetti iZotope li ho letti per intero, rivendicazioni comprese, prima del blocco. Gli altri brevetti sono
solo estratti.

## 1. Cosa fanno i concorrenti fra istanze: dati scambiati, frequenza, latenza

### Takeaway
Tre prodotti hanno funzioni documentate fra istanze. Si scambiano spettri, curve e parametri, nome, colore e ordine
delle tracce, livelli e comandi a distanza. Nessuno pubblica frequenza di aggiornamento, latenza o trasporto. Sonible fa
eccezione, ma con due versioni in contrasto: "processi condivisi" e poi "rete".

- **FabFilter Pro-Q 4**: lista delle istanze, spettro di un'altra istanza e collisioni.
- **sonible smart:EQ 4**: gruppi fino a 10 istanze, livelli Front/Middle/Back, un "group filter" appreso e comando a
  distanza.
- **iZotope**: Relay, Visual Mixer, Masking Meter, Mix Assistant e l'Unmask di Nectar.

Nelle fonti trovate, nessun prodotto in commercio documenta un unmasking dinamico che attraversi le istanze.
- Le correzioni automatiche fra istanze sono apprese o statiche: il group filter di smart:EQ 4, la curva che Nectar
  applica a Relay.
- Pro-Q 4 si limita a mostrare le collisioni.
- L'unmasking dinamico (Neutron Unmask) usa un vero sidechain.

### Cited Findings
**FabFilter Pro-Q 4.** Fonti:
- [aiuto Instance List](https://www.fabfilter.com/help/pro-q/using/instance-list): pagina attuale, senza data; cita Pro
  Tools 2025.12; letta il 2026-12-22;
- [aiuto Spectrum analyzer](https://www.fabfilter.com/help/pro-q/using/analyzer).

- [MANUAL] Una sola finestra mostra e comanda tutte le istanze di Pro-Q 4, Pro-C 3, Pro-DS e Pro-G della sessione, con
  altri plug-in annunciati. Le istanze sono raggruppate per traccia, nell'ordine delle tracce del DAW. La lista si apre
  dal pulsante col nome della traccia, al centro della barra inferiore. — [Instance List](https://www.fabfilter.com/help/pro-q/using/instance-list)
- [MANUAL] L'ordine delle istanze su una traccia si stabilisce quando il trasporto parte o si ferma. Se è sbagliato,
  fermare e riavviare la riproduzione lo corregge. — [Instance List](https://www.fabfilter.com/help/pro-q/using/instance-list)
- [MANUAL] Livelli di zoom:
  - al minimo Pro-Q 4 mostra solo gli spettri delle istanze e le collisioni, e Pro-C 3 solo Threshold e Wet Gain;
  - salendo compaiono le curve risultanti;
  - poi si modificano quasi per intero le istanze di altre tracce, EQ Sketch compreso.

  — [Instance List](https://www.fabfilter.com/help/pro-q/using/instance-list)
- [MANUAL] Per ogni istanza:
  - bypass e uscita (livello e pan);
  - un pulsante che alza per un momento il livello, per riconoscere la traccia;
  - menu dei preset, copia e incolla, avvio di EQ Match;
  - pin e filtri;
  - nome della traccia (e colore, dove possibile) letto dal DAW e rinominabile;
  - trascinando un file audio su un'istanza parte EQ Match con quel riferimento.

  — [Instance List](https://www.fabfilter.com/help/pro-q/using/instance-list)
- [MANUAL] Collisioni:
  - la traccia corrente è il riferimento;
  - le Pro-Q delle altre tracce mostrano le collisioni con l'ultima Pro-Q 4 della traccia di riferimento;
  - cambiare riferimento cambia anche lo spettro esterno visibile nell'interfaccia principale.

  — [Instance List](https://www.fabfilter.com/help/pro-q/using/instance-list)
- [MANUAL] Analizzatore:
  - il menu SC/Ext sceglie come spettro esterno il sidechain del plug-in oppure lo spettro post-EQ di qualunque altra
    Pro-Q 4, contornato in rosso chiaro;
  - Show Collisions accende in rosso le zone in cui le frequenze possono scontrarsi con lo spettro esterno, anche nella
    lista;
  - FabFilter lo presenta come indicazione, non scienza esatta, e consiglia la risoluzione High o Maximum per le
    basse;
  - con il bypass globale l'analizzatore è spento.

  — [Spectrum analyzer](https://www.fabfilter.com/help/pro-q/using/analyzer)
- [MANUAL] Dipendenze dal DAW. La lista è provata in Pro Tools, Logic Pro, Ableton Live, Studio One, Cubase, FL Studio
  e Reaper. Se il formato non passa l'ordine, ordina per nome. Limiti noti:
  - Pro Tools passa le posizioni delle tracce solo dalla 2025.12 e non i colori;
  - gli Audio Units non passano colori né ordine, quindi l'ordine è alfabetico;
  - in FL Studio l'ordine può sbagliare se alcune istanze introducono latenza;
  - il CLAP in FL Studio non passa nome e posizione della traccia.

  — [Instance List](https://www.fabfilter.com/help/pro-q/using/instance-list)
- [FORUM, estratto non verificato] Due affermazioni riportate:
  - in Bitwig, con una modalità di hosting che isola le istanze, la lista non vede le altre;
  - Pro-Q 4 vede tutte le istanze dello stesso host, anche di progetti diversi.

  — [forum FabFilter](https://prod.fabfilter.com/forum/add-comment/7890);
  [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=9013189)

**sonible smart:EQ 4** (articoli di help.sonible.com, date indicate su ciascuno; post del blog senza data).

- [OFFICIAL] Group View:
  - da ogni istanza si vedono le altre del gruppo e se ne modificano a distanza le curve EQ;
  - fino a dieci istanze per gruppo;
  - un analizzatore spettrale multicanale per tutti i membri;
  - livelli Front, Middle e Back fissano una gerarchia, e i livelli più bassi perdono le frequenze che mascherano;
  - Group Impact rende più o meno forti le correzioni complessive.

  — [sonible blog, 9 Use Cases for smart:EQ 4](https://www.sonible.com/blog/use-cases-smarteq4/)
- [MANUAL] Modi dello smart:filter:
  - track & group, il predefinito: squilibri della traccia più mascheramento con gli altri membri;
  - track: ignora il gruppo;
  - group: solo il mascheramento, e mostra una curva solo dentro un gruppo.

  — [help.sonible.com, 2023-12-20](https://help.sonible.com/hc/en-us/articles/11846425347996-What-are-the-three-different-modes-of-the-smart-filter-doing)
- [MANUAL] Il "group filter" calcolato per ridurre il mascheramento fra membri è voluto per creare gerarchia. Per questo
  l'Auto Gain ne ignora l'effetto sul livello. — [help.sonible.com, 2023-12-20](https://help.sonible.com/hc/en-us/articles/11846624878748-Why-is-the-auto-gain-not-fully-compensating-gain-changes-when-an-instance-is-part-of-a-group)
- [MANUAL] Durante l'apprendimento l'istanza estrae molte informazioni dall'audio e le salva nella sessione. Così può
  ricalcolare il risultato dopo la riapertura, per esempio cambiando profilo. La sessione cresce con il numero di
  istanze e con il tempo di apprendimento. — [help.sonible.com, 2023-12-27](https://help.sonible.com/hc/en-us/articles/11934030933660-Why-do-my-session-files-increase-in-size-when-saving-sessions-with-multiple-instances-of-smart-EQ-4)
- [MANUAL] Trasporto, con due affermazioni in tensione:
  - 2023-12-20: la comunicazione si basa su processi condivisi, quindi smart:EQ 4 non funziona nei DAW completamente
    sandboxed, per ora;
  - 2026-10-09: smart:EQ 4 "uses inter-plugin communication using your network, independently from your DAW". Preset
    e template salvati dal DAW, invece che con i preset interni, richiamano male le impostazioni di comunicazione. Le
    istanze allora interferiscono ("Group Section flickering").

  — [sandboxing, 2023-12-20](https://help.sonible.com/hc/en-us/articles/11848540070300-Does-sandboxing-work-with-smart-EQ-4);
  [flickering, 2026-10-09](https://help.sonible.com/hc/en-us/articles/13550384378780-Why-does-smart-EQ-4-jump-from-Group-view-to-Track-view-by-itself-and-the-Group-Section-starts-flickering)
- [MANUAL] In un gruppo non si possono mischiare formati, per esempio AU e VST3. — [help.sonible.com, 2025-03-25](https://help.sonible.com/hc/en-us/articles/11847437553180-Can-I-mix-different-plug-in-types-e-g-AU-and-VST3-in-a-group)
- [MANUAL] Con VST3 o AU, nella maggior parte degli host, il nome della traccia diventa il nome predefinito
  dell'istanza; con VST2 no. — [help.sonible.com, 2025-03-25](https://help.sonible.com/hc/en-us/articles/11847817145628-Why-are-Smart-EQ-4-instances-not-automatically-named-after-track-name)
- [PRESS, estratto] Una recensione nota che l'unmasking di gruppo non è dinamico. — [MusicTech](https://musictech.net/reviews/sonible-smarteq-4-review-future-of-ai-mixing/)

**iZotope.**
- [MANUAL] Relay 1.3.0 invia dati di misura ai plug-in compatibili IPC e riceve informazioni da loro:
  - Insight: spettrogramma, con fino a 8 Relay visibili, e intelligibilità;
  - Tonal Balance Control: Relay come sorgente;
  - Neutron: sorgente per il Masking Meter e il Balance Assistant; il Visual Mixer cambia a distanza gain, pan e width
    (pan e width solo su Relay stereo);
  - Nectar: sorgente Unmask nel Vocal Assistant; Nectar applica a Relay una curva EQ, e Relay mostra il nome della
    traccia che sta smascherando.

  Processo, DAW, offline e frequenza non sono trattati. — [Relay Help 1.3.0, IPC](https://s3.amazonaws.com/izotopedownloads/docs/relay/en/ipc/index.html)
- [OFFICIAL] Storia, nel 2017:
  - il Meter Bridge di Ozone 5 usava "Meter Taps" che mandavano dati audio a Ozone;
  - il Masking Meter di Neutron ha aggiunto analisi psicoacustica e controllo da un plug-in all'altro;
  - Tonal Balance Control (Ozone 8 / Neutron 2) regola l'EQ di ogni Neutron 2 e Ozone 8;
  - il Visual Mixer regola pan e gain di ogni Neutron 2.

  — [iZotope blog, R. McClellan, 2017-11-15](https://www.izotope.com/en/learn/developing-inter-plugin-communication-at-izotope)
- [OFFICIAL] Nel 2020:
  - Mix Assistant fissa i livelli dei Relay rispetto a una traccia "focus";
  - nel Masking Meter un EQ di Neutron prende come sorgente un altro Neutron o un Relay e accende le zone mascherate;
  - con l'Unmask di Nectar 3, il plug-in compatibile sulla traccia che maschera si adatta.

  I dati sono descritti solo in generale: livello, pan, gain, mascheramento. — [iZotope blog, W. Hunt, 2020-01-16](https://www.izotope.com/en/learn/inter-plugin-communication-explained)
- [MANUAL] L'Unmask di Neutron (doc 4.0.2) richiede un ingresso sidechain e agisce solo quando c'è mascheramento, su 32
  bande. Controlli: Amount, Sensitivity, Attack, Release e selettori di gamma. Non usa collegamenti fra istanze. — [Neutron 4 Help, Unmask](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/unmask/index.html)
- [OFFICIAL] La pagina di Neutron 5 conferma le 32 bande e il comportamento dinamico, con l'Unmask da una traccia o da
  un bus. Presenta Relay come canale leggero che abilita l'IPC. — [pagina Neutron 5, letta il 2026-12-22](https://izotope.com/products/neutron?tab=features)
- [FORUM, estratto] Visual Mixer vuoto in Bitwig 4 e funzionante in Live 11. — [Scaler forum](https://forum.scalermusic.com/t/izotope-neutron-visual-mixer-not-working-in-bitwig-studio-4/12382)

**Altri.**
- [FORUM] Spectral Engine (JonnyBMG, VST3/AU per macOS, provato in Cubase), sul KVR il 16-17 giugno 2026:
  - memoria condivisa, con slot allocati per compare-and-swap;
  - heartbeat e PID del proprietario per liberare gli slot di istanze morte;
  - frame pubblicati con un seqlock;
  - funzionamento solo in-process se il sistema rifiuta il segmento;
  - inviluppi in bande di tipo Bark, ruoli Lead/Support/Background;
  - un worker di sfondo legge il quadro ogni 20-40 ms circa; il taglio si muove con attacco e rilascio di decine o
    centinaia di ms;
  - ogni istanza dichiara come latenza il massimo del progetto.

  — [KVR, giugno 2026](https://www.kvraudio.com/forum/viewtopic.php?p=9256883)
- [OFFICIAL, estratto] discoLink (discoDSP) collega un plug-in ospite e un effetto sullo stesso canale. Usano ring buffer
  in memoria condivisa e messaggi IPC opachi da 256 byte. — [discoDSP](https://www.discodsp.com/discolink/)
- [CODE] SPECTRAIR ha già in lavorazione ZLINK/LinkBoard:
  - una lavagna per processo con 64 slot;
  - ogni membro di un gruppo pubblica una volta per blocco 120 punti a 1/12 d'ottava da 20 Hz (densità in dBFS/Hz);
  - legge la somma dei membri di rango più alto (Lead > Support > Background), che sostituisce il sidechain dell'Unmask.

  — `Source/Engine/ZLINK/LinkBoard.h`, `Source/Engine/SpectrairEngine.cpp` righe 826-849

### Inferences
- [INFERENCE] Uno smascheramento fra istanze dinamico, blocco per blocco, andrebbe oltre ciò che i concorrenti
  documentano. Le loro correzioni automatiche fra istanze sono apprese o statiche, e l'Unmask dinamico usa un sidechain
  vero. È un vantaggio, ma pone il problema dei tempi visto nella sezione 2. Basi: [smart:EQ group filter](https://help.sonible.com/hc/en-us/articles/11846624878748-Why-is-the-auto-gain-not-fully-compensating-gain-changes-when-an-instance-is-part-of-a-group),
  [Relay/Nectar](https://s3.amazonaws.com/izotopedownloads/docs/relay/en/ipc/index.html),
  [Neutron Unmask](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/unmask/index.html)
- [INFERENCE] Per il display serve:
  - una lista per traccia, come quella di Pro-Q 4, con nome e colore da `updateTrackProperties` (sezione 2);
  - ruolo, gruppo e "freschezza" del frame;
  - uno spettro esterno sovrapponibile.

  Le collisioni conviene calcolarle come sovrapposizione di livelli, non come classifica di "loudness loss" (sezione 3).
- [INFERENCE] Pro-Q 4 ricava l'ordine delle istanze su una traccia all'avvio del trasporto. È plausibile che osservi
  l'ordine delle chiamate di processo, ma il meccanismo non è documentato.
- [INFERENCE] Se Pro-Q 4 vede davvero istanze di progetti diversi nello stesso host, un registro per processo deve
  distinguere i progetti, per esempio con il numero di gruppo scelto dall'utente. Non esiste un'API standard per
  l'identità del progetto.

### Gaps
- Frequenza di aggiornamento, latenza e trasporto di Pro-Q 4 e iZotope: non documentati.
- Il trasporto reale di smart:EQ 4 resta incerto, tra processi condivisi e rete.
- Ozone 12: nessuna funzione fra istanze trovata nelle fonti consultate. Non ho letto il manuale di Ozone 12 né di
  Tonal Balance Control 3.
- Mancano misure indipendenti, per esempio quanto è vecchio lo spettro mostrato da un'altra istanza.
- Il comportamento di Pro-Q 4 sotto Bitwig è solo un estratto.

## 2. Meccanismi tecnici, DAW con processi separati, bounce offline e determinismo

### Takeaway
Dentro un processo basta un registro statico, il più semplice e veloce: è ciò che fanno LinkBoard e, probabilmente, i
concorrenti. Le letture e scritture devono essere senza lock (seqlock o frame con numero di sequenza; oggetti real-time
in stile farbot).

Il registro si rompe quando l'host separa le istanze:
- Bitwig in modalità "Individually";
- REAPER con processi separati o dedicati;
- FL Studio con "Make bridged".

Lì serve memoria condivisa con nome, nello spazio "Local\" di Windows, oppure la rete.

Il punto debole è l'ordine temporale. Nessun host garantisce che il blocco N di una traccia sia elaborato prima del
blocco N di un'altra:
- REAPER elabora "in anticipo", fuori ordine e a intervalli irregolari;
- l'ASIO-Guard di Cubase porta le tracce non monitorate avanti rispetto a quelle in tempo reale.

Quindi uno scambio dinamico non è deterministico nei bounce, se non si accetta un ritardo fisso o una curva congelata.

### Cited Findings
- [FORUM] JUCE, 2016:
  - la memoria condivisa funziona ma è difficile da sincronizzare (jules);
  - su Windows il blocco sparisce quando si chiude l'ultimo handle, su POSIX serve un processo server;
  - una `juce::SharedResourcePointer` condivide un oggetto fra istanze dello stesso processo;
  - le statiche valgono solo dentro un programma host;
  - `InterprocessConnection` e le named pipe richiedono un "discover" in broadcast;
  - AUv3 può mettere le istanze in processi diversi.

  — [forum JUCE, 2016](https://forum.juce.com/t/communication-between-plug-in-instances-multi-input-fx/17315)
- [OFFICIAL] Windows mette i file mapping con nome, per default, nello spazio della sessione; il prefisso "Local\" lo
  rende esplicito. Crearli in "Global\" da una sessione diversa dalla 0 richiede SeCreateGlobalPrivilege. Lo spazio
  globale non esiste per le app dello Store. — [Microsoft Learn, Kernel object namespaces, agg. 2025-04-15](https://learn.microsoft.com/en-us/windows/win32/termserv/kernel-object-namespaces)
- [PAPER, estratto dell'abstract] I seqlock leggono in modo speculativo, con load in gara dentro la sezione critica. Per questo stanno male con
  i modelli di memoria "data-race-free" dei linguaggi: in C++ i dati vanno letti con atomics o con fence adeguate. —
  [Boehm, MSPC 2012, DOI 10.1145/2247684.2247688](https://researchr.org/publication/Boehm12)
- [CODE, estratto] Il crate Rust `real-time` 0.8.0 dichiara che `readable` e `writable` usano gli stessi algoritmi del
  `RealtimeObject` di farbot (Fabian Renn-Giles, Meeting C++ 2019). Offre anche una FIFO SPSC limitata, senza lock,
  ottimizzata per un consumatore in tempo reale. — [README real-time 0.8.0](https://docs.rs/crate/real-time/0.8.0/source/README.md)
- [CODE] JUCE (master, licenza JUCE 9):
  - `TrackProperties` ha `std::optional<String> name` e `std::optional<uint32> colourARGB`;
  - `updateTrackProperties` arriva sul message thread, quando e quanto spesso decide l'host;
  - `isNonRealtime()` è vero nel rendering offline, presume il tempo reale se l'host non lo dice, e può essere
    inaffidabile prima di `prepareToPlay()`;
  - `getPlayHead()` si usa solo dentro `processBlock`, non va conservato e può valere `nullptr`;
  - `setLatencySamples()` si può richiamare se la latenza cambia.

  — [juce_AudioProcessor.h](https://raw.githubusercontent.com/juce-framework/JUCE/master/modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h)
- [OFFICIAL, estratto] `Vst::ChannelContext::IInfoListener` (VST 3.6.5) comunica al plug-in nome e colore del canale
  (`kChannelNameKey`, `kChannelColorKey`). — [Steinberg VST 3.6.5](https://steinbergmedia.github.io/vst3_dev_portal/pages/Versions/Version+3.6.5.html)
- [FORUM, estratto] Il supporto varia: il wrapper JUCE non riceveva nome e colore da Studio One, e un vecchio REAPER non
  chiamava `setChannelContextInfos`. — [JUCE, Studio One](https://forum.juce.com/t/vst3-wrapper-not-getting-info-in-studio-one/49789);
  [JUCE, nome/colore traccia](https://forum.juce.com/t/anyway-for-a-juce-plugin-to-detect-get-track-name-color-from-host-daw/17504?page=2)
- [OFFICIAL] Bitwig ha cinque modalità:
  - Within Bitwig: col motore audio;
  - Together: predefinita, tutti insieme in una sandbox separata dal motore;
  - By manufacturer: una sandbox per produttore, utile quando i plug-in devono comunicare;
  - By plug-in: le istanze dello stesso plug-in stanno insieme;
  - Individually: ogni plug-in nella sua sandbox, la più pesante per la memoria.

  — [Bitwig, Plug-in Hosting & Crash Protection](https://www.bitwig.com/learnings/plug-in-hosting-crash-protection-in-bitwig-studio-20/)
- [MANUAL] Bitwig: un cambio di modalità vale solo per i plug-in aggiunti dopo, finché non si riapre il progetto o si
  ricarica il motore. Un elenco permette di forzare "Individually" per singoli plug-in. La guida non indica la versione;
  la schermata è della 2.5. — [Bitwig User Guide](https://bitwig.com/userguide/latest/vst_plug-in_handling_and_options)
- [FORUM, estratto] REAPER ha tre modi:
  - "Native only", il predefinito, nel processo principale;
  - "Separate process": tutti i plug-in in bridge in un solo processo esterno;
  - "Dedicated process": un processo per plug-in.

  Si sceglie col tasto destro nell'FX browser. — [reaper.blog, 2012](https://reaper.blog/2012/02/run-plugin-as-dedicated-process/)
- [PRESS, estratto] In REAPER l'elaborazione "anticipativa" degli effetti gira a intervalli irregolari, spesso fuori ordine e un po'
  in anticipo. Fanno eccezione il monitoraggio a bassa latenza in registrazione e alcune schede DSP. — [Sound On Sound](https://www.soundonsound.com/techniques/running-multiple-plug-ins)
- [MANUAL] FL Studio:
  - "Make bridged" apre il plug-in in un processo separato, per circa 1-2 % di CPU per plug-in;
  - "Allow threaded processing" migliora l'uso dei core;
  - "Notify about rendering mode" va attivato perché il plug-in sappia che FL sta facendo un rendering;
  - "Use fixed size buffers" usa 2 ms se le sotto-opzioni sono spente.

  La pagina cita solo FL 20.7. — [FL Studio manual, Wrapper](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/wrapper.htm)
- [FORUM, estratto] Ableton Live 12: nessuna prova di sandbox; gli utenti la chiedono. — [forum Ableton](https://forum.ableton.com/viewtopic.php?p=1818161)
- [FORUM, estratto] Cubase 15: la sandbox è ancora una richiesta degli utenti nel 2026. — [forum Steinberg](https://forums.steinberg.net/t/fr-plug-in-sandboxing-for-better-cpu-and-a-crash-free-experience/1023467)
- [OFFICIAL] L'ASIO-Guard di Cubase e Nuendo, dalla versione 7, calcola l'audio in anticipo in una coda di prefetch per
  le tracce senza ingresso dal vivo. Monitorare una traccia la sposta subito sul percorso in tempo reale. Sono esclusi
  le tracce monitorate, i VSTi e le tracce MIDI armati, gli effetti esterni e alcuni plug-in, segnalati nel VST Plug-in
  Manager. — [Steinberg help, Details on ASIO-Guard](https://www.steinberg.help/r/details-on-asio-guard-in-cubase-and-nuendo)
- [CODE] `Vst::IPrefetchableSupport` (rilasciata in 3.6.5) ha tre valori: `kIsNeverPrefetchable`, `kIsYetPrefetchable`,
  `kIsNotYetPrefetchable`. Senza questa interfaccia decide l'host. I cambi si segnalano con
  `restartComponent(kPrefetchableSupportChanged)`. — [ivstprefetchablesupport.h](https://raw.githubusercontent.com/steinbergmedia/vst3_pluginterfaces/master/vst/ivstprefetchablesupport.h)
- [FORUM] Sul KVR, giugno 2026:
  - mystran: nessuna garanzia sui tempi relativi di elaborazione fra istanze, l'ordine può cambiare da un blocco
    all'altro; statistiche e display sono più sicuri delle funzioni sensibili alla latenza;
  - JonnyBMG: il suo sistema non fa elaborazione fra tracce accurata al campione, e non può farla; analizza
    all'ingresso, prima della propria latenza.

  — [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=9256883)
- [FORUM, solo titolo] Un thread si intitola "Ableton VST3 isNonRealtime() not set": Live potrebbe non segnalare
  l'offline ai VST3. — [JUCE forum](https://forum.juce.com/t/ableton-vst3-isnonrealtime-not-set/46912/2)
- [CODE] LinkBoard (SPECTRAIR, in lavorazione):
  - un writer per slot, lettori senza lock né allocazioni, numero di sequenza per frame;
  - 8 frame per slot con la posizione della timeline;
  - un lettore usa i frame finiti entro l'inizio del proprio blocco;
  - il commento presume che gli host finiscano il blocco N di ogni traccia prima di iniziare il N+1, e quindi che "two
    bounces are the same";
  - senza posizione usa il frame più recente degli ultimi 250 ms;
  - vede solo le istanze dello stesso processo.

  — `Source/Engine/ZLINK/LinkBoard.h`

### Inferences
- [INFERENCE] La premessa di LinkBoard sul blocco N non è garantita. La smentiscono tre fonti:
  - il comportamento anticipativo e fuori ordine di REAPER ([SOS](https://www.soundonsound.com/techniques/running-multiple-plug-ins));
  - il doppio percorso prefetch/tempo reale dell'ASIO-Guard ([Steinberg](https://www.steinberg.help/r/details-on-asio-guard-in-cubase-and-nuendo));
  - mystran ([KVR](https://www.kvraudio.com/forum/viewtopic.php?p=9256883)).

  La chiave giusta resta la posizione della timeline. Ma se il frame del produttore per quella posizione non c'è
  ancora, il lettore ripiega su un frame più vecchio, e due bounce possono differire. Opzioni:
  - documentare il limite;
  - leggere con un ritardo fisso D, per esempio 50-100 ms, quanto lo consente uno smoothing di decine o centinaia di ms;
  - offrire "Learn/Freeze": una curva "Make Room" appresa, salvata nello stato e congelata nel bounce, come il group
    filter appreso di smart:EQ 4. È l'unica via bit-identica.
- [INFERENCE] Mai far aspettare il thread audio un'altra istanza. Se l'host serializza le tracce nell'ordine "sbagliato"
  si blocca tutto, offline compreso.
- [INFERENCE] In Cubase una voce monitorata gira sul percorso in tempo reale, mentre il bus musica gira in prefetch,
  quindi in anticipo: leggerebbe frame vocali non ancora prodotti. Rispondere `kIsNotYetPrefetchable` quando il link è
  attivo sposterebbe l'istanza sul percorso in tempo reale, a prezzo di CPU e dropout. Non ho verificato come esporlo da
  JUCE.
- [INFERENCE] Il registro statico regge dove le istanze di SPECTRAIR stanno nello stesso processo:
  - REAPER nativo, Live 12, Cubase, e Studio One se non isola;
  - Bitwig in Within, Together, By manufacturer e By plug-in.

  Si rompe con Bitwig Individually, con REAPER in processo dedicato e con FL "Make bridged".

  Rimedio: un secondo trasporto in memoria condivisa con nome in "Local\":
  - layout versionato;
  - heartbeat e PID per gli slot orfani;
  - frame con sequenza, come Spectral Engine;
  - riconnessione silenziosa.

  La rete usata da smart:EQ 4 è più fragile: impostazioni salvate male, firewall. Basi: [Bitwig](https://www.bitwig.com/learnings/plug-in-hosting-crash-protection-in-bitwig-studio-20/),
  [FL](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/wrapper.htm),
  [sonible](https://help.sonible.com/hc/en-us/articles/13550384378780-Why-does-smart-EQ-4-jump-from-Group-view-to-Track-view-by-itself-and-the-Group-Section-starts-flickering),
  [Microsoft](https://learn.microsoft.com/en-us/windows/win32/termserv/kernel-object-namespaces)
- [INFERENCE] Un registro statico vive nel modulo: due DLL diverse (VST3 e un futuro CLAP, o due copie del .vst3) non si
  vedono. smart:EQ 4 vieta formati misti nello stesso gruppo. La memoria condivisa unirebbe anche formati diversi.
- [INFERENCE] La posizione che l'host passa è quella del blocco, ma l'audio che arriva a SPECTRAIR è già ritardato dai
  plug-in con latenza che lo precedono nella catena. Due tracce con catene diverse sono quindi sfasate della differenza
  di latenza a monte, decine di ms con un EQ a fase lineare. Lo smoothing lento lo assorbe, ma va scritto nel manuale.
- [INFERENCE] La UI dovrebbe dire quante istanze vede e avvisare quando il gruppo è vuoto ma l'host isola i plug-in. Per
  esempio: "Bitwig: usa By plug-in".

### Gaps
- Nessuna documentazione ufficiale dice se un host fa una barriera per blocco fra tracce. Bitwig, Live, Studio One e
  Pro Tools non lo dicono.
- Studio One e Pro Tools: modalità sandbox non verificate.
- REAPER: valore predefinito del buffer anticipativo. Ho visto 200 ms solo in un estratto di forum.
- Non verificato come un plug-in JUCE implementi `IPrefetchableSupport`.
- Non ho trovato una fonte primaria per il triple buffer: la ricerca si è interrotta.
- Live e isNonRealtime: ho visto solo il titolo del thread.

## 3. Brevetti: mascheramento fra tracce, comunicazione fra istanze, multicanale con gruppi

### Takeaway
La famiglia attiva e rilevante è quella iZotope, ora Native Instruments USA, "identifying and remediating sound
masking":
- quattro brevetti USA, priorità 2017-06-07, scadenza stimata 2038-05-24;
- solo Stati Uniti, più la pubblicazione PCT WO2018226418A1.

La rivendicazione più larga è la 1 di US11469731B2. Copre questi passi, su una banda e una finestra di tempo:
1. la loudness di una sorgente da sola;
2. la loudness della stessa sorgente in presenza delle altre;
3. il confronto fra le due;
4. una misura correttiva (EQ, attenuazione e altre) basata sul confronto.

Non ho trovato brevetti di Sonible, oeksound, Mastering The Mix o Steinberg su questi temi, né brevetti sulla
comunicazione spettrale fra istanze in sé. La ricerca però è incompleta per i blocchi anti-bot.

### Cited Findings
**Famiglia iZotope (Family ID 64565970).** Dati comuni ai quattro brevetti:
- inventori: McClellan, Wichern, Robertson, Wishnick, Lukin, Hines, LaPenn;
- titolare originale iZotope Inc., ora Native Instruments USA, Inc. (cambio di nome registrato il 2023-10-23);
- stato "Active", che Google indica come presunzione, non conclusione legale;
- scadenza stimata 2038-05-24.

Paesi: Stati Uniti (4 domande) più WO (1), cioè PCT/US2018/034336 pubblicata come WO2018226418A1; priorità dalla
provvisoria US 62/516,601 del 2017-06-07.

- [PATENT] **US10396744B2**: depositato 2019-01-17, concesso 2019-08-27, continuazione della PCT. Tassa del 4° anno
  pagata nel 2023 con sovrattassa. L'unica rivendicazione indipendente è la 1, un metodo:
  1. ricevere una registrazione multitraccia con tracce sincronizzate, due delle quali di strumenti diversi;
  2. calcolare la loudness della prima a più frequenze in un periodo;
  3. calcolare la loudness della seconda alle stesse frequenze;
  4. calcolare la loudness parziale della prima a una frequenza, in base alla loudness della seconda;
  5. ricavarne la "loudness loss";
  6. creare una registrazione multitraccia elaborata applicando misure basate sulla loss.

  Le dipendenti aggiungono:
  - pattern di eccitazione con FFT a risoluzione variabile;
  - soglie di udibilità e di loudness estrema;
  - soglia di mascheramento da un modello psicoacustico, in phon;
  - una GUI;
  - misure (filtraggio, mix, EQ, attenuazione, amplificazione, pan, compressione, rotazione di fase), anche automatiche;
  - più di due tracce.

  — [Google Patents US10396744B2](https://patents.google.com/patent/US10396744B2/en)
- [PATENT] **US10763812B2**: divisionale, depositato 2019-07-15, concesso 2020-09-01. Indipendenti: 1 (metodo), 12
  (supporto), 13 (sistema). Passi:
  1. identificare eventi di mascheramento della prima registrazione da parte della seconda, in un periodo e in una
     gamma di frequenze;
  2. per ogni evento, una loudness loss pari alla differenza fra la loudness in isolamento e la loudness parziale in
     presenza dell'altra;
  3. scegliere il sottoinsieme con le loss maggiori;
  4. mostrarlo in una GUI.

  Le dipendenti coprono:
  - percentili 99, 95, 90 e 80;
  - un grafico a barre dei conteggi per banda;
  - finestre e durate minime;
  - controlli EQ di ampiezza e frequenza;
  - una soglia regolabile.

  — [Google Patents US10763812B2](https://patents.google.com/patent/US10763812B2/en)
- [PATENT] **US10972065B2**: continuazione, depositato 2020-06-16, concesso 2021-04-06. Le indipendenti 1 (supporto) e
  2 (apparato) ripetono la catena del '744: loudness per frequenza, loudness parziale, loss, registrazione multitraccia
  elaborata. — [Google Patents US10972065B2](https://patents.google.com/patent/US10972065B2/en)
- [PATENT] **US11469731B2**: continuazione, depositato 2021-03-05, concesso 2022-10-11. Tassa del 4° anno pagata ad
  aprile 2026 con sovrattassa. Indipendente la 1; la 23 (apparato) e la 24 (supporto) rinviano alla 1. Passi:
  1. ricevere almeno una registrazione con più strumenti;
  2. calcolare la loudness del primo strumento in assenza degli altri, in almeno una gamma di frequenze e in un
     periodo;
  3. calcolare la sua loudness in presenza degli altri;
  4. confrontare;
  5. applicare misure in quella gamma e in quel periodo in base al confronto.

  Le dipendenti aggiungono:
  - loudness parziale, soglia di mascheramento, modello psicoacustico;
  - criteri: la differenza supera un valore o dura un tempo;
  - gamma in cui il primo strumento ha più energia;
  - misure e GUI.

  — [Google Patents US11469731B2](https://patents.google.com/patent/US11469731B2/en)
- [PATENT, estratto] **US9654869B2**, "System and method for autonomous multi-track audio processing":
  - titolari LANDR Audio Inc. e Queen Mary University of London; richiedente MixGenius Inc.;
  - inventori fra cui Joshua D. Reiss;
  - concesso 2017-05-16, priorità GB 1208012.3 del 2012-05-08;
  - rivendicazioni: estrarre caratteristiche da più tracce e fissare per ciascuna una funzione di controllo secondo
    regole;
  - descrizione: mascheramento stimato dalla sovrapposizione di centroide e spread spettrali, con shelving e notch.

  Stato e rivendicazioni complete non letti. — [Google Patents US9654869](https://patents.google.com/patent/US9654869);
  [uspto.report](https://uspto.report/patent/grant/9,654,869)
- [PATENT, estratto] **WO2015035492A1**, "System and method for performing automatic multi-track audio mixing": un
  "de-masker" confronta bande corrispondenti fra tracce e mantiene uno scarto. Esempio: −3 dB su una banda della
  chitarra per tenere 5 dB sotto la voce. Richiedente non confermato. — [Google Patents WO2015035492A1](https://patents.google.com/patent/WO2015035492A1/en)
- [PATENT, estratto] **US20040008851A1**, "Digital compressor for multi-channel audio system": raggruppa i canali
  surround, per esempio fronte legato al retro con LFE isolato, o centro isolato per i dialoghi. Non ho potuto
  confermare titolare, concessione (forse US7650002B2) e stato. — [RPX insight](https://insight.rpxcorp.com/pat/US20040008851A1)
- [PATENT, estratto] Altri risultati affini, non verificati:
  - GB2595222A (Waves Audio): DAW con suggerimenti di elaborazione;
  - US10983842B2: plug-in DSP in un processo separato, con un collegamento bidirezionale host-processo;
  - US20180190250A1: tablet che comanda plug-in incapsulati.

  — [US20150117685A1, dove compare GB2595222A](https://patents.google.com/patent/US20150117685A1/en);
  [US10983842 PDF](https://patentimages.storage.googleapis.com/44/38/27/46db31d21de210/US10983842.pdf), non scaricato;
  [US20180190250A1](https://patents.google.com/patent/US20180190250A1/en)
- [PAPER, estratto] Ricerca accademica recente:
  - TheMasker (SMC 2024), un VST3 che calcola una soglia di mascheramento dal sidechain e alza con un EQ dinamico le
    componenti sotto soglia;
  - un articolo MDPI Signals 2024 sull'EQ cross-adattivo fra tracce.

  — [SMC 2024](https://smcnetwork.org/smc2024/papers/SMC2024_paper_id126.pdf); [MDPI Signals](https://mdpi.com/2624-6120/5/4/35)

### Inferences
- [INFERENCE, non parere legale] Cosa evitare, per i brevetti iZotope:
  - ('731) calcolare, per la sorgente da proteggere, una loudness "da sola" e una "in presenza" delle altre (loudness
    parziale o mascherata) in una banda e in una finestra, confrontarle e agire in base al confronto. Vale sia via
    sidechain sia via istanze collegate;
  - ('744 e '065) la catena loudness per frequenza di due tracce, loudness parziale, loudness loss, multitraccia
    elaborato;
  - ('812) un display che sceglie e mostra gli eventi di mascheramento con la loss più alta, per esempio un
    percentile alto.
- [INFERENCE] La regola Unmask/ZLINK attuale confronta livelli di densità di potenza, in dB, per bin:
  - "presence": la chiave sopra il proprio fondo e vicina al proprio massimo;
  - "competition": il principale meno la chiave;
  - due smoothstep.

  Non calcola né la loudness parziale della chiave in presenza del principale né una loudness loss. Linguisticamente è
  una strada diversa dalle rivendicazioni. Ma come si interpretano "loudness" e "in the presence of" è una questione
  legale.

  Prudenza:
  - tenere la regola a rapporti di livello;
  - non collegare a quella decisione un modello psicoacustico di loudness parziale o di pattern di eccitazione (per
    esempio `ZAPE/MaskingModel`);
  - non mostrare classifiche di "loudness loss";
  - documentare con data le scelte nel repo;
  - chiedere un parere di libertà d'uso prima di un marketing rivolto agli USA.

  — `Source/Engine/SpectrairEngine.cpp` righe 808-849
- [INFERENCE] La famiglia elenca solo Stati Uniti e WO. I termini PCT per entrare nelle fasi nazionali (30-31 mesi dal
  2017-06-07, cioè tra fine 2019 e inizio 2020) sono scaduti, quindi non possono nascere membri EP o IT. Il rischio
  riguarda produzione, uso, vendita o importazione negli USA.
- [INFERENCE] Per US10396744B2 la finestra della tassa dei 7,5 anni si è aperta il 2026-08-27. Il termine ordinario è
  il 2027-02-27, con sovrattassa fino al 2027-08-27. È la regola generale USPTO, non verificata sul fascicolo: se la tassa
  non venisse pagata il brevetto decadrebbe. Gli altri tre restano in vigore almeno fino alle prossime scadenze.
- [INFERENCE] Collegare canali surround in gruppi, con LFE e centro isolabili, è tecnica nota almeno dal 2003-2004
  (US20040008851A1). Se concessa, sarebbe già scaduta per durata. Non ho trovato brevetti su soothe3.

### Gaps
- Nessun brevetto trovato per Sonible, oeksound, Mastering The Mix o Steinberg su mascheramento fra tracce, istanze
  collegate o soppressione di risonanze multicanale. Le ricerche erano con il motore web limitato a patents.google.com;
  la ricerca diretta per assegnatario era bloccata. Assenza di risultati non vuol dire assenza di brevetti. Neppure le
  recensioni di soothe3 lette parlano di "patent pending".
- Assegnatario, stato e rivendicazioni di US9654869B2, WO2015035492A1, US20040008851A1/US7650002B2 e GB2595222A: non
  verificati per i blocchi.
- Nessuna ricerca nel registro EPO o nel DPMA.
- Nessuna ricerca per CPC (G10H, H04S, G06F 9/54) sulla comunicazione fra istanze.
- Nessuna verifica su Yamaha, Dolby, Avid o Steinberg per l'analisi collegata multicanale.
- Serve un'analisi professionale di libertà d'uso.

## 4. soothe3 multicanale e il surround negli altri prodotti

### Takeaway
soothe3 arriva al 9.1.6 con cinque insiemi di canali:
- LR, C, LFE, Surround (wide, side, rear) e Ceiling (top front, middle, rear);
- per ogni insieme: profondità, bypass, solo e delta;
- legame su tre livelli: tutti gli insiemi (link all), dentro un insieme (group link), dentro una coppia stereo;
- la profondità di un insieme ne pesa anche l'analisi;
- bande assegnabili a coppie o insiemi;
- meter per canale.

Pro-Q 4 arriva al 9.1.6, a seconda di DAW e formato, ed esclude l'LFE per default. Neutron arriva al 7.1. Per smart:EQ
4 e Ozone 12 non ho trovato documentazione. SPECTRAIR oggi accetta solo mono e stereo.

### Cited Findings
- [MANUAL] soothe3, manuale modificato il 2026-12-07:
  - supporta surround e multicanale fino al 9.1.6, ma non elenca le disposizioni accettate;
  - su una traccia multicanale compare un pannello a destra del grafico, con la configurazione corrente;
  - insiemi: LR; C; LFE; Surround (surround wide, side e rear, se presenti); Ceiling (top front, top middle e top rear).

  — [oeksound soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] soothe3, controlli per insieme:
  - abilitare o escludere l'elaborazione, solo, delta;
  - scalare la profondità: abbassarla riduce anche il peso dell'insieme nell'analisi collegata.

  Link all:
  - al 100 % gli insiemi inclusi ricevono la stessa riduzione, basata sulla somma delle rilevazioni di tutti i canali e
    scalata dalla profondità di ciascun insieme;
  - si attiva per singolo insieme.

  Group link:
  - regola quanto si legano i canali dentro un insieme;
  - per un insieme esclude il link all;
  - LR e C contano come un solo insieme;
  - L e R restano separabili.

  Il link e il focus stereo valgono per tutte le coppie stereo. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] soothe3: le bande si assegnano a singole coppie stereo o a insiemi. I meter mostrano la riduzione massima per
  canale. Passando sopra un meter si vede la riduzione della coppia, con Ctrl quella del singolo canale. Il clic
  esclude una coppia, Ctrl-clic un solo canale. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] soothe3 non documenta il sidechain in multicanale né un trattamento speciale dell'LFE. La latenza non dipende
  dai canali: 2304, 0 o 3456 campioni a 44,1/48 kHz. Le impostazioni globali valgono per tutte le istanze ("Always
  render on ultra", "Low latency for all instances"). — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [OFFICIAL] Versioni di soothe3: 1.0.3 del 2026-05-19, poi 1.1.2 del 2026-12-16. Dato ripreso dalla nota precedente del
  progetto, pagina non riaperta. — [oeksound changelog](https://oeksound.com/changelog/soothe3)
- [MANUAL] Pro-Q 4:
  - supporta i formati surround e immersivi importanti fino al 9.1.6 Dolby Atmos, secondo DAW e formato;
  - l'interfaccia si adatta, e il meter d'uscita mostra tutti i canali con etichette;
  - un pannello sceglie gli altoparlanti per banda: di default tutti tranne gli LFE, che il pulsante All include o
    esclude;
  - si seleziona una fila o un singolo altoparlante, più un piazzamento L, R, M o S;
  - L/R e C si combinano in un solo insieme;
  - in surround niente panning d'uscita;
  - i preset con altoparlanti assenti disattivano le bande, finché non si ripristina il piazzamento.

  — [FabFilter Pro-Q 4, Surround and Dolby Atmos](https://www.fabfilter.com/help/pro-q/using/surround)
- [OFFICIAL, estratto; la pagina ora reindirizza] Neutron 5 porta il surround a tutti i moduli, fino al 7.1. — [iZotope Neutron surround](https://izotope.com/en/products/neutron/features/surround.html)
- [MANUAL] Nell'Unmask di Neutron (4.0.2) il pulsante LFE compare sulle tracce 5.1 e 7.1. Spento, l'LFE passa senza
  elaborazione, con compensazione della latenza. — [Neutron 4 Help, Unmask](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/unmask/index.html)
- [CODE] SPECTRAIR oggi accetta in `isBusesLayoutSupported` solo mono o stereo per il bus principale, e mono, stereo o
  disabilitato per il sidechain. — `Source/Plugin/PluginProcessor.cpp` righe 18-21 e 43-53

### Inferences
- [INFERENCE] Uno schema per SPECTRAIR, allineato a soothe3 e a Pro-Q 4:
  - insiemi per ChannelType: LR; C; LFE; Surround (Ls/Rs, Lss/Rss, Lsr/Rsr, Lw/Rw); Heights (tutti i top);
  - Lc/Rc delle disposizioni ITU sono frontali: proporli con LR+C;
  - LFE escluso per default, come Pro-Q 4, con passaggio compensato in latenza, come Neutron;
  - link all, group link e link della coppia, con peso dell'analisi proporzionale alla profondità, come soothe3;
  - bande assegnabili a insiemi o coppie;
  - meter per canale.
- [INFERENCE] Il sidechain può restare mono o stereo e pilotare tutti gli insiemi. Il frame di ZLINK di un'istanza
  multicanale può essere la somma di potenza dei canali collegati, LFE escluso, così i 120 punti restano uguali per
  tutte le istanze.
- [INFERENCE] Un vantaggio su soothe3 sarebbe documentare il sidechain multicanale e l'LFE, che oeksound lascia non
  documentati.

### Gaps
- smart:EQ 4 e Ozone 12: supporto surround non documentato nelle fonti trovate. Il centro assistenza Sonible non ne
  parla.
- soothe3: elenco delle disposizioni, sidechain e LFE non documentati.
- Neutron 5: il dato "7.1" è solo un estratto.

## 5. VST3 e JUCE: disposizioni, ordine dei canali, negoziazione, insidie

### Takeaway
In VST3 una disposizione è una maschera di bit, e l'ordine dei canali segue la posizione dei bit:
- 7.1.4 è `k71_4`: L R C Lfe Ls Rs Sl Sr Tfl Tfr Trl Trr;
- il 9.1.6 ha due varianti: `k91_6` ("9.1.6 ITU", con Lc/Rc) e `k91_6_W` ("9.1.6", Atmos, con Lw/Rw).

JUCE (master, licenza JUCE 9):
- ha `create7point1point4()`, `create9point1point6()` (oggi `k91_6_W`) e le varianti `...ITU()`;
- il wrapper rimappa ogni bus dall'ordine VST3 all'ordine JUCE;
- l'ordine effettivo nel buffer va letto con `getTypeOfChannel(i)`.

L'host chiede le disposizioni con `isBusesLayoutSupported`. Insidie:
- host che non rispettano la disposizione richiesta;
- l'LFE che non è sempre all'indice 3;
- "Ls/Rs" che indica posizioni diverse in 5.1 e 7.1.

### Cited Findings
- [CODE] `vstspeaker.h` (vst3_pluginterfaces master). Bit:
  - L 0, R 1, C 2, Lfe 3, Ls 4, Rs 5, Lc 6, Rc 7;
  - S/Cs 8, Sl 9, Sr 10, Tc 11;
  - Tfl 12, Tfc 13, Tfr 14, Trl 15, Trc 16, Trr 17;
  - Lfe2 18, M 19, Tsl 24, Tsr 25, Lcs 26, Rcs 27;
  - Lw 59, Rw 60.

  Disposizioni:
  - `k51` = L R C Lfe Ls Rs;
  - `k71Music` = L R C Lfe Ls Rs Sl Sr;
  - `k71Cine` = L R C Lfe Ls Rs Lc Rc;
  - `k71_2` = 7.1 + Tsl Tsr;
  - `k71_4` = 7.1 + Tfl Tfr Trl Trr;
  - `k71_6` = `k71_4` + Tsl Tsr;
  - `k91_4` / `k91_6` aggiungono Lc Rc (e Tsl Tsr);
  - `k91_4_W` / `k91_6_W` usano Lw Rw al posto di Lc Rc.

  Stringhe: `kString91_6` = "9.1.6 ITU", `kString91_6_W` = "9.1.6". `k91Atmos` è definito come `k71_2`, in disaccordo
  col suo commento. Gli helper scorrono i bit dal basso, quindi l'indice del canale segue la posizione del bit. — [vstspeaker.h](https://raw.githubusercontent.com/steinbergmedia/vst3_pluginterfaces/master/vst/vstspeaker.h)
- [CODE] `juce::AudioChannelSet` (master, JUCE 9), `ChannelType`:
  - left 1, right 2, centre 3, LFE 4;
  - leftSurround 5, rightSurround 6, leftCentre 7, rightCentre 8, centreSurround 9;
  - leftSurroundSide 10, rightSurroundSide 11;
  - topMiddle 12, topFrontLeft 13, topFrontCentre 14, topFrontRight 15, topRearLeft 16, topRearCentre 17,
    topRearRight 18;
  - LFE2 19, leftSurroundRear 20, rightSurroundRear 21, wideLeft 22, wideRight 23;
  - topSideLeft 28, topSideRight 29;
  - poi gli ambisonici e i canali bottom.

  `create7point1point4()` è "Dolby Atmos 7.1.4", equivalente a `k71_4` e a `kAudioChannelLayoutTag_Atmos_7_1_4`.
  `create9point1point6()` ora corrisponde a `k91_6_W`. Le vecchie versioni dell'SDK VST3 avevano solo i layout ITU,
  oggi disponibili come `create9point1point6ITU()` e simili. — [juce_AudioChannelSet.h](https://raw.githubusercontent.com/juce-framework/JUCE/master/modules/juce_audio_basics/buffers/juce_AudioChannelSet.h)
- [CODE] `juce_VST3Common.h`:
  - `getSpeakerType` e `getChannelType` mappano, fra gli altri: leftSurround→`kSpeakerLs`, leftSurroundSide→`kSpeakerSl`,
    leftSurroundRear→`kSpeakerLcs`, wideLeft→`kSpeakerLw`, topSideLeft→`kSpeakerTsl`, topMiddle→`kSpeakerTc`;
  - il "centre" di un set mono diventa `kSpeakerM`;
  - un `layoutTable` traduce le disposizioni con nome (`k71Music`, `k71Cine`, `k71_2`, `k71_4`, `k91_4`, `k91_6`, `_W`)
    nei canali JUCE in ordine VST3;
  - `ChannelMapping` rimappa ogni bus dall'ordine VST3 all'ordine JUCE.

  Il wrapper contiene anche commenti su host difettosi:
  - WaveLab conta male ingressi e uscite;
  - alcuni host cambiano la disposizione mentre il plug-in è attivo;
  - un commento segnala il caso in cui l'host ignora la disposizione richiesta.

  — [juce_VST3Common.h](https://raw.githubusercontent.com/juce-framework/JUCE/master/modules/juce_audio_processors_headless/format_types/juce_VST3Common.h)
- [CODE] JUCE, negoziazione:
  - `isBusesLayoutSupported` risponde quando l'host prova le disposizioni con `checkBusesLayoutSupported`; di default
    accetta tutto;
  - `canApplyBusesLayout` si chiama solo a elaborazione ferma;
  - `getChannelLayoutOfBus` dà la disposizione corrente.

  — [juce_AudioProcessor.h](https://raw.githubusercontent.com/juce-framework/JUCE/master/modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h)
- [MANUAL] Pro-Q 4 avverte che il supporto fino al 9.1.6 dipende da DAW e formato. — [FabFilter Pro-Q 4, Surround](https://www.fabfilter.com/help/pro-q/using/surround)
- [FORUM, estratto] In Cubase un utente faceva arrivare l'LFE al renderer Atmos solo attraverso un gruppo 7.1.2. Gli
  oggetti non portano LFE. — [forum Steinberg](https://forums.steinberg.net/t/why-is-routing-lfe-signal-to-atmos-renderer-so-hard/768842)
- [PRESS, estratto] Il bed fisso 7.1.2 corrisponde ai primi 10 canali di un file ADM. — [Sweetwater](https://www.sweetwater.com/insync/dolby-atmos-terminology-for-professionals/)

### Inferences
- [INFERENCE] Disposizioni da accettare, con ingresso uguale all'uscita:
  - mono, stereo, LCR, quad;
  - 5.0, 5.1, 6.0/6.1, 7.0, 7.1 (sia Music sia SDDS/Cine);
  - 5.1.2, 5.1.4, 7.0.2, 7.1.2, 7.0.4, 7.1.4, 7.0.6, 7.1.6;
  - 9.0.4, 9.1.4, 9.0.6 e 9.1.6, in entrambe le varianti ITU e `_W`.

  Sidechain: disabilitato, mono, stereo, oppure uguale al principale (sommato per la chiave). Rifiutare i casi in cui
  ingresso e uscita sono diversi.
- [INFERENCE] Non usare mai indici fissi. All'inizio di ogni `prepareToPlay` e a ogni cambio di layout:
  - costruire la tabella canale→insieme da `getChannelLayoutOfBus(true, 0).getTypeOfChannel(i)`;
  - controllare che il numero di canali del buffer coincida.

  L'elenco nei commenti di JUCE non è per forza l'ordine del buffer, perché il set è una maschera per tipo. Il "Ls/Rs"
  di VST3 è il surround nel 5.1 ma il retro nel 7.1 Music, e JUCE lo traduce col `layoutTable`.
- [INFERENCE] Test da prevedere:
  - pluginval con le disposizioni multicanale;
  - un host che non rispetta la richiesta, verificando l'uscita silenziosa senza crash;
  - Cubase/Nuendo con bed 7.1.2 e 7.1.4 verso il renderer;
  - REAPER con 16 canali.

### Gaps
- Nessuna lista ufficiale delle disposizioni offerte da ciascun DAW: Live 12, FL Studio, Studio One, Bitwig.
- Non verificato l'ordine dei canali nel buffer JUCE per ogni disposizione: va misurato con un test.
- Comportamento del Dolby Atmos Renderer: la guida PDF non è stata aperta.

## 6. LFE, centro e CPU attesa a 16 canali

### Takeaway
Le convenzioni convergono:
- l'LFE si tratta a parte: escluso per default in Pro-Q 4, insieme a sé in soothe3, bypass compensato in Neutron;
- Dolby lo vuole limitato in banda (brickwall a 120 Hz nell'encoder, filtro di monitor a 80 Hz) e lo calibra +10 dB;
- BS.1770 lo esclude dalla loudness;
- il centro si lega volentieri a L/R, come LR+C in soothe3 e Pro-Q 4.

Nessun concorrente pubblica la CPU multicanale. Le misure stereo di SPECTRAIR (3,9 % di un core in Balanced, 5,1 % in
Zero Latency) danno, in scala lineare, circa 31 % e 41 % di un core a 16 canali e 48 kHz, prima di risparmiare
sull'analisi collegata.

### Cited Findings
- [OFFICIAL] Dolby:
  - l'LFE va limitato in banda;
  - l'encoder Dolby Digital lo taglia a muro a 120 Hz;
  - i decoder consumer gestiscono i bassi a 80, 100 o 120 Hz;
  - per replicare l'ascolto consumer raccomanda un filtro di almeno terzo ordine a 80 Hz nel percorso LFE;
  - l'LFE si calibra 10 dB sopra i canali principali nelle bande da 20 a 80 Hz.

  Pagina senza data. — [Dolby Professional, Atmos Design Studio](https://professional.dolby.com/en-in/gaming/tutorial/atmos-design-studio/)
- [MANUAL] Pro-Q 4 esclude l'LFE per default. L/R e C si uniscono con un clic. — [Pro-Q 4, Surround](https://www.fabfilter.com/help/pro-q/using/surround)
- [MANUAL] soothe3 ha l'LFE come insieme a sé, e conta LR+C come un solo insieme per il group link. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] L'Unmask di Neutron 4.0.2 lascia passare l'LFE, se spento, con compensazione di latenza. — [Neutron 4 Help, Unmask](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/unmask/index.html)
- [PAPER] BS.1770-5 esclude l'LFE dalla loudness. Pesa L, R e C 1,0 e Ls/Rs 1,41 (+1,5 dB). Nell'allegato 3, 1,41 vale
  per elevazione sotto 30° e azimut fra 60° e 120°. Dato dalla nota precedente del progetto, PDF non riaperto. — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf);
  `docs/research/research_notes/Tecniche DSP per SPECTRAIR seconda versione/zero_latency_eq_loudness.md` righe 288-291
- [CODE] Misure del progetto in stereo:
  - Balanced 3,9 % di un core, il migliore di 15-45 passaggi, come nella v0.2;
  - Zero Latency 5,1 % contro il 3,6 % della v0.2.

  — `docs/DEVELOPMENT_LOG.md` righe 261-262; `docs/research/research_notes/Gara concorrenti e quarta versione/dsp_quality.md` riga 268
- [MANUAL] soothe3 e Pro-Q 4 non danno dati di CPU multicanale. soothe3 dice che il soft bypass non risparmia CPU. — [soothe3 manual](https://oeksound.com/manuals/soothe3);
  [Pro-Q 4, Surround](https://www.fabfilter.com/help/pro-q/using/surround)
- [MANUAL] Il bridge di FL Studio costa circa 1-2 % di CPU per plug-in. "Individually" di Bitwig è la modalità più pesante
  per la memoria. — [FL Studio](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/wrapper.htm);
  [Bitwig](https://www.bitwig.com/learnings/plug-in-hosting-crash-protection-in-bitwig-studio-20/)

### Inferences
- [INFERENCE] Stima della CPU:
  - la STFT di analisi e sintesi è per canale, quindi cresce in modo lineare: 16 canali sono 8 volte lo stereo;
  - circa 31 % (Balanced) e 41 % (Zero Latency) di un core a 48 kHz, circa il doppio a 96 kHz;
  - con l'LFE escluso sono 15/16 di questo;
  - la rilevazione collegata per insieme toglie parte del costo di analisi, ma non le FFT di sintesi.

  Le cifre vanno misurate con il benchmark del progetto su 7.1.4 e 9.1.6.
- [INFERENCE] Leve:
  - SIMD fra canali, che il progetto usa già fra i due canali stereo nel banco;
  - analisi condivisa per insieme;
  - LFE in un percorso leggero, solo ritardo o un filtro sotto 120 Hz;
  - niente thread propri nel plug-in, perché l'host già parallelizza le tracce.
- [INFERENCE] Pesi dell'analisi collegata: la profondità per insieme di soothe3, più un default ispirato a BS.1770
  (surround 1,41, LFE escluso, heights 1,0). Centro collegato a LR per default nelle voci Atmos musicali, dove spesso
  porta la voce. Va verificato all'ascolto.

### Gaps
- Nessun dato pubblico di CPU multicanale per soothe3, Pro-Q 4 o Neutron.
- Nessuna misura di SPECTRAIR oltre lo stereo.
- Nessuna fonte su quanto il centro debba legarsi a L/R nella musica Atmos.

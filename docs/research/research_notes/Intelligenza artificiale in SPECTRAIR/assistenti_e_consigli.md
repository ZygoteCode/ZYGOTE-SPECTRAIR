# Assistenti che ascoltano e propongono impostazioni

> Ricerca del 26/12/2026 per ZYGOTE SPECTRAIR: circa 40 ricerche e 60 pagine aperte, nessuna prova e nessun addestramento.
> **Etichette:** [V] pagina primaria aperta (lo strumento ne dà un estratto, non il testo integrale); [V, recensione] e
> [V, forum] fanno fede solo per il giudizio di chi scrive; [S] visto solo in un risultato di ricerca; [nota] già in una nota
> del progetto, non riletto; [I] deduzione o conto a mano; n.d. non documentato nelle pagine lette. Le altre sigle fra
> parentesi quadre sono link.

## In sintesi

1. **Verdetto.** Riconoscere la sorgente e caricare un profilo è scontato e non alza la qualità. Fra i consigli, una rete può
   aggiungere qualcosa in un solo posto, il giudice di LEARN, e solo se batte le regole in un ascolto alla cieca [I].
2. Un assistente sceglie un punto fra «quanto tolgo» e «quanto altero»; non migliora lo scambio. Lo migliorano le decisioni per
   banda e per istante accanto al DSP [I] (§7).
3. Dei 15 assistenti in tabella, tre dichiarano una rete neurale nelle pagine ufficiali lette: pure:EQ, Curves AQ, AI-Loudener [V].
4. Nessuna pagina letta descrive una ricerca che prova molte impostazioni nel motore, come fa LEARN, né cita prove d'ascolto [I].
5. Gli utenti apprezzano velocità e secondo parere; lamentano acuti spinti, troppa elaborazione, resa debole su bus e mix (§2).
6. Prevedere direttamente i parametri è rischioso: in un test del 2026 due dei tre modelli di questo tipo hanno preso voti più
   bassi del suono non trattato [V] [llmtools].
7. Una ricerca che parte da una previsione la migliora; che il giudice debba essere una rete non è dimostrato (§4).
8. L'ottimizzatore sfrutta il giudice: con 4.097 prove si è avvicinato secondo il giudice e allontanato dal bersaglio vero [V] [tape].
9. Un giudice generico come Audiobox Aesthetics lavora in mono a 16 kHz [V] [mixagent]: sopra gli 8 kHz, dove sta gran parte
   dell'aria, non sente nulla [I].
10. Brevetti: il LEARN di oggi va confrontato con Shure US12671941B2 e Fraunhofer WO2021239255; una rete che dà parametri entra
    nel terreno di Adobe, Yamaha e Sony (§6).

## 1. Prodotti

| Prodotto | Ascolta | Riconosce | Imposta | Rete dichiarata | Resta all'utente |
|---|---|---|---|---|---|
| Ozone 12, Master Assistant [V] [oz12] | la parte più forte, fino a 60 s [V, recensione] [sos-oz12] | il genere, per tentativo; circa 37 bersagli | EQ, dinamica, loudness, larghezza, Clarity, Stabilizer | machine learning, senza dettagli | macro, moduli, bersaglio proprio |
| Neutron 5, Mix Assistant [V, recensione] [sos-n5]; manuale v4 [V] [n4-man] | la traccia, tempo breve non precisato | v4: lo strumento si sceglie da una libreria | EQ, Sculptor, compressore, exciter, larghezza | v4: no; v5 non verificato | quattro macro, moduli |
| Nectar 4, Vocal Assistant [V, recensione] [sos-nectar] | la voce, durata n.d. | n.d. | EQ verso un profilo vocale, compressore, riverbero, delay | n.d. | forma, intensità, riferimento |
| RX 11, Repair Assistant [S] [rx] | durata n.d. | clipping, click, ronzio, rumore, riverbero, sibilanti; il materiale lo indica l'utente | moduli di restauro | machine learning | manopole per problema |
| smart:EQ 4 [V] [smarteq] | almeno 6 s di audio attivo | no, profilo scelto | curva di EQ, fissa o adattiva | IA, nessuna rete citata | portata, lisciatura, riferimento |
| smart:comp 3 [V] [smartcomp] | durata n.d. | no, profilo scelto | soglia, ratio, attack, release | IA, nessuna rete citata | una mappa di assetti completi in cui spostarsi |
| pure:EQ [V] [pureeq] | pochi secondi | no, profilo scelto | curva di EQ che si adatta | **sì** | stile, portata, intensità |
| SSL autoSeries, motore sonible [V, recensione] [sos-ssl] | 10 s | no, profilo e stile scelti | tutti i controlli | IA, non spiegata | confronto col suggerimento, distanza visibile sui controlli |
| Curves AQ [V] [aq] | durata n.d. | quattro zone dello spettro | cinque curve fra cui scegliere | **sì** | curva, quantità, statico o dinamico |
| StudioVerse, ricerca AI [V, recensione] [sos-sv] | pochi secondi | il tipo di sorgente | nulla: elenca catene pronte | machine learning, secondo la recensione | la scelta |
| LANDR Mastering Plugin [V] [landr] | durata n.d. | n.d. | la pagina non dice quali controlli muova | IA, nessun dettaglio | stile, livelli |
| AI-Loudener [V] [ailoud] | 3,5 s della parte più piena | n.d. | parametri interni | **sì**, convoluzionale | Drive |
| Logic Pro, Mastering Assistant [V] [apple] | tutto il progetto o una sezione | n.d. | EQ, loudness, larghezza | non citata | carattere, quantità, rianalisi |
| Pro-Q 4, EQ Match [V] [eqmatch] | ingresso e riferimento, circa 30 s | no | numero e tipo di bande | non citata | dettaglio |
| RESO [V] [reso] | durata n.d. | picchi che sporgono dai vicini | nodi con la riduzione suggerita | no: statistica | quali nodi attivare |

RESO è la funzione più vicina a LEARN [I]. Senza consigli sulle impostazioni: soothe3 e bloom ([analisi competitiva][comp]);
Accentize, dove la rete elabora l'audio [S] [acc]; Gullfoss, modello percettivo il cui produttore esclude il machine learning
[S] [gull]. smart:chain propone un'intera catena e dichiara IA senza dettagli [V] [chain]. Focusrite FAST è fuori produzione: la
pagina del prodotto rimanda a un avviso con quel titolo, non leggibile [V] [fast].

Dove l'interno è documentato, è semplice: Ozone 9 misura la somiglianza a dieci generi, la fonde in una curva bersaglio e usa il
fattore di cresta per decidere sulla dinamica, su almeno 30 s di ascolto [V] [oz9].

## 2. Utenti

Campioni piccoli; Reddit e Gearspace non letti.

- **Troppa elaborazione.** Ozone 10/11, 2023: un utente lamenta che carichi quasi tutti i moduli nuovi anche su mix buoni, un
  altro concorda [V, forum] [kvr-oz11].
- **Acuti spinti.** Ozone 12, 2026: due utenti; per uno, ripassare un mix già brillante lo schiarisce ancora [V, forum] [kvr-oz12].
- **Sempre uguale.** Neutron, 2016: un utente vede le stesse impostazioni per lo stesso strumento, soglia a parte; un altro ottiene
  EQ diversi da batterie diverse [V, forum] [kvr-n]. Lamentela contestata, non provata [I].
- **Bus e mix.** Neutron 5 convince sulle tracce singole ed è a volte aggressivo sul bus di batteria, forse per l'ascolto breve
  [V, recensione] [sos-n5]; StudioVerse rende meno sui mix interi [V, recensione] [sos-sv].
- **Prova diretta.** Neutron 5 contro un fonico su tre brani: fonico preferito due volte, un pareggio, a giudizio dell'autore. Voce
  aspra, stereo largo, sintetizzatori riconosciuti male; bene equilibrio e chiarezza [V, recensione] [mr].
- **Lodi.** Buon punto di partenza per tre utenti nel 2023 [V, forum] [kvr-oz11], secondo parere per due nel 2026 [V, forum]
  [kvr-oz12]; proposte SSL sensate, mai drastiche [V, recensione] [sos-ssl].
- **Studi.** Ai dilettanti bastano risultati discreti; semi-professionisti e professionisti vogliono controllo [V] [uso23]. Cinque
  professionisti osservati nel 2026 mettono prima la velocità; l'opacità pesa quando il risultato non piace, perché non si sa come
  correggerlo [V] [uso26].

## 3. Scienza: che cosa ha battuto un metodo semplice, all'ascolto

| Studio | Ascoltatori | Esito |
|---|---|---|
| DeepAFx, mastering, 2021 [V] [deepafx] | 17 | mediana 0,88 contro 0,79 di un servizio online commerciale; p ≈ 0,038, non significativo alla soglia usata |
| ST-ITO, 2024 [V] [stito] | 23 | regole semplici migliori sugli stili facili, peggiori sulle catene; ricerca alla pari con la rete diretta, meglio in 3 casi su 10 |
| Text2FX, 2024 [V] [text2fx] | 167 | voti positivi: EQ 45–48 % contro 22 % di parametri a caso; riverbero 52–53 % contro 49 % |
| EQ automatico di Native Instruments, 2024 [V] [ni] | 26, interni | quasi 2 a 1 sul non trattato; nessun metodo semplice a confronto |
| LLM2Fx-Tools, 2026 [V] [llmtools] | 16 | 62,8 su 100; DeepAFx-ST 54,8; **nessun effetto 39,1**; multi-task 34,9; regressione 16,2 |
| Mix automatico, 2022 [V] [automix] | 14 professionisti | pari al mix umano, superiore in chiarezza |
| MEGAMI, mix, 2025 [V] [megami] | 12 | vicino al mix umano; in alcuni brani va bene anche il solo pareggio di loudness |

Senza prova d'ascolto: DeepAFx-ST nella versione letta [V] [deepafx-st], Diff-MST [V] [diffmst], LLM2Fx [V] [llm2fx]. L'unico
studio trovato sulle risonanze (150 estratti, 15 professionisti) riporta scelte leggere e reti migliori di una costante [nota] [n-learn].

Il confronto con le regole o con il non fare nulla manca spesso; dove c'è, le regole reggono sui compiti semplici [I]. I risultati
vicini all'uomo riguardano livelli, EQ e riverbero di molte tracce, non le impostazioni di un plug-in [I].

## 4. Giudice più ricerca

**A favore**
- Previsione e poi ricerca: la ricostruzione sale da 18,2 a 22,6–23,1 dB (SI-SDR) su catene fino a tre effetti per chitarra. Il
  giudice è una misura scritta a mano; nessun ascolto [V] [pred-ric].
- ITO-Master: affinare dopo la previsione alza la somiglianza percepita (10 ascoltatori, p < 0,05), ma un'altra misura di qualità
  peggiora e il numero di passi va dosato [V] [itomaster].
- Una distribuzione ricavata da 365 preset riduce di un terzo l'errore sui parametri di ST-ITO; all'ascolto (16 persone) la ricerca
  ha la media più alta e la regressione la più bassa, senza significatività (p = 0,117) [V] [prior].
- MixAgent: rilevatore e critico addestrati (45.657 critiche) riducono l'errore del 19 %; critici generici migliorano il mix solo
  nel 42–52 % dei casi [V] [mixagent], cioè circa a caso [I].

**Contro**
- TAPE: dopo 4.097 prove l'errore è 2,91, contro 1,12 di una sola previsione e 2,34 del suono non trattato; CMA-ES pari alla
  ricerca casuale [V] [tape].
- Una rete addestrata solo sul PESQ sale a 3,82 (2,78 il riferimento) e dieci esperti la mettono ultima, sotto il segnale
  rumoroso [V] [pesq].
- Un giudice estetico alza i voti (14 ascoltatori), ma spinto troppo toglie varietà [V] [smart].
- Sette giudici generali concordano con le preferenze umane nel 54–71 % di 733 coppie di canzoni generate [V] [musecritic].

**Difese** [I]: giudice addestrato sulle uscite di questo motore, compresi i candidati «furbi» trovati dalla ricerca; intervalli
musicali; pochi candidati; limiti sul danno fuori dal giudice; una seconda misura mai ottimizzata; il non intervento sempre in gara.

## 5. Riconoscere sorgente e problema

| Modello | Dimensione | Ingresso | mAP su AudioSet | Licenza dei pesi |
|---|---|---|---|---|
| EfficientAT mn04 / mn10 [V] [effat] | 0,98 / 4,88 M parametri | 32 kHz [V] [effat-p] | 0,432 / 0,471 | repository MIT, pesi non citati |
| PANNs MobileNetV1 / Cnn14 [V] [panns] | 24 / 327 MB | n.d. | 0,389 / 0,431 | CC BY 4.0 |
| YAMNet [V] [yamnet] | 3,7 M; 69 M moltiplicazioni ogni 0,96 s | 16 kHz mono | 0,306 | n.d. |
| OpenL3 [V] [openl3] | n.d. | n.d. | n.d. | CC BY 4.0, codice MIT |
| CLAP di LAION [V] [clap] | n.d. | 48 kHz | n.d. | n.d.; versione musicale Apache 2.0 [V] [clap-m] |
| Essentia [V] [essentia] | n.d. | 16 kHz | n.d. | CC BY-NC-SA 4.0, non commerciale |

- **Strumento:** una rete da circa 2 M parametri arriva al 79 % e confonde le classi vicine [V] [ni].
- **Parlato o cantato:** oltre il 90 % su 2 s già nel 2005 [S] [sing05].
- **Aspro, rimbombante, spento, stanza rumorosa:** nessun archivio pubblico etichettato trovato. Esistono regressioni sul timbro, con
  correlazioni di rango 0,74–0,84 per profondità, brillantezza e ruvidità [S] [timbro]. Le misure che il motore già calcola
  (eccesso, sibilanti, fondo, pendenza) sono più vicine al problema di un'etichetta generica [I].

## 6. Brevetti

Google Patents rispondeva con errore: i dati [V] vengono da Patsnap, gli altri dalle note del progetto ([ricerca][n-learn],
[decisioni][pat]). Stati e scadenze sono stime; nessun parere legale.

| Brevetto | Rivendica, in breve | Scadenza stimata | Riguarda |
|---|---|---|---|
| Shure [US12671941B2][p-shure] | 1: su comando analizza il segnale di un dispositivo d'ingresso, configura un parametro, lo mostra, poi riceve altro segnale elaborato così. 6 e 14: registra un campione, configura anche il guadagno, mostra un aggiornamento suggerito [V] | 17/01/2044 [V] | **LEARN di oggi** |
| Fraunhofer WO2021239255 | più versioni valutate con più criteri, una scelta; in JP e CN un criterio è la somiglianza all'ingresso [nota] | 2040; US ed EP in esame | **LEARN e giudice** |
| Yamaha [US12682874B2][p-yamaha] | modello addestrato che dai tratti del suono dà un parametro regolabile [V] | 12/01/2045 [V] | previsione diretta |
| Adobe [US11900902B2][p-adobe] | rete che dà i parametri di un plug-in [nota] | 01/03/2042 [V] | previsione diretta |
| Sony US11069369B2 | rete che dà i parametri di un profilo bersaglio [nota] | 2038 | previsione diretta |
| Waves [US11687314B2][p-waves] | consiglio preso da un archivio, con addestramento su tracce prima e dopo un fonico [nota] | 08/10/2041 [V] | preset consigliati da una rete |
| iZotope, ora Native Instruments [US10635389B2][p-izotope] | riconosce la sorgente e ne ricava le impostazioni [nota] | 24/05/2038 [V] | riconoscitore |
| LANDR US9304988B2; Dolby US9621124B2 | informazioni semantiche scelgono schede di riferimento; un classificatore guida l'equalizzatore [nota] | 2034 | riconoscitore |
| Widex US9992586B2 | preferenze imparate da coppie votate dall'utente [nota] | 2034 | imparare dalle scelte |

Da evitare [I]: una rete da cui escono parametri; un riconoscitore che sceglie impostazioni; un archivio di lavori di fonici. Un
giudice che vota candidati già pronti e lascia scegliere l'utente sta più lontano, ma resta vicino a Fraunhofer. Nella
rivendicazione 1 di Shure il guadagno non compare: va letta da un professionista prima di altri passi su LEARN. Nessun brevetto
trovato a nome di sonible, né di Harman sugli assistenti [S].

## 7. Che cosa ne segue per SPECTRAIR

**Il limite di LEARN.** Sul parlato letto la proposta leggera della v0.3 toglie più della v0.2 (−1,48 contro −0,64 dB) e altera di
più la voce pulita (−0,86 contro −0,28 dB) [V] [readme]: il rapporto scende da 2,3 a 1,7 [I]. È un indizio che LEARN scelga
quanto, senza rendere il motore più preciso [I]; sul canto il bilancio migliora un po' [V] [readme]. Il rilevatore addestrato invece
distingue una risonanza aggiunta con area ROC 0,71 contro 0,51–0,55 delle regole [V] [readme]: lì una rete ha già aiutato.

**Nuovo e utile, in ordine** [I]
1. *Decisioni accanto al DSP.* Reti piccole che danno una probabilità per banda, con il taglio limitato dalle regole. Un precedente
   commerciale: smart:deess riconosce i fonemi e fa a meno della soglia [V] [deess].
2. *Un giudice di LEARN tarato su voti umani.* Oggi nessuna prova d'ascolto ha verificato il giudizio [V] [readme]. Servono prima
   coppie votate a pari loudness, rese da questo motore a 48 kHz; poi una rete piccola che ordina candidati già ammessi dai limiti.
   Lavora in sottofondo, senza costo nel thread audio.
3. *«Qui non serve nulla» fra le proposte.* Non è IA, costa poco ed evita l'errore peggiore del §3. In Ozone 12 compare solo per il
   bilanciamento della voce [V] [oz12].
4. *Più punti del brano,* dicendo quanto il consiglio è stabile: 8 s possono bastare per una traccia, meno per un bus.
5. *Il perché:* risonanze trovate, quanto si toglie, quanto si altera, distanza di ogni controllo dalla proposta.

**Solo marketing** [I]: caricare un profilo perché si è riconosciuta una voce (l'utente lo sa già; al massimo serve a ordinare i
preset), bersagli di genere, comandi a parole, regressione dei 104 parametri, giudice estetico generico, più candidati nella
ricerca, la scritta AI sulle regole di oggi.

I 271 preset possono delimitare la ricerca, ma nessuno li ha ancora ascoltati [V] [readme]: valgono quanto le misure che li hanno
tarati [I].

**Prima la prova, poi la rete** [I]. Alla cieca, a pari loudness, su materiale mai usato: la scelta del giudice contro suono non
trattato, impostazioni di fabbrica, miglior preset della categoria e LEARN attuale. Sessanta preferenze su cento confronti
indipendenti stanno due errori standard sopra il caso: sotto questa soglia la rete non entra.

## 8. Non trovato

- Manuali ufficiali di Ozone 12, Neutron 5 e Nectar 4 e pagina di RX 11 (errori 403 e 429); le durate segnate n.d.
- Che cosa ascoltino Waves Clarity, Online Mastering e IDX, SpectralBalance di Accentize, eventuali assistenti di Baby Audio.
- Architetture, dati di addestramento e accuratezze dei prodotti commerciali.
- Reddit e Gearspace. Un estratto di ricerca attribuisce a un utente l'idea che l'EQ di Ozone 12 sia quasi sempre uguale; nella
  pagina aperta non l'ho ritrovata.
- Archivio SAFE: non verificato. Da SocialFX, dopo il filtro di LLM2Fx, restano 273 assetti di EQ [V] [llm2fx].
- Punteggi numerici di ST-ITO e ITO-Master: solo in figura.
- Licenza dei pesi di YAMNet, EfficientAT e CLAP nel repository; costo reale su CPU di tutti i modelli.
- Rivendicazioni integrali di Adobe, Waves e iZotope; stato dei brevetti nei registri ufficiali.
- Uno studio che confronti all'ascolto assistente commerciale, preset e ricerca sulle impostazioni.

[oz12]: https://www.izotope.com/en/learn/how-to-use-master-assistant-in-ozone
[oz9]: https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/master-assistant/index.html
[sos-oz12]: https://www.soundonsound.com/reviews/izotope-ozone-12-advanced
[sos-n5]: https://www.soundonsound.com/reviews/izotope-neutron-5
[n4-man]: https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/assistant/index.html
[sos-nectar]: https://www.soundonsound.com/reviews/izotope-nectar-4-advanced
[rx]: https://www.izotope.com/en/products/rx/features/repair-assistant
[smarteq]: https://www.sonible.com/smarteq4/
[smartcomp]: https://www.sonible.com/smartcomp3/
[pureeq]: https://www.sonible.com/pureeq/
[chain]: https://www.sonible.com/blog/smartchain-is-out-now/
[deess]: https://www.sonible.com/blog/ai-improved-deesser/
[sos-ssl]: https://www.soundonsound.com/reviews/solid-state-logic-autoseries
[aq]: https://www.waves.com/plugins/curves-aq
[sos-sv]: https://www.soundonsound.com/reviews/waves-studioverse
[landr]: https://www.landr.com/mastering-plugin/
[ailoud]: https://techivation.com/ai-loudener/
[apple]: https://support.apple.com/108294
[eqmatch]: https://www.fabfilter.com/help/pro-q/using/eqmatch
[reso]: https://masteringthemix.com/pages/reso-manual
[fast]: https://support.focusrite.com/hc/en-gb/articles/33197751494546-FAST-plugins-are-discontinued
[acc]: https://www.soundonsound.com/news/accentize-release-dxrevive
[gull]: https://www.mixonline.com/?p=130250

[kvr-oz11]: https://www.kvraudio.com/forum/viewtopic.php?p=8743340
[kvr-oz12]: https://www.kvraudio.com/forum/viewtopic.php?p=9252759
[kvr-n]: https://www.kvraudio.com/forum/viewtopic.php?p=6584873
[mr]: https://musicradar.com/music-tech/can-ai-mix-better-than-a-real-mix-engineer-we-put-izotopes-ai-powered-neutron-5-to-the-test-to-find-out
[uso23]: https://arxiv.org/abs/2304.03407
[uso26]: https://arxiv.org/html/2605.29931

[deepafx]: https://ar5iv.labs.arxiv.org/html/2105.04752
[deepafx-st]: https://ar5iv.labs.arxiv.org/html/2207.08759
[stito]: https://arxiv.org/html/2410.21233
[text2fx]: https://arxiv.org/html/2409.18847
[ni]: https://arxiv.org/html/2407.16691
[llmtools]: https://arxiv.org/html/2512.01559
[automix]: https://arxiv.org/html/2208.11428
[megami]: https://arxiv.org/html/2511.08040
[diffmst]: https://arxiv.org/html/2407.08889
[llm2fx]: https://arxiv.org/html/2505.20770

[pred-ric]: https://arxiv.org/html/2604.22276
[itomaster]: https://arxiv.org/html/2506.16889
[prior]: https://arxiv.org/html/2505.11315
[mixagent]: https://arxiv.org/html/2610.29093
[tape]: https://arxiv.org/html/2610.40759
[pesq]: https://arxiv.org/html/2406.03460v1
[smart]: https://arxiv.org/html/2504.16839
[musecritic]: https://arxiv.org/html/2608.11755

[effat]: https://github.com/fschmid56/EfficientAT
[effat-p]: https://arxiv.org/html/2211.04772v3
[panns]: https://zenodo.org/records/3987831
[yamnet]: https://github.com/tensorflow/models/blob/master/research/audioset/yamnet/README.md
[openl3]: https://github.com/marl/openl3
[clap]: https://github.com/LAION-AI/CLAP
[clap-m]: https://huggingface.co/laion/larger_clap_music
[essentia]: https://essentia.upf.edu/models.html
[sing05]: https://www.isca-archive.org/interspeech_2005/ohishi05_interspeech.pdf
[timbro]: https://audiocommons.github.io/assets/files/AC-WP5-Surrey-D5.3%20Evaluation%20report%20on%20the%20first%20prototypes%20of%20the%20timbral%20characterisation%20tools.pdf

[p-shure]: https://eureka.patsnap.com/patent/US12671941B2
[p-yamaha]: https://eureka.patsnap.com/patent/US12682874B2
[p-adobe]: https://eureka.patsnap.com/patent/US11900902B2
[p-waves]: https://eureka.patsnap.com/patent/US11687314B2
[p-izotope]: https://eureka.patsnap.com/patent/US10635389B2

[comp]: ../../competitive_analysis.md
[n-learn]: ../Riferimento%20e%20rilevazione%20rapida%20terza%20versione/fast_detection_and_search.md
[pat]: ../../../decisions/patents.md
[readme]: ../../../../README.md

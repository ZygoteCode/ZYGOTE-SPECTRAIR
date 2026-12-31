# Decisione: brevetti rilevanti e scelte per restarne distinti

> **Non è un parere legale.** Questa nota registra ciò che la ricerca ha trovato (riassunti e stralci di
> rivendicazioni su Google Patents, non i testi completi) e le scelte di progetto prese per tenere il motore di
> ZYGOTE SPECTRAIR distinto dai metodi rivendicati. Prima di qualunque uso commerciale serve una verifica di
> libertà di attuazione (freedom-to-operate) da parte di un professionista dei brevetti. La licenza AGPL del
> codice non dà alcun diritto su brevetti di terzi.

Fonti: `docs/research/research_notes/Risonanze spettrali e aria armonica/oeksound_soothe.md` (sezione "Patents") e,
per la v0.2, `docs/research/reports/Tecniche DSP per SPECTRAIR seconda versione.md` con le sue note
(`bandwidth_extension.md`, `masking_models.md`, `zero_latency_eq_loudness.md`).

## US10587238B2 — "Sound processing method" (Oeksound Oy; depositato 26/10/2017, concesso 10/03/2020)
Stato secondo Google Patents: attivo, scadenza stimata 26/10/2037 (stima di Google, non una conclusione legale).
Rivendicazioni indipendenti 1 e 6, come riassunte dalla pagina:
1. segmenti sovrapposti del segnale;
2. spettro di modulo per segmento;
3. un "profilo" ottenuto **filtrando passa-alto lungo la frequenza** per togliere la forma complessiva dello
   spettro e tenerne i picchi;
4. elaborazione del profilo per regolare i picchi e le zone vicine;
5. **trasformata di Hilbert** del profilo elaborato → spettro complesso di una risposta impulsiva a **fase minima**;
6. **convoluzione** di quella risposta impulsiva con il segmento.

Rivendicazioni dipendenti: smussatura passa-basso dei picchi (2), passa-basso "a scorrimento" con taglio diverso
per bin (3), pesatura dipendente dal bin, ad esempio 1/√k (4), scala e inversione del profilo (5).

## FI131506B1 — "Signal processing method" (Oeksound Oy; priorità 24/08/2023, concesso in Finlandia 28/05/2025)
Famiglia: EP4513895, JP2025031659A, **US20260057866A1 (in esame)**. Scopo dichiarato: "adaptive tonality
control". La rivendicazione 1 combina due risposte, poi convolute con l'ingresso:
- una risposta **dipendente dalla forma**: spettro di modulo → filtro di smussatura → curva di pesatura →
  **detrending con adattamento di una curva** → inversione;
- una risposta **dipendente dal livello**: seconda smussatura, curva di pesatura, funzione di limitazione del
  livello che dà un coefficiente per frequenza.

Le dipendenti includono la trasformata di Hilbert per la fase minima (4) e la combinazione
|H| = p·A^(B^q)·B oppure p·(B·A + (1 − B))·B (6).

## Scelte di progetto di ZYGOTE SPECTRAIR
Queste regole valgono per tutto il motore e sono verificate in revisione del codice:

1. **Nessuna costruzione di filtri a fase minima con la trasformata di Hilbert** a partire da un profilo
   spettrale, e **nessuna convoluzione dell'ingresso con una risposta impulsiva ricavata dall'analisi**.
   - Nei modi STFT il guadagno è una maschera reale (fase zero) moltiplicata sullo spettro del frame e
     risintetizzata con overlap-add pesato (WOLA, finestre sqrt-Hann; ricostruzione verificata dai test).
   - Il modo Zero Latency (v0.2) usa un banco di sezioni IIR parametriche (dynamic EQ classico): dodici campane a
     variabili di stato di cui l'analisi decide frequenza, larghezza e profondità. Sono a fase minima perché lo è ogni
     campana, non perché una risposta impulsiva sia stata ricavata da un profilo; non c'è trasformata di Hilbert né
     convoluzione.
2. **La rilevazione non è un filtraggio passa-alto dello spettro di modulo né un detrending invertito.**
   - La statistica principale è un **modello a picchi discreti**: picchi rilevati nello spettro mediato nel
     tempo, livello di ogni picco confrontato con una regressione sui picchi vicini **escludendo il picco
     stesso** ("leave-one-out"), più la persistenza in frequenza nel tempo (esperimenti E01–E02).
   - Le zone rumorose usano statistiche di banda su scala ERB.
   - I rilevatori del tipo "spettro meno spettro smussato" (media o mediana lungo la frequenza, come in
     Grachten et al. 2019 e nel metodo "media locale" dell'esperimento E01) somigliano al filtraggio
     passa-alto lungo la frequenza della rivendicazione 3 di US10587238B2: restano **solo riferimenti
     sperimentali** negli script di ricerca e non entrano nel motore. (Inferenza da far valutare nella
     revisione dei brevetti, non una conclusione legale.)
3. **La riduzione è una funzione a soglia dell'eccesso stimato** (ginocchio morbido, profondità, tetto Max
   Reduction, protezioni), non l'inversione di uno spettro. Non c'è combinazione forma/livello nella forma
   p·A^(B^q)·B.
4. Ogni nuova tecnica di rilevazione o di realizzazione del filtro viene confrontata con le rivendicazioni
   sopra **prima** di essere implementata. Il confronto si annota qui (tabella rivendicazioni / soluzione) e nel
   DEVELOPMENT_LOG.

## Aggiunte della v0.2 (21/12/2026)

### Rilevazione e filtro, rispetto ai due brevetti oeksound
| Elemento rivendicato | Soluzione della v0.2 |
|---|---|
| profilo da filtro passa-alto lungo la frequenza | nessuno: picchi discreti, ciascuno contro la retta dei vicini, escluso sé stesso |
| detrending dello spettro con adattamento di una curva, poi inversione | le **gobbe di lungo periodo** e il **profilo delle note** confrontano un punto con una retta **locale** attraverso i picchi dei due lati (1–3 o 2–6 ERB), centro escluso; il risultato è un'evidenza che passa per una soglia, non uno spettro da invertire. **È la parte più vicina a questo elemento: da far esaminare per prima** |
| risposta che dipende dal livello, combinata come p·A^(B^q)·B | assente; il livello conta solo in Hard, come soglia |
| convoluzione dell'ingresso con la risposta ottenuta | assente: maschera reale nei modi STFT, filtri IIR parametrici in Zero Latency |
| analisi più lunga del blocco di applicazione | l'analisi da 8192 punti della banda bassa dà bersagli proiettati sui bin principali; anche qui nessuna convoluzione |

### Restauro della banda (Restore)
Le idee di base risultano scadute (SBR: US6680972B1, US7328162B2, US6708145B1; exciter Aphex: US4150253A; Sony US8295507B2
decaduto); molte combinazioni recenti no. Regole seguite, con il brevetto che le motiva (stati e scadenze **presunti** da Google):

| Brevetto | Che cosa rivendica, in breve | Regola nel codice |
|---|---|---|
| Dolby US9236061B2 e collegati (fino al 2033) | trasformata, fase moltiplicata per un fattore, risintesi | mai moltiplicare le fasi dei bin |
| Fraunhofer US8996362B2 (2030), US9697838B2 (2033) | dilatazione nel tempo più decimazione; phase vocoder più copia | niente time-stretch, niente phase vocoder, niente copie |
| Fraunhofer USRE50676E1, USRE50710E1 e altri (2030) | scelta guidata fra almeno due algoritmi su quattro | **un solo** generatore, nel dominio del tempo |
| Harman EP3092640B1, US10192564B2 (2035) | trattamento proporzionale alla frequenza del taglio trovato | la quantità è sempre la manopola Restore; il taglio trovato decide solo **dove** |
| Harman US10741196B2 (2036) | riconoscere materiale SBR dalla varianza spettrale | nessun riconoscitore di SBR |
| Sony US10134418B2 (2034), US10381019B2 (2033) | il maggiore fra banda alta misurata e stimata | contenuto nuovo solo sopra il taglio, sommato, mai confrontato con il misurato |

### Mascheramento
Costanti prese dalla letteratura e da implementazioni aperte (Johnston, PEAQ, modello 2 MPEG). US8509450B2 (CSR, priorità 2010) rivendica
guadagni che rendono l'audio udibile sopra il rumore ambientale a partire dalle soglie di mascheramento dei due segnali: qui non c'è
rumore ambientale e il modello serve solo a **non** tagliare ciò che il segnale stesso copre.

## Aggiunte della v0.3 (21/12/2026)
Ricerche: `docs/research/research_notes/Riferimento e rilevazione rapida terza versione/` (stati e scadenze **presunti** da
Google Patents; nessuna lettura dei registri nazionali). Nessun parere legale.

### Profilo del brano
Medie di lungo periodo dello stesso tipo della v0.2 (gobbe su una griglia ERB contro una retta locale, centro escluso), tenute
senza oblio per tutta la canzone e riusate dalla prima nota. Non si inverte né si sottrae uno spettro lisciato, non si
convolve nulla, il livello non entra come risposta. Il giudizio sulle voci (altezza dei picchi medi delle parziali sopra la retta
dei vicini a 0,75–1,5 ERB) decide **quanto** tagliare ciò che passa la soglia, non è una curva da applicare. Arte nota utile:
US6341166B1 (LSI Logic, 1997, scaduto) e US5245665A (Sabine, scaduto) tengono in memoria le impostazioni trovate per un brano o
una sessione.

### Zero Latency più rapido
| Brevetto (presunto attivo) | Che cosa rivendica, in breve | Soluzione della v0.3 |
|---|---|---|
| oeksound US10587238B2 (2037), FI131506B1 / EP4513895A2 / US20260057866A1 | profilo per passa-alto lungo la frequenza o curva adattata e invertita; risposta di forma combinata con una di livello; filtro a fase minima per Hilbert o cepstro; convoluzione | le campane IIR restano impostate dai picchi della curva (come in v0.2); nessuna trasformata di Hilbert né cepstro, nessuna convoluzione. I due percorsi (analisi lunga e analisi corta) danno **due tagli dello stesso tipo** e vale il maggiore: non è una risposta di forma moltiplicata per una di livello |
| Cirrus US7774396B2 (2029) | guadagni per sottobanda da un'analisi laterale, filtro a fase minima per cepstro causale, aggiornato in linea | i guadagni diventano parametri di campane (frequenza, Q, profondità), nessun cepstro |
| GN US8019105B2 (2029) | apparecchio acustico; tempo di attacco o rilascio che segue la differenza fra livello e livello medio o di picco | nessun apparecchio acustico; l'attacco non dipende dal livello: un secondo percorso parallelo decide **quando** si è indietro (livello della finestra corta sopra quello della lunga), con i suoi tagli |
| Psyx US9691408B2 (2035) | riduzione per banda per un tempo fisso su un transiente, con clipper e tabella | assente |

Ciò che resta nel filtro fra due note (il taglio che l'evidenza persistente giustifica) ha come arte nota US5245665A (Sabine,
scaduto 2010: notch dedicati tenuti per tutta la sessione) e US5717772A (Motorola, scaduto 2015). Nessun brevetto trovato
rivendica di pre-applicare una risonanza ricordata; la ricerca non è esaustiva.

### Brano di riferimento
Scelta di fondo, dalla ricerca: **misurare, calcolare una volta, congelare**. Lo spettro medio del brano si misura mentre il
brano viene imparato (o da un file), quello del riferimento da un file; la curva si calcola una volta e resta ferma finché
l'utente non cambia riferimento, quantità o portata; la applica uno stadio a parte (campane IIR fisse), mai la maschera di
un frame. **Non è un porto sicuro**: il testo Dolby descrive anche l'analisi dell'intero brano con un guadagno statico. Da far
esaminare per prima a un professionista.

| Brevetto (presunto attivo) | Che cosa rivendica, in breve | Soluzione della v0.3 |
|---|---|---|
| Dolby US11430463B2 (2039), EP3821430B1, CN112384976B | per ogni frame, guadagni di banda calcolati mappando statistiche del livello (anche la media) dell'ingresso su un profilo di riferimento; EP: guadagno statico più uno dinamico | nessun calcolo per frame: una sola curva, congelata; nessun guadagno dinamico combinato |
| Adobe US8965756B2 (2033), GB2489083B | forma dell'ingresso da almeno due medie con costanti di tempo diverse; confronto con la forma di riferimento; guadagno per filtro | una sola media, su tutto il brano (non si riusano le medie del rilevatore) |
| Soundtheory US11158341B2 (2038), EP3704690B1 | risposta del filtro calcolata da funzioni di base sotto un criterio di corrispondenza (minimi quadrati, fase minima vincolata) | campane fisse a un terzo d'ottava; ciascuna legge la curva al proprio centro, divisa per una costante di progetto del banco (la sovrapposizione delle gonne). Nessun adattamento né soluzione di sistemi |
| Oxford Digital US9025792B2 (2031) | ottimizzazione iterativa delle impostazioni dei filtri verso una risposta obiettivo, con valori di prova | nessuna iterazione |
| Dolby US8090120B2 (2028) | corrispondenza nel dominio della loudness specifica | dominio della densità di potenza, nessun modello di loudness specifica |
| LANDR US9304988B2 (2034) | scelta del riferimento in un database con informazioni semantiche | il riferimento è il file scelto dall'utente; nessun database |
| Dolby US9621124B2 (2034) | un classificatore del tipo di audio guida l'equalizzatore | nessun classificatore |
| oeksound US20260057866A1 (in esame) | lisciatura, pesatura, detrending con curva adattata, inversione, convoluzione | differenza fra due spettri medi lisciata con una gaussiana; nessuna curva adattata, nessuna inversione dello spettro d'ingresso, nessuna convoluzione |
| Bigo CN116259327B (solo Cina, 2043) | spettro a media mobile corretto con la sua differenza dallo spettro a breve termine | nessuna correzione a breve termine |

Arte nota utile: US6341166B1 (LSI Logic, 1997, scaduto: misurare un riferimento e la sorgente, confrontare, impostare
l'equalizzatore), Steinberg FreeFilter (1998), WO2015035492A1 (MixGenius, indicato come cessato).

### LEARN che prova le impostazioni
| Brevetto (presunto) | Che cosa rivendica, in breve | Soluzione della v0.3 |
|---|---|---|
| Fraunhofer WO2021239255 (concesso JP7580495B2, CN115699172B fino al 2040; US20230087486A1, EP4158627A1 in esame) | segnale con una parte obiettivo e una laterale; due modificatori danno due versioni; ciascuna è valutata, una è scelta con più valori indipendenti o almeno due criteri (JP e CN: somiglianza percettiva all'ingresso) | nessuna separazione in parti; si valutano le **curve di guadagno** (taglio alle sonde e alle risonanze confermate, taglio dove nulla risuona, sfarfallio), mai la somiglianza all'ingresso; si propongono tre impostazioni e **sceglie l'utente**. **Da far esaminare per prima** |
| Shure US12671941B2 (2044) | analizza un campione dell'ingresso, configura un'impostazione e mostra visivamente un aggiornamento suggerito | LEARN esisteva dalla v0.2 (regole fisse); ora prova e propone tre impostazioni. **Da confrontare con le rivendicazioni complete** |
| Waves US11687314B2 (2041), Adobe US11900902B2, Sony US11069369B2, Yamaha US12682874B2 | modelli addestrati su lavori di fonici o reti che danno parametri | nessun modello addestrato |
| Widex US9992586B2 (2034) | modello delle preferenze dell'utente da coppie valutate | non si impara dalle scelte dell'utente |

## Aggiunte della v0.4 (22/12/2026)
Ricerche: `docs/research/research_notes/Gara concorrenti e quarta versione/` (`instances_and_surround.md`, `tsn_and_ml.md`,
`dsp_quality.md`, `vocal_detection.md`). Stati e scadenze **presunti** da Google Patents; nessuna lettura dei registri
nazionali. Nessun parere legale.

### Istanze che si parlano e "fa' spazio"
| Brevetto (presunto attivo) | Che cosa rivendica, in breve | Soluzione della v0.4 |
|---|---|---|
| iZotope (ora Native Instruments) US11469731B2, US10396744B2, US10763812B2, US10972065B2 (solo USA, priorità 2017, fino al 2038 circa) | '731: loudness di una sorgente da sola e in presenza delle altre, in una banda e in una finestra, confronto, misura correttiva; '744 e '065: catena di loudness per frequenza di due tracce, loudness parziale, "loudness loss"; '812: un display che sceglie e mostra gli eventi di mascheramento con la perdita più alta | la regola di ZLINK è quella di Unmask della v0.2: **rapporti di livello** di densità di potenza (dB/Hz) per punto, una "presenza" della chiave sopra il suo fondo e vicino al suo massimo, una "competizione" (principale meno chiave), due smoothstep. Nessun modello di loudness, né parziale né specifica, nessun pattern di eccitazione (il `MaskingModel` di ZAPE non entra in questa decisione), nessuna "loudness loss", nessuna classifica di eventi nel display (solo la forma tratteggiata "room for"). Da far esaminare prima di un marketing rivolto agli USA |
| US9654869B2 (elaborazione multitraccia autonoma), US20040008851A1 (compressore multicanale) | — | stato e rivendicazioni non letti; le istanze si scambiano solo spettri medi, non c'è un mixer centrale che decide per le tracce |

Le istanze pubblicano lo spettro su una bacheca in memoria condivisa del processo (lettura senza blocchi); non esiste un
processo o un collegamento esterno (US10983842B2 riguarda plug-in in un processo separato).

### Surround
Gruppi di canali con un'analisi per gruppo (coppie speculari, oppure tutti, oppure ciascuno), LFE lasciato com'è, pesi di
BS.1770 nella misura della loudness. Nessun brevetto trovato; US20040008851A1 (raggruppare i canali di un compressore) non
è stato letto per intero e, se concesso, sarebbe già scaduto per durata.

### Tonal Focus (taglio solo della parte tonale)
| Brevetto (presunto attivo) | Che cosa rivendica, in breve | Soluzione della v0.4 |
|---|---|---|
| Fraunhofer US10770051B2 (2037), EP3430612B1 | classificare ogni bin in base a una **variazione di frequenza** stimata dallo spettrogramma di modulo (tensore di struttura) | nessun tensore di struttura né stima di variazione di frequenza: mediane di Fitzgerald (DAFx 2010, arte nota pubblicata) lungo il tempo (7 frame) e lungo la frequenza (17 bin) |
| Eventide US10430154B2 (2037) | due segnali da sorgenti distinte; divisione in flussi tonale e transiente tramite stabilità dei picchi; combinazione selettiva dei flussi | un solo ingresso; nessun flusso separato né ricombinato: la quota tonale m = H/(H+P) **pesa il taglio** già calcolato (g_eff = 1 − m·(1 − g)), un guadagno reale per bin |
| US9230557, US12175988 | trattamento a parte di un evento transiente; sottrazione "originale meno porzione senza transienti" | rivendicazioni non lette; il motore non forma mai due porzioni del segnale |

### Rilevatore addestrato sulle voci
| Brevetto (presunto attivo) | Che cosa rivendica, in breve | Soluzione della v0.4 |
|---|---|---|
| Sony US11069369B2 (2038) | una rete dà i parametri di un profilo spettrale **bersaglio**; i guadagni sono bersaglio meno spettro | nessun bersaglio: la rete (MLP 15→24→12→1 per banda di mezzo ERB) dà solo una **probabilità** che la banda sia una risonanza aggiunta; la legge di guadagno delle regole resta quella e la probabilità ne scala il taglio |
| Dolby US9621124B2, iZotope US10635389B2 e US9031243B2 | un classificatore del tipo di audio (voce, batteria) guida l'equalizzatore o eventi di controllo | nessun classificatore del tipo di contenuto: il peso vale solo dove le regole già misurano una voce (la quota di voce della v0.2) |
| Waves US11687314B2, Adobe US11900902B2, Yamaha US12682874B2 | modelli addestrati su lavori di fonici o reti che danno parametri | addestrato solo su voci con risonanze aggiunte di proposito (VocalSet, PTDB-TUG); mai su uscite di altri prodotti |

Licenze dei concorrenti: FabFilter vieta di usare il suo software per addestrare intelligenza artificiale, Slate di usarlo per
creare, addestrare o provare modelli: le uscite dei concorrenti non entrano mai nei dati del rilevatore.

### Low Latency e Zero Latency, bassi chirurgici, exciter
- Le campane IIR guidate dall'analisi (Low Latency come Zero Latency, Surgical Bass sotto 250 Hz): arte nota Sabine
  US5245665A (scaduto 2010: notch stretti impostati da una FFT) e GN/Kates US7277554B2 (scaduto 2021). I guadagni diventano
  parametri di campane (frequenza, Q, profondità), nessuna convoluzione con una risposta ricavata dall'analisi, nessun
  filtro a fase minima per Hilbert o cepstro.
- Nessun banco a basso ritardo di Fraunhofer (CLDFB US8452605B2, attivo fino al 2030 circa; LD-MDCT US8036903B2): non usati.
- Exciter: passa-basso del 4° ordine a 10 kHz sull'ingresso del generatore d'armoniche. Nessun brevetto trovato su questo
  limite d'ingresso; US8145478 e US8346542 ("band widening" con oversampling) non letti.

## Aggiunte della v0.5 (22/12/2026)
Ricerche: `docs/research/research_notes/Punti deboli quinta versione/` (`deess_selectivity.md`, `singing_held_notes.md`,
`air_enhancement.md`, `deep_reduction_and_smarteq.md`). Stati e scadenze **presunti** da Google Patents. Nessun parere legale.

### De-Ess che lascia le vocali
| Brevetto (presunto attivo) | Che cosa rivendica, in breve | Soluzione della v0.5 |
|---|---|---|
| Dolby US10867620 (~2037); US11322170, US12051435, EP3692530 (~2039); US12462826, EP4000064 (~2041) | combinazioni di: rapporto con l'inviluppo del buffer precedente **e** soglia sulla frequenza degli attraversamenti dello zero; sibilanza "eccessiva" decisa rispetto al livello di lungo periodo del non sibilante; soglia del rivelatore adattata quando si rilevano fricative piatte o suoni impulsivi | il frame è giudicato dalla quota di potenza 4-11 kHz sul totale del frame stesso e dalla piattezza spettrale di quella banda (nessun buffer precedente, nessun attraversamento dello zero, nessuna soglia adattata); la profondità viene dal livello HF sopra la sua media (meccanismo invariato dalla v0.2) |
| Gibson US6373953 | — | scaduto |

### Conferma dal rumore (canto e parlato)
Nessun brevetto trovato che rivendichi di distinguere le risonanze della catena (microfono, stanza, EQ) dalle formanti di una voce
guardando i frame rumorosi (respiri, fricative); la ricerca non è esaustiva. Arte nota vicina: la stima cieca della risposta di
un canale dal parlato (Gaubitch et al., IEEE TASLP 2013), che usa però modelli di spettro pulito per classi. Lo SPECTRAIR media
solo la forma locale (gobba a 1-3 ERB) dei frame rumorosi e la usa per pesare un taglio già deciso dalle regole.

### Aria della v0.5
| Brevetto (presunto attivo) | Che cosa rivendica, in breve | Soluzione della v0.5 |
|---|---|---|
| Aphex (Freedman Electronics) US8290169B1 (~2031) | ritardare il percorso diretto rispetto al ramo passa-alto perché le armoniche arrivino prima | nessun ritardo relativo: lift spettrale e generatore restano allineati nel tempo (latenza compensata) |
| BBE US5510752, Packard, SBR EP1157374 | — | scaduti secondo Google Patents |

La v0.5 cambia solo la forma della curva (campana a 7 kHz asimmetrica, rampa 7-11 kHz) e come si combinano le guardie
(il minimo invece del prodotto); il lift sparisce subito sui frame sibilanti.

### Deep Range
Togliere tutto l'eccesso di ciò che supera la soglia: arte nota Dolby US8976979B2 (grado α da 0 a 1 verso una forma, scaduto per
mancato pagamento) e Sabine US5245665A (scaduto). Nessun brevetto trovato su leggi di profondità di soppressori di risonanze.

## Studio sulle reti neurali (26/12/2026, nulla di implementato)
Ricerche: `docs/research/research_notes/Intelligenza artificiale in SPECTRAIR/`. Stati e scadenze **presunti**, rivendicazioni lette in
forma condensata o da note precedenti; nessun parere legale.

| Brevetto | Che cosa rivendica, in breve | Regola per il progetto |
|---|---|---|
| Fraunhofer US11562764B2 (2038), EP3701527B1 (da leggere) | generatore grezzo, rete che dallo spettrogramma ricava i parametri della banda mancante; ogni variante della rivendicazione 1 ha uno strato convoluzionale | per Restore nessuna rete convoluzionale; una rete densa con memoria solo dopo l'esame di un professionista |
| Sony US10134418B2 (2034), US10381019B2 (2033) | il maggiore fra banda alta misurata e stimata | nessuna rete che alza l'aria fino al livello stimato per quella voce |
| Adobe US11900902B2 (2042), Yamaha US12682874B2 (2045), Sony US11069369B2 (2038) | reti da cui escono i parametri di un effetto | nessuna rete che dà valori di manopole: dà una distribuzione, il taglio lo decide una formula |
| iZotope US10635389B2 (2038), LANDR US9304988B2, Dolby US9621124B2 (2034) | riconoscere la sorgente e ricavarne le impostazioni | nessun riconoscitore che sceglie impostazioni o preset |
| Waves US11687314B2 (2041) | consigli da un archivio di lavori di fonici | nessun dato di fonici |

Da leggere per intero prima di qualunque uso commerciale: Shure US12671941B2 e Fraunhofer WO2021239255, vicini al LEARN già pubblicato.

## Aggiunte della v0.6 (30/12/2026)
Pagine lette su Google Patents il 30/12/2026 (rivendicazioni indipendenti, in parafrasi; stati e scadenze sono **assunzioni** di Google, non
conclusioni legali). La ricerca è stata fatta a sviluppo quasi finito e **prima** della pubblicazione, non prima di scrivere il codice come vorrebbe la
regola 4: annotato perché non si ripeta. Nessun parere legale.

### Restore: armoniche e soffio, livelli stimati dalla banda che c'è
| Brevetto | Che cosa rivendica, in breve | Soluzione della v0.6 |
|---|---|---|
| **QNX (oggi Malikie) US7912729B2** (stimato attivo fino al 19/01/2030) | segnale a banda stretta; un controllore estende le armoniche *delle vocali* con una non linearità che comprende un **circuito che eleva al quadrato** un segmento; un generatore di rumore casuale fa *le consonanti*; nel tempo. Riv. 11: decidere se un tratto è vocale o consonante e scegliere il metodo | nessun quadratore: la non linearità è quella dell'exciter della v0.1 (tanh con polarizzazione, antiderivata, parte lineare tolta). Nessuna decisione vocale/consonante e nessuna scelta fra due metodi: le due sorgenti ci sono sempre, sommate, e la quota di armoniche viene dalla piattezza dello spettro e dalla distanza dal taglio. **È il brevetto più vicino: da far esaminare per primo** |
| **QNX US8200499B2**, continuazione (stimato attivo fino al 04/06/2027) | come sopra, più due amplificatori che portano le due vie all'inviluppo dell'ingresso filtrato passa-alto; oppure valutazione di una caratteristica del parlato che decide il metodo | come sopra; i livelli non sono l'inviluppo dell'ingresso ma stime per terzo d'ottava |
| **Qualcomm US8260611B2** (stimato attivo fino al 02/07/2030); la domanda europea della stessa famiglia, EP1864101, è del 3 aprile 2006 e ha quindi superato i vent'anni | estendere le armoniche di un segnale basato sull'**eccitazione** della banda stretta (il residuo di un segnale vocale), modulare un rumore con un inviluppo calcolato, sommarli con pesi che variano nel tempo | nessuna eccitazione, nessun residuo, nessun codificatore: si lavora sul suono registrato; il rumore non è modulato da un inviluppo calcolato ma moltiplicato per il segnale stesso della banda |
| Motorola (oggi Google) US8433582B2, US8527283B2 | stimare l'energia della banda alta dal contenuto di una "banda di transizione" sotto il bordo; correggerla agli attacchi | indicati entrambi come **scaduti** per tasse non pagate; della famiglia europea (EP2238593, EP2238594) non è stato letto lo stato. Il tetto lento della v0.6.1 guarda il livello appena sotto il taglio, ma solo come limite: la stima viene da sette livelli su più ottave e dalla pendenza, non da quella banda da sola |
| Sony US10134418B2, US10381019B2 | il maggiore fra banda misurata e stimata | come nella v0.2: contenuto nuovo solo sopra il taglio, sommato |
| Fraunhofer US11562764B2 | rete con strato convoluzionale che dà i parametri della banda | nessuna rete: minimi quadrati e medie |

Arte nota utile: la mappatura lineare fra banda bassa e inviluppo della banda alta e il rumore modulato dalla banda bassa sono nella letteratura
sull'estensione di banda del parlato degli anni Novanta e dei primi Duemila.

### LEARN: suoni diversi, dubbio, bande
| Brevetto (presunto) | Che cosa rivendica, in breve | Soluzione della v0.6 |
|---|---|---|
| Shure US12671941B2 (2044), Fraunhofer WO2021239255 | vedi v0.3 | restano i due più vicini a LEARN. In più rispetto alla v0.3: le proposte si giudicano con l'evidenza per suoni diversi, mai con la somiglianza all'ingresso; sceglie l'utente |
| iZotope US10635389B2, Dolby US9621124B2, LANDR US9304988B2 | riconoscere la sorgente o il tipo di audio e ricavarne le impostazioni | nessun riconoscimento: il De-Ess dipende da quanto sono forti i fotogrammi con l'energia fra 4 e 11 kHz, non dall'aver stabilito che è una voce |
| Adobe, Waves, Yamaha, Sony (reti che danno parametri) | modelli addestrati da cui escono valori di manopole | nessun modello addestrato: statistiche in forma chiusa dicono dove c'è una gobba e con quanto dubbio; i valori vengono da una formula e da prove sul motore |
| Bose US7483540B2 e famiglia (US9609433B2 indicato come scaduto) | equalizzare una stanza da misure con un microfono | nessun segnale di prova, nessun microfono di misura |

## Da fare prima di una distribuzione commerciale
- v0.6: QNX US7912729B2 e US8200499B2, Qualcomm US8260611B2, stato europeo di Motorola EP2238593/EP2238594 (Restore).
- Leggere i testi completi delle rivendicazioni (US10587238B2, US20260057866A1 nella forma concessa, EP4513895).
- Leggere i testi completi dei brevetti sul restauro della banda elencati sopra (qui solo le rivendicazioni indipendenti, in forma
  condensata) e verificarne lo stato nei registri nazionali.
- Far esaminare da un professionista la tabella rivendicazioni / soluzione del motore.
- v0.4: leggere le rivendicazioni di US9230557, US12175988, US8145478, US8346542 e la famiglia iZotope nella forma in vigore
  (tasse di mantenimento), prima di un marketing rivolto agli USA.

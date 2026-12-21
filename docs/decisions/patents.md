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

## Da fare prima di una distribuzione commerciale
- Leggere i testi completi delle rivendicazioni (US10587238B2, US20260057866A1 nella forma concessa, EP4513895).
- Leggere i testi completi dei brevetti sul restauro della banda elencati sopra (qui solo le rivendicazioni indipendenti, in forma
  condensata) e verificarne lo stato nei registri nazionali.
- Far esaminare da un professionista la tabella rivendicazioni / soluzione del motore.

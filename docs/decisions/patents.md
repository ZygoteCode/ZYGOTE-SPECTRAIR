# Decisione: brevetti rilevanti e scelte per restarne distinti

> **Non è un parere legale.** Questa nota registra ciò che la ricerca ha trovato (riassunti e stralci di
> rivendicazioni su Google Patents, non i testi completi) e le scelte di progetto prese per tenere il motore di
> ZYGOTE SPECTRAIR distinto dai metodi rivendicati. Prima di qualunque uso commerciale serve una verifica di
> libertà di attuazione (freedom-to-operate) da parte di un professionista dei brevetti. La licenza AGPL del
> codice non dà alcun diritto su brevetti di terzi.

Fonte: `docs/research/research_notes/Risonanze spettrali e aria armonica/oeksound_soothe.md` (sezione "Patents").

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
   - Il modo a bassa latenza usa un banco di sezioni IIR parametriche (dynamic EQ classico), progettate con le
     formule del cookbook RBJ e non ottenute da un profilo spettrale.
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

## Da fare prima di una distribuzione commerciale
- Leggere i testi completi delle rivendicazioni (US10587238B2, US20260057866A1 nella forma concessa, EP4513895).
- Far esaminare da un professionista la tabella rivendicazioni / soluzione del motore.

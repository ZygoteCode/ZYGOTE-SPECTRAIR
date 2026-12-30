# Strategia di validazione e benchmark

Obiettivo: dimostrare con esperimenti riproducibili che cosa ZYGOTE SPECTRAIR fa e che cosa non fa. Nessuna
superiorità rispetto a soothe3, Fresh Air o altri prodotti viene dichiarata senza un confronto a livello
allineato con versioni legalmente disponibili; nessuna metrica singola viene presentata come misura della
"naturalezza". Le soglie di superamento qui sotto sono **proposte da calibrare** con gli ascolti; quelle
derivate dalle note di ricerca portano il loro codice (vedi `docs/research/user_pain_points.md` e
`competitive_analysis.md`).

## 1. Materiale di prova

| Insieme | Contenuto | Stato |
|---|---|---|
| **Sintetico etichettato** (`Research/Python/zsp/signals.py`) | toni armonici con pendenza e vibrato; rumore bianco/rosa; risonanze RBJ note (frequenza, guadagno, Q); voce sintetica a formanti con fricative e plosive etichettate; batteria sintetica; seni, coppie di toni, sweep | in uso (deterministico, con verità a terra) |
| **Voce reale, parlata e cantata**: VocalSet (Wilkins, Seetharaman, Wahl, Pardo, ISMIR 2018; Zenodo 1442513; **CC BY 4.0**) | 20 cantanti; per ciascuno un brano parlato, brani a note tese e con vibrato | in uso per misure interne con 12 cantanti; l'audio **non** viene distribuito nel repository (il percorso locale si passa con la variabile `SPECTRAIR_VOCALSET`). Fino al 21/12/2026 si leggevano solo i brani parlati, per errore |
| **Parlato reale**: PTDB-TUG (Pirker, Wohlmayr, Petrik, Pernkopf, Interspeech 2011; **ODbL 1.0**) | 20 lettori, frasi in inglese | in uso dalla v0.2 (8 voci) con le stesse regole (`SPECTRAIR_PTDB`) |
| **Insiemi della v0.6** (`Research/Experiments/v06_material.py`): VCTK 0.92, TSP, URSing (voci sole), GuitarSet, canzoni CC BY e CC0 di Free Music Archive, più VocalSet e PTDB-TUG | 250 registrazioni di dodici secondi: *fit* (114, da qui le costanti), *dev* (55, su queste si decide), *held* (81, guardate alla fine) | in uso per Restore e LEARN; copie locali, autori in `THIRD_PARTY_NOTICES.md` |
| Altri strumenti reali, mix del proprietario | registrazioni con licenza esplicita o del proprietario | **da fare**; ci sono chitarre acustiche vere e canzoni intere (sopra), per il resto linee sintetiche |

## 2. Famiglie di test

### 2.1 Risonanze (spec. 11.2)
Segnali: toni armonici, rumore e voce con picchi stretti (Q 15–30) e larghi (Q 2–6), statici e in movimento
(sweep lento della frequenza), armonici e inarmonici, con transitori. Misure (uscita allineata alla latenza,
livelli per bande ERB e per armonica):
- attenuazione alla frequenza della risonanza; errore sulla frequenza centrale della riduzione (dalla curva di
  guadagno esportata); larghezza a metà riduzione;
- variazione delle bande vicine (±1 ERB) e lontane; stabilità (deviazione standard della riduzione nel tempo);
- tempo di risposta e overshoot su gradini di risonanza.
Criteri proposti: la risonanza scende di ≥ 3 dB a Depth 100 %, le armoniche non risonanti cambiano < 0,3 dB
(test automatico), il materiale pulito cambia < 0,2 dB (test automatico).

### 2.2 Preservazione del carattere (11.3)
Segnali puliti (senza risonanze aggiunte). Misure: inviluppo spettrale per bande ERB su vocali e su fricative
separatamente, energia armonica, HNR stimato, centroide, flatness, crest factor, risposta ai transitori.
Criteri proposti: mediana delle bande vocaliche entro −0,3 dB ai default, peggior banda entro −1,5 dB;
"do no harm" su registrazioni pulite: riduzione media ≤ 1 dB e variazione di loudness ≤ 0,5 LU (UPP-9).

### 2.3 Enhancement (11.4)
- THD e componenti non armoniche su seni (1–8 kHz), IMD SMPTE (60 Hz + 7 kHz) e tra componenti acute
  (7 + 8 kHz, 19 + 20 kHz), aliasing su sweep; criterio: componenti non armoniche < −60 dB rispetto al
  segnale (test automatico) e ANMR < −10 dB (AE-4, misurata dalla v0.2). **Le frequenze di prova non devono essere
  sottomultipli della frequenza di campionamento**: i loro alias cadono sulle armoniche e non si vedono (errore della v0.1).
- Sibilanti: livello delle fricative etichettate con e senza Sibilance Protection; criterio proposto: le
  fricative salgono ≤ 1 dB mentre la banda d'aria sulle vocali sale ≥ 2 dB (AE-3).
- Rumore: livello del fondo nelle pause con aria al massimo; criterio: ≤ 1 dB di aumento (OS-11).
- Livello: con Gain Match la loudness d'uscita resta entro ±0,5 dB da quella d'ingresso.

### 2.4 Coordinamento (11.5) — il test che giustifica l'architettura
Stesso materiale (voce con risonanza in alto e fricative, segnali brillanti e scuri), quattro configurazioni:
- **A** solo soppressione (Spectral Control);
- **B** solo enhancement (Spectral Enhance);
- **C** soppressione + enhancement **senza** coordinamento (interruttore di ricerca `coordination = false`:
  regole ZSCI e budget ZSB spenti = due processori in serie con le stesse impostazioni);
- **D** Z-SPECTRA completo (coordinamento attivo).
Misure: energia ricreata alla frequenza della risonanza soppressa (C contro D), aumento delle sibilanti,
variazione della brillantezza, costo di trasformazione, livello allineato, artefatti (indicatori di rumore
musicale, §2.6). Ipotesi da verificare: D ricrea meno energia nella risonanza
soppressa e alza meno le sibilanti di C, a parità di aria sulle vocali.

### 2.5 Tempo reale, latenza, CPU
Latenza riportata = misurata, al campione, in ogni modo e frequenza (test automatico); CPU per modo con
`spectrair_perf` (caso peggiore stereo, tutte le funzioni attive) a 44,1/48/96 kHz; zero allocazioni e
invarianza a blocchi (test automatici).

### 2.6 Rumore musicale (v0.2)
Rumore bianco attraverso i guadagni che il programma chiede via sidechain: rapporto di kurtosis di Uemura, limite di lavoro 0,2 (meno
di mezzo punto sulla scala d'ascolto di quel lavoro); forma dello spettro sul programma (Torcoli) contro un EQ statico con la curva
media. Da validare con ascolti su soppressori di risonanze.

### 2.7 Confronto fra versioni (v0.2)
Il renderer costruito dal tag precedente elabora **oggi** gli stessi segnali: niente confronti con numeri di vecchi report. Oltre alle
stesse manopole si confronta **a parità di danno** sulle voci pulite (si alza Depth della versione vecchia fino allo stesso danno).
`v02_regression.py` ripete 56 casi in circa sei secondi a ogni modifica del motore.

### 2.8 Voci: danno e presa (v0.2, `v02_voices.py`)
- **Due gruppi di persone disgiunti**: uno per tarare, uno mai usato; sempre parlato **e** canto, riportati separati.
- **A regime**: file ripetuti fino a 16 s, misura dai 6 s. L'evidenza di lungo periodo ha bisogno di secondi: con file corti un rilevatore più lento
  sembra solo più delicato.
- **Presa netta**: variazione alla risonanza aggiunta meno quella della registrazione intatta nella stessa banda; tagliare la voce pulita non è un merito.
- Confronto fra versioni **a parità di danno**, interpolando la curva danno/presa al variare di Depth.

### 2.9 Preset (v0.2)
Ogni preset sul materiale della sua famiglia, pulito e con una risonanza di +10 dB nel suo campo: taglio, peggiore banda pulita, loudness.
La taratura cerca il bersaglio della sua intensità e **non** forza i casi che il motore non può rilevare.

### 2.10 Prontezza (v0.3, `v03_song_profile.py`, `v03_zero_latency.py`)
- **Prima nota**: quota del taglio a regime nei primi 100, 250, 500 ms dall'inizio della riproduzione, con e senza profilo del brano.
- **Punto d'avvio**: lo stesso passaggio suonato dall'inizio e da 5 s prima; differenza dei tagli applicati, media e massima.
- **Note dopo una pausa** (Zero Latency): cambiamento alla risonanza nei primi 10, 30, 60 ms di ogni nota contro quello a regime, e contro Balanced.
- **Quota persa**: parte del taglio di Balanced che Zero Latency non fa, sulle voci mai usate con una risonanza aggiunta; tempi allineati
  (centro del frame per i modi STFT, metà rampa per Zero Latency). Il renderer va usato con blocchi pari al passo, altrimenti registra un frame
  su due.
- Il costo si misura insieme: danno e presa sulle voci, rumore bianco e rosa.

### 2.11 Riferimento (v0.3, `v03_reference.py`)
Distanza dal bilanciamento: terzi d'ottava 100 Hz–10 kHz lisciati a un'ottava (senza, contano le note), livelli allineati, valore efficace. Casi con
risposta nota (stesso brano con un EQ noto), altri brani, materiale inadatto; loudness prima e dopo; fruscio nelle pause.

### 2.12 LEARN (v0.3, `v03_learn.py`)
Impara su una registrazione, giudica su **un'altra** della stessa persona con danno e presa del §2.8, contro le impostazioni di partenza sugli stessi file;
si contano solo le proposte offerte. Limite dichiarato: le misure sono della stessa famiglia di quelle con cui LEARN sceglie.

### 2.13 Restore (v0.6: `v06_restore.py`, `v06_texture.py`, `v06_codecs.py`)
- Registrazione intera, tagliata di netto, restaurata: si confronta ogni banda ERB sopra il taglio ogni 10 ms con l'originale. Suoni intonati e no a parte: una
  regola che dà lo stesso livello a tutti sembra giusta in media ed è sbagliata due volte.
- Livelli tenuti alla soglia d'udito in quiete, **solo per giudicare**, mai per stimare le costanti (la retta imparerebbe la soglia).
- Tessitura: ripetizione al periodo dell'altezza, nella struttura fine e nell'inviluppo, contro l'originale e contro un rumore costante.
- File passati per codificatori veri e per una linea telefonica; falsi allarmi su registrazioni intatte.

### 2.14 LEARN (v0.6: `v06_evidence_fit.py exam`, `v06_bands.py`, `v06_learn.py`, `v06_knobs.py`)
- L'orecchio si giudica sull'**audio** con la risonanza aggiunta, non sull'inviluppo con i decibel sommati (dava 0,99-1,00 invece di 0,85-0,94).
- Si impara su una registrazione e si giudica su **un'altra** della stessa sorgente passata per la stessa catena, sempre accanto alle impostazioni di serie: una proposta
  che non le batte non serve.
- Quota della coloritura tolta **e** danno sulla registrazione pulita, mai uno solo dei due; posti sbagliati per registrazione pulita accanto a quelli trovati.

## 3. Test d'ascolto (11.6) — protocollo, non ancora eseguiti (pagina pronta: `v04_listening.py`)
- **ABX** per l'udibilità (artefatti, differenze a parità di livello), almeno 16 prove per condizione,
  significatività con test binomiale.
- **Valutazioni a stimoli multipli** (stile MUSHRA, con riferimento nascosto e ancore) per naturalezza,
  chiarezza, brillantezza, intelligibilità, fatica, transitori, artefatti, preferenza.
- Sempre **a loudness allineata** (Gain Match o allineamento offline), ordine randomizzato, ascoltatori
  multipli (almeno 10 per una prima indicazione), sorgenti multiple, più livelli d'intensità.
- Analisi: modelli misti (ascoltatore come effetto casuale); nessuna superiorità statistica dichiarata senza
  partecipanti e analisi adeguati.

## 4. Confronto con i concorrenti (11.7) — politica ed esecuzione
Solo con demo o licenze legalmente disponibili, stessi segnali e livelli, impostazioni, versione, frequenza,
buffer e latenza documentati; nessun tentativo di replicare algoritmi non pubblici. Non eseguito nella v0.1, v0.2 e v0.3.

**Eseguito nella v0.4** sulla macchina dove i prodotti hanno licenza (mai in CI: la licenza FabFilter vieta l'elaborazione automatica
su server; le uscite non entrano mai nei dati di addestramento): `spectrair_bench_host` e `v04_competitors.py`, 48 kHz, blocchi di
512, offline, allineamento per latenza e correlazione, loudness integrata uguale, ogni prodotto lungo la propria quantità e
interpolato alla stessa riduzione. Prove: risonanze sulle voci (presa netta, danno, 200–3000 Hz, flutter), aria, de-ess, squilli
dei tamburi. Risultati, versioni e limiti: `Research/Reports/COMPETITORS_v0.4.md`. Le affermazioni pubbliche riportano versione,
materiale e metrica (Direttiva 2006/114/CE, D.Lgs. 145/2007); nessuna affermazione di "suono migliore" senza ascolto.

## 5. Riproducibilità
Ogni report in `Research/Reports/` riporta versione DSP, impostazioni, frequenza, blocco e latenza (sidecar
JSON della telemetria). Gli script sono in `Research/Experiments/` e `Research/Python/`; i segnali sintetici
sono seminati. Il renderer offline usa esattamente il motore del plug-in.

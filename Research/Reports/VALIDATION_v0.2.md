# ZYGOTE SPECTRAIR v0.2.0 — rapporto di validazione

Generato il 2026-12-21 da `Research/Experiments/v02_validation.py`. 48 kHz, qualità Balanced se non indicato; ogni numero esce dal DSP di produzione tramite il renderer offline. Le colonne *v0.1* sono misurate oggi con il renderer costruito dal tag v0.1.0, sugli stessi segnali. Il materiale sintetico ha semi fissi: mostra che cosa fa il motore a segnali noti e non sostituisce gli ascolti, **che non sono ancora stati fatti**.

## 1. Controllo delle risonanze: v0.1, v0.2 e Zero Latency sullo stesso materiale

Variazione di livello in dB, impostazioni di default (Depth 50 %) salvo indicazione; *forte* = Depth 100 %, Sensitivity 60 %. *Pulito* = stesso segnale senza risonanza: la peggiore banda (o armonica) toccata. Qualità Balanced; ultima colonna: Zero Latency.

| Segnale | Misura | v0.1 | **v0.2** | v0.2 Zero Latency |
|---|---|---|---|---|
| tono 200 Hz, +12 dB Q15 a 3 kHz | alla risonanza | -2.07 | **-4.22** | -4.36 |
| idem, forte | alla risonanza | -5.13 | **-8.78** | -9.09 |
| tono 200 Hz pulito, forte | pulito | -0.00 | **-0.00** | +0.00 |
| risonanza **larga** +8 dB Q3 a 5 kHz, Detail 0 | alla risonanza | -0.00 | **-5.93** | -5.95 |
| rumore rosa, +12 dB Q15 a 3 kHz | alla risonanza | -0.78 | **-2.33** | -2.38 |
| voce sintetica, +10 dB Q12 a 3,5 kHz | alla risonanza | -1.73 | **-2.94** | -2.98 |
| voce sintetica pulita, Vocal Integrity | pulito | -0.63 | **-0.39** | -0.25 |
| **basso** 55 Hz, rimbombo +9 dB Q8 a 220 Hz | alla risonanza | -0.05 | **-3.59** | -4.44 |
| idem, armonica vicina a 165 Hz | vicina | -0.00 | **-0.23** | -0.49 |
| basso pulito | pulito | -0.00 | **-0.00** | +0.00 |
| **batteria**, squillo a 900 Hz | alla risonanza | -0.02 | **-2.23** | -2.17 |
| batteria senza squillo, stesse impostazioni | pulito (corpo del rullante) | -0.00 | **-2.69** | -2.58 |
| batteria pulita, default | pulito | -0.02 | **-0.08** | -0.03 |
| risonanza debole coperta da una banda forte | alla risonanza (non udibile) | -0.31 | **-0.00** | +0.00 |
| la stessa, da sola | alla risonanza | -1.36 | **-3.68** | -4.02 |
| flauto 660 Hz con soffio | pulito | -0.00 | **-0.00** | +0.01 |

Su questo materiale, a parità di manopole, la v0.2 taglia di più: chi apre una sessione della v0.1 può abbassare Depth. Le parti nuove sono il basso (analisi da 8192 punti sotto 500-900 Hz), le risonanze larghe (Detail sotto il 50 %), gli squilli che tornano a ogni colpo e il peso di udibilità. Il corpo di un rullante (190 Hz) è un tono dentro il suo rumore, come uno squillo: al default è lasciato stare; con Selectivity oltre il 50 %, che cerca gli squilli, va escluso con Low Limit (i preset lo fanno).

## 2. Voci vere

VocalSet: 12 cantanti, ciascuno con un brano parlato, uno cantato a note tese e uno con vibrato; PTDB-TUG: 8 lettori. In tutto 44 registrazioni: metà delle persone è servita a tarare il rilevatore (22 registrazioni), l'altra metà **mai** (22). Vocal Integrity, default; a regime (file ripetuti fino a 16 s, misura dai 6 s).

*Pulito*: peggiore banda ERB (150 Hz-16 kHz) della registrazione intatta; *zona vocali*: la stessa fra 200 e 3000 Hz. *Presa netta*: variazione a una risonanza aggiunta (+10 dB, Q12, media di 400, 700, 1500, 3000 e 6000 Hz) meno quella della registrazione intatta nella stessa banda.

| Materiale | File | Pulito: v0.1 → **v0.2** | Zona vocali: v0.1 → **v0.2** | Presa netta: v0.1 → **v0.2** | Presa della v0.1 a parità di danno |
|---|---|---|---|---|---|
| parlato (VocalSet) | 12 | -0.86 → **-0.69** | -0.44 → **-0.35** | -0.59 → **-0.72** | -0.47 |
| lettura (PTDB-TUG) | 8 | -0.40 → **-0.30** | -0.18 → **-0.19** | -0.43 → **-0.56** | -0.31 |
| canto, note tese (VocalSet) | 12 | -1.92 → **-2.05** | -1.49 → **-1.38** | -0.53 → **-0.56** | -0.56 |
| canto, vibrato (VocalSet) | 12 | -1.32 → **-1.20** | -0.99 → **-0.66** | -0.48 → **-0.44** | -0.43 |
| solo voci mai usate: parlato (VocalSet) | 6 | -0.79 → **-0.64** | -0.45 → **-0.39** | -0.58 → **-0.68** | -0.48 |
| solo voci mai usate: lettura (PTDB-TUG) | 4 | -0.37 → **-0.32** | -0.19 → **-0.22** | -0.42 → **-0.56** | -0.36 |
| solo voci mai usate: canto, note tese (VocalSet) | 6 | -2.12 → **-2.32** | -1.48 → **-1.62** | -0.48 → **-0.42** | -0.52 |
| solo voci mai usate: canto, vibrato (VocalSet) | 6 | -1.49 → **-1.38** | -0.90 → **-0.59** | -0.42 → **-0.40** | -0.39 |

Presa netta per frequenza (v0.2): parlato -0.31 a 400 Hz, -0.42 a 700 Hz, -0.82 a 1500 Hz, -1.23 a 3000 Hz, -0.81 a 6000 Hz; lettura -0.49 a 400 Hz, -0.23 a 700 Hz, -0.36 a 1500 Hz, -0.75 a 3000 Hz, -0.95 a 6000 Hz; canto, note tese -0.14 a 400 Hz, -0.33 a 700 Hz, -0.69 a 1500 Hz, -0.97 a 3000 Hz, -0.67 a 6000 Hz; canto, vibrato -0.10 a 400 Hz, -0.36 a 700 Hz, -0.59 a 1500 Hz, -0.93 a 3000 Hz, -0.23 a 6000 Hz.

Lettura: sul **parlato** la v0.2 prende di più e tocca meno la voce pulita; sul **canto** le due versioni sono alla pari, con meno variazioni nella zona delle vocali (sulle note tese delle voci mai usate la v0.2 è leggermente peggiore, sul vibrato leggermente migliore). Le note tenute restano il materiale più difficile: le formanti alte di un cantante (3-8 kHz) stanno ferme come una risonanza e sono strette quanto lei. Sotto 700 Hz si prende poco: lì stanno le prime formanti, e il motore preferisce proteggerle.

Fino al 21/12/2026 questa suite leggeva di VocalSet solo gli estratti parlati, chiamandoli canto. La misura sul canto vero ha mostrato che il rilevatore di allora era peggiore della v0.1 sulle note tenute; è stato corretto prima della pubblicazione (DEVELOPMENT_LOG).

Dataset usati da copie locali, solo per misura, non distribuiti: *VocalSet* (Wilkins, Seetharaman, Wahl, Pardo, ISMIR 2018, Zenodo 1442513, CC BY 4.0); *PTDB-TUG* (Pirker, Wohlmayr, Petrik, Pernkopf, Interspeech 2011, ODbL 1.0).

## 3. Risonanze del corpo e della stanza su linee melodiche

Note diverse ogni 0,3 s attraverso una risonanza fissa (+10 dB, Q10): la nota che ci cade sopra rimbomba. Dentro un fotogramma una fondamentale non ha vicini sotto di sé; la v0.2 confronta le note fra loro (profilo delle note, da Selectivity 50 % in su, mai sulle voci).

| Linea | Motore | Pulita, peggiore banda | 165 Hz | 280 Hz | 420 Hz | 900 Hz |
|---|---|---|---|---|---|---|
| chitarra pizzicata | v0.1, Selectivity 75 % | -0.81 | -0.04 | -0.12 | -0.01 | -1.94 |
| chitarra pizzicata | v0.2, Selectivity 50 % | -0.79 | -0.32 | -1.87 | -0.67 | -4.84 |
| chitarra pizzicata | **v0.2, Selectivity 75 %** | -0.63 | -2.21 | -2.09 | -0.29 | -4.51 |
| chitarra, registro largo | v0.1, Selectivity 75 % | -0.60 | -0.04 | -0.12 | -0.70 | -0.11 |
| chitarra, registro largo | v0.2, Selectivity 50 % | -1.85 | -0.64 | -1.12 | -2.56 | -0.47 |
| chitarra, registro largo | **v0.2, Selectivity 75 %** | -1.93 | -1.65 | -1.48 | -2.54 | -0.28 |
| archi | v0.1, Selectivity 75 % | -0.11 | -0.01 | -0.04 | -0.04 | -1.28 |
| archi | v0.2, Selectivity 50 % | -0.61 | -0.09 | -0.80 | -0.57 | -4.10 |
| archi | **v0.2, Selectivity 75 %** | -0.25 | -0.01 | -1.83 | -0.85 | -4.27 |
| basso | v0.1, Selectivity 75 % | -0.00 | -0.00 | -0.02 | -0.02 | -0.36 |
| basso | v0.2, Selectivity 50 % | -0.65 | -1.57 | -1.51 | -1.67 | -2.38 |
| basso | **v0.2, Selectivity 75 %** | -0.38 | -1.67 | -1.75 | -2.67 | -2.94 |

**Quanto costa il profilo alle linee pulite** (30 linee senza risonanze, anche melodie che tornano sempre sulla stessa nota; Selectivity 75 %, Depth 60 %): da solo sposta la banda più toccata di -0.37 dB (mediana), -1.97 dB nel caso peggiore, quando una nota ricorrente gli sembra una risonanza. Tutto il motore insieme: -0.67 dB di mediana, -2.17 dB nel caso peggiore.

## 4. Rumore musicale

Due indicatori oggettivi. *Kurtosis sul rumore* (Uemura et al. 2008): rumore bianco attraverso i guadagni guidati dal programma via sidechain, ln(kurt uscita / kurt ingresso); 0 = nessun rumore musicale aggiunto, 0,2 = meno di mezzo punto sulla scala d'ascolto di quel lavoro, 0,45 = un punto su 4. *Forma sul programma* (Torcoli 2019) meno lo stesso valore per un EQ statico con la curva media. Autotest dello strumento: rumore bianco 6.01 (teoria 6), sottrazione spettrale 2.716 (teoria 2,718).

| Qualità | Default: kurtosis media / massima | Default: forma, massima | Forte: kurtosis media / massima | Forte: forma, massima |
|---|---|---|---|---|
| Eco | +0.012 / +0.032 | +0.043 | +0.104 / +0.283 | +0.085 |
| Low Latency | +0.004 / +0.008 | +0.008 | +0.032 / +0.060 | +0.020 |
| Balanced | +0.016 / +0.044 | +0.057 | +0.150 / +0.419 | +0.114 |
| High Quality | +0.016 / +0.044 | +0.056 | +0.150 / +0.417 | +0.113 |
| Ultra | +0.028 / +0.072 | +0.058 | +0.281 / +0.811 | +0.105 |
| Zero Latency | +0.015 / +0.041 | +0.047 | +0.129 / +0.358 | +0.108 |

Ai default il motore resta molto sotto i limiti in ogni qualità: sul rumore non taglia (la tonalità pesa l'evidenza), quindi non insegue picchi casuali. **Tarature provate e scartate**: un attack più lento dove l'evidenza è debole (30, 60, 90 ms) abbassa la kurtosis del 9 % ma anche il taglio del 14 %, cioè a parità di taglio non migliora. I massimi vengono dal canto (i tagli seguono le note): sul parlato e sul materiale sintetico le impostazioni forti restano sotto 0,2 in Balanced. Nessuno di questi indicatori è stato validato con ascolti su soppressori di risonanze.

## 5. Generatore armonico

Componenti non armoniche (aliasing) rispetto al segnale, seno di ampiezza 0,5, Harmonic Density e Excitation al 100 %, 48 kHz:

| Frequenza | v0.1, 20 Hz-20 kHz | **v0.2, 20 Hz-20 kHz** | v0.2, 20-24 kHz |
|---|---|---|---|
| 3.517 kHz | -88 dB | **-88 dB** | -133 dB |
| 5.023 kHz | -79 dB | **-88 dB** | -124 dB |
| 7.019 kHz | -61 dB | **-88 dB** | -114 dB |
| 9.007 kHz | -57 dB | **-87 dB** | -91 dB |
| 11.003 kHz | -51 dB | **-83 dB** | -132 dB |
| 13.007 kHz | -61 dB | **-82 dB** | -95 dB |
| 15.013 kHz | -50 dB | **-78 dB** | -114 dB |

**Correzione alla v0.1.** Il report della v0.1 dava componenti non armoniche sotto −104 dB a 1; 3,5; 6 e 12 kHz. A 1, 6 e 12 kHz (sottomultipli di 48) gli alias cadono esattamente sulle armoniche e non si vedono: accanto, a 12,007 kHz e con le stesse impostazioni, la v0.1 misura −67 dB. Con toni forti e spinta massima la v0.1 (2×) sta fra −50 e −61 dB da 7 a 15 kHz. La v0.2 lavora a 4×.

Rapporto rumore/maschera pesato A (ANMR, Kahles et al. 2019: sotto −10 dB l'aliasing è considerato inudibile), seno 0,5:

| Impostazione | 3.5 kHz | 4.2 kHz | 5.6 kHz | 7.0 kHz | 9.4 kHz | 11.2 kHz | 14.1 kHz |
|---|---|---|---|---|---|---|---|
| 44.1 kHz, Excitation 50 % | -74 | -48 | -72 | -45 | -54 | -43 | -20 |
| 44.1 kHz, Excitation 100 % | -74 | -51 | -68 | -52 | -33 | -27 | -3 |
| 48 kHz, Excitation 50 % | -57 | -73 | -68 | -51 | -47 | -57 | -25 |
| 48 kHz, Excitation 100 % | -58 | -73 | -65 | -54 | -34 | -38 | -12 |

Due toni (44,1 kHz, 0,2 ciascuno, Density 100 %, Excitation 70 %): 7 + 8 kHz: differenza -61 dB, terzo ordine -27 / -26 dB; 11 + 12 kHz: differenza -61 dB, terzo ordine -26 / -26 dB. I prodotti di terzo ordine fanno parte dell'effetto (un generatore armonico su due toni li produce per definizione); quelli bassi restano trascurabili.

Timbre, armoniche pari rispetto alle dispari (seno 3,5 kHz): 0 % → -138 dB, 25 % → -8 dB, 50 % → -2 dB, 75 % → +3 dB, 100 % → +7 dB.

Rnonlin su voce (1 = nessuna distorsione percepibile): Density 0 % 1.000, 30 % 0.999, 100 % 0.992; per confronto un clip duro della stessa voce 0.861. La metrica viene dagli altoparlanti: qui ordina le impostazioni, non le certifica.

## 6. Restauro della banda (Restore)

Materiale a banda piena (rumore modulato, −3 dB/ottava), tagliato a mattone come fa un codec e poi restaurato in automatico (Restore 100 %):

| Taglio | Banda ricostruita | Prima | Dopo, rispetto all'originale |
|---|---|---|---|
| 9 kHz | 9.7-18.0 kHz | -126 dB | **-2.6 dB** |
| 12 kHz | 12.7-19.0 kHz | -124 dB | **-2.2 dB** |
| 15 kHz | 15.7-19.0 kHz | -122 dB | **-2.6 dB** |

Registrazione scura per natura (passa-basso a 12 dB/ottava da 3 kHz): variazione massima 1.2e-07, cioè nessun intervento. Il contenuto è nuovo (seconde armoniche dell'ottava sotto il taglio), non quello perso.

## 7. Zero Latency: quanto è in ritardo il taglio

Una parziale a 3 kHz sale di 12 dB all'improvviso (Depth 100 %, Sensitivity 60 %); tempi rispetto all'audio allineato in uscita:

| Qualità | Latenza | Metà del taglio finale | 90 % | Taglio finale |
|---|---|---|---|---|
| Balanced | 2116 campioni (44.1 ms) | 20 ms | 69 ms | -5.82 dB |
| Low Latency | 292 campioni (6.1 ms) | 129 ms | 224 ms | -3.08 dB |
| Zero Latency | 0 campioni (0.0 ms) | 51 ms | 99 ms | -6.00 dB |

In Zero Latency nessun campione è trattenuto: il segnale passa per dodici campane a variabili di stato. Il taglio arriva però più tardi del suono, e sui transienti non c'è lookahead: la modalità è pensata per suonare e per il palco, sulle risonanze che restano.

## 8. Loudness e limitatore

Misuratore LUFS: entro 0,03 LU dai segnali EBU Tech 3341 a 44,1, 48 e 96 kHz (test automatici). Limitatore true-peak a −1 dBTP su voce e batteria a +7.8 dBTP: uscita -0.95 dBTP (misura 8×), latenza aggiunta 88 campioni. Soft clip, senza latenza: picco campione -1.00 dBFS, true peak +3.06 dBTP (non controlla i picchi fra i campioni).

## 9. Coordinamento: A/B/C/D

Voce sintetica con una risonanza nella regione dell'aria (+10 dB Q8 a 6 kHz) e fricative, dopo 3 s. Impostazioni comuni: Hybrid, Depth 80 %, Sensitivity 60 %, Mid Air 50 %, High Air 60 %, Harmonic Density 50 %. A = senza aria; B = Depth 0; C = entrambi **senza** coordinamento (regole ZSCI e budget ZSB spenti = due processori in serie); D = Z-SPECTRA completo.

| Configurazione | Vocali, alla risonanza (5,85-6,15 kHz) | Vocali, ai suoi lati (5-5,6 e 6,5-7 kHz) | Vocali, aria 9-14 kHz | Fricative 4-11 kHz |
|---|---|---|---|---|
| A solo soppressione | -2.04 | -0.00 | -0.01 | -0.71 |
| B solo enhancement | +1.19 | +1.47 | +1.72 | +0.89 |
| C serie non coordinata | -0.65 | +1.55 | +1.75 | +0.23 |
| D Z-SPECTRA | -2.00 | +1.39 | +1.66 | -0.10 |

Lettura: in serie (C) aria e armoniche restituiscono 1.4 dei 2.0 dB tolti alla risonanza; coordinate (D) ne restituiscono 0.0, e l'aria attorno resta quasi la stessa (+1.7 contro +1.7 dB). Regole: niente lift dove si taglia, né su una risonanza confermata mentre il suo taglio riposa; niente armoniche sopra regioni soppresse; budget. Materiale sintetico: la verifica percettiva richiede gli ascolti.

## 10. Latenza e CPU

Un core della macchina di sviluppo (AMD Zen 2), stereo, 48 kHz, blocchi da 512; migliore di tre passate. Tabella completa: [PERF_v0.2.md](PERF_v0.2.md). Fra parentesi la v0.1.

| Qualità | Latenza | Uso tipico | Caso peggiore |
|---|---|---|---|
| Eco | 1060 campioni (22.1 ms) | 2.1 % (5.3) | 4.6 % (7.6) |
| Low Latency | 292 campioni (6.1 ms) | 4.5 % (6.0) | 8.5 % (9.1) |
| Balanced | 2116 campioni (44.1 ms) | 3.9 % (7.9) | 8.7 % (13.1) |
| High Quality | 2116 campioni (44.1 ms) | 5.4 % (11.1) | 13.6 % (20.5) |
| Ultra | 4164 campioni (86.8 ms) | 5.8 % (13.6) | 14.9 % (32.7) |
| Zero Latency | 0 campioni (0.0 ms) | 3.6 % | 10.4 % |

Il caso peggiore della v0.2 comprende più lavoro di quello della v0.1 (restauro, sei bande, limitatore, risonanze larghe). Kernel AVX2 + FMA; senza AVX2 il motore usa codice portabile, circa 1,5-2,5 volte più lento.

## 11. Preset di fabbrica

271 preset resi sul materiale della loro famiglia ([PRESETS_v0.2.md](PRESETS_v0.2.md)). Taglio della risonanza di prova contro peggiore banda del materiale pulito, mediane:

| Intensità | Preset | Alla risonanza (dB) | Pulito, peggiore (dB) |
|---|---|---|---|
| Gentle | 18 | −0.71 | −0.21 |
| Moderate | 113 | −1.86 | −0.54 |
| Strong | 51 | −3.33 | −1.28 |
| Extreme | 4 | −5.11 | −2.40 |
| Moderate (bus e master) | 25 | −0.78 | −1.33 |

33 preset su 211 restano fuori dalla finestra della loro intensità, quasi tutti di pochi decimi; quelli per risonanze sotto 350 Hz di una sola linea o di una voce fanno poco su questo materiale. Variazione di loudness massima -2.5 LU (preset estremi). I preset sono tarati con le misure, **non con le orecchie**.

## 12. Limiti

- Nessun test d'ascolto, nessun confronto con altri prodotti, nessuna prova estesa in DAW diverse.
- Risonanze sotto 700 Hz sulle voci: prese solo in parte, per proteggere le prime formanti; sul canto il rilevatore non è migliore della v0.1.
- Il profilo delle note ha bisogno di qualche battuta e può prendere per risonanza una nota ricorrente (-1.97 dB nel caso peggiore a Depth 60 %, §3).
- Picchi stabili e naturali di una voce o di uno strumento (formante del cantante, corpo del rullante) assomigliano a risonanze: Character, Low Limit e le bande servono a escluderli.
- Le soglie degli indicatori percettivi vengono da altri ambiti (cancellazione del rumore, altoparlanti, aliasing): qui ordinano le impostazioni.

Durata dell'esecuzione: 253 s.

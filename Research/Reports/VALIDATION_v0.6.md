# Validazione della v0.6 (31/12/2026)

Scritto da `Research/Experiments/v06_validation.py`: le tabelle vengono dai file in `v0.6_raw/`, che sono l'uscita degli script; le frasi sono a mano.
Confronti con la v0.5.0 (renderer costruito dal tag, o Algorithm v0.5, che è lo stesso motore campione per campione). Decibel di livello; 48 kHz.

**Restore è quello della v0.6.1.** La v0.6.0, uscita poche ore prima, aveva un difetto che il suo esame non poteva vedere perché guardava solo sopra il taglio (§3). La correzione è stata decisa su *fit* e *dev*, ma il
difetto era stato visto anche sull'esame, che quindi è stato guardato due volte. LEARN non è cambiato fra le due.

**Materiale.** Registrazioni con licenza libera, copie locali mai distribuite (autori in `THIRD_PARTY_NOTICES.md`), divise per persona:
*fit* (114 registrazioni: le costanti vengono da qui), *dev* (55: su queste si sono prese le decisioni), *esame* (81: guardate alla fine, a costanti ferme).
VCTK, TSP, URSing, GuitarSet e Free Music Archive sono nuove per il progetto; le persone d'esame di PTDB-TUG e VocalSet erano già state misurate nelle versioni
precedenti, mai per Restore né per questo LEARN. Due limiti della divisione: GuitarSet è diviso per brano (stesse chitarre e stessi sei musicisti in tutti gli insiemi), URSing per canzone (qualche cantante può ricorrere). Ogni registrazione dura dodici secondi.
**Se non è scritto altro, i numeri sono quelli dell'esame.** Nessun ascolto: dove si dice "più vicino", è una misura.

## In breve

- **Restore**, registrazioni tagliate a 8 kHz e restaurate, errore del livello sopra il taglio sui suoni intonati: voci lette 7,7 → 4,4 dB, cantate 9,7 → 5,2,
  chitarre 6,1 → 3,8, canzoni 5,8 → 4,3; su consonanti, respiri e attacchi 6,9 → 5,0, 6,1 → 3,7, 4,5 → 2,8, 5,2 → 4,2. Tagliate a 4 kHz migliora in sette casi su otto;
  non migliora sulle canzoni fuori dai suoni intonati (7,9 → 8,1 dB).
- **File veri**: la fine della banda si trova come nella v0.5 (telefono e MP3 a 32 e 24 kbit/s 18 volte su 18); l'errore sopra la fine scende in ogni caso (MP3 a 32 kbit/s 6,1 → 4,4 dB sui suoni
  intonati, telefono 11,5 → 9,1).
- **Ciò che resta sotto il taglio non viene coperto**: più di 6 dB di troppo in 0 registrazioni su 81, a 4 e a 8 kHz (v0.5: 2 e 7; v0.6.0: 5 e 0). Bilanciamento sopra il taglio, errore medio: 6,8 → 4,9 dB a 4 kHz,
  5,9 → 4,2 a 8 kHz; le canzoni però restano circa 3 dB più scure del vero.
- **LEARN**, imparato su una registrazione e giudicato su un'altra (32 casi), quota di coloritura tolta / danno sulla registrazione pulita: LIGHT 8 % / 0,21 dB →
  8 % / 0,08; NATURAL 9 % / 0,28 → 14 % / 0,17; FIRM 11 % / 0,37 → 21 % / 0,34. Le impostazioni di serie: 9 % / 0,21. Non migliora FIRM sul canto (13 → 9 %) e la sua
  banda peggiore (−1,51 → −2,32 dB).
- **Una banda sul punto giusto** toglie 4,2 dB di una risonanza di +10; le impostazioni di serie 0,7.
- **Sessioni vecchie intatte**: con Algorithm v0.5 e v0.4 i 33 casi di `v04_identity.py` danno gli stessi campioni della v0.5.0.
- **Il resto del motore non è cambiato**: con Restore spento Algorithm v0.6 dà gli stessi campioni di v0.5.

## 1. Che cosa non cambia

`v04_identity.py`, 33 casi mono e stereo (ogni qualità, M/S, link, sidechain Key e Unmask, profilo del brano, riferimento, monitor, limitatore, De-Ess, armoniche, tre
casi con Restore, 44,1/48/96 kHz) contro il renderer della v0.5.0: differenza massima 0 con Algorithm v0.5, 0 con Algorithm v0.4 e, spegnendo Restore da entrambe le parti, 0 anche con
Algorithm v0.6. In più, una sessione salvata dal VST3 della v0.5.0 (come sta, e con Restore acceso) aperta nel VST3 della v0.6.0 in un host: compare come Algorithm v0.5 e dà gli stessi campioni.

## 2. Restore: il livello degli acuti

Ogni registrazione è tagliata di netto (fase lineare), restaurata con Restore al 100 % e Auto, e confrontata con l'originale ogni 10 ms in ogni banda ERB sopra il taglio.
*Errore*: radice della media dei quadrati, dB. *Troppo forte*: quota di bande con più di 6 dB in eccesso. *Intonati* e *consonanti, respiri* vengono dall'originale (periodicità
sotto 1,2 kHz), non da ciò che guarda il plug-in. I livelli sono tenuti alla soglia d'udito in quiete: ciò che nessuno sente non conta, per questo a 12 kHz gli errori sono piccoli per tutti.

| Taglio | Materiale | Suoni | Senza Restore | v0.5: errore / troppo forte | v0.6: errore / troppo forte |
|---|---|---|---|---|---|
| 4 kHz | voci lette | intonati | 19,2 | 12,4 / 39 % | 8,8 / 24 % |
| 4 kHz | voci lette | consonanti, respiri | 24,3 | 12,1 / 10 % | 9,8 / 12 % |
| 4 kHz | voci cantate | intonati | 19,4 | 12,1 / 29 % | 9,7 / 25 % |
| 4 kHz | voci cantate | consonanti, respiri | 20,2 | 13,0 / 7 % | 8,9 / 5 % |
| 4 kHz | chitarre | intonati | 18,0 | 8,8 / 22 % | 7,2 / 20 % |
| 4 kHz | chitarre | altri | 16,9 | 8,6 / 11 % | 6,7 / 10 % |
| 4 kHz | canzoni | intonati | 24,1 | 8,7 / 30 % | 8,0 / 19 % |
| 4 kHz | canzoni | altri | 27,4 | 7,9 / 24 % | 8,1 / 15 % |
| 8 kHz | voci lette | intonati | 10,7 | 7,7 / 27 % | 4,4 / 5 % |
| 8 kHz | voci lette | consonanti, respiri | 15,3 | 6,9 / 13 % | 5,0 / 6 % |
| 8 kHz | voci cantate | intonati | 9,9 | 9,7 / 33 % | 5,2 / 14 % |
| 8 kHz | voci cantate | consonanti, respiri | 11,2 | 6,1 / 13 % | 3,7 / 6 % |
| 8 kHz | chitarre | intonati | 8,8 | 6,1 / 18 % | 3,8 / 9 % |
| 8 kHz | chitarre | altri | 8,4 | 4,5 / 6 % | 2,8 / 2 % |
| 8 kHz | canzoni | intonati | 12,1 | 5,8 / 17 % | 4,3 / 9 % |
| 8 kHz | canzoni | altri | 14,4 | 5,2 / 17 % | 4,2 / 9 % |
| 12 kHz | voci lette | intonati | 0,5 | 0,7 / 1 % | 0,6 / 0 % |
| 12 kHz | voci lette | consonanti, respiri | 1,3 | 1,7 / 2 % | 1,7 / 3 % |
| 12 kHz | voci cantate | intonati | 0,4 | 0,5 / 0 % | 0,3 / 0 % |
| 12 kHz | voci cantate | consonanti, respiri | 0,4 | 0,5 / 0 % | 0,4 / 0 % |
| 12 kHz | chitarre | intonati | 0,4 | 0,4 / 0 % | 0,2 / 0 % |
| 12 kHz | chitarre | altri | 0,1 | 0,1 / 0 % | 0,0 / 0 % |
| 12 kHz | canzoni | intonati | 0,8 | 0,9 / 1 % | 0,7 / 1 % |
| 12 kHz | canzoni | altri | 1,3 | 1,3 / 2 % | 1,0 / 1 % |

Dove resta indietro: a 4 kHz un errore di 7-10 dB è ancora grande (l'ottava 4-8 kHz di una voce dipende dalla vocale e dalla persona più che da ciò che sta sotto); sulle voci cantate
un quarto delle bande è ancora troppo forte.

## 3. Restore: il bilanciamento, e ciò che sta sotto il taglio

Altro modo di guardare: livello medio (potenza) dell'intera registrazione, come lo mostra un analizzatore, dopo i primi tre secondi. *Sopra*: dal taglio a un'ottava più su (al massimo 16 kHz), meno l'originale: mediana e,
fra parentesi, dimensione media dell'errore. *Coperte*: registrazioni in cui appena sotto il taglio (fra 0,82 e 0,97) c'è più di 6 dB di troppo, cioè suono nuovo sopra ciò che c'era ancora. *Mancate*: fine mai trovata (escluse dal resto).

| Taglio | Materiale | Sopra, v0.5 | Sopra, v0.6 | Coperte, v0.5 → v0.6 | Mancate, v0.5 → v0.6 |
|---|---|---|---|---|---|
| 4 kHz | voci lette | −1,8 (5,1) dB | −0,4 (3,8) dB | 0 → 0 su 27 | 0 → 0 |
| 4 kHz | voci cantate | −4,9 (10,3) dB | −1,3 (6,4) dB | 1 → 0 su 24 | 0 → 0 |
| 4 kHz | chitarre | −5,4 (6,1) dB | −3,6 (4,4) dB | 0 → 0 su 10 | 1 → 0 |
| 4 kHz | canzoni | 1,0 (5,2) dB | −3,6 (4,9) dB | 1 → 0 su 20 | 0 → 0 |
| 4 kHz | **tutto** | −1,7 (6,8) dB | −2,7 (4,9) dB | 2 → 0 su 81 | 1 → 0 |
| 8 kHz | voci lette | −0,8 (3,9) dB | −2,4 (4,0) dB | 0 → 0 su 27 | 0 → 0 |
| 8 kHz | voci cantate | 6,9 (9,2) dB | −0,2 (4,1) dB | 6 → 0 su 24 | 1 → 0 |
| 8 kHz | chitarre | −0,4 (2,0) dB | −1,4 (2,4) dB | 0 → 0 su 10 | 1 → 0 |
| 8 kHz | canzoni | 0,7 (6,5) dB | −3,0 (5,5) dB | 1 → 0 su 20 | 1 → 1 |
| 8 kHz | **tutto** | 0,7 (5,9) dB | −1,4 (4,2) dB | 7 → 0 su 81 | 3 → 1 |

**Il difetto della v0.6.0.** Sopra la formante del cantante (circa 3 kHz) molte voci cadono di 20-50 dB in mezzo chilohertz, come un filtro. La regola che cerca la fine vera di un file ricampionato la scambiava per quella: Restore partiva
fino a 750 Hz troppo in basso e copriva gli acuti deboli rimasti, da 9 a 29 dB di troppo fra 3,3 e 3,9 kHz, in 9 registrazioni cantate su 80 tagliate a 4 kHz (5 su 24 dell'esame). Due rimedi: sotto i 7 kHz si parte dove la
registrazione finisce davvero; e in media su tre secondi il suono nuovo non supera di oltre 8 dB ciò che c'è appena sotto la fine, come accade in tutte le registrazioni intere tranne circa una su cento (`jumps.txt`, 169
registrazioni). Risultato: 0 su 250 a 4 kHz (*fit*, *dev* ed esame insieme).

**Dove non è meglio.** Le canzoni escono in media 3 dB più scure del vero; la v0.5 in media era giusta, con errori più grandi nei due sensi. A 8 kHz l'errore medio delle chitarre
(2,0 → 2,4 dB) e delle voci lette (3,9 → 4,0) non scende. Le rette stimano il livello tipico in decibel, e i momenti forti (piatti, attacchi) restano sotto.
Provati e lasciati, su *dev*: dinamica della stima più ampia e margine della pendenza più piccolo; aggiustavano le canzoni e peggioravano le voci.

## 4. Restore: di che cosa sono fatti gli acuti

Quanto la banda generata si ripete al periodo dell'altezza, nella struttura fine (armoniche: verso 1; rumore: circa 0,1) / nell'inviluppo (rumore costante: 0; soffio che pulsa con la
voce: di più). Fotogrammi intonati delle voci.

| Taglio | Voci | Registrazione | 4,2-6 kHz | 6-8 kHz | 8,3-12 kHz | 12-16 kHz |
|---|---|---|---|---|---|---|
| 4 kHz | lette | intera (il vero) | 0,33 / 0,46 | 0,25 / 0,39 | 0,20 / 0,44 | 0,16 / 0,31 |
| 4 kHz | cantate | intera (il vero) | 0,54 / 0,55 | 0,43 / 0,50 | 0,31 / 0,50 | 0,23 / 0,43 |
| 4 kHz | lette | v0.5 | 0,33 / 0,61 | 0,31 / 0,62 | 0,28 / 0,65 | 0,28 / 0,63 |
| 4 kHz | cantate | v0.5 | 0,55 / 0,67 | 0,49 / 0,68 | 0,41 / 0,69 | 0,36 / 0,67 |
| 4 kHz | lette | v0.6 | 0,27 / 0,42 | 0,22 / 0,43 | 0,17 / 0,48 | 0,16 / 0,48 |
| 4 kHz | cantate | v0.6 | 0,47 / 0,47 | 0,32 / 0,40 | 0,21 / 0,42 | 0,17 / 0,41 |
| 8 kHz | lette | intera (il vero) |  |  | 0,20 / 0,44 | 0,16 / 0,31 |
| 8 kHz | cantate | intera (il vero) |  |  | 0,31 / 0,50 | 0,23 / 0,43 |
| 8 kHz | lette | v0.5 |  |  | 0,23 / 0,60 | 0,22 / 0,59 |
| 8 kHz | cantate | v0.5 |  |  | 0,36 / 0,62 | 0,32 / 0,62 |
| 8 kHz | lette | v0.6 |  |  | 0,17 / 0,43 | 0,16 / 0,43 |
| 8 kHz | cantate | v0.6 |  |  | 0,30 / 0,43 | 0,23 / 0,41 |

La v0.5 pulsava troppo (0,59-0,69 contro 0,31-0,55 del vero): si sentirebbe come un ronzio. La v0.6 sta vicina al vero nell'inviluppo; nella struttura fine resta sotto sulle note cantate fra 6 e 12 kHz:
lì il vero ha armoniche più nitide.

## 5. Restore: file veri

Diciotto registrazioni passate per i codificatori di ffmpeg o per una linea telefonica simulata (300-3400 Hz, 8 kHz, μ-law) e riportate a 48 kHz; Restore in Auto.

| File | Fine trovata, v0.5 → v0.6 | dopo (v0.6) | Errore sopra la fine, intonati / altri: v0.5 | v0.6 |
|---|---|---|---|---|
| MP3 64 kbit/s | 16/18 → 16/18 | 1,6 s | 0,0 / 0,0 dB | 0,0 / 0,0 dB |
| MP3 32 kbit/s | 18/18 → 18/18 | 1,6 s | 6,1 / 6,3 dB | 4,4 / 4,1 dB |
| MP3 24 kbit/s | 18/18 → 18/18 | 1,6 s | 8,7 / 13,2 dB | 7,1 / 10,2 dB |
| AAC 48 kbit/s | 3/18 → 3/18 | 1,6 s | nessuno da misurare | nessuno da misurare |
| Opus 24 kbit/s | 0/18 → 0/18 | - | nessuno da misurare | nessuno da misurare |
| Opus 16 kbit/s | 0/18 → 0/18 | - | nessuno da misurare | nessuno da misurare |
| file a 16 kHz | 17/18 → 17/18 | 1,6 s | 3,9 / 4,5 dB | 3,4 / 2,6 dB |
| telefono | 18/18 → 18/18 | 1,6 s | 11,5 / 12,2 dB | 9,1 / 10,9 dB |

AAC e Opus riempiono da soli i loro acuti: una fine si trova solo sopra i 18 kHz (3 file AAC su 18). **Falsi allarmi**: 7 registrazioni intatte su 81, le stesse con v0.5 e v0.6, tutte canzoni MP3. Quattro finiscono davvero fra 18,5 e 19,25 kHz; in tre la banda finisce a
16-17,5 kHz per quattro-sei secondi (`alarms_detail.txt`), probabilmente perché lì il codificatore ha lasciato cadere gli acuti. Nessuna voce e nessuna chitarra.

## 6. LEARN: l'orecchio

A ogni registrazione viene aggiunta una risonanza (Q da 4 a 14, 250 Hz-9 kHz) e si chiede in ogni punto se è aggiunta o della sorgente. *Area ROC*: 1 = distingue sempre, 0,5 = tira a
sorte. Il giudizio della v0.5 era il profilo medio nel tempo degli stessi secondi.

| Materiale | Area ROC a +4 / +7 / +10 dB: v0.5 | v0.6 | v0.6: trovate a +10 dB, certezza oltre 40 % / 60 % | v0.6: posti sbagliati per registrazione pulita, oltre 40 % / 60 % | v0.5: posti sbagliati |
|---|---|---|---|---|---|
| voci lette | 0,61 / 0,83 / 0,77 | 0,87 / 0,97 / 0,94 | 67 / 26 % | 0,30 / 0,07 | 2,70 |
| voci cantate | 0,58 / 0,72 / 0,77 | 0,71 / 0,85 / 0,89 | 58 / 21 % | 0,58 / 0,17 | 6,96 |
| chitarre | 0,54 / 0,54 / 0,81 | 0,82 / 0,88 / 0,92 | 20 / 0 % | 0,40 / 0,10 | 6,00 |
| canzoni | 0,64 / 0,85 / 0,85 | 0,74 / 0,86 / 0,85 | 65 / 20 % | 0,70 / 0,20 | 4,30 |

La v0.5 prendeva per risonanze da 3 a 7 gobbe naturali di ogni registrazione pulita: su un cantante, quasi 7. La v0.6 ne segna meno di una, ma è prudente: da *possible* (40 %) in su
trova circa due risonanze forti su tre sulle voci e nelle canzoni, da *likely* (60 %) in su al massimo una su quattro. Sulle chitarre trova poco: in dodici secondi sente quattro suoni diversi, e quattro sono
pochi (nel plug-in LEARN ascolta fino a venti secondi). Sulle canzoni l'area migliora solo a +4 dB; i posti sbagliati scendono anche lì.

## 7. LEARN: che cosa fa una banda sul punto giusto

Diciassette voci, risonanza di +10 dB (Q 12) a 700, 1500, 3000 e 6000 Hz; cambiamento di livello (`v06_bands.py`).

| Impostazione | Sulla risonanza (700 / 1500 / 3000 / 6000 Hz) | Stesso punto, voce pulita | Taglio più profondo altrove |
|---|---|---|---|
| impostazioni di serie | −0,67 dB (−0,4 / −0,5 / −1,0 / −0,8) | −0,09 dB | −0,60 dB |
| Depth 100 % e Deep Range | −2,23 dB (−1,7 / −2,0 / −2,7 / −2,5) | −0,36 dB | −2,12 dB |
| banda sul punto, Sensitivity 0 dB, Depth 200 % | −1,21 dB (−0,7 / −1,0 / −1,7 / −1,4) | −0,17 dB | −0,59 dB |
| banda sul punto, Sensitivity +8 dB, Depth 200 % | −4,17 dB (−3,1 / −4,2 / −4,9 / −4,5) | −0,97 dB | −0,54 dB |
| banda sul punto, Sensitivity +12 dB, Depth 200 % | −4,16 dB (−3,1 / −4,2 / −4,9 / −4,5) | −0,97 dB | −0,54 dB |

Oltre +8 dB di Sensitivity non si guadagna altro: LEARN usa da +4 a +12 dB e Depth da 100 a 200 %, secondo la certezza. Se la banda è messa per errore su una voce pulita, lì toglie circa 1 dB.

## 8. LEARN: dal primo all'ultimo passo

LEARN ascolta una registrazione, con o senza due risonanze aggiunte (da +5 a +10 dB, Q da 4 a 12, 300 Hz-8 kHz); le impostazioni che propone lavorano su **un'altra** registrazione della stessa voce, chitarra o
canzone, passata per la stessa catena. *Tolto*: quota della coloritura aggiunta che scompare. *Danno*: quanto cambia la registrazione pulita, media delle bande ERB (fra parentesi la banda peggiore).
De-Ess, aria e Restore esclusi.

| Materiale | Impostazioni | v0.5: tolto / danno (banda peggiore) | v0.6: tolto / danno (banda peggiore) |
|---|---|---|---|
| voci lette | impostazioni di serie | 7 % / 0,09 dB (−0,55) | 7 % / 0,09 dB (−0,55) |
| voci lette | LIGHT | 4 % / 0,12 dB (−0,74) | 4 % / 0,06 dB (−0,48) |
| voci lette | NATURAL | 7 % / 0,17 dB (−0,95) | 11 % / 0,17 dB (−1,05) |
| voci lette | FIRM | 8 % / 0,31 dB (−1,37) | 18 % / 0,39 dB (−1,98) |
| voci cantate | impostazioni di serie | 10 % / 0,21 dB (−1,28) | 10 % / 0,21 dB (−1,28) |
| voci cantate | LIGHT | 6 % / 0,26 dB (−2,14) | 11 % / 0,06 dB (−0,64) |
| voci cantate | NATURAL | 6 % / 0,39 dB (−2,81) | 19 % / 0,13 dB (−1,25) |
| voci cantate | FIRM | 13 % / 0,42 dB (−2,59), proposta 7/8 volte | 9 % / 0,41 dB (−3,06), proposta 6/8 volte |
| chitarre | impostazioni di serie | 12 % / 0,30 dB (−1,14) | 12 % / 0,30 dB (−1,14) |
| chitarre | LIGHT | 14 % / 0,17 dB (−0,82) | 11 % / 0,13 dB (−0,77) |
| chitarre | NATURAL | 13 % / 0,21 dB (−0,95) | 18 % / 0,21 dB (−1,11) |
| chitarre | FIRM | 15 % / 0,43 dB (−1,30), proposta 6/8 volte | 34 % / 0,25 dB (−1,85), proposta 6/8 volte |
| canzoni | impostazioni di serie | 6 % / 0,24 dB (−1,08) | 6 % / 0,24 dB (−1,08) |
| canzoni | LIGHT | 10 % / 0,28 dB (−0,97) | 7 % / 0,07 dB (−0,31) |
| canzoni | NATURAL | 12 % / 0,36 dB (−1,20) | 10 % / 0,16 dB (−0,73) |
| canzoni | FIRM | 11 % / 0,34 dB (−0,83), proposta 6/8 volte | 19 % / 0,27 dB (−2,15) |
| **tutto** | impostazioni di serie | 9 % / 0,21 dB (−1,01) | 9 % / 0,21 dB (−1,01) |
| **tutto** | LIGHT | 8 % / 0,21 dB (−1,17) | 8 % / 0,08 dB (−0,55) |
| **tutto** | NATURAL | 9 % / 0,28 dB (−1,48) | 14 % / 0,17 dB (−1,04) |
| **tutto** | FIRM | 11 % / 0,37 dB (−1,51), proposta 27/32 volte | 21 % / 0,34 dB (−2,32), proposta 28/32 volte |

Con la v0.5 premere LEARN valeva quanto non premerlo: NATURAL toglieva quanto le impostazioni di serie e danneggiava di più. Con la v0.6 LIGHT toglie quanto le impostazioni di serie con meno di metà del danno,
NATURAL una volta e mezza con meno danno, FIRM più del doppio con più danno (ed è spesso una banda sola, profonda: la sua banda peggiore peggiora). Dove non migliora: FIRM sul canto; LIGHT e NATURAL sulle canzoni
tolgono un po' meno della v0.5, con meno di metà del danno; LIGHT anche sulle chitarre (14 → 11 %). Restano numeri piccoli: otto registrazioni per riga, e anche con FIRM quattro quinti della coloritura restano dove sono.
**I casi peggiori** (*dev*, 32 casi, `dev_learn_worst.txt`), perché una media li nasconde: più coloritura di prima in 0 casi su 16 con LIGHT, 2 con NATURAL e 3 con FIRM (al massimo × 1,12; le impostazioni di serie 1
su 16, × 1,08); la banda toccata più a fondo su una registrazione pulita è −3,5 / −3,2 / −3,7 dB (di serie −3,6).
Fra le 32 registrazioni colorate LEARN ha trovato (certezza oltre il 40 %) il 56 % delle risonanze; su quelle pulite ha segnato 0,38 posti ciascuna.

## 9. LEARN: le altre manopole

Otto registrazioni per tipo, come sono e con un difetto noto (`v06_knobs.py`, `held/knobs.txt`).

- **Restore**: proposto per tutte le voci e le chitarre tagliate a 8 kHz e per 7 canzoni su 8; mai per voci e chitarre intere; per una canzone com'è, un MP3 che in quel passaggio finisce a 16 kHz.
- **De-Ess**: su nessuna voce com'è. Con le consonanti alzate di 8 dB, su 7 lettori su 8 (in media 56 %) e su un cantante su 8 (nel canto le consonanti sono poche e deboli). Sbaglia su una canzone,
  un brano elettronico molto brillante: prende i piatti per «s». Il testo del plug-in per questo dice "s sounds or cymbals".
- **Aria**: su 6 chitarre su 8 (sono registrazioni scure) e su una canzone, su nessuna voce; mai quando gli acuti sono fruscio (0 su 32) o ha trovato la fine della registrazione; la propone invece sull'unica
  canzone tagliata a 8 kHz di cui non ha trovato la fine.
- Il limite di 17 kHz per Restore è stato messo dopo l'esame (tre canzoni di sviluppo su 47 lo ricevevano a 18-19 kHz). L'esame è stato ripetuto: nessuna di queste cifre è cambiata.

## 10. Che cosa non è verificato

- Nessun ascolto, né di Restore né di LEARN. Un errore più piccolo non vuol dire per forza un suono più bello.
- La CPU non è stata misurata (decisione del proprietario). Con Restore spento il motore è quello della v0.5.
- Nessuna prova in DAW reali.
- Le voci lette sono tutte in inglese; l'unico strumento da solo è la chitarra acustica.

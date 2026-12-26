# Aria e ricostruzione delle alte: che cosa può dare una rete piccola

Stato al 26/12/2026: circa 20 ricerche e 35 fra pagine e articoli letti, solo studio, conti a mano.
**[V]** letto sulla pagina primaria («nota prec.»: in un giro passato, non riletto oggi); **[S]** visto solo in un risultato di ricerca; **[I]** deduzione o conto nostro.

## In breve

1. **Verdetto: sì, ma solo per Restore e solo quando manca molto.** Una rete che stima l'inviluppo mancante, con il suono fatto dai generatori, merita una prova per tagli fra circa 4 e 12 kHz.
2. Sopra i 15 kHz basta la regola attuale. Per Mid e High Air non ho trovato ascolti che giustifichino una rete.
3. La prova più vicina è dentro Opus 1.6: circa 370 mila parametri che guidano filtri e non linearità chiudono circa metà della distanza d'ascolto fra parlato con banda di 8 kHz e parlato pieno.
4. I generatori completi arrivano quasi all'originale sul parlato, ma AP-BWE chiede circa 130 volte quel calcolo e UDM+ circa 17.000.
5. La banda bassa dice poco di quella alta: un quinto dell'informazione per il parlato telefonico, quasi due quinti con 100–200 ms di memoria. Si ottiene un risultato plausibile, non l'originale.
6. La misura più usata, la distanza log-spettrale, premia gli spettri troppo lisci: non va usata per scegliere.
7. Una ricostruzione cieca mediocre suona peggio del file non trattato: serve una via «non toccare».
8. Un brevetto Fraunhofer, indicato come attivo fino al 2038, rivendica questa stessa idea per reti con strati convoluzionali: condiziona l'architettura.
9. Prima di addestrare serve la prova dell'oracolo: l'inviluppo vero dentro il nostro generatore. Se non batte la regola all'ascolto, nessuna rete d'inviluppo lo farà.
10. Taglia proposta: circa 30 mila pesi e 2,8 milioni di moltiplicazioni al secondo per canale, senza latenza in più.

## 1. Stato dell'arte

MOS e DMOS vanno da 1 a 5, MUSHRA da 0 a 100. LSD è la distanza log-spettrale: più bassa è meglio, ma vale solo dentro lo stesso articolo. Per NU-Wave 2 da 8 a 48 kHz si legge 1,09 (AP-BWE), 1,49 (BDR-BWE) o, sulla sola banda alta, 1,58 (UniverSR) [V]. Le celle sono [V]; «—» vuol dire non indicato nelle pagine lette.

| Sistema | Parametri | Calcolo | Tempo reale | LSD 8→48; 16→48 kHz | Ascolto (originale; non trattato) | Dati |
|---|---|---|---|---|---|---|
| [AP-BWE](https://arxiv.org/html/2401.06387v2), 2024 | 29,8 M ([UBGAN](https://arxiv.org/html/2505.16404v2)) | 17,9 GFLOP/s; CPU 18 volte più veloce del tempo reale | non in streaming ([StreamWSR](https://arxiv.org/pdf/2609.03381)) | 0,84; 0,72 | MOS 4,11 (4,17; 3,69) | VCTK, 44 h |
| NU-Wave 2 e UDM+, diffusione (misurati in AP-BWE) | —; 6,3 M (StreamWSR) | 1.385 e 2.370 GFLOP/s; CPU 93 e 74 volte più lenta | — | 1,09; 0,86 e 1,03; 0,79 | MOS 3,75 e 3,98 | VCTK |
| [AERO](https://ar5iv.labs.arxiv.org/html/2211.12232), 2022 | — | — | lavoro futuro | 12→48: 0,92 | MUSHRA voce 96,7 (98,5; 69,8); musica 11→44 kHz 84,2 (95,3; 47,6) | VCTK; MusDB, 10 h |
| [HiFi-GAN+](https://gfx.cs.princeton.edu/pubs/Su_2021_BEI/ICASSP2021_Su_Wang_BWE.pdf), 2021 | — | — | non causale | — | MOS 16→48: 4,35 (4,48; circa 3,8 da figura) | VCTK |
| [FLowHigh](https://arxiv.org/html/2501.04926), 2025; NVSR nella stessa tabella | 49,4 M (StreamWSR); — | 213 GFLOP/s a 16 kHz; — | non in streaming; — | 0,81; 0,71 e 0,99; 0,90 | nessuno | VCTK |
| [AudioSR](https://arxiv.org/html/2309.07314), 2023 | 500 M (Wave-U-Mamba) o 672 M (UniverSR) | 8,2 s di GPU per 5,1 s, in FlashSR | lavoro futuro | — | MOS voce 3,40 (4,51; 2,22), musica 3,28 (3,80; 2,11), in FlashSR | circa 7.000 h |
| [FlashSR](https://arxiv.org/html/2501.10807), 2025 | 639 M (UniverSR) | 0,36 s di GPU per 5,1 s | — | — | MOS voce 3,67, musica 3,56 | 3.800 h |
| [UniverSR](https://arxiv.org/html/2510.00771), 2025 | 57 M | — | — | solo banda alta, musica: 0,98; 0,93 | solo in figura | 731 h |
| [Wave-U-Mamba](https://arxiv.org/html/2409.09337), 2024 | 4,2 M | 5,4 ms di GPU per secondo | — | 0,87; 0,75 | MOS 4,01 (4,24; 2,57) | VCTK |
| [BDR-BWE](https://arxiv.org/html/2610.22910), ottobre 2026 | 1,8 M | 16,8 GMAC/s | strati bidirezionali | 0,76; 0,63 | nessuno | VCTK |
| [SEANet streaming](https://ar5iv.labs.arxiv.org/html/2010.10677), 2020 | — | 1,5 ms ogni 16 su un core di telefono | causale, 16 ms | uscita a 16 kHz | sotto la versione non causale | VCTK |
| [EBEN](https://ar5iv.labs.arxiv.org/html/2303.10008), 2023 | 1,9 M | — | — | uscita a 16 kHz | alla pari con SEANet | — |
| TRAMBA, Mamba, 2024 (in StreamWSR) | 5,2 M | 0,72 GFLOP/s a 16 kHz | non in streaming | 8→16: 0,79 | — | VCTK |
| StreamWSR, settembre 2026 | 9,0 M | 2,1 GFLOP/s a 16 kHz | causale, senza sguardo avanti | 8→16: 0,73 | nessuno | VCTK |
| [BBWEXNet](https://eurasip.org/Proceedings/Eusipco/Eusipco2023/pdfs/0000031.pdf), 2023 | 306 k | circa 8 GFLOP/s (figura) | causale, 16 ms | 16→48: 1,04 | MUSHRA circa +24 sul non trattato (figura) | VCTK, 28 h |
| UBGAN, 2025 | 250 k | 0,21 GFLOP/s | causale, 20 + 5 ms | uscita a 32 kHz | solo in figura | — |
| [BBWENet](https://arxiv.org/abs/2412.11392v4), in Opus 1.6 | circa 370 k | 0,14 GFLOP/s | causale, 10 + 0,3 ms | — | DMOS circa 4,68 (4,88; 4,43), da figura | oltre 900 voci |
| [Tesi UPF](https://zenodo.org/records/23191958), ottobre 2026, 24→48 | — | CPU circa 35 volte più veloce | causale, 13,3 ms | — | — | — |
| [Stream.FM](https://arxiv.org/abs/2512.19442), 2025 | — | — | causale, 48 ms in tutto | — | — | — |

Sul parlato pulito la distanza dall'originale è piccola; sulla musica resta larga (AERO). Nessun lavoro letto riporta un ascolto sul canto. Licenze viste: codice di AP-BWE MIT [S], libopus BSD [V, nota prec.].

## 2. Ibridi e parametrici

- **BBWENet.** Una rete con convoluzioni e GRU legge 32 bande ERB e differenze di fase ogni 10 ms; regola filtri variabili, una non linearità e una ripiegatura dello spettro. La non linearità serve ai suoni sonori, la ripiegatura a quelli sordi; togliere l'una o l'altra peggiora un ascolto informale ([articolo](https://arxiv.org/abs/2412.11392v4)) [V]. La [pagina di Opus 1.6](https://opus-codec.org/demo/opus-1.6) dichiara circa metà della distanza recuperata [V].
- **DDSP per la musica**, da 2 a 8 kHz. La rete dà ampiezze delle armoniche e filtro del rumore. Per 42 ascoltatori è «discreta»; ResNet, solo rumore e file non trattato sono «scarsi», una copia spettrale cieca «cattiva». La LSD quasi non separava solo rumore e armoniche più rumore (10,06 e 9,95), l'orecchio sì ([articolo](https://arxiv.org/abs/2311.07363)) [V].
- **Filtro variabile dopo un generatore completo**, da 8 a 48 kHz: MUSHRA da 74 a 78, originale 90, ascoltatori interni ([articolo](https://arxiv.org/html/2407.15624v1)) [V].
- **Fricative.** La stima cieca di Fraunhofer a volte le sbaglia; un solo bit trasmesso serve a correggerle ([scheda](https://cris.fau.de/publications/230327088/)) [V].
- **Telefonia.** Una rete per il solo inviluppo riduce la distanza cepstrale di 1,18 dB ed è preferita all'ascolto; il guadagno viene dal rapporto di energia fra le bande più che dalla forma ([Abel e Fingscheidt](http://ieeexplore.ieee.org/document/8063328/)) [S].
- **Rischio.** Nel test di HiFi-GAN+ il metodo classico a predizione lineare prende meno del file non trattato (figura 3) [V].

[I] L'ibrido arriva a metà strada, il generatore completo quasi in fondo. Bastano 250–370 mila parametri a reti che guidano anche filtri o forma d'onda; per una rete di **solo** inviluppo il guadagno d'ascolto non è dimostrato a 8–16 kHz.

## 3. Quanto è prevedibile la banda alta

- **Informazione comune.** Fra banda telefonica e 3,7–8 kHz: 1,59 bit su 7,82 (20 %); fino a circa 38 % con la variazione nel tempo. La distorsione a 3,4–7 kHz scende da circa 7 a 6 dB, con il meglio fra 100 e 200 ms ([Nour-Eldin e Kabal 2007](https://www.isca-archive.org/interspeech_2007/noureldin07_interspeech.pdf)) [V]. Conclusione simile in [Nilsson et al. 2002](https://lup.lub.lu.se/record/4092571) [V].
- **Limite teorico.** 2,2–2,6 bit per frame a 3,5–7 kHz ([Jax e Vary 2002](https://www.iks.rwth-aachen.de/fileadmin/publications/jax02b.pdf)) [V]. Con la loro formula l'errore minimo, senza memoria, passa da circa 4,4 dB a 3,6–3,7 dB [I]: conoscere la banda bassa toglie meno di 1 dB.
- **Ciò che non si indovina.** In [n-SBG](https://arxiv.org/html/2506.06732v1) la versione cieca ottiene ViSQOL 3,38, quella che riceve 2,6 kb/s 4,38 [V].
- **La LSD inganna.** Due rumori indipendenti con lo stesso inviluppo distano già 0,79; uno spettro del tutto liscio 0,56 [I]. In HiFi-GAN+ le varianti con LSD minima hanno artefatti udibili [V]. Lo 0,83–0,88 di FLowHigh sulla sola banda alta equivale a circa 2,6–3,9 dB d'errore d'inviluppo, se le alte sono rumorose [I].
- **Che cosa perdona l'orecchio.** Le soglie di livello sono circa 5 dB nell'ottava di 8 kHz e 8–10 dB in quella di 16 kHz ([Monson et al. 2014](https://doi.org/10.1121/1.4829525)) [V, nota prec.]. In BBWEXNet fermarsi a 16 kHz invece che a 24 costa 2–3 punti su 100 [V, figura]. Sovrastimare l'energia disturba più che sottostimarla ([US7359854](https://patents.google.com/patent/US7359854)) [S].

[I] Obiettivo sensato: 4–5 dB d'errore medio per banda, vicino alla soglia d'ascolto.

## 4. Riconoscere il danno

- Il taglio da solo non prova un codec ([Koops et al. 2024](https://zenodo.org/record/14877453/files/000088.pdf)) [V, nota prec.].
- Le reti tendono a imparare la forma dei filtri d'addestramento; il rimedio è la varietà (riferito nell'articolo DDSP) [V]. Un lavoro del 2026 usa oltre 400 filtri di quattro famiglie fra 3 e 18 kHz e segue per frame il bin attivo più alto ([articolo](https://arxiv.org/html/2601.14356v1)) [V].
- Microfono e stanza cambiano la risposta giusta: BBWENet punta alla plausibilità e insegna alla rete a non estendere il rumore [V].
- Un confronto del 2026 su reti causali per la musica mostra che l'elaborazione sempre attiva può peggiorare l'ingresso, e consiglia di lasciarlo intatto se la stima è incerta ([articolo](https://arxiv.org/pdf/2607.12872)) [V].

[I] Per i tagli netti la regola attuale non ha bisogno di una rete. Nei casi morbidi (nastro, microfono opaco) può servire un solo numero di fiducia fra «manca» e «è scuro per natura».

## 5. L'aria come processo appreso

- Nessun ascolto trovato su reti che danno aria a voci già a banda piena; il confronto del 2026 qui sopra non ne contiene [V].
- L'EQ automatico verso spettri bersaglio è preferito quasi 2 a 1 da 26 ascoltatori interni ([DAFx 2024](https://arxiv.org/abs/2407.16691)) [V, nota prec.], ma riguarda tutto lo spettro.
- La stessa parola corrisponde a curve diverse per persone diverse ([SocialEQ](https://archives.ismir.net/ismir2013/paper/000173.pdf)) [S, nota prec.].

[I] La rete di Restore potrebbe anche dire quanta banda alta sarebbe naturale per una voce scura. Confrontare stima e misura e tenere la maggiore è però ciò che rivendica Sony (punto 6): per l'aria conviene restare alle curve della v0.5.

## 6. Brevetti

Non è un parere legale; scadenze presunte da Google Patents, rivendicazioni lette in forma condensata.

| Brevetto | Contenuto | Scadenza | Regola |
|---|---|---|---|
| Fraunhofer [US11562764B2](https://patents.google.com/patent/US11562764B2/en) | generatore grezzo, rete che dallo spettrogramma ricava i parametri della banda mancante, elaborazione; ogni variante della rivendicazione 1 ha uno strato convoluzionale | attivo, 26/08/2038 [V] | nessuna convoluzione |
| [EP3701527B1](https://data.epo.org/gpi/EP3701527B1), stessa famiglia | concesso il 30/08/2023 [S] | non letta | leggerlo prima di scrivere codice |
| Sony [US10134418B2](https://patents.google.com/patent/US10134418B2/en), [US10381019B2](https://patents.google.com/patent/US10381019B2/en) | sottobande alte stimate dalle basse, confrontate con le misurate, si usa la maggiore | 2034, 2033 [V, nota prec.] | contenuto nuovo solo sopra il taglio |
| Fraunhofer [USRE50676E1](https://patents.google.com/patent/USRE50676E1/en), [USRE50710E1](https://patents.google.com/patent/USRE50710E1/en) | scelta guidata fra almeno due algoritmi su quattro | 2030 [V, nota prec.] | armoniche e rumore sommati, mai alternati |
| Dolby [US9236061B2](https://patents.google.com/patent/US9236061B2/en) | trasposizione armonica con le fasi | 2033 [V, nota prec.] | mai moltiplicare le fasi |
| Harman [EP3092640B1](https://patents.google.com/patent/EP3092640B1/en), [US10741196B2](https://patents.google.com/patent/US10741196B2/en) | trattamento proporzionale al taglio; riconoscere materiale SBR | 2035, 2036 [V, nota prec.] | quantità sempre dell'utente |
| SBR [US6680972B1](https://patents.google.com/patent/US6680972B1/en), [US7328162B2](https://patents.google.com/patent/US7328162B2/en), [US6708145B1](https://patents.google.com/patent/US6708145B1/en) | copia, inviluppo, pavimento di rumore | scaduti: 2018, 2020, 2020 [V, nota prec.] | arte nota utile |

[I] Una rete densa con GRU, alimentata dalle bande già misurate dal motore, sembra fuori dal testo letterale della rivendicazione 1 americana. Va fatta esaminare prima di pubblicare.

## Che cosa ne segue per SPECTRAIR

Tutto [I], salvo i dati già citati.

- **Prima, senza rete.** Aggiungere a Restore un ramo di rumore sagomato, dosato con la sibilanza già misurata: BBWENet e DDSP indicano che servono due sorgenti. Poi la prova dell'oracolo: registrazioni piene tagliate a 4, 8 e 12 kHz, ricostruite con l'inviluppo vero e confrontate alla cieca con la regola e con il file tagliato.
- **Ingressi**, ogni 512 campioni: 28 bande da 1 ERB fra 200 Hz e 8 kHz, relative al livello del frame e mascherate sopra il taglio; le stesse medie su 150 ms; tonalità in 6 zone, sibilanza, quota di voce, attacco, frequenza del taglio. Sono 66 numeri, quasi tutti già calcolati.
- **Uscite:** 15 bande da 1 ERB fra 4 e 20 kHz, in dB rispetto all'ottava sotto il taglio; quota di rumore in 4 zone; una fiducia che riporta verso la regola o verso zero.
- **Taglia:** strato denso da 64, GRU da 64, uscita da 20: circa 30 mila pesi e 2,8 MMAC/s, 25 volte meno di BBWENet. Per lo studio fuori linea: larghezza doppia (circa 110 mila pesi) e decisione ritardata di 100 ms.
- **Perdita:** errore in dB per banda con zona morta di 2 dB; sovrastima pesata 2–3 volte; un termine sulla variazione fra frame, contro le stime appiattite; solo bande sopra il taglio e sopra il fondo. Nessun discriminatore: la grana la fa il DSP.
- **Dati:** voci native a 44,1 o 48 kHz, controllando file per file che l'energia arrivi a 20 kHz (BBWENet ha dovuto scartarne); parlato e soprattutto canto; tagli di pendenze diverse, codec veri, EQ, rumore, stanze; registrazioni scure per natura da non toccare; divisione per cantante. Mai uscite di altri prodotti.
- **Come giudicarla:** errore per banda separato fra vocali e sibilanti, su cantanti esclusi; quota di frame oltre 3 dB di troppo; nessun intervento sulle registrazioni scure; ascolto cieco a volume pareggiato con il file non trattato fra le scelte. Riferimenti: regola attuale, **inviluppo medio fisso** per ogni taglio, oracolo. Se la rete non supera l'inviluppo medio, si scarta.
- **Da lasciare fuori:** forma d'onda, diffusione e GAN in tempo reale; tagli sotto 4 kHz nel primo giro; rete per l'aria; classificatori del contenuto; quantità legata al taglio; la parola «ripristina».
- **Se l'oracolo delude:** l'alternativa per lo studio è un generatore completo da 2–4 milioni di parametri (classe BDR-BWE o Wave-U-Mamba), fuori linea e da addestrare sul canto. È un lavoro molto più grande.

## Non trovato

- Ascolti di reti piccole di solo inviluppo a 8–16 kHz, e ascolti sul canto.
- Bit d'informazione comune per 8–16 kHz: [Liu e Bao 2014](https://link.springer.com/article/10.1186/s13636-014-0041-6) (8–14 kHz) non si apriva.
- Un banco pubblico che separi sorgenti scure per natura da sorgenti tagliate.
- Ascolti su aria o exciter appresi.
- Rivendicazioni di EP3701527B1 e di tre brevetti vicini visti solo per titolo: US12002479, US11985179, US12670921 [S]. Famiglia IGF di Fraunhofer e brevetti iZotope non controllati.
- Valori esatti del test di BBWENet (letti dalla figura) e licenze di codice e pesi della maggior parte dei sistemi.
- Testo completo di Abel e Fingscheidt 2018 e fonte primaria sulla sovrastima dell'energia.

# Orecchio e giudici: chi può dire se una voce suona aspra, risonante, spenta o naturale

> Nota di ricerca per ZYGOTE SPECTRAIR, 26 dicembre 2026. Solo studio: nessun addestramento, nessuna misura, conti fatti a mano.
> **[V]** letto sulla pagina indicata · **[S]** visto solo nel risultato di una ricerca · **[I]** deduzione o calcolo nostro.
> Circa 60 ricerche e 45 pagine lette. Gli articoli con DOI JASA sono letti come schede PubMed.

## In dieci righe

1. **Verdetto: nessun giudice automatico sa dire se una voce trattata è meno aspra e ancora naturale. Lo decidono le persone; le formule servono a portare loro buoni candidati.**
2. Per addestrare conviene una formula, non una rete: la misura D di Moore e Tan segue gli ascoltatori a 0,95, 0,90 e 0,86 proprio sulla colorazione, dove PEAQ scende fino a 0,20 [V].
3. Non ho trovato raccolte aperte con voci, risonanze e giudizi d'ascolto insieme.
4. Le raccolte "parola → equalizzazione" usano chitarra, piano e batteria; la più nota impara male i tagli stretti [V].
5. Quasi nessuna dichiara una licenza. Per pesi distribuiti col plug-in oggi è chiara e utile solo PVQD (CC BY 4.0) [V].
6. Un modello di brillantezza che in generale arriva a 0,81 scende a 0,57 sulle voci [V].
7. Gli stessi dB non pesano uguale: contano larghezza e banda, non solo profondità (§3).
8. I giudici che lavorano a 16 kHz non possono sentire l'aria [I].
9. Ottimizzare contro un giudice ne alza il voto, non la qualità: confermato a dicembre 2026 su nove giudici [V].
10. Mezz'ora e 40 coppie alla cieca scelgono fra due motori se uno vince circa tre volte su quattro [I].

## 1. Dati con giudizi umani

| Raccolta | Contenuto | Frequenza | Licenza | Pesi nel plug-in? [I] |
|---|---|---|---|---|
| [SocialEQ](https://archives.ismir.net/ismir2013/paper/000173.pdf), copia in [SocialFX](https://huggingface.co/datasets/seungheondoh/socialfx-original) | 731 sessioni valide, 324 parole, curve a 40 bande; "harsh" 15 sessioni, "bright" 16 [V]. In tutto [1.595 curve](https://arxiv.org/html/2505.20770) [V] | 44,1 kHz | Non dichiarata; il sito originale non risponde più [V] | No, finché non è chiarita |
| [SAFE](https://www.open-access.bcu.ac.uk/4105/1/Semantic%20Description%20of%20Timbral%20Transformations%20in%20Music%20Production-RS.pdf) | 2.694 regolazioni con una parola, 1.679 di equalizzatore [S] | non trovata | [Plug-in GPLv3](https://github.com/semanticaudio/SAFE) [V]; dati: non trovata | No, per ora |
| [Mix Evaluation](https://dafx.de/paper-archive/details/UnYR1t0GX1zguWmAtrpMFg) | 180 mix, quasi 5.000 preferenze e commenti [S] | non trovata | Non trovata | No, per ora |
| [MixologyDB](https://huggingface.co/datasets/mclemcrew/MixologyDB) | 114 mix previsti, con parametri dei plug-in e giudizi, senza audio [V] | non indicata | MIT [V] | Sì per i parametri, non per l'audio |
| [MixJudge](https://arxiv.org/html/2610.30783) (2026) | 78.740 esempi di voce nel mix ("harsh", "dull", "muddy"); difetti creati da ricette, nessun ascoltatore [V] | 44,1 kHz | Non dichiarata | No: insegna una formula, non l'orecchio |
| Equalizzazione da frasi | [1.320 regolazioni di 11 persone](https://arxiv.org/html/2601.09448) e [circa 90.000 scelte](https://arxiv.org/html/2609.12607); due soli comandi, ±6 dB [V] | non indicata | Pubblicazione dei dati non dichiarata [V] | No |
| [DPAM](https://ar5iv.labs.arxiv.org/html/2001.04460) e [CDPAM](https://ar5iv.labs.arxiv.org/html/2102.05109) | Circa 55.000 risposte "uguale o diverso"; fra i disturbi c'è un'equalizzazione a tre bande [V] | non indicata | Non indicata | No, per ora |
| [VCTK-RVA](https://arxiv.org/html/2505.09382) | 101 voci, 6.038 coppie, 18 parole ("bright", "muffled", "shrill") [V]; confronta persone, non lavorazioni | non indicata | [Non dichiarata](https://github.com/vTAD2025-Challenge/vTAD) [V] | No, per ora |
| [PVQD](https://data.mendeley.com/datasets/9dz247gnyb/4) | 296 registrazioni vocali su scale cliniche, almeno 3 esperti che votano due volte [V] | 44,1 kHz | CC BY 4.0 [V] | **Sì**, citando la fonte |
| [SingMOS-Pro](https://arxiv.org/html/2510.01812v4) | 7.981 clip cantati, 44.247 voti sulla sintesi; nessuna equalizzazione [V] | 16 kHz; solo 413 clip a 44,1 [V] | [CC BY 4.0](https://huggingface.co/datasets/TangRain/SingMOS-Pro/blob/main/README.md) [S] | Sì, ma risponde a un'altra domanda |
| [ODAQ](https://arxiv.org/html/2401.00197) | 240 campioni, 6.240 voti su artefatti; nessuna equalizzazione [V] | 44,1 e 48 kHz | Permissiva, da leggere nel pacchetto [V] | Da controllare; utile per gli artefatti |
| [Somiglianza di timbro](https://arxiv.org/html/2507.07764v1) | 21 raccolte, 334 suoni, 2.614 giudizi [S] | non verificata | Non trovata | No, per ora |

- Senza licenza dichiarata i diritti restano riservati. Una clausola non commerciale non si concilia con un plug-in AGPL, che chiunque può usare per lavoro [I, non è un parere legale].
- PVQD serve a riconoscere ruvidità e sforzo naturali di una voce, da non scambiare per risonanze [I].
- In SocialEQ chi rivota lo stesso suono si conferma poco (correlazione mediana 0,41) [V]. Una rete "parola → curva" imparerebbe una media di opinioni diverse [I].

## 2. I giudici

Nessuna pagina letta misura la risposta di un giudice a 2 dB in una sola banda: quella colonna è una deduzione.

| Giudice | Nato da | Banda | Accordo con gli ascoltatori | 2 dB in una banda? [I] | Licenza |
|---|---|---|---|---|---|
| **D di Moore e Tan** | [Naturalezza di voce e musica](https://doi.org/10.1121/1.1577552), 168 condizioni di pendenza, ondulazione e taglio [V] | 55–16.800 Hz | [0,95 / 0,90 / 0,86](https://pmc.ncbi.nlm.nih.gov/articles/PMC7983238/) su tre prove con colorazione [V] | Sì, è continuo; soglia non trovata | Formula da riscrivere [I] |
| GPSMq | Modello dell'udito | 315–12.500 Hz | 0,95 / 0,87 / 0,93, stesse prove [V] | Sì, non agli estremi | Non cercata |
| [HAAQI](https://pmc.ncbi.nlm.nih.gov/articles/PMC4849486/), parte lineare | 3 brani, 32 filtri (anche risonanze aggiunte), 34 ascoltatori [V] | 80–8.000 Hz | 0,965 [V] | Sì sotto 8 kHz, aria esclusa | Formula pubblicata |
| PEAQ e PEMO-Q | Codec | – | 0,78 / 0,49 / 0,20 e 0,78 / 0,21 / 0,19, stesse prove [V] | No | Non cercata |
| [ViSQOL](https://github.com/google/visqol) | Codec e telefonia | 48 kHz in modo audio | Equalizzazione: non dichiarato [V] | Non dimostrato | Apache 2.0 [V] |
| CDPAM | Risposte umane del §1 | – | 0,61–0,93 su otto prove [V] | Forse | Non indicata |
| [NISQA, "coloration"](https://ar5iv.labs.arxiv.org/html/2104.09494) | Parlato con codec, passa-banda, clipping [V] | Fino a 20 kHz | 0,91–0,94, solo parlato [V] | Forse difetti larghi | [Pesi non commerciali](https://github.com/gabrielmittag/NISQA) (letta in una ricerca precedente) |
| UTMOS, DNSMOS | Parlato e sintesi | [16 kHz](https://arxiv.org/pdf/2508.01796) per UTMOS [S] | [Deboli sul canto](https://arxiv.org/html/2510.01812v4) [V] | No | – |
| [AudioBox Aesthetics](https://arxiv.org/html/2502.05139v1) | 97.000 campioni, circa 500 ore [V] | 16 kHz mono [V] | Qualità di produzione: 0,887 su musica reale, 0,587 su un'altra prova [V] | No, sordo sopra 8 kHz | CC BY 4.0 [S] |
| [SongEval](https://arxiv.org/html/2505.10793) | 2.399 canzoni, cinque voti musicali [V] | – | 0,912 [V] | No, giudica la composizione | Non dichiarata |
| FAD e CLAP | Somiglianza fra insiemi o con un testo | Dipende dalla rete | [Equalizzazione mai provata](https://arxiv.org/html/2311.01616) [V]; guidata da CLAP riesce nel [45–48 % dei giudizi, a caso nel 22 %](https://arxiv.org/html/2409.18847) [V] | No | – |
| [AudioCommons](https://audiocommons.github.io/assets/files/AC-WP5-Surrey-D5.7%20Evaluation%20report%20on%20the%20second%20prototypes%20of%20the%20timbral%20characterisation%20tools.pdf) | 102–218 suoni per parola [V] | – | Brillantezza 0,81, ruvidità 0,56, rimbombo 0,67; **brillantezza sulle voci 0,57** [V] | Solo indicatore | [Apache 2.0](https://pypi.org/project/timbral_models/) [V] |

AudioCommons sbaglia proprio dove lavoriamo noi: sopravvaluta la durezza di una voce molto sibilante, e il rimbombo è la parola su cui gli ascoltatori sono più incerti [V].

## 3. Quanto pesa un errore in dB

| Che cosa cambia | Quando si sente | Fonte |
|---|---|---|
| Risonanza a 1 kHz, musica pop (la meno rivelatrice) | Circa ±1,5 dB a Q 1, ±3 a Q 10, ±5 a Q 50 | [Sintesi di Toole e Olive](https://medialibrary.dev/approfondimenti/psicoacustica/aes-psicoacustica-04-risposta-risonanze-timbro-en.pdf) [S] |
| Deviazioni che si sentono allo stesso modo | ±5 dB strette, ±3 medie, ±0,5 larghe | [Toole, Harman](https://www.harman.com/documents/audioscience_0.pdf) [S] |
| Ottava degli 8 kHz, parlato e canto | Circa 5 dB | [Monson 2014](https://doi.org/10.1121/1.4829525) [V] |
| Ottava dei 16 kHz | 8–10 dB | Stessa [V] |
| Prima armonica rispetto alla seconda | 3,18 dB in media | [Kreiman 2010](https://doi.org/10.1121/1.3478784) [V] |
| Errore casuale sullo spettro di uno strumento | 8 % quasi mai, 16–24 % a volte, 32 % quasi sempre (circa 0,7, 1,3–1,9 e 2,4 dB [I]) | [Horner 2004](https://doi.org/10.1121/1.1778741) [V] |

Moore e Tan aggiungono tre regole [V]: le pendenze guastano allo stesso modo in su e in giù; un'ondulazione guasta di più se è profonda, se si infittisce fino a 0,2 cicli per ERB (la larghezza di un filtro dell'orecchio) e se copre tutta la banda; per il parlato pesano soprattutto i medi.

**Pesi proposti [I].** Dividere ogni errore per la sua soglia e contare in soglie, non in dB:

- fra 500 Hz e 5,6 kHz: 1,5 dB per un errore largo, 3 a Q 10, 5 a Q 50;
- nell'ottava degli 8 kHz: 5 dB; più su: 8–10 dB.

Così 1 dB perso su un'ottava a 3 kHz conta come circa 3 dB intorno a 8 kHz e 5–7 dB oltre 11 kHz.

**Cautele.** Sotto 500 Hz, con rumore rosa, la soglia [scende quando il Q sale](https://eprints.hud.ac.uk/id/eprint/24317/1/FazendaStephensonGoldberg-PerceptualThresholdsModalDecay.pdf) [S]: lì questa scala non vale. E una soglia dice se una differenza si sente, non se dà fastidio.

**"Aspro".** Il dato più vicino riguarda suoni di ogni genere, non la musica: quelli sgradevoli si concentrano [fra 2,5 e 5,5 kHz](https://doi.org/10.1121/1.3006380), con modulazioni da 1 a 16 Hz [V]. Giustifica un peso maggiore alla risonanza rimasta in quella zona, da confermare all'ascolto [I]. La brillantezza invece è una [dimensione unica e robusta](https://doi.org/10.1121/10.0002275), legata al baricentro dello spettro, almeno su 14 strumenti [V].

## 4. Dalla colorazione dei diffusori alla voce

Il modello di Olive per i diffusori premia la regolarità. In un'[implementazione aperta](https://docs.rs/autoeq-cea2034/0.3.0/src/autoeq_cea2034/lib.rs.html) vale 12,69 − 2,49·NBD(asse) − 2,99·NBD(ambiente) − 4,31·LFX + 2,32·SM [V]. NBD è la deviazione media in mezze ottave da 100 Hz a 12 kHz, LFX l'estensione in basso, SM quanto la curva segue una retta. Funziona perché un diffusore ha una risposta giusta; una voce no [I]. E il gusto divide anche dove un bersaglio esiste: per le cuffie il [64 % preferisce la curva Harman, il 21 % vuole meno bassi](https://acousticstoday.org/issues/2022AT/Spring2022/files/basic-html/page66.html) [V].

Per le voci dentro un mix non ho trovato studi. Il più vicino usa parti sintetiche: [ognuno preferisce il proprio mix](https://mdpi.com/2076-3417/9/8/1695) e la maggior parte si regola in modo indipendente [S]. Si trasferisce quindi la forma della misura (regolarità, deviazioni strette), non il bersaglio [I].

## 5. Quante prove servono

Due motori e una scelta per coppia. Se la preferenza vera è p, per accorgersene l'80 % delle volte con il 5 % di rischio servono circa n = [(0,98 + 0,84·√(p(1−p))) / (p − 0,5)]² coppie [I].

| Preferenza vera | Coppie necessarie | Quanto spesso 40 coppie decidono |
|---|---|---|
| 80 % | 20 | 98 % |
| 75 % | 29 | 90 % |
| 70 % | 47 | 70 % |
| 65 % | 85 | 43 % |
| 60 % | 194 | 21 % |

- **Pareggi.** Con confronti bilanciati, dare 2 punti a chi vince e 1 a testa nel pareggio produce la stessa classifica del [modello di Bradley-Terry esteso](https://books.google.com/books/about/On_Extending_the_Bradley_terry_Model_to.html?id=uiAJOAAACAAJ), che ricava la forza di ogni versione dalle vittorie [S].
- **MUSHRA** (voti da 0 a 100 con riferimento nascosto) è un metodo da gruppo: le medie si stabilizzano verso le [sei risposte per file](https://arxiv.org/html/2509.19219) [V].
- **Poche etichette bastano se i comandi sono pochi.** [Dieci-venti confronti](https://doi.org/10.1109/TASLP.2014.2377581), 5–10 minuti, hanno regolato fino a quattro parametri per dieci persone con problemi di udito [S]. SocialEQ ricava una curva da 40 giudizi in poco meno di cinque minuti in media [V].

## 6. Quando il giudice viene ingannato

- [Nove giudici del parlato](https://arxiv.org/html/2612.16096) (dicembre 2026): disturbi almeno 40 dB sotto il segnale ne alzano il voto. Un modello riaddestrato per piacere a cinque di loro guadagna fino a 1,75 punti su DNSMOS, ma gli ascoltatori non sentono miglioramenti significativi. Usarne tanti non protegge, e sale anche un giudice di controllo costruito sulla stessa base [V].
- [PESQ come obiettivo](https://arxiv.org/html/2609.35054): dodici esperti preferiscono i modelli senza. La forza nei confronti è 0,534 senza PESQ, poi 0,371 e 0,095 al crescere del suo peso [V].
- [Voci sintetiche pulite](https://arxiv.org/html/2609.13150): il giudice migliore concorda con le persone nel 52,8 % delle coppie, contro un massimo umano del 76,4 %. Usato come premio, uno di questi giudici ha fatto crollare la qualità [V].

**Difese [I]:** nessun giudice appreso nel gradiente; la rete può solo muovere pochi guadagni limitati e lisci, quindi non ha spazio per disturbi nascosti; allarme se il voto sale mentre D o il danno peggiorano; ogni versione da pubblicare passa dall'ascolto.

## 7. Che cosa ne segue per SPECTRAIR

**Per addestrare: solo formule.** Una misura in soglie d'ascolto (§3), su filtri dell'orecchio da 55 a 16.800 Hz, con quattro voci: errore largo, errore stretto, risonanza rimasta, salti di pendenza fra bande vicine. È la famiglia di D e di HAAQI, la cui parte lineare vale 1 − 0,329·σ₁ − 0,671·σ₂, dove σ₁ e σ₂ sono dispersioni delle differenze di eccitazione [V]. Affianca il conto attuale, che misura dB e non quanto si sentono, e lo sostituisce se gli ascolti la confermano [I].

**Per scegliere fra versioni:** la stessa misura su voci mai usate, più presa, danno e sibilanti, a pari sonorità. NISQA solo come secondo parere sul parlato e solo in laboratorio. Esclusi UTMOS, DNSMOS, AudioBox, SongEval e FAD. Se misura e ascolto si contraddicono, vince l'ascolto e i pesi si rifanno [I].

**Solo le persone possono dire** quanta risonanza togliere prima che la voce perda carattere, quanta aria è troppa, che cosa significano "aspro", "nasale" e "rimbomba" su una voce.

**L'assistente** non deve tradurre parole in curve fisse: propone due versioni e chiede quale piace. Dieci-venti scelte possono bastare per quattro comandi (§5) [I].

### Mezz'ora di ascolto: protocollo pronto [I]

1. **Preparazione, fatta da un programma.** 40 passaggi diversi di 6–8 s: 16 cantati, 12 parlati, 12 di voce dentro un mix, da voci non usate per tarare. Le due versioni sono allineate al campione e a pari sonorità (scarto massimo 0,1 LU), con ordine e nomi nascosti. L'originale si può ascoltare ma non si vota.
2. **Minuti 0–2.** Quattro coppie di riscaldamento, una con una risonanza evidente. Non contano.
3. **Minuti 2–28.** 48 coppie da circa 30 s in tre blocchi, con un minuto di pausa fra l'uno e l'altro: le 40, sei ripetute a ordine invertito e due formate dallo stesso file. Domanda: "Quale terresti nel disco?". Risposte: A, B, uguale. Se viene spontanea, una parola: aspro, spento, nasale, rimbomba, finto.
4. **Decisione sulle 40.** Vantaggio = scelte per un motore meno scelte per l'altro; i pareggi valgono zero. Ci si ferma prima se arriva a 15. Alla fine vince chi ha almeno 14 (27 a 13 senza pareggi). Il rischio complessivo di proclamare un vincitore inesistente è sotto il 5 %.
5. **Altrimenti** nessuna preferenza è dimostrata: decidono le misure o il costo.
6. **Validità.** Almeno 5 ripetizioni su 6 con la stessa risposta (a caso succede nell'11 % dei casi) e "uguale" sulle due coppie identiche. Il risultato vale per quella persona e quei passaggi.

**Se la domanda è "quanti dB si sentono"** si usa una scala adattiva: si parte da 2 dB, passi di 0,5, dodici inversioni, media delle ultime otto. È il metodo di [Kreiman](https://pmc.ncbi.nlm.nih.gov/articles/PMC2981120/) [V]; in mezz'ora ci stanno due o tre soglie [I].

### Dalle risposte a un piccolo giudice [I]

- Cinque pesi, non una rete: danno largo, danno stretto, risonanza rimasta, variazione dell'aria, sibilanti. Si stimano con una regressione logistica sulle differenze fra le due versioni, partendo dalle soglie del §3.
- Tre-cinque sessioni, cioè 120–200 scelte. Le coppie nuove si prendono dove il giudice è più incerto, il criterio di [ASAP](https://arxiv.org/abs/2004.05691) [V]; dieci per sessione restano casuali, per controllarlo.
- Si usa solo se indovina almeno tre coppie su quattro fra quelle mai viste, e solo per scegliere, mai per addestrare. Un caso vicino invita alla prudenza: con al massimo 1.000 coppie, un giudice tarato migliora sul migliore singolo [solo dell'1,5–6,6 %](https://arxiv.org/html/2609.13150) [V].
- Ogni risposta si salva con audio, versione e impostazioni: sono le sole etichette con la domanda giusta e diritti chiari.

## 8. Non trovato

- Test d'ascolto pubblici su equalizzatori dinamici o soppressori di risonanze, oltre a quello già in [scientific_literature.md](../../scientific_literature.md) (W5).
- Studi sull'equalizzazione delle voci nel mix; annotazioni di "aspro" o "sibilante" su voci cantate.
- La risposta misurata di un giudice a 2 dB in una banda.
- I testi completi di Toole e Olive (1988), Olive (1997), Bücklein (1981) e Moore e Tan (2004): le pagine AES erano rifiutate o fuori servizio. Le soglie per Q vengono quindi da sintesi, e la formula esatta di D va presa dall'articolo.
- Soglie per il livello delle formanti e per la nasalità; ripetibilità in dB delle scelte dei fonici.
- Licenze di SocialEQ, SAFE, Mix Evaluation, VCTK-RVA, DPAM e delle raccolte di timbro: vanno chieste agli autori.
- Una conferma sulla pagina originale per i numeri di SAFE, Mix Evaluation, delle raccolte di timbro e dei dieci-venti confronti.

# ZYGOTE SPECTRAIR — Pain point degli utilizzatori

Resonance suppressor, dynamic EQ, exciter e air enhancer: lamentele verificate, classificazione, contromisure e test.

**Data** 2026-12-20 · **Fonti uniche**: le note in `docs/research/research_notes/Risonanze spettrali e aria armonica/` (`user_pain_points.md`, `oeksound_soothe.md`, `air_exciters.md`, `competitors_extended.md`), dove si trovano autori e date dei post. Nessun fatto esterno. **Alimenta** l'architettura, `docs/validation/benchmark_strategy.md` e la roadmap.

## Sintesi
- L'**over-processing** (suono spento, sterile, appiattito) è la lamentela più ripetuta (soothe: 7 utenti in 4 thread KVR e 3 recensioni, 2017–2026) ed è imputata soprattutto all'uso eccessivo: serve un processore difficile da usare male.
- **Artefatti, transienti, latenza e CPU** hanno pochi utenti verificati, ma i manuali del vendor ne confermano i meccanismi: sono requisiti misurabili.
- Negli **exciter** pesano l'eccesso (l'orecchio si adatta) e le sibilanti esaltate; l'aliasing è misurabile, ma la sua udibilità divide gli utenti 2 a 2.
- Forum maggiori non leggibili: i conteggi sono **limiti inferiori**; nessun post contiene misure.
- **Prima release**: tetto di riduzione, protezione armonica, indipendenza dal livello, delta, A/B a pari loudness, latenza esatta, misure pubblicate; nessuno stadio di aria senza protezioni.

## 1. Metodo e copertura
- **Letto sulla pagina**: 9 thread KVR (link in tabella) e le user review KVR di soothe2, Fresh Air e Gullfoss; recensioni di Sound On Sound, We Rave You, Tape Op, MusicRadar e MusicManta; due articoli SOS sugli exciter (1995, 2009); manuali e changelog dei vendor.
- **Non leggibile**: Reddit (l'API di ricerca rifiuta il dominio; un thread compare solo come riassunto di ricerca di un mirror); HTTP 403 da Gearspace, VI-Control, forum Cakewalk, homerecording.com, Logic Pro Help e MusicTech; 429 da iZotope. Lì si concentra gran parte della discussione: **ogni conteggio è un limite inferiore**, sbilanciato verso KVR.
- **Evidenza**: *verificato* = letto sulla pagina. [SNIPPET-ONLY], *search-summarized*, *search excerpt* = visto solo in un riassunto di ricerca: elencato in 4.2, **mai contato**. *Utenti distinti* = autori verificati; le fonti del vendor provano un meccanismo, non la frequenza; gli articoli di esperti sono fonti, non utenti. Nessun post letto contiene misure. Tutto è parafrasato.
- **Tag** delle note: [FORUM] utenti; [REVIEW] recensioni e user review; [VENDOR-RESPONSE], [MANUAL], [OFFICIAL], [INTERVIEW] vendor; [PAPER] letteratura; [INFERENCE] ragionamento delle note.
- **Classificazione**: una o più etichette, la prima è la principale; *design limit*, *commercial* e *usability* delle note sono ricondotti a queste sei.

| Etichetta | Codice nelle note | Criterio |
|---|---|---|
| lamentela isolata | ISOLATED | un solo utente o una sola fonte |
| problema ripetuto da più utilizzatori | REPEATED | almeno due utenti distinti verificati |
| limite tecnico dimostrabile | TECH-LIMIT | misurabile, documentato dal vendor o insito nel metodo |
| preferenza soggettiva | SUBJECTIVE | gusto o flusso di lavoro |
| errore d'uso | MISUSE | impostazioni eccessive o uso improprio |
| problema dipendente dalla registrazione | RECORDING-DEP | dipende dalla sorgente registrata |

- **Test e soglie**: UPP-n = `user_pain_points.md` (Implications, n); OS-n = `oeksound_soothe.md`, AE-n = `air_exciters.md` (lezione n); CE-Dn = `competitors_extended.md` (Dn). **Ogni soglia è una proposta delle note, non uno standard**, da calibrare in `docs/validation/benchmark_strategy.md` con ascolti pilota e misure di soothe3 e Fresh Air dove le licenze lo permettono. *Da fissare* = nessun numero nelle note.

## 2. Tabella dei pain point
Conteggi verificati, limite inferiore.

| ID | Pain point | Evidenza verificata | Fonti rappresentative | Prodotto / versione | Classificazione |
|---|---|---|---|---|---|
| RS-1 | Over-processing: spento, sterile, appiattito, contenuto utile rimosso | 7 utenti in 4 thread + 3 recensioni (3 contro-voci); altri prodotti: 3 fonti | [FORUM] [KVR 586693][k586], [KVR 592171][k592], [KVR 610648][k610]; [REVIEW] [We Rave You][wry], [Tape Op][tape], [SOS Curves][soce] | soothe v1–3 (2017–2026); Curves Equator, Neutron 5, Gullfoss 1.4.1 | problema ripetuto da più utilizzatori; errore d'uso; preferenza soggettiva; limite tecnico dimostrabile |
| RS-2 | Artefatti: fragilità, brillantezza aggiunta, phase distortion, distorsione in basso, residuo rumoroso | 1 utente + 2 manuali + 1 changelog | [FORUM] [KVR 492974][k492]; [VENDOR-RESPONSE] [man. soothe2][ms2], [man. soothe3][ms3]; [OFFICIAL] [changelog soothe2][cl2] | soothe v1; soothe2 (fix 1.1.3); soothe3 | limite tecnico dimostrabile; errore d'uso |
| RS-3 | Transienti impastati dall'FFT | 1 utente in 3 thread + 1 recensione + doc. di 3 vendor | [FORUM] [KVR 585152][k585], [KVR 610648][k610]; [REVIEW] [SOS Curves][soce]; [MANUAL] [man. Gullfoss][gfm], [Pro-Q 4 help][pq4] | soothe2, DSEQ3, MSpectralDynamics, Curves Equator, Gullfoss Live, Pro-Q 4 | limite tecnico dimostrabile |
| RS-4 | Sibilanti: non sostituisce il de-esser; degradate verso il rumore o *breathy* (lisp solo da snippet) | 0 utenti; 1 recensione + manuale | [REVIEW] [We Rave You][wry]; [VENDOR-RESPONSE] [man. soothe3][ms3] | soothe3 | limite tecnico dimostrabile; problema dipendente dalla registrazione; errore d'uso |
| RS-5 | Latenza (tracking, live, parallelo); il modo a latenza zero perde qualità | 0 utenti; dati vendor + 4 articoli; 1 contro-voce | [VENDOR-RESPONSE] [man. soothe3][ms3]; [REVIEW] [SOS soothe2][sos2], [MusicManta][manta]; [MANUAL] [Pro-Q 4 help][pq4] | soothe2 ≈45 ms, soothe3 2304/3456/0 campioni, Pro-Q 4 spectral ≈70–209 ms, Gullfoss ≈21 ms | limite tecnico dimostrabile |
| RS-6 | CPU; il bypass non risparmia CPU | 2 utenti (altri prodotti) + 2 manuali; 1 contro-voce | [VENDOR-RESPONSE] [man. soothe2][ms2], [man. soothe3][ms3]; [FORUM] [KVR 585152][k585], [KVR 573676][k573], contro-voce [KVR Gullfoss][kvgf] | soothe2/3, MSpectralDynamics, TEOTE | limite tecnico dimostrabile |
| RS-7 | Depth difficile, dipendenza dal livello, preset non trasferibili, rimozione difficile da sentire, bias d'ascolto | 3 utenti in 3 thread + 1 recensione + manuali | [FORUM] [KVR 592171 p2][k592b], [KVR 492974][k492], [KVR 610648][k610]; [REVIEW] [We Rave You][wry]; [VENDOR-RESPONSE] [man. soothe2][ms2], [man. soothe3][ms3] | soothe v1–3 | problema ripetuto da più utilizzatori; limite tecnico dimostrabile; errore d'uso |
| RS-8 | Il dynamic EQ sembra più rapido o preciso | 5 utenti in 2 thread; 1 contro-argomento | [FORUM] [KVR 592171][k592], [KVR 592171 p2][k592b], [KVR 586693][k586] | soothe2 contro Pro-Q 3, Nova GE, Slick EQ GE | preferenza soggettiva; problema ripetuto da più utilizzatori |
| RS-9 | Solo taglio | 2 utenti in 2 thread | [FORUM] [KVR 610648][k610], [KVR 585152][k585] | soothe2, DSEQ | limite tecnico dimostrabile; problema ripetuto da più utilizzatori |
| RS-10 | Immagine stereo che cambia senza link | 0 utenti; 2 manuali | [VENDOR-RESPONSE] [man. soothe3][ms3]; [MANUAL] [PDF soothe2][ms2p] | soothe2, soothe3 | limite tecnico dimostrabile |
| RS-11 | Sessioni incompatibili con la versione precedente | 1 recensore, 2 recensioni | [REVIEW] [SOS soothe3][sos3], [SOS soothe2][sos2] | soothe2 su v1; soothe3 su soothe2 | lamentela isolata |
| RS-12 + EX-6 | Prezzo; iLok o connessione obbligatoria; dibattito sulla *stampella* (non DSP) | prezzo: 6 utenti in 3 thread (5 contrari) + 2 recensioni; licenza: 3 utenti; stampella: 3 utenti in 2 thread | [FORUM] [KVR 592171][k592], [KVR 563217][k563], [KVR 620887][k620]; [REVIEW] [We Rave You][wry], [KVR FA reviews][kvfa] | soothe v1–3 (soothe3 $259); Fresh Air, Clariphonic | prezzo e licenza: problema ripetuto da più utilizzatori, preferenza soggettiva; stampella: preferenza soggettiva, problema dipendente dalla registrazione |
| RS-13 | Sidechain dipendente dall'allineamento del DAW | 0 utenti; 1 recensione + 2 manuali | [REVIEW] [SOS soothe2][sos2]; [MANUAL] [PDF soothe2][ms2p], [man. Gullfoss][gfm] | soothe2; Gullfoss ≥ 1.9.0 | limite tecnico dimostrabile; lamentela isolata |
| RS-14 | Mancano attack/release per banda e un Max Cut inclinabile | 0 utenti; 2 recensioni | [REVIEW] [CM soothe2][cm2], [SOS soothe3][sos3] | soothe2, soothe3 | lamentela isolata |
| EX-1 | Aria facile da esagerare: assottiglia, affatica, l'orecchio si adatta | 1 user review + 2 articoli + 2 guide vendor | [REVIEW] [KVR FA reviews][kvfa], [SOS 2009][sosq], [SOS 1995][sos95]; [MANUAL] [man. Fresh Air][fam] | Fresh Air v1.0 (2022); exciter hardware | errore d'uso; lamentela isolata (per Fresh Air) |
| EX-2 | Sibilanti esaltate; il de-esser dopo spesso non basta | 0 utenti; 2 articoli | [REVIEW] [SOS 2009][sosq], [SOS 1995][sos95] | Aphex, SPL Vitalizer | limite tecnico dimostrabile; problema dipendente dalla registrazione |
| EX-3 | Asprezza digitale e aliasing | 4 utenti in 1 thread (2 contro 2) + 1 articolo | [FORUM] [KVR 585390][kal]; [REVIEW] [SOS 2009][sosq]; [MANUAL] [Ozone 9][oz9] | exciter e saturatori | limite tecnico dimostrabile; preferenza soggettiva |
| EX-4 | Rumore, hiss e code sollevati | 0 utenti; 2 articoli + 1 manuale | [REVIEW] [SOS 2009][sosq], [SOS 1995][sos95]; [MANUAL] [man. Gullfoss][gfm] | exciter hardware, Vitalizer, Gullfoss | limite tecnico dimostrabile (plausibile, non confermato da utenti) |
| EX-5 | Aria statica o dinamica; Fresh Air contro concorrenti | 2 utenti in 1 thread, in disaccordo | [FORUM] [KVR 620887][k620]; [OFFICIAL] [Slate Fresh Air][fap] | Fresh Air, Clariphonic 2, Air Shelf, Maag | preferenza soggettiva |
| EX-7 | Fase di boost HF e percorsi paralleli (*phase pulling*) | 1 utente + 1 articolo + 1 manuale | [FORUM] [KVR 620887][k620]; [REVIEW] [SOS 2009][sosq]; [MANUAL] [guida Aphex][aph] | EQ, exciter in parallelo, Aphex Type III | limite tecnico dimostrabile |
| EX-8 | Senza generazione armonica non si ricrea l'aria mancante | 0 utenti; 1 articolo | [REVIEW] [SOS 1995][sos95] | BBE, Dolby Spectral Enhancer | limite tecnico dimostrabile |
| DQ-1 | Pre-ringing a fase lineare; fase che varia elaborando | 2 utenti in 3 thread + 1 manuale | [FORUM] [KVR 563217][k563], [KVR 573676][k573]; [MANUAL] [Pro-Q 4 help][pq4] | DSEQ, Gullfoss, Pro-Q 4 | limite tecnico dimostrabile (pre-ringing); lamentela isolata (fase variabile) |
| DQ-2 | Colorazione (*sheen*) dei bilanciatori automatici | 3 utenti in 1 thread | [FORUM] [KVR 573676][k573] | Gullfoss | preferenza soggettiva |
| DQ-3 | Controlli opachi o rigidi, apprendimento ripido, Learn da rifinire | 4 utenti in 4 thread + 3 recensioni | [FORUM] [KVR 585152][k585], [KVR 610648][k610]; [REVIEW] [SOS SO Pro][soso], [SOS Curves][soce] | MSpectralDynamics, Smooth Operator, Gullfoss, Ozone 12, Curves Equator | problema ripetuto da più utilizzatori; preferenza soggettiva |
| DQ-4 | Dubbio che l'effetto sia reale; nessuna misura pubblica | 2 utenti in 2 thread + scettici su Usenet | [FORUM] [KVR 610648][k610], [KVR 585152][k585], [rec.audio.pro][rap] | bx_refinement, TEOTE, BBE | problema ripetuto da più utilizzatori; preferenza soggettiva |

## 3. Soluzioni architetturali e test
Vincoli da `docs/decisions/patents.md`: maschera STFT reale a fase zero con overlap-add, banco IIR nel modo a bassa latenza, rilevazione per confronto con i picchi vicini (leave-one-out). Ogni test dà il criterio di superamento.

### 3.1 Resonance suppressor

**RS-1 · Over-processing.** Altre fonti: [FORUM] [KVR 492974][k492], [KVR Gullfoss][kvgf]; [REVIEW] [SOS soothe2][sos2], [SOS Neutron 5][son5]; [INTERVIEW/REVIEW] il vendor ammette l'eccesso [MR feature][mrf]; [VENDOR-RESPONSE] Mix, Max Cut e Wet Trim come rimedi [man. soothe3][ms3].
- *Soluzione*: budget di riduzione: tetto Max Reduction in dB reali, profondità come eccesso rispetto ai picchi vicini, protezione armonica (parziali dell'f0 e componenti tonali stabili attenuate meno dei picchi stretti inarmonici), compensazione di livello, quasi nessuna azione senza risonanze (UPP-1, OS-4, OS-9).
- *Test*: (a) *do no harm* su corpus senza risonanze → riduzione media ≤ 1 dB, Δloudness ≤ 0,5 LU, LTAS a 1/3 d'ottava ≤ 0,5 dB RMS in 100 Hz–10 kHz (OS-9, CE-D8); (b) risonanze iniettate, pari riduzione dei picchi rispetto a soothe3 (se licenziato) e pari loudness → più energia sulle parziali e calo minore del centroide (UPP-1); (c) attenuazione mai oltre il tetto di più di 0,5 dB (OS-4).

**RS-2 · Artefatti.** [INFERENCE] La brillantezza aggiunta viene da un solo caso (2017): ipotesi da testare. Isolato: [FORUM] RX sfuma in frequenza ma non nel tempo [KVR 585152][k585]. *Soluzione*: maschera smussata nel tempo (slew per frame) e in frequenza (larghezza minima ERB), floor per bin, finestre contro l'aliasing circolare (UPP-2, OS-7). *Test*: Depth 0 → null < −120 dBFS; seni + rumore rosa → nessuna banda sopra l'ingresso (UPP-2); seno a 60 Hz + burst con 20 dB di riduzione → bande laterali entro ±50 Hz ≤ −60 dB rispetto al seno (OS-7).

**RS-3 · Transienti.** *Soluzione*: separazione transienti/stazionario con riduzione allentata sugli onset; costanti di tempo per frequenza (UPP-3, CE-D2). *Test* (CE-D2): risonanza su stem di batteria → riduzione ≥ 6 dB fuori dagli onset; 0–20 ms dopo l'onset crest factor entro 0,5 dB e spectral flux entro il 10 %.

**RS-4 · Sibilanti.** *Soluzione*: rilevatore di fricative (energia HF, flatness, zero-crossing rate) che sui frame sibilanti usa un'attenuazione larga con floor invece di notch profondi; *lisp guard* sul rapporto sibilante/vocale; release minimo contro il *breathy*; confronto con un de-esser dedicato come Pro-DS (UPP-4). *Test* (UPP-4): voci etichettate, pari riduzione dei picchi sibilanti → rapporto sibilante/vocale nell'intervallo di voci non elaborate.

**RS-5 · Latenza.** [VENDOR-RESPONSE] Il low latency di soothe3 perde il lookahead e reagisce tardi, per esempio sul vibrato [man. soothe3][ms3]. Contro-voce [REVIEW]: per chi mixa il low latency è poco utile [We Rave You][wry]. *Soluzione*: HQ STFT con lookahead e bassa latenza con banco IIR, a latenza costante dichiarata al campione e invariata con bypass e parametri (UPP-5, OS-5, CE-D1). *Test*: impulso a 44,1/48/96/192 kHz → latenza misurata = dichiarata (OS-5); bassa latenza ≤ 1–3 ms (UPP-5) con picco residuo ≤ HQ + 1 dB su picchi di +12 dB fra 300 Hz e 7 kHz (CE-D1); vibrato ±50 cent a 3 kHz → ritardo del notch pubblicato (OS-5).

**RS-6 · CPU.** *Soluzione*: FFT SIMD, render di qualità separato, bypass che ferma il calcolo ma conserva la latenza, nessuna allocazione nel thread audio (UPP-6). *Test*: benchmark headless a 48 kHz, buffer 32–1024 → caso peggiore entro il budget realtime, N istanze senza dropout, CPU in bypass prossima a zero (soglia da fissare) (UPP-6, CE-D10).

**RS-7 · Depth, livello, ascolto.** [MANUAL] La depth di soothe2 è *referenziale*, non in dB assoluti [PDF soothe2][ms2p]. [INFERENCE] Un A/B non allineato premia la versione più forte o brillante. *Soluzione*: rilevazione relativa invariante al livello, riduzione e tetto in dB reali, delta e ascolto per banda, A/B integrato a pari loudness (UPP-7, OS-2, OS-10). *Test*: voce a −30, −18 e −6 dBFS → riduzione media per banda ERB stabile entro 1 dB (OS-2); A/B entro 0,5 LU (UPP-7); wet + delta contro dry ≤ −100 dBFS (OS-10).

**RS-8 · Workflow.** [FORUM] Un dynamic EQ fisso non segue l'intonazione [KVR 592171][k592]. *Soluzione*: bande dell'utente con semantica da dynamic EQ e rilevazione spettrale interna, risonanza rilevata fissabile con un clic, inseguimento dell'intonazione (UPP-14). *Test* (UPP-14): tempo e modifiche per una riduzione obiettivo non peggiori di un dynamic EQ e di soothe3 (criterio proposto qui); errore in cent su una risonanza in glissando (soglia da fissare).

**RS-9 · Solo taglio.** *Soluzione*: aria coordinata con la soppressione: solo dove l'HF è sotto una pendenza obiettivo adattiva, mai sui bin risonanti, autolimitata su materiale brillante (UPP-8, CE-D3). *Test*: guadagno sui bin risonanti mai sopra quello di soppressione (UPP-8); bande ERB aspre ≤ +1 dB rispetto alla sola soppressione, banda 10–20 kHz all'obiettivo ±1 dB (CE-D3).

**RS-10 · Stereo.** *Soluzione*: rilevazione linkata di default, M/S/L/R, link continuo, differenza di guadagno fra canali limitata (UPP-12, CE-D5). *Test*: risonanza solo in L o in S → ILD entro 0,2 dB e correlazione entro 0,02 nelle bande non risonanti, somma mono entro 0,5 dB (CE-D5); link 0 % → R ridotto ≤ 0,1 dB (OS-10).

**RS-11 · Compatibilità.** *Soluzione*: ID stabili e stato versionato con migrazione. *Test*: in CI gli stati di ogni release precedente si ricaricano identici (UPP-15).

**RS-12 + EX-6 · Prezzo, licenze, stampella.** Altre fonti: [REVIEW] [KVR soothe2 reviews][kvs2]; [FORUM] [KVR 592171 p2][k592b], [KVR 586693][k586]; [INTERVIEW/REVIEW] per il vendor non salva le registrazioni scadenti [MR feature][mrf]. *Soluzione*: AGPL-3.0 senza gestori di licenze (UPP-16, `docs/decisions/licensing.md`); contro la stampella, guida alla ripresa e *do no harm*. *Test*: il VST3 della release si scarica senza account e funziona offline; test (a) di RS-1.

**RS-13 · Sidechain.** *Soluzione*: smoothing tollerante al disallineamento del key, offset manuale (proposta). *Test* (CE-D10): key spostato fino a 64 campioni → deviazione RMS della curva di guadagno ≤ 0,5 dB.

**RS-14 · Dinamiche per banda, tetto inclinabile.** *Soluzione*: costanti di tempo per frequenza con tilt e override per banda; tetto inclinabile in dB (OS-3, OS-4). *Test*: burst a 100 Hz, 1 kHz e 8 kHz → attack/release 10–90 % entro ±10 % del progetto (OS-3); tetto: test (c) di RS-1.

### 3.2 Exciter e air enhancer

**EX-1 · Aria esagerata.** Altre fonti: [MANUAL] Aphex: ne basta poco [guida Aphex][aph]. *Soluzione*: quantità che segue il deficit HF e si autolimita; auto-trim e ascolto a pari loudness di default (UPP-8, AE-7). *Test* (AE-7): con auto-trim la loudness resta entro ±0,5 LU su tutta la corsa dei controlli; A/B interni entro ±0,1 LU.

**EX-2 · Sibilanti esaltate.** *Soluzione*: generazione armonica con gate sulle sibilanti, armoniche dal contenuto vocalico e tonale, ordine de-ess → enhance, lift ridotto dove il rilevatore segnala sibilanza o risonanza (UPP-9, AE-3). *Test* (AE-3): voci a pari loudness, ΔA = variazione media in 10–16 kHz, ΔS = variazione del 95° percentile dell'RMS su 5 ms in 5–10 kHz → ΔS ≤ +1 dB con ΔA ≥ +3 dB; baseline: shelf statico con lo stesso ΔA.

**EX-3 · Aliasing.** *Soluzione*: ADAA di 1° o 2° ordine + oversampling 2–4× con filtri a fase minima, o sintesi band-limited; passa-alto prima della non linearità; curve morbide di basso ordine (UPP-10, AE-1, AE-4). *Test*: sweep log al drive massimo → ANMR < −10 dB, confine di udibilità secondo [PAPER] [Kahles 2019][kah], e aliasing < −90 dBFS (AE-4); toni 7 + 8 kHz e 11 + 12 kHz → prodotti di differenza ≤ −70 dB (AE-1).

**EX-4 · Rumore e code.** [INFERENCE] Una legge tipo Dolby A alza anche l'hiss. *Soluzione*: noise floor per banda; nessun lift dove l'SNR è basso; legge a tre regioni: niente sotto la soglia di rumore, massimo sul dettaglio debole, verso 0 dB sui picchi (UPP-11, AE-2, CE-D4). *Test*: room tone rosa a −60 dBFS → rumore nelle pause +1 dB al massimo (AE-2, CE-D4); riverbero con RT60 di 2 s → EDT e T20 entro il 5 % (CE-D4).

**EX-5 · Statica o dinamica.** *Soluzione*: aria dipendente dal segnale di default, shelf statico come baseline. *Test*: a pari ΔA, ΔS minore dello shelf (metriche di EX-2); ascolti ciechi entro ±0,5 LU (AE-7).

**EX-7 · Fase e percorsi paralleli.** [INFERENCE] L'ADAA aggiunge mezzo campione di ritardo e un'attenuazione in alto. *Soluzione*: dry allineato per il Mix (ritardi ADAA e oversampling compresi), droop equalizzato, una sola maschera, *phase pulling* solo come parametro esplicito (UPP-13, AE-5, OS-6). *Test*: generatore a zero → dry+wet entro ±0,5 dB, nessun notch oltre 1 dB (AE-5); Mix al 50 % con riduzione statica → ripple ≤ 0,3 dB in fase lineare (OS-6).

**EX-8 · Aria mancante.** *Soluzione*: lift dell'aria esistente separato dalla ricostruzione (bandwidth extension), attiva solo se si rileva un limite di banda o un deficit HF (AE-10). *Test* (AE-10): ingressi filtrati a 8, 11 e 16 kHz → energia ricostruita entro ±3 dB/ottava dalla pendenza estrapolata; full-band → ≤ 0,5 dB aggiunti sopra 10 kHz.

### 3.3 Dynamic EQ e altri strumenti

**DQ-1 · Pre-ringing e fase variabile.** Altre fonti: [FORUM] [KVR 585152][k585]. *Soluzione*: percorso IIR causale a bassa latenza; fase lineare opzionale a kernel limitato; slew del guadagno, rilevatore simmetrico con isteresi; la maschera STFT a fase zero non è a fase minima, quindi frame e smoothing si dimensionano sul pre-echo (UPP-13, CE-D7). *Test*: impulso → energia 1–50 ms prima ≤ −60 dB (CE-D1); risonanza a 120 Hz su kick → riduzione ≥ 6 dB, pre-echo 5–100 ms ≤ −50 dB (CE-D7); tono + kick → modulazione del tono sotto soglia da fissare (UPP-13).

**DQ-2 · Colorazione automatica.** *Soluzione*: obiettivi automatici neutri di default, opt-in e visibili. *Test*: test (a) di RS-1; full-band → ≤ 0,5 dB aggiunti sopra 10 kHz (AE-10).

**DQ-3 · Controlli e apprendimento.** Altre fonti: [FORUM] [KVR 586693][k586], [KVR 573676][k573]; [REVIEW] [SOS Ozone 12][soz]. *Soluzione*: pochi controlli in unità fisiche con semantica documentata, pannello avanzato, delta per stadio, Learn deterministico (CE-D6, CE-D9). *Test*: delta di soppressione + delta di enhancement = delta totale entro −100 dBFS (CE-D6); Learn su 5 sezioni di 10 s → deviazione standard ≤ 1 dB, stesso ingresso → curva identica (CE-D9).

**DQ-4 · Effetto non verificabile.** [OFFICIAL] Nessuna misura dietro la promessa di Slate [Slate Fresh Air][fap]; una sola user review per DSEQ3 [KVR DSEQ3][dseq]. *Soluzione*: report di misura generato dagli script a ogni release, più il delta (CE-D10). *Test*: ogni numero pubblicato si riproduce su una macchina pulita entro la tolleranza dichiarata.

*Non trattato*: smart:EQ 4 senza sandboxing né gruppi misti [OFFICIAL] [sonible][son].

## 4. Cercato ma non trovato, o non verificato

### 4.1 Non trovato nelle pagine verificate
- soothe descritto come *sandy*, *grainy*, *swirly* o *watery*: **non trovato**.
- soothe che trasforma le sibilanti in rumore: **nessun post**; solo un meccanismo affine nel manuale di soothe3 (hard mode con Detail molto alto) [VENDOR-RESPONSE] [man. soothe3][ms3].
- Lamentele degli utenti sulla CPU di soothe: **non trovate**. Feedback degli utenti su soothe3: quasi assente.
- Fresh Air che alza hiss o rumore, crea aliasing, esalta le sibilanti o è scomodo sul mix bus: **nessuna lamentela verificata** (il thread Gearspace ha dato 403); nessuna misura né curva Plugin Doctor pubblica [FORUM] [KVR Fresh Air][kvfp].
- Sibilanti e fatica da exciter in un plug-in: solo articoli su hardware.
- Pumping e interazione di fase fra bande sovrapposte: **nessuna lamentela utente verificata**.
- Post 2025–2026 su Gullfoss o Smooth Operator, misure di utenti, confronti ciechi, studi su IMD o aliasing degli exciter: **nessuno**.

### 4.2 Visti solo come snippet: non contati
Snippet che cambierebbero una classificazione se confermati (altri nelle note):
- RS-3: transienti quasi slavati con soothe2 [FORUM, search snippet only] [GS mastering][gsm].
- RS-4: lisp da de-essing profondo, su altri de-esser [SNIPPET-ONLY] [SOS E2][e2], [KVR 569385][k569].
- RS-5, RS-6: soothe2 a 2048 campioni anche in bypass [SNIPPET-ONLY] [GS attack][gsa]; Pro-Q 4 a 100–128 ms per istanza [FORUM] (search-summarized) [FF 7873][ff73], [FF 7940][ff79]; soothe3 pesante per la CPU [REVIEW, low confidence] [Dubspot][dub].
- RS-10, DQ-1: Pro-Q 4 spectral solo linkato o separato, pre-ringing in basso [FORUM] (search-summarized, mirror di Reddit) [mirror Reddit][red].
- EX-1, EX-2: tre utenti Gearspace su Fresh Air (assottiglia, molto aggressivo, senza asprezza) [SNIPPET-ONLY] [GS Fresh Air][gsf].
- EX-4: Gullfoss alzerebbe rumore 15–22 kHz e code di riverbero [FORUM] (search-summarized) [KVR p8274887][k827], [KVR p7519596][k751].
- DQ-1: phasing di Gullfoss solo in test ciechi [SNIPPET-ONLY] [LPH Gullfoss][lpg]; bande parallele sovrapposte imprevedibili [SNIPPET-ONLY] [KVR 443112][k443].
- Slate: snippet in `user_pain_points.md`, ma letto sulla pagina in `air_exciters.md`, quindi [OFFICIAL].

## 5. Priorità per la prima release
**Criterio**: ripetizione verificata × tecnicità; un limite confermato dal vendor pesa quasi come un problema ripetuto, e pesa il costo del rinvio (latenza, fase, ID). Ordine delle note: over-processing; artefatti, transienti e fase; latenza e CPU; depth e livello; exciter; aliasing; pumping (snippet); prezzo e licenze.

| Priorità | Pain point | Motivo | Gate di release |
|---|---|---|---|
| P0 | RS-1, RS-7 | i più ripetuti, con componente tecnica | test (a)–(c) di RS-1; invarianza al livello, dB reali, delta, A/B a pari loudness |
| P0 | RS-2, DQ-1, EX-7 | limiti documentati dal vendor | null a Depth 0, test a 60 Hz, pre-echo sotto soglia, Mix al 50 % piatto |
| P0 | RS-5, RS-6, DQ-4 | richiesti dalla specifica | latenza dichiarata al campione da 44,1 a 192 kHz; nessun dropout; report riproducibile |
| P0 | RS-10, RS-11, RS-12 + EX-6 | tecnico; costo nullo solo all'inizio; ripetuto | link di default; ID stabili; nessun gestore di licenze |
| P1 | RS-3, RS-4, RS-5 (bassa latenza) | tecnici, pochi utenti | transienti (CE-D2), modo sibilanti, percorso IIR ≤ 1–3 ms |
| P1 | RS-9, EX-1…EX-5, EX-8 | identità del prodotto, rischi documentati | nessuno stadio di aria senza coordinamento, auto-trim, gate sulle sibilanti, ADAA + oversampling, guardia sul rumore |
| P2 | RS-8, RS-13, RS-14, DQ-2, DQ-3 | preferenze o richieste isolate | workflow ibrido, sidechain, dinamiche per banda, Learn deterministico |

Se la prima release include già lo stadio di aria, le sue voci P1 diventano P0. RS-3 si misura già in P0 (pre-echo, crest factor).

## Riferimenti

[k592]: https://www.kvraudio.com/forum/viewtopic.php?t=592171
[k592b]: https://www.kvraudio.com/forum/viewtopic.php?t=592171&start=15
[k586]: https://www.kvraudio.com/forum/viewtopic.php?t=586693&start=30
[k492]: https://www.kvraudio.com/forum/viewtopic.php?t=492974&start=15
[k610]: https://www.kvraudio.com/forum/viewtopic.php?t=610648
[k585]: https://www.kvraudio.com/forum/viewtopic.php?t=585152&start=15
[k563]: https://www.kvraudio.com/forum/viewtopic.php?t=563217&start=75
[k573]: https://www.kvraudio.com/forum/viewtopic.php?t=573676
[kal]: https://www.kvraudio.com/forum/viewtopic.php?t=585390
[k620]: https://www.kvraudio.com/forum/viewtopic.php?t=620887
[kvs2]: https://www.kvraudio.com/product/soothe2-by-oeksound/reviews
[kvfa]: https://www.kvraudio.com/product/fresh-air-by-slate-digital/reviews
[kvfp]: https://www.kvraudio.com/product/fresh-air-by-slate-digital
[kvgf]: https://www.kvraudio.com/product/gullfoss-by-soundtheory
[wry]: https://weraveyou.com/2026/07/oeksound-soothe-3-review/
[sos3]: https://www.soundonsound.com/reviews/oeksound-soothe-3
[sos2]: https://www.soundonsound.com/reviews/oeksound-soothe-2
[cm2]: https://www.musicradar.com/reviews/oeksound-soothe2
[tape]: https://tapeop.com/reviews/gear/174/oeksound-soothe3-plug-in
[mrf]: https://www.musicradar.com/music-tech/its-success-was-something-no-one-could-have-expected-how-oeksounds-soothe-became-one-of-modern-productions-most-ubiquitous-plugins
[manta]: https://www.musicmanta.com/news/oeksound-soothe3
[ms2]: https://oeksound.com/manuals/soothe2/
[ms2p]: https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf
[ms3]: https://oeksound.com/manuals/soothe3
[cl2]: https://oeksound.com/changelog/soothe2
[sosq]: https://www.soundonsound.com/sound-advice/q-would-aural-exciter-improve-my-sound
[sos95]: https://www.soundonsound.com/techniques/how-enhancers-work
[fam]: https://docs.slatedigital.com/FreshAir/Fresh%20Air.html
[fap]: https://slatedigital.com/fresh-air/
[aph]: https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf
[oz9]: https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/exciter/index.html
[kah]: https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf
[gfm]: https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf
[soce]: https://www.soundonsound.com/reviews/waves-curves-equator
[soso]: https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro
[soz]: https://www.soundonsound.com/reviews/izotope-ozone-12-advanced
[son5]: https://www.soundonsound.com/reviews/izotope-neutron-5
[pq4]: https://www.fabfilter.com/help/pro-q/using/processingmode
[son]: https://www.sonible.com/smarteq4/
[dseq]: https://www.kvraudio.com/product/dseq3-by-tbproaudio/details
[rap]: https://groups.google.com/g/rec.audio.pro/c/YZ0pXKCiY3c
[gsm]: https://gearspace.com/threads/soothe2-for-mastering.1346964/latest
[e2]: https://www.soundonsound.com/reviews/eiosis-e2-de-esser-1216
[k569]: https://www.kvraudio.com/forum/viewtopic.php?t=569385
[gsa]: https://gearspace.com/threads/make-soothe2-attack-faster.1433670/
[ff73]: https://prod.fabfilter.com/forum/topic/7873/anyone-getting-super-long-latency-pro-q-4
[ff79]: https://prod.fabfilter.com/forum/topic/7940/project-wide-latency-caused-by-pro-q-4
[dub]: https://blog.dubspot.com/oeksound-soothe3-2026
[red]: https://www.reddit.com/r/audioengineering/comments/1ianxzx/soothe_vs_pro_q_4_spectral
[gsf]: https://gearspace.com/threads/slate-digital-fresh-air-free-plugin.1333732/
[k827]: https://www.kvraudio.com/forum/viewtopic.php?p=8274887
[k751]: https://www.kvraudio.com/forum/viewtopic.php?p=7519596
[lpg]: https://www.logicprohelp.com/forums/topic/121870-gullfoss-automatic-eq/
[k443]: https://www.kvraudio.com/forum/viewtopic.php?t=443112

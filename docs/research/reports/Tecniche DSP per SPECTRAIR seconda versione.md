# Analizzare più a lungo, tagliare solo l'udibile

La seconda versione di SPECTRAIR deve cambiare ciò che il motore ascolta e ciò che misura, non il modo in cui ricostruisce il segnale: le tecniche che hanno retto la verifica lasciano intatto l'unico percorso STFT e gli aggiungono una seconda analisi, due pesi sul rilevatore, un banco di filtri alternativo e un banco di prova. Per il basso basta una STFT di sola analisi da 8192 punti a 48 kHz, che non aggiunge latenza; il taglio pieno resta però largo quasi tre bin principali, circa **61 Hz in Balanced**. Le formanti si proteggono con un LPC di ordine 10–12 calcolato dallo spettro di potenza, senza ricampionare, e un modello di mascheramento in stile PEAQ lascia stare le risonanze che il resto del segnale copre. Il rumore musicale si misura con la kurtosis di Uemura sul rumore e con quella di Torcoli sul programma, e il primo parametro da ritarare è l'**attack da 8 ms**, da sei a nove volte più rapido delle scale temporali documentate. Il generatore armonico va giudicato con un ANMR sotto −10 dB e con coppie di toni scelte perché l'aliasing non cada sui prodotti legittimi; la banda mancante si ricostruisce con **un solo generatore non lineare nel dominio del tempo**, perché le rivendicazioni attive di Dolby, Fraunhofer, Harman e Sony toccano le alternative più ovvie. La latenza zero chiede circa dodici campane a variabili di stato pilotate dalla stessa analisi, e l'uscita chiede la loudness BS.1770-5 e un limitatore true-peak con lookahead, che a latenza zero non può esistere. Nessuna di queste soglie è stata validata su un soppressore di risonanze: sono punti di partenza da confermare con gli ascolti, e la parte sui brevetti è un triage ingegneristico, non un parere legale.

## L'analisi si sdoppia, la sintesi resta una sola

### Una finestra da 8192 punti che ascolta e non suona

In Balanced i bin distano 23,4 Hz a 48 kHz. Su un basso a 55 Hz le armoniche stanno a poco più di due bin l'una dall'altra, il lobo principale della finestra ne occupa tre e un rimbombo a 220 Hz si fonde con le parziali vicine: la v0.1 lo tagliava di 0,05 dB in Balanced e di 1,0 dB in Ultra, dove i bin sono larghi la metà (misura interna del progetto). Serve più risoluzione, ma non nella sintesi. La trasformata a Q costante invertibile di Holighaus e colleghi lega il ritardo alla risoluzione più fine, è stata provata con fette da 4096 a 65536 campioni (93–1486 ms a 44,1 kHz) e avverte che modificare i coefficienti produce blocking e time aliasing ([Holighaus et al. 2013](https://arxiv.org/abs/1210.0084)). Dividere la sintesi in due bande concentra l'errore alla frequenza di taglio, 300 Hz nel lavoro di Liuni e colleghi, mentre la loro variante in cui le bande guidano soltanto l'analisi ricostruisce con errori attorno a 1e-16 ([Liuni et al. 2011](https://ar5iv.labs.arxiv.org/html/1109.6651)).

**La scelta per la v2 è quindi una seconda STFT di sola analisi**, lunga 8192 campioni a 44,1 e 48 kHz e raddoppiata a ogni raddoppio della frequenza di campionamento, calcolata ogni 512 campioni circa sui soli campioni passati. I precedenti sono due. La Multi-Resolution FFT di Dressler ricava più lunghezze di finestra sommando le DFT di blocchi elementari con uno sfasamento lineare, `X[k] = Σ_l X_l[k]·e^(−j2πklL/N)`, e applica la finestra per convoluzione in frequenza ([Cancela, Rocamora e López 2009](https://zenodo.org/records/1416788/files/CancelaRL09.pdf)); il risultato è una migliore estrazione delle sinusoidi nell'audio polifonico ([Dressler 2006, abstract](https://dafx.de/paper-archive/details/yV2YSOcVlH_fBuWZHz6OYw)). Il modello di loudness di Glasberg e Moore usa sei FFT in parallelo, con finestre da 64 ms sotto gli 80 Hz a 2 ms sopra i 4 kHz ([Moore 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4227665)). Nella prova interna la stessa risonanza passa da **−0,05 a −1,43 dB** in Balanced, con le parziali vicine a −0,09 e −0,17 dB e il basso pulito intatto.

Il prezzo è un'evidenza in ritardo, non una latenza. Una finestra causale di L campioni è centrata (L − N)/2 campioni prima del frame principale: con 8192 punti sono 64 ms in Balanced e High Quality, 43 in Ultra, 75 in Eco e 83 in Low Latency (calcolo nostro). Una finestra asimmetrica accorcia il ritardo, ma apre le gonne spettrali proprio accanto alle parziali forti del basso.

| Finestra di analisi, 8192 campioni a 48 kHz | Ritardo rispetto al frame di Balanced | Leakage a 4 / 8 / 16 bin lunghi (5,9 Hz l'uno) |
|---|---|---|
| Hann simmetrica | 64 ms | −42 / −62 / −81 dB |
| Blackman-Harris simmetrica | 64 ms | −55 / −93 / −112 dB |
| Asimmetrica, discesa negli ultimi 2048 campioni | 41 ms | −28 / −50 / −70 dB |
| Asimmetrica, discesa negli ultimi 1024 campioni | 29 ms | −22 / −36 / −57 dB |

La Hann simmetrica resta la scelta migliore, perché il ritardo si gestisce dividendo i compiti: l'analisi lunga decide **dove e quanto**, quella principale decide **quando**. Il taglio proposto dalla finestra lunga va moltiplicato per la presenza istantanea misurata sui bin principali, così la riduzione non sopravvive alla nota che l'ha causata. Il passaggio fra le due analisi è una dissolvenza di circa un'ottava che parte da una ventina di bin principali, con un minimo di 500 Hz: **500–900 Hz** in Balanced, High Quality e Ultra. Un interruttore netto riporterebbe il difetto misurato da Liuni.

### Il taglio pieno non scende sotto i tre bin

L'analisi fine trova la risonanza, ma è la finestra di sintesi a decidere quanto stretto può essere il rimedio. Due finestre sqrt-Hann in cascata equivalgono a una Hann ([Smith, SASP](https://ccrma.stanford.edu/~jos/sasp/MLT_Sine_Window.html)), e il guadagno effettivo è la curva richiesta smussata su circa ±1,5–2 bin. Con N = 2048 e overlap 4, un guadagno di −12 dB su un solo bin attenua di 8,1 dB un seno centrato e di 4,1 dB uno a mezzo bin di distanza; su tre bin i −12 dB sono pieni entro mezzo bin, ma la gonna arriva a ±2 bin (calcolo nostro). **Il taglio pieno più stretto è quindi largo circa 61 Hz a metà profondità in Balanced e 30 Hz in Ultra**, cioè Q 3,6 e Q 7 a 220 Hz. Chi vuole di più nel basso deve passare a filtri ricorsivi, come quelli dell'ultima sezione.

Resta da portare la decisione dalla griglia fine ai bin principali. La regola più fedele fa perdere a ogni bin l'energia che perderebbe se i guadagni fini agissero su ciò che quel bin vede davvero:

```
G[k]² = Σ_j |W(ν_j − k)|² · P[j] · g[j]²  /  Σ_j |W(ν_j − k)|² · P[j]

ν_j   frequenza del bin fine j, espressa in bin principali
P[j]  potenza del bin fine, mediata nel tempo
g[j]  guadagno deciso sulla griglia fine
W     risposta in frequenza della finestra sqrt-Hann principale (±1.5 bin)
```

Su un basso a 55 Hz con 6 dB richiesti a 220 Hz questa proiezione ne applica 5,1; pesare i dB con la potenza dei bin fini coperti ne applica 5,2, prendere il massimo 5,4, mentre la media semplice dei dB si ferma a **2,0** (simulazione nostra). Le prime due regole sono quindi equivalenti in pratica e la terza ha un difetto sul rumore, dove il massimo di quattro bin sovrastima di 2,7 dB con un solo frame e ancora di 0,9 dB dopo 16 medie indipendenti. Un limite resta comunque: con un Mi grave a 41 Hz le parziali distano 1,8 bin, e ogni proiezione che centra il bersaglio toglie circa mezzo dB anche a quella accanto.

### La FFT pesa un settimo del carico, e la finestra lunga costa di più

La richiesta di una FFT più veloce poggia su un'ipotesi che la misura ridimensiona. Il nucleo attuale, radix-2 scalare con passata di bit reversal, lavora a circa 2,3 GFLOP/s e impiega circa 115 µs per una trasformata reale da 8192 punti (misura nostra, CPU desktop Zen 2, MSVC `/O2`). Le trasformate del percorso principale valgono **fra il 12 e il 18 % del carico** misurato nella v0.1: anche una FFT istantanea porterebbe Ultra a 96 kHz dal 32,6 a circa il 28 % di un core. L'analisi lunga pesa di più, perché 8192 punti ogni 512 campioni aggiungono 2,2 punti percentuali di core in stereo a 48 kHz, e 16384 punti a 96 kHz ne aggiungono 4,7. **La prima ottimizzazione è quindi decimare prima di trasformare**: dopo una cascata half-band per 16 (32 a 96 kHz, 64 a 192) bastano 512 punti per avere gli stessi 5,86 Hz, e la trasformata scende a 0,1 punti percentuali. In Eco e in Low Latency, dove la dissolvenza sale, servono 1024 punti dopo una decimazione per 8 e 2048 dopo una per 4. La seconda ottimizzazione è un profilo del restante 80 % abbondante, cioè analisi, smoothing e generatore armonico; la FFT viene terza.

Quando ci si arriva, la struttura da tenere è quella attuale, una trasformata complessa da N/2 punti più una passata di ricombinazione; da cambiare è il nucleo. Le passate Stockham radix-4, con una radix-2 quando log2(N/2) è dispari, riordinano i dati da sole ed eliminano il bit reversal, che secondo gli autori di FFTW ha un costo non trascurabile soprattutto fuori cache. Gli stessi autori spiegano perché non vale inseguire lo split radix: il numero di operazioni non predice più la velocità, e non conoscono compilatori capaci di vettorizzare bene questo codice da soli ([Frigo e Johnson 2005](https://www.fftw.org/fftw-paper-ieee.pdf)). Dentro la trasformata conviene separare parti reali e immaginarie, così ogni registro AVX2 porta otto farfalle indipendenti, con i twiddle calcolati in double e salvati nell'ordine di lettura. L'ordine di grandezza del guadagno viene dai benchmark di pffft, fra **5 e 9 volte** più veloce di KISS FFT in media geometrica su nove macchine ([pffft, benchmark](https://github.com/marton78/pffft/blob/master/docs/benchmarks.md)); la stessa libreria non ha trovato vantaggi nell'AVX-512 in precisione singola, quindi un ramo dedicato non serve ([pffft](https://github.com/marton78/pffft)).

Il ramo veloce va compilato in un'unità a parte con `/arch:AVX2`, che abilita anche FMA e alcune istruzioni BMI, mentre il default x64 di MSVC è SSE2 ([Microsoft, /arch](https://learn.microsoft.com/en-us/cpp/build/reference/arch-x64)). La scelta avviene una sola volta in `prepare()`, con puntatori a funzione, dopo aver controllato OSXSAVE, `(_xgetbv(0) & 6) == 6`, AVX, FMA e AVX2: l'esempio di Microsoft legge solo i bit della CPU e non dice se il sistema operativo salva i registri YMM ([Microsoft, __cpuid](https://learn.microsoft.com/en-us/cpp/intrinsics/cpuid-cpuidex); [vectorclass](https://github.com/vectorclass/version2/blob/master/instrset_detect.cpp)). Prima di tornare a codice SSE serve `_mm256_zeroupper()` ([Agner Fog](https://www.agner.org/optimize/optimizing_cpp.pdf)). La precisione float basta, con un test che tenga l'errore sotto −120 dB rispetto a un riferimento in double su tutte le dimensioni e in entrambi i rami. Nessuna libreria esterna è necessaria: [pocketfft](https://github.com/mreineck/pocketfft), [KISS FFT](https://github.com/mborgerding/kissfft) e [muFFT](https://github.com/Themaister/muFFT) hanno licenze permissive e servono solo da confronto, mentre FFTW è GPL con alternativa a pagamento ([FFTW](https://www.fftw.org/doc/License-and-Copyright.html)) e KFR è GPLv2+ o commerciale ([KFR](https://github.com/kfrlib/kfr)).

## Il rilevatore impara che cosa lasciare stare

### Dodici poli bastano per le formanti, finché la voce resta bassa

Una formante ha quasi la stessa firma di una risonanza: un picco largo fra 50 e 220 Hz negli adulti, stabile per la durata di una vocale ([Kent e Vorperian 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)). Il modo economico di riconoscerla è un modello a soli poli del tratto vocale, e le implementazioni di riferimento convergono sulla stessa ricetta.

| Implementazione | Frequenza effettiva | Poli | Finestra | Pre-enfasi | Che cosa scarta |
|---|---|---|---|---|---|
| [Praat](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html) (Burg) | il doppio del soffitto: 5000 Hz uomo, 5500 donna, 8000 bambino | 10, due per formante | 25 ms effettivi | +6 dB/ottava da 50 Hz | sotto 50 Hz e oltre soffitto − 50 Hz |
| [Snack / WaveSurfer](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c) | 10 kHz | 12 | 49 ms, cos⁴ | 0,7 | fuori dagli intervalli di ogni formante |
| [KARMA](https://ar5iv.labs.arxiv.org/html/1107.0076) | 7 kHz | 12 | 20 ms, Hamming | 0,7 | nulla: filtro di Kalman |
| [Esempio MATLAB](https://www.mathworks.com/help/signal/ug/formant-estimation-with-lpc-coefficients.html) | quella del segnale | 2·Nf + 2 | Hamming | AR(1) con 0,63 | F < 90 Hz, «bw» > 400 |

Dentro un processore STFT non serve ricampionare. L'autocorrelazione è la DFT inversa dello spettro di potenza ([Aalto](https://speechprocessingbook.aalto.fi/representations/linear-prediction)), e fermare la somma ai bin sotto il soffitto equivale a filtrare e decimare al doppio del soffitto: è la «selective linear prediction» di Makhoul ([Makhoul 1975, abstract](https://www.scilit.net/publications/e8f8ab45b4327ea3d842eec65a5af011)). La formula qui sotto è una derivazione nostra, verificata contro il ricampionamento ideale con uno scarto relativo di 1,4e-5.

```
K = round(f_c · N / fs);   fs' = 2K · fs / N                      # f_c = 5500 Hz, 5000 per voci basse
α = exp(−2π · F_pe / fs');   P'[k] = P[k] · (1 + α² − 2α·cos(πk/K))   # F_pe fra 50 e 200 Hz
r[m] = (1/2K) · ( P'[0] + (−1)^m·P'[K] + 2·Σ_{k=1..K−1} P'[k]·cos(πkm/K) ),   m = 0…p,  p = 10–12
Levinson-Durbin  →  A(z);   radici z = ρ·e^{jθ}  →  F = θ·fs'/2π,   B = −(fs'/π)·ln ρ
candidati validi:  50 Hz < F < f_c − 50 Hz;   B < 400–600 Hz;   F/B ≥ 2–3
```

La formula della larghezza di banda contiene una trappola: l'esempio MATLAB ne usa una quattro volte più piccola, per cui la sua soglia di 400 Hz equivale a circa 1600 Hz nella convenzione standard e non va copiata (calcolo nostro). **Il frame conta più dell'ordine**: i tracker di riferimento lavorano su 20–50 ms, quindi i 2048 punti di Balanced a 48 kHz (43 ms) vanno bene, i 4096 di Ultra (85 ms) impastano le transizioni e i 256 di Low Latency (5 ms) non contengono un periodo glottale di una voce a 100 Hz. L'analisi formantica deve perciò avere un frame proprio da 1024–2048 punti a 48 kHz, qualunque sia la modalità; il costo, fra 1,5 e 3 mila moltiplicazioni per l'autocorrelazione, è trascurabile accanto alle FFT.

Praat e Snack seguono le formanti cercando il cammino ottimo sull'intera traccia, cosa che in tempo reale costerebbe latenza. Gli autori di KARMA usano un filtro di Kalman che può girare anche solo in avanti, in tempo reale e con un po' più di incertezza: rumore di processo di 320 Hz per passo da 10 ms sulle frequenze e di 100 Hz sulle bande, e nei silenzi la sola predizione ([Mehta et al. 2012](https://ar5iv.labs.arxiv.org/html/1107.0076)). Il rumore va scalato con la radice del passo: 330 Hz a 512 campioni, 234 a 256, 117 a 64 (calcolo nostro). L'alternativa minima è una maschera con tenuta di circa 100 ms. In entrambi i casi la maschera attenua il taglio, `cut ← cut·(1 − ρ·M(f))`, ed è a sua volta moltiplicata per una confidenza di voce; i default di Praat danno due soglie da cui partire, 0,45 per la forza di periodicità fra 75 e 600 Hz e 0,03 per il silenzio relativo ([Praat, pitch](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Pitch__ac____.html)). Sulle sibilanti la confidenza deve andare a zero.

La larghezza della maschera deve coprire l'errore del tracker, non solo la formante. Sul corpus VTR l'errore RMS di KARMA è **114, 226 e 320 Hz su F1, F2 e F3**, quello di Praat 185, 254 e 303 ([Mehta et al. 2012](https://ar5iv.labs.arxiv.org/html/1107.0076)), e nel caso migliore la stima sbaglia di circa f0/4 ([Kent e Vorperian 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)). La semilarghezza proposta è `h = max(B/2, ERB(F)/2, f0/2)`, con un tetto attorno a 300 Hz: il termine f0/2 garantisce che le due armoniche ai lati della formante restino dentro. Il noto difetto di questi metodi, tirare la stima verso l'armonica più forte ([Shadle et al. 2016, abstract](https://scholar.korea.ac.kr/handle/2021.sw.korea/89679)), qui aiuta, perché porta la maschera proprio sul picco che il soppressore avrebbe tagliato (inferenza nostra).

Il metodo si ferma dove finisce il modello. Sopra 350–400 Hz di fondamentale le armoniche distano più di quanto è larga una formante, spesso più del doppio, e i soprani accordano la prima risonanza a f0 fra circa 500 e 1000 Hz ([Garnier et al. 2010, abstract](https://hal.archives-ouvertes.fr/hal-00480078/file/GARNIER-JASA-2010.pdf)): la parziale più forte è la voce, non un difetto. Lì la confidenza deve scendere e la protezione passare a un inviluppo cepstrale che tocca le armoniche, il true envelope con lifter di Hamming scelto da Röbel e Rodet ([Röbel e Rodet 2005, abstract](https://dafx.de/paper-archive/details/EDSTSaO17Gd_0LV03iwDfw)), con un taglio del lifter attorno a fs/(2·f0), cioè 109 coefficienti a 48 kHz per una voce a 220 Hz e 55 a 440 (calcolo nostro). La seconda eccezione è il singer's formant, un picco largo e stabile vicino a 3 kHz prodotto dall'addensarsi di F3, F4 e F5 nelle voci classiche ([Sundberg 2001, abstract](https://read.qxmd.com/read/11411472/level-and-center-frequency-of-the-singer-s-formant)): quando la voce è riconosciuta, un picco largo alcune centinaia di hertz fra 2,2 e 3,4 kHz, la regione misurata su tenori e baritoni ([spettro medio a lungo termine, abstract](https://synapse.koreamed.org/articles/1158251)), merita un tetto di riduzione, mentre una risonanza stretta e fissa resta riducibile.

Il complemento della protezione è la conferma: un picco che resta alla stessa frequenza per due o tre secondi di programma, mentre le formanti si spostano, è una risonanza fissa, e può abbassare la soglia e far ritirare la maschera. Su sei voci reali con una risonanza aggiunta di +10 dB a Q 12 il taglio ai default passa così da −0,46 a −1,36 dB, al prezzo di una banda peggiore sulle voci pulite che va da −0,82 a −1,19 dB (misura interna): la conferma va quindi tarata insieme alla maschera, non dopo. Gli effetti della sola protezione sono incoraggianti ma piccoli: la banda ERB peggiore di una voce sintetica passa da −0,57 a −0,36 dB, la regione di F1 di voci reali da −0,65 a −0,50 dB, e il taglio sulle risonanze aggiunte non cambia. Le stesse prove hanno corretto un'attribuzione: la banda peggiore della v0.1 su VocalSet, −1,4 dB, non era una formante ma un picco stabile a 7,9 kHz di quella registrazione.

### Una risonanza coperta non va tagliata

Il secondo peso risponde a una domanda diversa: questa risonanza si sente? La riduzione del rumore ci lavora da decenni. Tsoukalas e colleghi sopprimono solo la parte del rumore che supera la soglia di mascheramento, con guadagni di intelligibilità fino al 40 % quando i parametri sono noti con precisione ([Tsoukalas et al. 1997, abstract](https://doi.org/10.1109/89.641296)), e Virag regola la sottrazione sulla stessa soglia ([Virag 1999, abstract](https://infoscience.epfl.ch/record/86677)). Per SPECTRAIR l'eccesso risonante prende il posto del rumore e **il segnale privato dell'eccesso prende il posto della maschera**. Escludere la risonanza dalla propria maschera è indispensabile: con gli indici del modello 1 di MPEG un tono starebbe sempre 6–13 dB sopra la soglia che lui stesso genera, qualunque sia lo sfondo ([toolame, modello 1](https://sources.debian.org/src/toolame/02l-3/psycho_1.c)).

```
z = 7·asinh(f / 650)                      # griglia da 0.5 Bark: 57 bande fra 20 Hz e 20 kHz
I[k]                                      # potenza calibrata: seno a fondo scala = 96 dB SPL
B(b) = Σ_{k∈b} I[k]·10^(−s[k]/10)         # segnale senza eccesso; s[k] = eccesso rilevato, dB
R(b) = Σ_{k∈b} I[k] − B(b)                # eccesso risonante
S(b←j) = −27·(z_j − z_b)                          per b < j     [dB]
       = −(24 + 230/f_j − 0.2·L_j)·(z_b − z_j)    per b > j     L_j = 10·log10 B(j)
M(b) = Σ_j B(j)·10^(S(b←j)/10) / norma(b)         # norma = stessa somma su uno spettro piatto a 60 dB SPL
O(b) = t·max(15.5 + z, 24.5) + (1 − t)·5.5        # t = tonalità della maschera, 0…1
T(b) = max( 10^(ATH(f)/10), M(b)·10^(−O(b)/10) )
ATH(f) = 3.64·f^−0.8 − 6.5·e^(−0.6(f−3.3)²) + 0.001·f⁴      # f in kHz
peso(b) = smoothstep( 10·log10(R/T); −3, +3 )     # 0 = coperta, 1 = udibile
```

Le pendenze e la scala vengono dal modello d'orecchio di PEAQ ([GstPEAQ](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c)), gli offset dal modello 2 di MPEG ([toolame, modello 2](https://sources.debian.org/src/toolame/02l-3/psycho_2.c)), la soglia in quiete da Terhardt ([Bosi e Goldberg, citati su auditory.org](https://auditory.org/mhonarc/2014/msg00216.html)). L'offset di 5,5 dB per le maschere rumorose è coerente con ECMA-418-1, secondo cui un tono diventa appena udibile circa 4 dB sotto il rumore della sua banda critica ([ECMA-418-1](https://ecma-international.org/wp-content/uploads/ECMA-418-1_3rd_edition_december_2024.pdf)). Fra le scelte aperte, due vanno risolte verso la prudenza. La somma delle maschere resta una somma di potenze, perché l'esponente 0,4 di PEAQ alza di altri 4,5 dB la soglia combinata di due maschere uguali e quindi taglia meno. Il livello d'ascolto, che un plugin non conosce, va assunto alto: la convenzione ISO vale 96 dB SPL per un seno a fondo scala ([toolame, ATH](https://sources.debian.org/src/toolame/02l-3/ath.c)), il default di PEAQ 92, e un livello sottostimato farebbe ignorare risonanze che si sentono. Il mascheramento in avanti si approssima come in PEAQ, filtrando ogni banda della maschera con τ = 8 ms + 22 ms·(100 Hz/f) e tenendo il massimo fra valore filtrato e istantaneo: è un credito breve e prudente, utile soprattutto sugli squilli di batteria.

Applicata a casi semplici, la ricetta si rivela conservativa. Nel rumore rosa giudica udibile una risonanza già sopra **1–2,3 dB per Q fra 3 e 15** e sopra 2–3,6 dB per Q 30, mentre un picco a Q 60 deve arrivare a 3–5,6 dB; in un tono con fondamentale a 200 Hz una parziale sollevata di 6 dB è coperta solo se sta 38–48 dB sotto le altre (simulazione nostra). La soglia di eccesso del rilevatore ai default è già più alta, 5,25 dB, quindi il peso non cambia il carattere del soppressore: gli impedisce di muoversi su ciò che è sepolto. Restano tre limiti. Il modello vede solo la traccia su cui è inserito, e una risonanza coperta può emergere dopo un compressore o un EQ a valle, per cui la funzione deve restare un controllo da 0 a 1. Sopra circa 17,5 kHz la formula di Terhardt dichiara inudibile anche un seno a fondo scala, una proprietà della formula e non dell'udito. Infine **nessuna fonte trovata documenta un soppressore di risonanze che usi questa verifica**, quindi il beneficio percettivo va dimostrato con un ABX a parità di taglio medio. Il costo non è un ostacolo: 57 bande richiedono circa 3300 moltiplicazioni per frame, e la stessa ricetta si applica alla finestra lunga, la sola che risolva mezzo Bark sotto i 300 Hz con margine.

## Il rumore musicale ha un numero, e l'attack è il primo sospetto

### Due misure, perché il programma non è rumore

Il rumore musicale nasce da picchi di guadagno isolati, brevi e stretti, e la statistica che li vede è la kurtosis dei valori di potenza. La misura classica confronta la kurtosis del rumore dopo e prima del trattamento, con momenti grezzi e non centrali.

```
x    = |X[k,l]|² / media_l |X[k,l]|²       # ogni bin diviso per la propria media a lungo termine
kurt = E[x⁴] / E[x²]²                      # stima diretta, momenti grezzi: il rumore gaussiano vale 6
g = ln E[x] − E[ln x];   a = ( 3 − g + √((g − 3)² + 24g) ) / (12g)
kurt_γ = (a + 2)(a + 3) / (a(a + 1))       # stima a forma gamma: 6.05 sul rumore gaussiano
ΔΨ   = ln( kurt_uscita / kurt_ingresso )   # 0 = nessun rumore musicale aggiunto
voto ≈ 2.235 · ΔΨ                          # 0 = naturale … 4 = dannoso
```

La regressione viene da nove ascoltatori, con correlazione 0,84 ([Uemura et al. 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf)); invertendola, ΔΨ = 0,45 vale un punto della scala e 0,2 meno di mezzo punto, che diventa il **limite di partenza ai default**. Nel 2012 lo stesso gruppo ha confermato l'ordinamento con altri undici ascoltatori ([Kanehara et al. 2012](https://naist.repo.nii.ac.jp/record/4898/files/APSIPA2012_171.pdf)). Tre avvertenze separano una misura utile da una ingannevole. La prima è il segno: la sottrazione spettrale alza la kurtosis, un soppressore di risonanze la abbassa, e un taglio di 1 dB sul 5 % dei bin più forti del rumore bianco dà già ΔΨ = −0,34; i voti pubblicati coprono solo il lato positivo, quindi sul lato negativo il numero ordina le impostazioni ma non le promuove. La seconda è lo stimatore: i momenti diretti quasi non vedono un floor (44,3 senza, 44,0 con −14 dB, per una sottrazione b = 2), mentre la stima a forma gamma dello stesso articolo reagisce ai buchi, per cui servono entrambi e mai mescolati nello stesso rapporto. La terza è il rumore della statistica, di ottavo ordine in ampiezza: serve circa un minuto di segnale. L'autotest è semplice, perché il rumore bianco deve dare 6,0 e una sottrazione di potenza b senza floor deve dare un rapporto pari a e^b (verificato: 2,716 per b = 1).

Per ottenere la condizione di solo rumore in un processore che reagisce al programma, il rumore entra dall'ingresso principale e il programma dal sidechain: i guadagni vengono dalla musica, la misura dal rumore. Esch e Vary usano la stessa separazione, applicando al rumore i guadagni calcolati sulla miscela ([Esch e Vary 2009](https://www.iks.rwth-aachen.de/fileadmin/publications/esch09.pdf)). Sul programma intero serve invece la variante di Torcoli, che toglie dal conto i bin vuoti: spettrogramma in dB con pesatura A, floor 20 dB sotto il livello complessivo, tre bande (50–750 Hz, 0,75–6 kHz, 6–16 kHz), kurtosis a momenti centrali lungo la frequenza, valore assoluto del log-rapporto per frame limitato a 0,5, scelta della banda peggiore e media pesata con l'energia. A 48 kHz usa una finestra seno da 1024 campioni, overlap del 50 % e DFT da 2048. Ha raggiunto **r = 0,95** su un test di codifica audio e 0,71 su uno di separazione, dove le kurtosis semplici non correlavano ([Torcoli 2019](https://ar5iv.labs.arxiv.org/html/2105.13079)). Poiché reagisce a qualunque cambiamento di forma spettrale, anche innocuo, il risultato va confrontato con un controllo: lo stesso file filtrato da un EQ statico pari alla media nel tempo della curva applicata. Il confronto fra due impostazioni ha senso solo a parità di taglio medio, altrimenti vince quella che lavora meno. Nessuna di queste misure è stata validata su soppressori di risonanze o EQ dinamici.

### Lo smoother insegue picchi che durano un frame

Tre fonti indipendenti collocano fra **45 e 75 ms** il confine fra rumore musicale e componenti reali. Lo smoothing cepstrale di Breithaupt usa β = 0,7–0,8 su un passo di 16 ms, cioè 45–72 ms ([Breithaupt et al. 2007](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)); la regola decision-directed con α = 0,98, spiegata da Cappé, equivale nel rumore a circa 61 ms con lo stesso passo ([Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)); Goh e colleghi cercano creste di sette frame da 8 ms, 56 ms, perché quelle del rumore musicale sono più corte ([Goh et al. 1998](https://phyweb.physics.nus.edu.sg/~phytanb/postprocessing.pdf)). Le conversioni in millisecondi sono nostre. L'attack di SPECTRAIR vale 8 ms a 1 kHz: in Balanced un picco casuale viene inseguito per il **74 % in un solo hop**, per il 93 % sopra i 7,2 kHz, e poi trattenuto dal release di 120 ms. Gli altri freni oggi non lavorano. Il limite di 400 dB/s interviene solo su salti oltre 5,8 dB, mentre i tagli tipici stanno fra 0,5 e 1,5 dB, e sotto circa 1,2 kHz lo smoothing in frequenza è al suo minimo di 0,8 bin, più stretto del lobo della finestra, quindi non può mediare un picco isolato con vicini indipendenti.

La cura è rallentare solo dove l'evidenza è debole, il principio che Cappé individua come ragione del successo della regola decision-directed: lisciare le variabili vicine alla soglia, lasciar passare quelle forti.

```
e = eccesso − soglia  [dB]
τ_attack(e) = 60 ms · (8/60)^clamp(e/6, 0, 1)      # 60 ms alla soglia, 22 a +3 dB, 8 da +6 dB
```

Una versione più economica ammette l'attack rapido solo se l'eccesso c'era già in un frame precedente, come fa Audacity, che chiede due finestre su cinque sopra la soglia ([Audacity](https://doxy.audacityteam.org/_noise_reduction_base_8cpp_source.html)). Le altre leve vengono dopo, in quest'ordine, ognuna ripetuta in ogni modalità di qualità.

| Leva | Oggi | Riferimento | Valori da provare |
|---|---|---|---|
| Attack con evidenza debole | 8 ms | 45–75 ms (convertiti, vedi sopra); Audacity fa scendere il guadagno in 100 ms | 8, 20, 40, 60, 90 ms |
| Limite di velocità del taglio | 400 dB/s | 57 dB/s in discesa e 258 in risalita (Audacity a 6 dB, calcolo nostro) | 50, 100, 200, 400 dB/s |
| Smoothing in frequenza con evidenza debole | 0,25 ERB, σ ≥ 0,8 bin | 280 Hz in Audacity, fino a 656 Hz in Esch e Vary | 0,25, 0,5, 1 ERB; σ ≥ 0,8, 1,5, 2,5 bin |
| Taglio massimo sui bin rumorosi | 12 dB (Max Cut) | 15 dB in Esch e Vary, 6 dB in Audacity | 3, 6, 12 dB |
| Release | 120 ms | oeksound consiglia di allungarlo contro la distorsione di fase dei tagli profondi ([soothe2](https://oeksound.com/manuals/soothe2/)) | 60, 120, 240 ms |

Se non basta, il passo successivo è lo smoothing cepstrale del log-guadagno, applicato alla sola evidenza istantanea perché le risonanze persistenti conservino la loro velocità. Per una costante di 45 ms β vale 0,79 con un hop di 10,7 ms, 0,89 a 5,3 e 0,97 a 1,33, e le quefrency sotto 0,5 ms restano libere; costa una coppia di FFT in più per frame e canale. Il brevetto più vicino non lo blocca: US8271271B2 risulta decaduto nel 2016 per mancato pagamento, la controparte europea non è in vigore, e le rivendicazioni coprono solo la compensazione del bias ([US8271271B2](https://patents.google.com/patent/US8271271B2/en); [EP2151820B1](https://patents.google.com/patent/EP2151820B1/en)). Anche i due brevetti Ericsson su media adattiva del guadagno e convoluzione lineare risultano scaduti nel 2018 ([US6459914B1](https://patents.google.com/patent/US6459914B1/en); [US6175602B1](https://patents.google.com/patent/US6175602B1/en)). Prima di toccare qualunque valore conviene però misurare: con tagli così piccoli il motore potrebbe già passare, e allora lo smoother va lasciato com'è.

## Aggiungere armoniche senza sporcare, e senza calpestare rivendicazioni

### L'aliasing si giudica contro la maschera, non contro lo zero

Il rapporto segnale/rumore non correla con l'aliasing percepito, perché conta quanto l'alias dista dalle armoniche che possono coprirlo. L'A-weighted noise-to-mask ratio risolve il problema, e **sotto −10 dB l'aliasing è considerato inudibile** ([Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)). La procedura parte da un secondo di uscita a regime con un seno in ingresso: finestra di Chebyshev da 120 dB, lettura di ampiezza e fase a ogni multiplo di f0 sotto Nyquist, risintesi additiva della serie ideale, residuo per differenza. Il modello di mascheramento è quello usato dallo stesso gruppo nel 2012 ([Välimäki, Pekonen e Nam 2012](https://mac.kaist.ac.kr/pubs/ValimakiPeknenNam-jasa2012.pdf)).

```
S(L, Δz) = L + ( −27 + 0.37·max(L − 40, 0)·u(Δz) )·|Δz|   [dB]      # u = 1 per Δz ≥ 0, altrimenti 0
maschera(b) = max( ATH(f), livello diffuso del segnale ideale − 10 dB )   # seno a fondo scala = 96 dB SPL
ANMR = 10·log10( Σ_b residuo_A(b) / Σ_b maschera_A(b) )                   # FFT Hann da 1024 punti, pesatura A
```

L'harness si tara riproducendo la curva senza oversampling di Kahles, un hard clip a 0,1 a 44,1 kHz che sale da circa −40 dB a 27,5 Hz a +25–30 dB vicino ai 4 kHz (valori letti dalla figura). La soglia nasce da ascolti su denti di sega ([Lehtonen et al. 2012, abstract](https://doi.org/10.1121/1.4748964)), quindi su musica è un filtro di selezione e non un limite di udibilità dimostrato. Gli stessi autori ritengono che 2× o 4× possano bastare per non linearità miti. Da noi 2× non è bastato: toni forti fra 5 e 15 kHz producevano alias fra −50 e −60 dB in piena banda udibile (misura interna), perciò la v2 deve lavorare a **4× con antiderivative antialiasing del primo ordine**, che a 192 kHz perde solo 0,5 dB a 20 kHz (calcolo nostro).

Rnonlin risponde a un'altra domanda, quanto il risultato suoni distorto. È la media, pesata per livello, della massima correlazione incrociata fra le uscite di 40 filtri gammatone larghi 1 ERB, da 50 Hz a 19,7 kHz, su frame da 30 ms e con una ricerca del ritardo di ±10 ms; vale 1 se i segnali sono identici. Le costanti disponibili vengono da una tesi di Aalborg che lo ha reimplementato: peso pieno entro 40 dB dalla banda più forte, nullo oltre 80, e soglie di udibilità fra 0,958 e 0,999 a seconda della distorsione ([de Santis e Henin 2007](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)). In quella replica, nove ascoltatori e un solo brano, la correlazione con i giudizi è 0,95, contro −0,48 della THD, ma uno studio successivo su più altoparlanti e segnali l'ha trovata **scarsa** e ha dovuto aggiungere una normalizzazione ([Olsen et al. 2016, abstract](https://orbit.dtu.dk/en/publications/modelling-the-perceptual-components-of-loudspeaker-distortion/)). Per SPECTRAIR ha senso solo in forma relativa: lo stesso generatore in tempo reale contro la sua versione sovracampionata 64–100 volte, con un valore sotto 0,996 come segnale d'allarme per analogia con le soglie del clipping. Contro il segnale dry misurerebbe le armoniche volute. La metrica Gm di Geddes e Lee va invece esclusa dai report: la formula riportata nella tesi e il suo esempio non concordano, 2,17 contro 1,5 per T(x) = x + x³ (calcolo nostro), quindi può solo ordinare le curve di Timbre fra loro.

L'intermodulazione fra acuti, il meccanismo più plausibile dell'asprezza di un exciter, si misura con due toni uguali e tre prodotti: `d2 = A(f2−f1)/(A1+A2)` e `d3 = (A(2f1−f2) + A(2f2−f1))/(A1+A2)`, secondo la convenzione DFD, mentre CCIF legge 6,02 dB in più ([Audio Precision](https://www.audioprecision.com/news/more-about-imd); [REW](https://www.roomeqwizard.com/help/help/html/spectrum.html)). La coppia 11 + 12 kHz contiene però una trappola. A 48 kHz, 3·f2 si ripiega esattamente su f2 e 2·f2 + f1 cade sui 13 kHz del prodotto legittimo, perché 12 kHz è un quarto della frequenza di campionamento: l'aliasing diventa indistinguibile dall'intermodulazione. **La prova va fatta a 44,1 kHz**, dove gli alias stanno a 100 Hz dai prodotti, oppure con toni scordati come 11017 e 12013 Hz e finestre di almeno un secondo (calcolo nostro). Livello, drive e mix vanno sempre dichiarati, e prodotti legittimi e alias riportati separati.

### Il taglio di un codec si riconosce da tre prove

Ricostruire la banda mancante richiede prima di sapere che manca. I valori di taglio sono pubblici, perché stanno nel codice degli encoder.

| Encoder, stereo | 96 kb/s | 128 | 160 | 192 | 256 | 320 | Bitrate variabile |
|---|---|---|---|---|---|---|---|
| MP3, [LAME](https://android.googlesource.com/platform/external/lame/+/refs/heads/master/libmp3lame/lame.c) (codice del 2010) | 15,1 kHz | 17,0 | 17,5 | 18,6 | 19,7 | 20,5 | V0 19,5; V2 18,5; V5 16,5 |
| AAC-LC, [FDK](https://android.googlesource.com/platform/external/aac/+/master/libAACenc/src/bandwidth.cpp) | 14,3 kHz | 15,5 | 16,1 | 17,0 | 17,0 | 17,0 | da VBR 1 a 5: 13,0; 13,0; 15,75; 16,5; 19,3 |
| AAC, [FFmpeg](https://raw.githubusercontent.com/FFmpeg/FFmpeg/master/libavcodec/psymodel.h) (a 44,1 kHz) | 15,0 kHz | 16,0 | 17,0 | 18,0 | 20,0 | 22,0 | nessun taglio |
| Opus, [RFC 6716](https://datatracker.ietf.org/doc/html/rfc6716) | bande da 4, 6, 8, 12 e 20 kHz, mai oltre 20 | | | | | | |

Questi valori rafforzano una diagnosi, non la sostituiscono: Koops e colleghi mostrano che il taglio da solo non è né necessario né sufficiente per riconoscere un codec, e che l'FDK-AAC lascia passare transienti sopra il proprio taglio ([Koops et al. 2024](https://zenodo.org/record/14877453/files/000088.pdf)). Servono quindi tre prove insieme: **ripidità**, una caduta di almeno 25 dB in poche centinaia di hertz; **vuoto**, tutta la banda superiore al livello del fondo; **persistenza**, misurata sui soli frame forti, con almeno 3 s di programma e 1,5 s di conferma. Sono soglie nostre, perché la ricerca non ha trovato un criterio numerico pubblicato. Una registrazione scura per natura perde pochi decibel su quella distanza e deve restare intatta. Lo schema del rilevatore di banda di libopus, energia per banda, gate rispetto al picco e isteresi, è un modello collaudato e con licenza BSD ([libopus](https://raw.githubusercontent.com/xiph/opus/main/src/analysis.c)); l'utente deve poter vedere la frequenza trovata e correggerla, come nel comando Learn di iZotope ([RX 8, Spectral Recovery](https://s3.amazonaws.com/izotopedownloads/docs/rx8/en/spectral-recovery/index.html)).

Il contenuto nuovo si genera nel dominio del tempo. L'ottava sotto il taglio passa in un raddrizzatore o in una caratteristica pari, che porta un seno da f a 2f; un passa-alto del quarto ordine a f_c e un tetto a 20 kHz isolano le armoniche. È la strada pubblicata da Larsen, Aarts e Danessis per aggiungere un'ottava alla musica compressa ([Larsen et al. 2002, abstract](https://www.aes.org/e-lib/browse.cfm?elib=11432)), e la raddrizzazione della banda base era già il metodo tradizionale nel parlato del 1979 ([Makhoul e Berouti 1979, abstract](https://doi.org/10.1109/ICASSP.1979.1170672)). Il livello prosegue la pendenza misurata, con un margine di sicurezza.

```
L(f) ≈ L_c + s·log2(f/f_c)                 # retta ai minimi quadrati su [f_c/2, f_c − 500 Hz], s in dB/ottava
obiettivo(f) = L_c + (s − 6)·log2(f/f_c)   # per f_c < f < min(2·f_c, 20 kHz)
guadagno = Quantità · √( rapporto obiettivo/sorgente · P_sorgente / P_generata )   # medie da 5 ms
```

Una caratteristica quadratica cresce con il quadrato dell'ingresso, quindi la sorgente va normalizzata prima del generatore; il raddrizzatore, omogeneo, non ne ha bisogno. L'inseguimento a 5 ms fa passare i transienti. I limiti sono chiari: fra 15 e 20 kHz manca meno di un'ottava ed è il caso sicuro, mentre la banda telefonica (3,4 kHz) e le registrazioni acustiche (circa 2,5 kHz) chiedono contenuto che nessuna pendenza può indovinare. Il comando deve dire «rigenera», non «ripristina». La verifica usa master lossless codificati e decodificati, con la distanza log-spettrale limitata alla banda nuova e normalizzata in energia, perché la scala falsa il confronto ([AudioSR](https://github.com/haoheliu/versatile_audio_super_resolution)), più un controllo negativo di registrazioni scure senza codec.

### Fra i brevetti la strada più sgombra è un generatore solo

Le idee di base risultano scadute; molte combinazioni recenti no. La tabella riassume le rivendicazioni indipendenti lette in forma condensata sulle pagine di Google Patents, che dichiara presunti sia gli stati sia le scadenze.

| Famiglia e stato indicato | Che cosa chiedono le rivendicazioni lette | Regola per SPECTRAIR |
|---|---|---|
| SBR di base: [US6680972B1](https://patents.google.com/patent/US6680972B1/en) scaduto nel 2018, [US7328162B2](https://patents.google.com/patent/US7328162B2/en) nel 2020, noise floor [US6708145B1](https://patents.google.com/patent/US6708145B1/en) nel 2020 | Copia della banda bassa con correzione dell'inviluppo, anche alla cieca | Risulta scaduta negli Stati Uniti; da sola non serve |
| Exciter Aphex [US4150253A](https://patents.google.com/patent/US4150253A/en) scaduto; Sony 2006 [US8295507B2](https://patents.google.com/patent/US8295507B2/en) decaduto | Passa-alto, generatore di armoniche, somma; copia scalata delle sottobande sotto il taglio | Non risultano più in vigore: sono la base del generatore |
| Dolby: [US9236061B2](https://patents.google.com/patent/US9236061B2/en) attivo fino al 2033, con almeno nove brevetti collegati indicati come attivi; [US12266374B2](https://patents.google.com/patent/US12266374B2/en) fino al 2031 (rivendicazioni non leggibili) | Finestra, trasformata di ordine dipendente dal fattore T, **fase alterata da T**, risintesi; nessun decoder richiesto | Mai moltiplicare le fasi dei bin per 2, 3 o 4 |
| Fraunhofer: [US8996362B2](https://patents.google.com/patent/US8996362B2/en) fino al 2030, [US9697838B2](https://patents.google.com/patent/US9697838B2/en) fino al 2033 | Dilatazione nel tempo per 2 e per 3 più decimazione; phase vocoder per una zona e copia per l'altra | Niente time-stretch più ricampionamento, niente phase vocoder |
| Fraunhofer, reissue: [USRE50676E1](https://patents.google.com/patent/USRE50676E1/en), [USRE50710E1](https://patents.google.com/patent/USRE50710E1/en) e altri cinque non letti, fino al 2030 | Scelta, guidata da un segnale di controllo, fra **almeno due di quattro algoritmi**, compresi copia SBR e distorsione non lineare | Un solo generatore, nessuna commutazione fra metodi |
| Harman: [EP3092640B1](https://patents.google.com/patent/EP3092640B1/en) fino a gennaio 2035, [US10192564B2](https://patents.google.com/patent/US10192564B2/en) fino ad aprile 2035 | Brick wall costante all'inizio del segnale, indicazione di trattamento **proporzionale a quella frequenza**, trattamento delle parti perse a quel livello | La quantità la decide l'utente e non dipende dal taglio rilevato |
| Harman 2016: [US10741196B2](https://patents.google.com/patent/US10741196B2/en) fino al 2036 | Riconoscere materiale SBR dalla varianza spettrale sopra e sotto una soglia | Non aggiungere un riconoscitore di SBR |
| Sony 2012: [US10134418B2](https://patents.google.com/patent/US10134418B2/en) fino al 2034, [US10381019B2](https://patents.google.com/patent/US10381019B2/en) fino al 2033 | Stimare le sottobande alte da quelle basse, confrontarle con le misurate e **usare la maggiore** | Mai il massimo fra misurato e stimato; contenuto nuovo solo sopra il taglio |

La lettura delle rivendicazioni ha cambiato una raccomandazione. Una miscela di generatore non lineare e copia spettrale, dosata con la tonalità della sorgente, sembrava la soluzione più versatile, ma si avvicina ai reissue di Fraunhofer, che elencano proprio quei due metodi fra i quattro. Le differenze esistono, perché quelle rivendicazioni parlano di algoritmi nel dominio spettrale, di un segnale di controllo e di un parametro SBR; difenderle è lavoro per un consulente, non una scelta da fare in codice. Un generatore unico, nel tempo, con quantità decisa dall'utente costa meno, si prova meglio e poggia sull'arte nota più antica. Un'arte nota vecchia, va ricordato, non protegge da un brevetto recente su una combinazione specifica.

## A latenza zero il lookahead sparisce, in uscita diventa indispensabile

### Dodici campane seguono la curva entro un quarto di decibel

soothe3 dichiara 0 campioni a 44,1 e 48 kHz nella modalità a bassa latenza, al prezzo del lookahead e con fase minima obbligata ([manuale soothe3](https://oeksound.com/manuals/soothe3)), e Waves offre una variante live senza latenza ([Waves](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression)); nessuno dei due spiega come. La strada con fondamenti pubblicati è un banco di EQ dinamici in cascata, guidato dall'analisi STFT che corre in parallelo. Il mattone giusto è il filtro a variabili di stato con integrazione trapezoidale: Zavalishin mostra che nel sistema continuo la modulazione del cutoff equivale a deformare l'asse del tempo e non rompe la stabilità ([Zavalishin 2020](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf)), e Wishnick la dimostra anche per il filtro discreto, per qualunque variazione limitata di cutoff e smorzamento positivi ([Wishnick 2014](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf)). Le formule seguenti coincidono con i prototipi RBJ ([W3C, Audio EQ Cookbook](https://www.w3.org/TR/audio-eq-cookbook/)) entro 1e-12 dB (verifica nostra).

```
A = 10^(G_dB/40)
campana:     g = tan(π·fc/fs);        k = 1/(Q·A);   m0 = 1;    m1 = k·(A² − 1);     m2 = 0
low shelf:   g = tan(π·fc/fs)/√A;     k = 1/Q;       m0 = 1;    m1 = k·(A − 1);      m2 = A² − 1
high shelf:  g = tan(π·fc/fs)·√A;     k = 1/Q;       m0 = A²;   m1 = k·(1 − A)·A;    m2 = 1 − A²

a1 = 1/(1 + g·(g + k));   a2 = g·a1;   a3 = g·a2
per campione:  v3 = x − s2;   v1 = a1·s1 + a2·v3;   v2 = s2 + a2·s1 + a3·v3
               s1 = 2·v1 − s1;   s2 = 2·v2 − s2;    y = m0·x + m1·v1 + m2·v2
```

Stabile non significa silenzioso. Nel test MUSHRA di Wishnick un salto di guadagno da −4 a +4 dB su una campana ha preso 43 punti con il filtro a variabili di stato contro i 95 della forma diretta trasposta, e la qualità seguiva l'energia delle bande laterali. **Il guadagno di ogni banda va quindi interpolato campione per campione**, in dB, con uno smoothing effettivo di 2–10 ms: il riferimento senza artefatti di quel test usava una finestra di 10 ms. Frequenza e Q si muovono in scala logaritmica e più lentamente. Il costo è di circa quattro moltiplicazioni e sei somme per banda e campione, 12 milioni di moltiplicazioni al secondo per 16 bande stereo a 96 kHz, più una tangente per aggiornamento; gli stati restano in double, perché a 30 Hz e 192 kHz g vale 4,9e-4.

Assegnare le bande è un problema di approssimazione. Si parte dalla curva di riduzione già calcolata, si prende il minimo più profondo, se ne ricava il Q dalla larghezza a metà profondità, `1/Q = 2·sinh( (ln 2/2)·BW·ω0/sin ω0 )` con BW in ottave e ω0 = 2π·fc/fs, che per una campana RBJ non dipende dal guadagno, e si sottrae la campana dal residuo in dB, dove le cascate si sommano esattamente. Su curve sintetiche con 12 risonanze sparse fra 100 Hz e 12 kHz **dodici campane lasciano un errore di 0,24 dB RMS**; otto bastano fino a otto risonanze, sedici non migliorano in modo sensibile (simulazione nostra). La continuità segue le regole di inseguimento dei picchi di Smith: ogni banda prende il candidato più vicino entro 1/12–1/6 d'ottava, un'isteresi evita accensioni e spegnimenti, chi resta senza candidato congela la frequenza e rilascia verso 0 dB prima di tornare libero ([Smith, SASP](https://ccrma.stanford.edu/~jos/sasp/Peak_Matching_Step_5.html)).

Il limite è il tempo. Senza lookahead il guadagno arriva da un frame centrato N/2 campioni prima, più l'attesa del frame successivo: con 1024 punti e hop 256 sono 10,7–16 ms a 48 kHz, con 2048 e 512 21–32 ms (calcolo nostro). I primi millisecondi di un transiente passano intatti, e la modalità va presentata come live. Il generatore armonico può restare acceso: restituisce solo armoniche nuove, senza copia della banda d'ingresso, quindi il ritardo di circa 1 ms dei suoi filtri non crea un comb filter con il segnale diretto (inferenza nostra, da verificare con una somma mono). Lo stesso banco è anche l'unica via a tagli più stretti di tre bin nel basso, in ogni modalità. Sul piano dei brevetti la domanda statunitense di oeksound ancora pendente rivendica la convoluzione con una risposta ottenuta da smoothing, pesatura, detrending e inversione dello spettro ([US20260057866A1](https://patents.google.com/patent/US20260057866A1/en)); un banco parametrico progettato con le formule RBJ non percorre quei passi, ma il punto resta nella lista per il consulente.

### La loudness usa le costanti dello standard a ogni frequenza

Il Gain Match attuale confronta l'energia, che dà al basso più peso di quanto gliene dia la pesatura K. BS.1770-5 definisce la pesatura K solo a 48 kHz e chiede alle altre frequenze la stessa risposta ([ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)). I parametri di libebur128, leggibili nel codice di FFmpeg ([FFmpeg ebur128](https://www.ffmpeg.org/doxygen/trunk/ebur128_8c_source.html)), riproducono la tabella dello standard entro 1e-15 e danno i coefficienti ovunque; con la normalizzazione del secondo stadio, che è nostra, lo scarto rispetto a 48 kHz scende da 0,04 a 0,008 dB.

```
stadio 1:  K = tan(π·1681.974450955533/fs);  Q = 0.7071752369554196
           Vh = 10^(3.999843853973347/20);   Vb = Vh^0.4996667741545416;   d1 = 1 + K/Q + K²
           b = [ Vh + Vb·K/Q + K²,  2(K² − Vh),  Vh − Vb·K/Q + K² ]/d1;    a = [ 1,  2(K² − 1)/d1,  (1 − K/Q + K²)/d1 ]
stadio 2:  K = tan(π·38.13547087602444/fs);  Q = 0.5003270373238773;       d2 = 1 + K/Q + K²
           b = [ 1, −2, 1 ] · 1.0049949/d2;                                a = [ 1,  2(K² − 1)/d2,  (1 − K/Q + K²)/d2 ]

L = −0.691 + 10·log10( Σ_i G_i·z_i )      # z_i = media quadratica del canale filtrato; G = 1 per L e R
```

Le misure derivate sono finestre rettangolari senza altri tempi: Momentary 0,4 s, Short-term 3 s aggiornata almeno 10 volte al secondo, Integrated con blocchi da 400 ms sovrapposti al 75 % e due gate, −70 LUFS assoluto e −10 LU relativo ([EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf)). Sotto-blocchi da 100 ms bastano per tutte. Il filtro va eseguito in double, perché ad alte frequenze di campionamento i poli del secondo stadio sfiorano il cerchio unitario. Il Gain Match diventa `makeup = L_dry − L_wet` sulla stessa finestra e sul dry allineato in latenza, limitato a ±12 dB e congelato quando il dry scende sotto −70 LUFS, così le pause non vengono gonfiate.

### Nel limitatore true-peak l'errore nasce nel rilevatore

R 128 fissa per la produzione un massimo di **−1 dBTP** ([EBU R 128](https://tech.ebu.ch/docs/r/r128.pdf)), che diventa il soffitto di default. La struttura è quella descritta da Signalsmith: guadagno richiesto campione per campione, minimo mobile, release esponenziale, media mobile non più lunga del minimo, audio ritardato di altrettanto ([Signalsmith Audio](https://signalsmith-audio.co.uk/writing/2022/limiter/)).

```
tp[n]   = max( |x|, |x interpolato 8×| )                       # nei due intervalli accanto al campione n
req[n]  = min( 1, soffitto/tp[n] )
g1      = minimo mobile di req su L campioni
g2      = g1 se g1 < g2, altrimenti g2 + (1 − e^(−1/(τ·fs)))·(g1 − g2)
g3      = due medie mobili di L/2 campioni ciascuna            # lunghezza totale ≤ L
y[n]    = x[n − (L − 1) − D]·g3[n]                             # D = ritardo dell'interpolatore
L = 2 ms (fra 1 e 5),   τ = 100 ms (fra 50 e 200),   soffitto = −1 dBTP − 0.1 dB di margine
```

L'intuizione comune è che un lookahead più lungo renda il limitatore più preciso. Una simulazione su quattro segnali sintetici dice altro: con L da 1 a 5 ms lo sforamento non cambia, mentre cambia con l'interpolatore. Il FIR 4× d'esempio dello standard, piatto solo fino a 20 kHz, lascia passare **0,16–0,20 dB** su materiale con energia fino a circa 20 kHz; uno 8× da 32 coefficienti per fase, un sinc con finestra di Kaiser β = 8 e 16 campioni di ritardo, scende a 0,04–0,08. Su rumore saturato con energia fino a Nyquist lo sforamento resta oltre 1 dB con ogni rilevatore provato, contro i 7 dB di un rilevatore a campioni. I produttori arrivano alla stessa conclusione da un'altra strada: iZotope descrive l'oversampling del solo rilevatore e un secondo stadio che riesamina l'uscita ([iZotope](https://www.izotope.com/en/learn/true-peak-limiter)), e FabFilter promette 0,1 dB con 4× e almeno 0,1 ms di lookahead, con circa 5 ms di latenza aggiuntiva ([FabFilter Pro-L 2](https://www.fabfilter.com/help/pro-l/using/truepeaklimiting)). La sottostima teorica del misuratore è `20·log10(cos(π·f/(n·fs)))`: 0,69 dB nel caso peggiore a 4×, 0,17 a 8× ([ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)). A latenza zero nulla di tutto questo è possibile: resta un soft clip sovracampionato a fase minima, dichiarato per quello che è.

### Le scelte e le prove che le confermano

| Voce | Scelta | Valori di partenza | Prova di accettazione (soglie nostre) | Solidità |
|---|---|---|---|---|
| Basso | STFT di sola analisi, proiezione pesata con l'energia, presenza istantanea come gate | 8192 punti Hann, ogni 512 campioni, dissolvenza 500–900 Hz | Rimbombo di +9 dB a 220 Hz su basso a 55 Hz: almeno 1 dB ai default, parziali vicine entro 0,3 dB, basso pulito invariato | alta |
| FFT | Decimare l'analisi lunga, profilare, poi Stockham radix-4 AVX2 + FMA con ramo SSE2 | ÷16 e 512 punti a 48 kHz | Errore sotto −120 dB contro double, rami equivalenti, CPU per modalità pubblicata prima e dopo | alta |
| Formanti | LPC su frame proprio, maschera su F1–F3 con confidenza | 1024–2048 punti, 12 poli sotto 5,5 kHz, h = max(B/2, ERB/2, f0/2) | Banda peggiore entro h dalle formanti ≤ 0,5 dB; su una risonanza fissa si perde al più il 20 % del taglio | media |
| Mascheramento | Eccesso contro la maschera del segnale senza eccesso | 0,5 Bark, 96 dB SPL, peso fra −3 e +3 dB, controllo 0–1 | Stimoli sotto soglia lasciati e sopra soglia tagliati; ABX a parità di taglio medio | bassa finché non si ascolta |
| Rumore musicale | ΔΨ sul rumore, variante di Torcoli sul programma meno il controllo statico | ΔΨ ≤ 0,2 ai default e 0,45 al massimo; scarto dal controllo ≤ 0,05 | Autotest 6,0 ed e^b; ascolto su scala 0–4 per ritarare i limiti | media |
| Smoother | Attack dipendente dall'evidenza | 60 ms alla soglia, 8 ms da +6 dB | Risonanza +12 dB Q 15 nel rosa: taglio finale entro 0,5 dB da oggi, 90 % raggiunto al più un hop dopo | media |
| Generatore | 4× con ADAA, ANMR, IMD a due toni | Seni fino a 10 kHz; 11 + 12 kHz a 44,1 kHz | ANMR ≤ −10 dB; alias e prodotti legittimi separati; Rnonlin relativo ≥ 0,996 | alta per l'aliasing, bassa per Rnonlin |
| Banda mancante | Un solo generatore pari nel tempo | 25 dB, 3 s di programma, −6 dB/ottava oltre la pendenza, tetto 20 kHz | Taglio trovato entro 500 Hz su file codificati; nessun intervento su registrazioni scure; pendenza entro ±3 dB/ottava | media |
| Latenza zero | 12 campane e 2 shelf a variabili di stato | Smoothing 2–10 ms, aggancio 1/12–1/6 d'ottava | Latenza misurata 0; errore del banco ≤ 0,5 dB RMS; nessun clic a gradini di guadagno | media |
| Loudness | BS.1770-5 con coefficienti per ogni frequenza | Sotto-blocchi da 100 ms | Segnali EBU Tech 3341 entro ±0,1 LU | alta |
| True peak | Rilevatore 8×, lookahead 2 ms | −1 dBTP con 0,1 dB di margine | Segnali EBU 15–23 entro +0,2/−0,4 dB; soffitto rispettato su materiale fino a 20 kHz | alta |

### Che cosa non è stato possibile verificare

| Voce | Che cosa manca | Conseguenza |
|---|---|---|
| Kurtosis, mascheramento e formanti nei soppressori | Nessuna validazione pubblicata su questo tipo di processore | Le soglie valgono come ordinamento finché non ci sono ascolti propri |
| Rnonlin | L'articolo del 2004 è a pagamento; le costanti vengono dalla tesi, la critica di Olsen è nota solo dall'abstract | Usarlo solo in forma relativa |
| ANMR | Il testo completo di Lehtonen et al. 2012 non è stato letto: bande critiche, dominio della pesatura A e medie sono ricostruiti | Tarare sulla figura di Kahles prima di citare valori |
| Gm | Normalizzazione originale sconosciuta | Escluderla dai report |
| LPC in banda limitata | Nessun confronto trovato fra autocorrelazione e metodo di Burg per l'accuratezza delle formanti | Verificare su vocali sintetiche con formanti note |
| True envelope | Soglia di arresto e regola esatta dell'ordine non lette; il lifter fs/(2·f0) è un nostro argomento di campionamento | Provarla su voci acute prima di adottarla |
| Modelli MPEG | Costanti lette da implementazioni aperte e brevetti, non dal testo ISO/IEC 11172-3 | Descriverli come «in stile», non come conformi |
| Brevetti | Rivendicazioni lette in forma condensata, stati presunti da Google, validazioni nazionali degli EP e ricerca di anteriorità non esaustive | Revisione professionale prima di una distribuzione commerciale |
| Banda mancante | Nessun criterio pubblicato di ripidità, nessun confronto oggettivo fra non linearità e copia, tagli dell'AAC di Apple non trovati, tabelle LAME 3.100 non controllate | Corpus proprio di file codificati |
| Zero latenza dei concorrenti | Nessuna documentazione su numero di bande o metodo | Confronti solo dall'esterno |
| Campane con guadagno lisciato | Wishnick ha provato solo salti singoli | Misurare le bande laterali con traiettorie reali |
| MSVC | Nessuna documentazione trovata sull'inserimento automatico di `vzeroupper` | Chiamarlo sempre in modo esplicito |

## Conclusione

Le otto aree esaminate hanno una risposta comune: quasi nulla di ciò che manca a SPECTRAIR sta nel modo in cui applica il guadagno, e quasi tutto sta nel modo in cui decide e in quello in cui si controlla. La sintesi a tre bin non è un difetto da correggere ma un vincolo da conoscere, e il banco di campane nato per la latenza zero si rivela anche lo strumento per superarlo nel basso, il che ne raddoppia il valore e suggerisce di progettarlo subito come componente condiviso. Allo stesso modo la prudenza sui brevetti e la buona ingegneria indicano la stessa architettura: un generatore solo, nel tempo, con la quantità in mano all'utente.

L'ordine di costruzione ne discende. Prima il banco di prova, perché attack, maschere e generatore si possono tarare solo a parità di taglio medio e contro controlli statici; poi la decimazione dell'analisi lunga, che rende più della riscrittura della FFT; poi l'attack dipendente dall'evidenza, la modifica più piccola con l'effetto atteso più grande. Il rischio residuo non è tecnico ma percettivo: maschere, pesi e soglie arrivano da codec, cancellazione del rumore e fonetica, e soltanto un ascolto in cieco a loudness allineata può dire se in un soppressore di risonanze lavorano nella direzione giusta. Se quel test smentisse il mascheramento o la protezione delle formanti, la v2 resterebbe intera, perché entrambi sono pesi che si possono riportare a zero.

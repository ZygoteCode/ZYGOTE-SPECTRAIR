# Fast detection for Zero Latency, and settings search for Learn

Research date 2026-12-21. Only the analysis path is in question: the audio passes through IIR bells and nothing is resynthesised.

**Marks.** [full] full text read (PDFs as text, web pages and patents through the fetch tool's extraction) · [abstract] · [snippet] search summary only · [patent] Google Patents page, claims read unless stated · [calc] own numerical check (numpy), not a source. JASA abstracts were read through PubMed. Patent status and expiry are Google's assumptions; nothing here is legal advice.

## 0. Bottom line

- A model of today's chain (2048-point sqrt-Hann, hop 512, 40 ms level smoothing, 8 ms gain attack) reaches half cut after 50.8 ms for a partial that rises by 12 dB. The measured value is 51 ms, so the model is usable for comparisons [calc].
- No single change is enough: window alone 44 ms, smoothing alone (10 ms) 38 ms, hop alone (128) 49 ms. Together, for the same rise: **14-18 ms above about 1 kHz**, 24-32 ms below it [calc].
- A remembered resonance can reach half cut in **1-4 ms above 1.2 kHz**, 7-10 ms at 300-600 Hz, 12-15 ms at 150 Hz [calc]. One that never moves needs no detector: a static bell has no attack.
- Objective scores do not reliably agree with listeners, so Learn should propose and the user should choose.
- The patent family closest to Learn is Fraunhofer's (section 6, row 6).

## 1. Low-delay analysis windows

- **Florencio 1991** takes delay as the centre of gravity of w². Asymmetry moves the time leakage into the past and saves up to about 25 % of the window length. Hann: delay 0.50 L; widths 1.4 / 2.0 / 3.3 / 5.6 bins at −3 / −6 / −20 / −40 dB. Parabolic exponential t(1−t)e^(−5t), t counted from the newest sample: 0.23 L; 1.4 / 2.2 / 6.2 / 21.4 bins. The price is in the skirts, not in the main lobe. — [full] [ICASSP 1991](https://www.microsoft.com/en-us/research/wp-content/uploads/2016/02/AsymWindows_icassp1991.pdf). My code reproduces these rows closely [calc].
- **Mauler & Martin 2007** pair a long analysis window with a short synthesis window. — [abstract, via search] [IEEE](https://ieeexplore.ieee.org/document/7098797). Shape as restated later: long half-Hann rise, then the falling half of a root-Hann. With 32 ms analysis and 8 ms synthesis (rise:fall about 7:1), separation gained up to 1.5 dB SDR over an 8 ms symmetric window. — [full] [Wang 2021](https://arxiv.org/pdf/2106.11794). With 64 ms analysis, scores stayed constant while the synthesis window shrank from 32 to 2 ms. — [full] [Wood 2019](https://arxiv.org/pdf/1904.03130)
- **G.729**: half Hamming of 200 samples plus quarter cosine of 40 (5:1). Attenuation at offset 4/N is only 18.1 dB, against 42.7 dB for a Hamming window. A non-zero edge (pedestal) makes the estimated spectrum jump as the window slides; a Hann edge avoids it. — [full] [Kabal 2003](https://www.mmsp.ece.mcgill.ca/Documents/Reports/2003/KabalR2003b.pdf)
- **AAC-ELD**: the analysis window reads 120 fewer future samples and extends into the past. Transform delay falls from 960 to 720 samples (20 to 15 ms at 48 kHz), with a response similar to a sine window. — [full] [AES 6998](https://www.iis.fraunhofer.DE/content/dam/iis/de/doc/ame/conference/AES-122-Convention_AAC-ELD_LowBitrateHighQualityCommunication_AES6998.pdf)
- **Speech recognition**: asymmetric tapers have a wider main lobe and lower side lobes; at 0 dB SNR word accuracy rose from 31.8 to 35.6 % with the best taper. — [full] [Alam 2012](https://new.eurasip.org/Proceedings/Eusipco/Eusipco2012/Conference/papers/1569582649.pdf). **Limit of the benefit**: a fixed asymmetric pair brought no significant gain to a strong enhancement network, a clear one to a weak network at 3 ms. — [full] [Wu & Braun 2024](https://arxiv.org/html/2409.10358v1)

Windows at 48 kHz [calc]. "R+F" = Hann rise + Hann fall toward the newest sample.

| Window | Centre of gravity | Width −6 / −20 / −40 dB | A sudden tone reaches −3 dB after |
|---|---|---|---|
| sqrt-Hann 2048 (today) | 21.3 ms | 38 / 61 / 235 Hz | 27.1 ms |
| 1792+256 | 12.7 ms | 44 / 132 / 402 Hz | 19.2 ms |
| 1920+128 | 11.2 ms | 43 / 148 / 660 Hz | 18.2 ms |
| parabolic exp., 2048 | 9.8 ms | 51 / 145 / 476 Hz | 15.4 ms |
| **896+128** | 6.3 ms | 88 / 264 / 805 Hz | 9.6 ms |
| 448+64 | 3.2 ms | 176 / 528 / 1610 Hz | 4.8 ms |

Three checks on synthetic signals [calc]:

- **512 points fail on voices.** With pitch pulses at 90 Hz, the band level of 448+64 ripples by 5 dB even after 5 ms smoothing. 896+128 gives 1.7 dB, and 0.3-0.9 dB once the level at 2-3 ERB on both sides is subtracted (100-150 Hz voices).
- **White noise.** Frames in which a bin exceeds its neighbours by more than 6 dB: 0.13 % today; 0.5 % with 896+128 and 10 ms smoothing. With an 8 dB gate this falls to 0.05 %.
- **Hop.** Hop 64 gains nothing over 128; hop 256 costs about 1 ms.

## 2. Other detectors

- **Gammatone and IIR banks** obey the same time-bandwidth limit. The envelope of a 4th-order gammatone peaks at 3/(2π·1.019·ERB), with ERB = 0.108f + 24.7. — [full] [arXiv 1503.07015](https://arxiv.org/pdf/1503.07015). That is 13 ms at 100 Hz, 6 ms at 500 Hz, 3.5 ms at 1 kHz and 1.3 ms at 3 kHz [calc].
- **Sliding DFT**: one complex multiplication and addition per bin and sample, valid only after N samples. It removes the hop, not the window delay. — [full] [DSPRelated](https://www.dsprelated.com/showarticle/776.php)
- **Warped filters**: less group delay than a conventional compressor of similar resolution, but more at low than at high frequencies. — [abstract] [Kates & Arehart 2005](https://link.springer.com/article/10.1155/ASP.2005.3003). Values in ms were not read.
- **Gains computed in frequency, applied by a time-domain filter** (our architecture): the autoregressive form is minimum phase, with a delay of a few samples and subjective quality similar to the warped filter bank. — [abstract] [Löllmann & Vary 2006](https://www.iks.rwth-aachen.de/publikationen/publications-detail//loellmann06c/)
- **Howling suppression** makes the same trade: 4 ms frames so that howling can be caught before it is heard, or 93 ms frames for resolution, with 25-50 % overlap and a persistence test (3 frames of 5). Some notches may be fixed at set-up while others stay dynamic. — [full] [van Waterschoot & Moonen 2011](https://ftp.esat.kuleuven.be/pub/sista/vanwaterschoot/reports/08-13.pdf)

## 3. How fast must the cut be?

- **Resonance type matters.** Summary of Fryer and of Toole & Olive (primary not read): thresholds are lowest with white or pink noise, −29 to −23 dB at Q = 1, and rise by 3 dB per doubling of Q. Q > 50 is more audible with transients, Q < 10 with continuous complex sound. — [full] [Mateljan 2007](https://www.artalabs.hr/papers/im-aaaa2007.pdf). Olive 1997 (63-500 Hz) is reported with the opposite trend for noise: thresholds fall as Q rises. — [snippet] [Fazenda 2015](https://eprints.hud.ac.uk/id/eprint/24317/1/FazendaStephensonGoldberg-PerceptualThresholdsModalDecay.pdf). The conflict is unresolved here.
- **Spectral shape needs time.** Below about 100 ms a larger increment is needed. — [abstract] [Green 1984](https://doi.org/10.1121/1.390765). Thresholds fall with duration up to a transition time; auditory filters that sharpen after the onset would explain it. — [abstract] [Dai & Green 1993](https://doi.org/10.1121/1.405456). Spectral-ripple detection is stable down to about 100 ms and much worse at 50 ms. — [full] [Isarangura 2019](https://pmc.ncbi.nlm.nih.gov/articles/PMC7838824)
- **Loudness integrates.** A 5 ms sound must be 10-19 dB stronger than a 200 ms one to be equally loud. — [abstract] [Florentine 1996](https://doi.org/10.1121/1.415236)
- **Onsets weigh more**, with a time constant of about 300 ms. — [full] [Fischenich 2021](https://pmc.ncbi.nlm.nih.gov/articles/PMC8017310)
- **Timbre is recognised early**: voice against instrument is above chance from 4 ms in selected listeners; d′ is about 2.5 at 16 ms and 3 at 32 ms. — [full] [Isnard 2019](https://pmc.ncbi.nlm.nih.gov/articles/PMC6541711); same order of magnitude in [Suied 2014](https://doi.org/10.1121/1.4863659) [abstract]
- **Low frequencies are slow.** With music, the shortest detected modal decay is 0.51 s at 63 Hz and 0.12 s at 250 Hz. — [abstract] [Fazenda 2015](https://doi.org/10.1121/1.4908217)

*Inference.* 51 ms is long enough to hear the colour of a resonance at every note. With simple energy integration, 10·log10(T/200 ms), an uncut excess counts 6 dB less after 51 ms, 11 dB less after 16 ms and 16 dB less after 5 ms. A 10-12 dB resonance left alone for 16 ms therefore weighs about as much as a steady excess of −1 to +1 dB. So 15-20 ms is a sound target, 5 ms adds little except for strong resonances above 1 kHz, and weak ones (< 6 dB) do not need a fast path. A resonance with Q 20 at 200 Hz takes 32 ms (time constant) to build up anyway [calc].

## 4. How fast may the gain move?

- An instantaneous response is avoided because it distorts; smoothing the detector clearly lowers THD. — [full] [Giannoulis 2012](https://joshreiss.github.io/documents/2012/GiannoulisMassbergReiss-dynamicrangecompression-JAES2012.pdf)
- Usual compressor ranges: attack 5-250 ms, release 5-3000 ms, shorter for percussive signals. — [full] [Ma 2015](https://joshreiss.github.io/documents/2015/Ma%202015%20-%20Intelligent%20Multitrack%20Compression.pdf)
- Two-speed example: attack 3 ms when a band is more than 10 dB above its peak detector, otherwise 20 ms; release 200 or 70 ms. Its author reports less audible modulation noise. — [patent, description; row 4 below] [US20060233408A1](https://patents.google.com/patent/US20060233408A1/en)
- The click-free ramp time of a tone depends on level, slope and frequency; a decay may be about three times faster than a rise. — [abstract] [Miyasaka 1980](https://auditory.org/postings/2001/382.html). Clicks are less audible in wider noise bands and absent in broadband noise. — [abstract] [Miyasaka & Sakai 1981](https://www.jstage.jst.go.jp/article/jasj/37/12/37_KJ00001455139/_article/-char/en)
- A commercial dynamic EQ scales attack and release with band frequency. — [full] [Ozone 9 manual](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/dynamic-eq/index.html)
- Flutter: adults detect 10 Hz modulation of broadband noise at −20.2 dB. — [full] [Walker 2019](https://pmc.ncbi.nlm.nih.gov/articles/PMC7112713/). That is 1.7 dB peak to peak [calc]. For tones of 2 kHz and above, sensitivity stays flat up to 100-130 Hz. — [abstract] [Kohlrausch 2000](https://doi.org/10.1121/1.429605)
- Splatter of a 12 dB cut through our bell (Q 8), against a simple masked threshold of a 150 Hz harmonic sound: it stays masked with a time constant of about 12 ms at 150 Hz, 8 ms at 300-600 Hz, 3 ms at 1.2 kHz and 0.5-1 ms from 3 kHz [calc].

## 5. Choosing settings automatically

**What listeners confirmed**

- *Resonance depth.* 15 professionals chose the amount of resonance attenuation on 150 excerpts: median 0.188 on a 0-1 scale, with weak to moderate agreement. Networks predicted it better than a constant did. — [full] [Grachten 2019](https://arxiv.org/pdf/1807.08636)
- *Compressor from features.* Ratio and threshold chosen by 15 engineers were regressed on signal features. 16 listeners then preferred the automatic mixes overall, level with or above two semi-professional ones. — [full] [Ma 2015](https://joshreiss.github.io/documents/2015/Ma%202015%20-%20Intelligent%20Multitrack%20Compression.pdf)
- *Equaliser from masking.* A semi-autonomous system came close to a professional mix, yet its authors found existing masking measures unsuited to perceived masking. — [snippet] [Hafezi & Reiss 2015](https://aes2.org/publications/elibrary-page/?id=17637)
- *Spectral smoothness.* For loudspeakers, the mean deviation inside half-octave bands was among the best predictors of preference. A regression fitted almost perfectly on 13 loudspeakers fell to r = 0.70 on 70: do not trust weights set on few examples. — [patent] [US8311232B2](https://patents.google.com/patent/US8311232B2/en)
- *General quality.* Among twelve measures on 14 listening tests, the 2f-model was best for both coding and separation. — [abstract] [Torcoli 2021](https://arxiv.org/abs/2110.11438). Resonance suppression was not among the domains.

**Search strategies**

- ST-ITO: CMA-ES, 64 candidates for up to 25 steps, on chains of 36-73 parameters; 23 listeners; the authors warn against concluding from the metric alone. — [full] [arXiv 2410.21233](https://arxiv.org/html/2410.21233)
- With 4,097 renders CMA-ES beat random search on its own metric (0.26 against 0.37) but not on the real target (p = 0.68). Metrics and listeners disagreed. — [full] [TAPE 2026](https://arxiv.org/pdf/2610.40759)
- Optimisers exploit extreme values; restricting ranges to musical ones fixed it. 90 % of the gain came in the first 10 % of the budget. — [full] [arXiv 2603.15905](https://arxiv.org/html/2603.15905)
- Genetic search, CMA-ES and particle swarm beat Nelder-Mead and least squares on 8 parameters. — [full] [Cámara 2023](https://arxiv.org/pdf/2309.14761)
- Random search is efficient because few parameters matter. — [abstract] [Bergstra & Bengio 2012](https://jmlr.org/papers/v13/bergstra12a.html). Default CMA-ES population: 4 + ⌊3 ln n⌋. — [full, relevant part] [Hansen](https://ar5iv.arxiv.org/html/1604.00772)

## 6. Patents

All rows [patent]. "Left out" = claim element our design can omit.

| # | Patent | Owner · priority · status | Independent claims, condensed | Left out |
|---|---|---|---|---|
| 1 | [US10587238B2](https://patents.google.com/patent/US10587238B2/en) | Oeksound · 2017-10-26 · active, 2037-10-26 | Overlapping segments; outline of the spectrum by high-pass along frequency; adjusted; Hilbert transform to a minimum-phase response; convolution | Hilbert step, convolution. No claim on speed or memory |
| 2 | [FI131506B1](https://patents.google.com/patent/FI131506B1/en); [EP4513895A2](https://patents.google.com/patent/EP4513895A2/en), [US20260057866A1](https://patents.google.com/patent/US20260057866A1/en) | Oeksound · 2023-08-24 · FI granted 2025, no expiry shown; EP and US pending | Shape-dependent response (smooth, weight, subtract a fitted curve, invert) combined with a level-dependent one; input convolved with the result | Convolution; inverted detrended spectrum |
| 3 | [US7774396B2](https://patents.google.com/patent/US7774396B2/en) | Dynamic Hearing, now Cirrus · 2005-11-18 · active, 2029-06-10 | Side analysis gives sub-band gains; minimum-phase filter through a causal cepstrum; in-line time-domain filter updated | Cepstral filter synthesis: bells are set directly |
| 4 | [US8019105B2](https://patents.google.com/patent/US8019105B2/en) | GN · 2005-03-29 · active, 2029-09-17 | Hearing aid with microphone, compressor, receiver; attack or release time follows the difference between level and average or peak level | Microphone, receiver; also the variable attack, with two parallel paths |
| 5 | [US9691408B2](https://patents.google.com/patent/US9691408B2/en) | Psyx · 2014-12-16 · active, 2035-09-23 | Per-band gain drop for a set time on a transient, with clipper, high-pass, scaler and table | Clipper chain |
| 6 | WO2021239255: [JP7580495B2](https://patents.google.com/patent/JP7580495B2/en), [CN115699172B](https://patents.google.com/patent/CN115699172B/en); [US20230087486A1](https://patents.google.com/patent/US20230087486A1/en), [EP4158627A1](https://patents.google.com/patent/EP4158627A1/en) | Fraunhofer · 2020-05-29 · JP and CN granted, 2040-05-29; US and EP pending | Signal with a target and a side portion; two modifiers give two versions; each is evaluated; one is selected using several independent values or at least two criteria. JP and CN require perceptual similarity to the input as criterion | Target/side portions; similarity to the input; rendering the versions (score gain curves instead); final choice left to the user. A weighted sum of several scores is **not** a safe way out: dependent claim 3 covers weighted values |
| 7 | [US9304988B2](https://patents.google.com/patent/US9304988B2/en) | LANDR · 2013-08-28 · active, 2034-08-30 | Semantic information selects records in a reference database, which supply the processing values | Semantic data, database |
| 8 | [US11687314B2](https://patents.google.com/patent/US11687314B2/en) | Waves · 2020-05-18 · active, 2041-10-08 | Machine trained on tracks before and after a human mixer; recommendation chosen from a database to reach a target feature | Training on engineers' work, database |
| 9 | [US11900902B2](https://patents.google.com/patent/US11900902B2/en) | Adobe · 2021-04-12 · active, 2042-03-01 | A deep encoder turns audio into plug-in parameters | Neural encoder |
| 10 | [US11069369B2](https://patents.google.com/patent/US11069369B2/en) | Sony · 2017-09-28 · active, 2038-09-27 | A neural network gives model parameters; gains = target spectrum minus power spectrum of the weighted window | Neural network |
| 11 | [US10635389B2](https://patents.google.com/patent/US10635389B2/en) | iZotope · 2017-06-07 · active, 2038-05-24 | Identify the source, derive settings, modify, user adjusts; crossover at the edge of a band of strong peaks, different compression inside | Source-driven settings, crossover |
| 12 | [US9031243B2](https://patents.google.com/patent/US9031243B2/en) | iZotope · 2009-09-28 · active, 2031-10-09 | Three-stage analysis to a sound label that drives control events | Labels |
| 13 | [US12682874B2](https://patents.google.com/patent/US12682874B2/en); [US12413925B2](https://patents.google.com/patent/US12413925B2/en) | Yamaha · 2022-03-24 · active, 2045-01-12; Acer · 2023-05-05 · active, 2044-03-21 | Trained models from sound features to processor or compressor parameters | Trained model |
| 14 | [US9025792B2](https://patents.google.com/patent/US9025792B2/en) | Oxford Digital · 2009-12-30 · active, 2031-08-26 | Iterative optimisation of filter settings toward a target frequency response; each iteration picks a value among test values | Iteration over test values |
| 15 | [US8965756B2](https://patents.google.com/patent/US8965756B2/en) | Adobe · 2011-03-14 · active, 2033-12-25 | Reference spectral shape; input shape from at least two averagers with different time constants; comparison gives a gain per filter | The second averager. **Concerns the Reference feature** |
| 16 | [US9992586B2](https://patents.google.com/patent/US9992586B2/en) (claims 1 and 19 read) | Widex · 2014-07-08 · active, 2034-07-08 | Pairs of sounds rated by the user; Bayesian model of the preference finds the settings | Preference model |

**Useful prior art (descriptions, not claims).** [US5245665A](https://patents.google.com/patent/US5245665A/en) (Sabine, expired 2010): dedicated notches kept for the whole session, with frequency, depth and state in memory. [US5717772A](https://patents.google.com/patent/US5717772A/en) (Motorola, expired 2015): one notch set configured once, one updated regularly. [US20110224976A1](https://patents.google.com/patent/US20110224976A1/en) (Oticon): several variants run on one signal, the best predicted one kept. [US20150112672A1](https://patents.google.com/patent/US20150112672A1/en) (Apple, 2013, granted patent shown as lapsed): genetic search of parameters against a predicted quality score.

Read and set aside: LANDR [US9654869B2](https://patents.google.com/patent/US9654869B2/en) (rules across several tracks), iZotope [US10396744B2](https://patents.google.com/patent/US10396744B2/en) (masking between tracks), Northwestern [USRE48462E1](https://patents.google.com/patent/USRE48462E1/en) (EQ curves from described sounds).

No patent was found that claims pre-applying a remembered resonance, or scoring many settings of a resonance suppressor and offering several. The search used a general engine, so absence is not proven.

## 7. Recommendations (all inference)

**Analysis** (48 kHz; scale with the sample rate)

| Range | Window | Hop | Role |
|---|---|---|---|
| above 1 kHz (crossfade 0.8-1.6 kHz) | 896+128 | 128, or 256 to save CPU | fast path |
| 0.3-1 kHz | 1792+256 | 256 | fast path, 24-32 ms |
| all, and below 0.3 kHz | today's long windows | 512 | slow path, unchanged |

Shape, with n = 0 the newest sample: ½−½cos(π(n+½)/F) for n < F, then ½+½cos(π(n−F+½)/R). Keep R:F = 7:1 and both edges at zero. Do not use 512 points on voices.

**Smoothing.** Run two parallel estimates and take the larger cut.
- Rises: fast path with a one-pole of 10 ms on power, measured against the neighbours at 2-3 ERB. Open it from 8 dB of excess (6 dB if tonal), with the slow path's cut law and protections (formants, masking). Expected half cut above 1 kHz: 22 / 18 / 15 ms for rises of 10 / 12 / 15 dB; weaker rises stay with the 40 ms path (55-61 ms) [calc].
- Falls: never let the fast path release the gain. Hold about 20 ms, then today's 120 ms.

**Gain speed.** One-pole in dB, updated per sample: 12 ms up to 200 Hz, 8 ms at 300-600 Hz, 3 ms at 1.2 kHz, 1-2 ms from 3 kHz. Release at least three times slower. Limit: gain flutter on steady voices below 0.5 dB peak to peak between 2 and 130 Hz.

**Remembered resonances.**
- Fixed in frequency and level on every note (room, microphone): static bell at the learned depth, no detector.
- Excited only by some notes: follow v1² + v2², the squared band-pass and low-pass outputs of the bell. They are in quadrature at the centre, so a tone there gives no ripple [calc]. Smooth 2-4 ms, trigger about 4 dB above the band's usual ratio to its neighbours, apply part of the learned depth at once and the rest when the analysis confirms.

**Settings search.**
- Analyse the captured seconds once; per candidate repeat only the evidence → cut → smoothing stages.
- 4-6 parameters within musical ranges; **64 quasi-random candidates** (96 % chance that one is in the best 5 % [calc]), then 3 × 8 around the best three: 88 in all. More renders mostly exploit the metric.
- One score, in dB, from the gain curves and the predicted output levels, without rendering audio: (a) remaining excess over the neighbours at 1-3 ERB, long-term and in 100 ms frames; (b) average cut where there is no evidence; (c) flutter between 2 and 130 Hz; (d) a penalty for heavy settings, since engineers chose light ones. Hard limits on mean and maximum cut.
- Offer three that differ in strength (light, best score, firm), loudness-matched. Never apply one automatically. Set the weights with our own listening test first.

**Avoid because of patent X**
- Turning the gain curve into a filter by Hilbert transform or cepstrum, or convolving the input with it: rows 1, 2, 3.
- Describing or building the two paths as a shape response times a level response: row 2.
- One detector whose attack time varies with level: row 4.
- Choosing a version by its perceptual similarity to the input, or splitting voice and background first: row 6. Learn as proposed still scores and pre-selects candidates, so this family needs a professional opinion before release.
- Neural networks, source labels, or databases of productions behind the settings: rows 7-13.
- Fitting bells by trying values round after round toward a target curve: row 14. The bank's two correction passes deserve a professional look.
- In Reference, measuring the input with several time constants: row 15. Use one long average.
- Learning a preference model from the user's choices: row 16.

## 8. Not verified

- Full texts not reached: Toole & Olive 1986/1988, Olive 1997, Mauler & Martin 2007 and 2009, Kates & Arehart 2005 (values in ms), Rozman & Kodek 2007, Hafezi & Reiss 2015, Pestana's thesis. No click-free ramp values in ms were found.
- EP4158627A1: abstract and description only; the claims were cut off.
- No patents by sonible, or by Waves on resonance suppression, turned up. The assignee lists refused automated access.
- All [calc] figures come from synthetic signals and a rough masking model. Missing: false cuts on real clean voices, plosives and drums, and listening tests.

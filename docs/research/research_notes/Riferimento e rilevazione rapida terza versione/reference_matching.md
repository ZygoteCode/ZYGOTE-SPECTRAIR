# Reference matching: moving a track's long-term balance towards a file the user loads

Research date 2026-12-21. Source status is given per source at the end: **FT** full text read, **AB** abstract only, **SN** search snippet only. Web pages were read through a fetch tool that extracts answers; PDFs were converted locally. "Own calculation" and "inference" are mine. This is not legal advice.

## 1. LTAS: how it is measured and how much audio it needs

| Source | Material | Resolution | Averaging | Silence and level |
|---|---|---|---|---|
| [Pestana 2013][P13] | 772 number-one singles, mono | 4096 samples at 44.1 kHz, no overlap | mean magnitude; songs scaled to unit sum, cumulative distributions averaged | none described |
| [Adrian & Bitzer 2014][AB14] | 20 pop titles per year | power spectral density | mean per decade | first and last 5 % cut; levelled with ITU-T P.56 |
| [Monson 2012][M12] | singing, speech | 2048 Hamming, 50 % overlap; octave and 1/3-octave bands | frame averaging not stated; band energies summed | silent frames dropped (43 dB threshold) |
| [Yilmaz 2025][Y25] | read speech | 160 Hz bands | FFT average | pauses and unvoiced sounds cut |
| [IoSR `ltas.m`][IO] | open toolbox | 4096 Hann, 50 % overlap | mean power, 1/3-octave smoothing | none |
| [Matchering][MT] | open mastering tool | 4096 rectangular, no overlap | mean magnitude | only [pieces of up to 15 s][MTc] at or above average [RMS][MTl] |

**Shape**
- Slope: about 5 dB/octave from 100 Hz to 4 kHz, then steeper ([Pestana][P13]); about 6 dB/octave from 100 Hz to 10 kHz ([Adrian][AB14]); −2.35 dB/octave at 200 Hz growing to −8.94 at 6.4 kHz ([Elowsson][E18]).
- Semitone ripple survives averaging over a hundred or more songs ([Pestana][P13], [Adrian][AB14]). Pestana advises discarding tonal detail and keeping the broad contour.
- Genres differ by more than 10 dB at the top end ([Pestana][P13]). Spread between tracks is lower in the mids and especially high in the lows ([Elowsson][E18]).
- Vocal loudness alone reshapes the LTAS: per 1 dB of overall level, bands move about 0.5 dB at low frequencies and 1.5 dB at 1.5–3 kHz ([Nordenberg & Sundberg][N03]).

**Time to a stable estimate**
- Speech: spectral correlation measures settle after about 30 s, and removing low-level samples with a threshold is stressed ([Li, Hughes & House 1969][L69]). [Yilmaz][Y25] calls 30–40 s long enough.
- Halving about 20 s of voiced speech had virtually no effect; using one third did (Löfqvist & Mandersson 1987, as reported by [Yilmaz][Y25]).
- [Master 2006][MA06] prints "20' - 40'" (minutes) for the same literature. Seconds fit the other sources (inference).
- Music: a 1975 study tested the influence of duration ([Acustica][J75]), but its result could not be read. **No published convergence curve for music was found.** Statistics are not the limit: a stationary 1/3-octave band at 63 Hz has about 0.4 dB error after 10 s and 0.2 dB after 30 s (own calculation, 4.34/√(BT)). Song structure is (inference).

## 2. Matching towards a target: literature

- **[Ma, Reiss & Black 2013][MA13]**: real-time VST, target from commercial recordings, Yule-Walker IIR by least squares. The full text was not readable. The co-author's reviews add a hysteresis gate so only active content is measured, and frame-to-frame smoothing of both the desired response and the applied filter ([2016][VR16], [2017][R17]). They give no time constants, filter order or gain limits.
- The same group's patent texts divide target by input, then smooth the ratio ([US9654869B2][LM]), and keep the total level roughly constant, for example +3/−3 dB instead of +6/0 dB ([WO2015035492A1][MG]).
- **[Perez-Gonzalez & Reiss 2009][PG09]**: per-band gating against an ambience microphone. Five bands under-boosted the lows; no formal listening test.
- **[Mockenhaupt 2024][MK24]**: 256 log bins from 20 Hz to 22 kHz, zero-mean dB, Gaussian smoothing with σ = 3 bins (about 0.28 octave FWHM, own calculation), difference scaled to a 12 dB maximum. 26 internal listeners preferred the result almost 2:1.
- **[Matchering][MT]**: smoothing window of 3.75 % of a 10-octave log grid (about 0.375 octave, own calculation); a floor on the denominator but no gain limit.
- **[Germain 2016][G16]**: one filter cannot match speech and background noise together. Treating them separately clearly beat simple matching.
- Time constants in patent texts: averagers of 1, 10 and 20 s ([Adobe][AD]); 30 s to 5 min for long-term balance ([STMicroelectronics, abandoned][ST]).

**Reported problems**
- A bass-heavy target on a vocal-solo track boosts bands without meaningful signal. A bass repeating one note makes the match cut that note and raise its empty neighbours ([Dolby][D18]).
- A band needing more than 12 dB may be noise: its gain is set to zero, and the others are capped near 6 dB ([Shure][SH]). Adobe cuts a 30–40 dB difference to about 6 dB ([Adobe][AD]); Dolby caps boost at +10 dB ([Dolby][D18]).
- Static matching depends heavily on the audio chosen ([Dolby 2009][D09b]).
- Different genre or instrumentation calls for large boosts and can distort ([SOS 2000][S00]).

## 3. Products: documented behaviour only

| Product | Detail / smoothing | Amount and limits | Listening time | Warnings |
|---|---|---|---|---|
| [FabFilter Pro-Q 4][FF] | slider sets number of bands | none stated | normally settles within 30 s | none |
| [Logic Match EQ][LG] | semitones (12 = one octave); Fade Extremes | [Apply][LG2] defaults to 100 % | whole source and mix | lower Apply to avoid extreme changes; [dynamics not matched][LG3] |
| [Ozone 9 Match EQ][OZ] | Smoothing; low and high cutoffs | "under 50%" suggested | not stated | 100 % amount with no smoothing can sound extreme |
| [RX 9 EQ Match][RX] | none | 10–40 % often enough | not stated | 100 % can sound unnatural |
| [Tonal Balance Control][TB] | 1/3-octave or wider hides notes | target is a range | 5 s or more, or whole track | intros and solos skew single-file targets |
| [smart:EQ 4][SE] | Smoothing parameter | impact level, may be negative | 6 s minimum ("about 10 seconds" elsewhere) | choose the closest factory profile for the reference |
| [Voxengo CurveEQ][VX] | 60 points can sound "hollow"; fewer usually better | works around 0 dB, ignores level | several seconds | EQ must be flat while measuring |
| Steinberg FreeFilter ([1998][S98], [2000][S00]) | 30 third-octave bands | ±15 dB; Morph 0–200 %, reviewer used 40–60 % | track or section | works best with similar genre and instruments |

A [CurveEQ tutorial][SM] blends three references with 15 points, and drops matching below about 400 Hz where a kick had contaminated the reference.

## 4. Patents

Status and expiry are **as shown by Google Patents**, which calls them assumptions. "Official" means the claims were read in the EPO text or in the USPTO scan (for example [US11430463B2][D18P]); otherwise they were read on Google Patents.

### 4.1 Live

| Patent | Independent claim, condensed | What we can leave out (inference) |
|---|---|---|
| **[US11430463B2][D18]**, [EP3821430B1][D18E], CN112384976B "Dynamic EQ". Dolby; priority 2018-07-12; active to 2039-07-11 | US (official): split into frames and bands; *for each frame*, measure band levels as a level distribution, compute each band's gain by mapping properties of it onto a target profile representing a reference distribution, apply, resynthesise. Claim 16 covers moments; the text names means. EP (official) also needs a static, a dynamic and a combined final gain | Per-frame gain computation and any dynamic gain. **Dropping quantiles is not enough in the US: a mean is a moment** |
| **[US8965756B2][AD]** (to 2033-12-25), [GB2489083B][ADG] (to 2032-03-05). Adobe; 2011-03-14; active | Official: reference shape from a reference signal; input shape from several averagers, at least two with different time constants; compare; gain per filter; equalise; output. GB claims not readable | The second averager |
| **[US8090120B2][D04]**. Dolby; 2004-10-26; active to 2028-12-19 ([US8488809B2][D04b], [US9608584B2][D04c] expired 2025-10-25) | Official: compute a target *specific loudness*, derive time- and frequency-varying parameters that close the gap, apply. Dependent claims scale by desired over measured spectral shape | Any specific-loudness domain |
| **[US11158341B2][SO]**, [EP3704690B1][SOE]. Soundtheory; 2017-12-22; active to 2038-12-12 | Official (US): log target = weights × basis functions; compute a constrained response (such as minimum phase) from other basis functions under a matching criterion; filter. EP adds dynamic change by user or auditory model | The fit: no least squares or pseudo-inverse to set bell gains |
| [US9304988B2][LS]. LANDR; 2013-08-28; active to 2034-08-30 | Official: semantic features identify a record in a database of references, which supplies processing values or targets | Semantic lookup and database |
| [US9654869B2][LM] (to 2033-10-10), [GB2503867B][LMG] (to 2032-05-08). LANDR; 2012-05-08; active | Official: automatic mixing by rules, at least one for one track and one for several. Mastering EQ only in dependent claims. GB claims not readable | Cross-track rules |
| [US9621124B2][DC]. Dolby; 2013-03-26; active to 2034-03-17 | Official: classify audio type continuously and steer the equaliser by the confidence | Classifier |
| [US10635389B2][IZ]. iZotope; 2017-06-07; active to 2038-05-24 | Identify sound source, derive settings, refine them, user edit; crossover at a peak range with compression | All of it |
| [US11515853B2][SA] (Samsung, to 2040-11-04), [EP3688756B1][SY] and [US11069369B2][SYU] (Sony, 2017-09-28; US active to 2038-09-27, UK part lapsed) | A neural network derives the equalisation | Neural network |
| [US9099084B2][QN]. Malikie; 2012-05-04; active to 2032-05-04 | Two stored average-speech curves blended by an intelligibility measure | The blend |
| [CN116259327B][BI]. Bigo; 2023-03-07; active to 2043-03-07 | Moving-average spectrum against a reference, corrected by its difference from the short-time spectrum | Short-time correction |
| [US20260057866A1][OE]. oeksound; 2023-08-24; pending | Smoothing, weighting, detrending by curve fit, inversion, plus a level-dependent response; convolution | Detrending, level response, convolution |

**For the Learn feature, not this one:** [US12671941B2][SH] (Shure; 2022-06-03; active to 2044-01-17; official) claims analysing input audio, configuring a setting and showing it visually; two of its three independent claims record a sample and display a suggested update. [US11687314B2][WV] (Waves; 2020-05-18; active to 2041-10-08) claims a machine trained on human mixes that picks recommendations from a database.

### 4.2 Expired, lapsed or ceased: useful prior art

- [US6341166B1][LSI] (LSI Logic, 1997-03-12, expired 2017-03-12): measure a reference and the current source, compare, set the equaliser, recall settings per recording. This is the closest expired teaching.
- [FreeFilter][S98], July 1998: learn source, learn destination, match, scale.
- [US8929567B2][D09a] and [US8976979B2][D09b] (Dolby, 2009-05-26): "Expired - Fee Related". The first describes a capture function for audio with desired properties.
- [WO2015035492A1][MG] (MixGenius, 2013-09-13): claims 18–20 and 25 are practically this feature, with band levels moved towards a target averaged from a "target audio file", frame by frame. Shown as ceased, with non-entry events for Germany and Europe and no US or Canadian member. Confirm in the registers.

### 4.3 Not found

- **sonible**: no patent in any search. **Apple**: no spectrum-matching patent; [US20090290725A1][AP] (EQ from metadata) is abandoned.
- **Harman**, **Bose**: only [playback, room and noise control][HA] or [level-dependent bass][BO] turned up (snippets). **Waves**: [US11531519B2][WC] moves track gains towards a tonal metric.
- Gracenote [US11218125B2][GN] is active to 2039; its claims were not readable.
- These searches do not prove absence.

## 5. Recommendations (all inference)

1. **Measure, compute once, freeze.** Take both long-term spectra, compute one curve when the measurement ends, then hold it until the user re-measures. Apply it as a separate static EQ stage, not inside the per-frame mask. Broad bells and shelves are enough. This follows the 1997–1998 prior art, cannot follow notes, and works in every latency mode. **It is not a safe harbour:** it drops the per-frame gain step of Dolby's US claim, but Dolby's text also describes whole-song analysis with a static gain. A continuously adapting curve is closer still.
2. **Measurement.** Mean power in one accumulator, summing channel powers rather than the mono mix. Use identical code for file and track, frames of 4096–8192 points, and [BS.1770][BS] gating (400 ms blocks, −70 LKFS absolute, −10 dB relative).
3. **Band resolution.** Store 1/6-octave bands from 20 Hz to 20 kHz, each at least two FFT bins wide.
4. **Smoothing width.** Gain curve one octave wide by default, user range 1/3 to 2 octaves, never narrower. A 1/3-octave bump keeps about 0.3 of its height at one octave but 0.7 at 1/3 octave (own calculation, Gaussian shapes).
5. **Minimum audio.** Count gated audio only. Do nothing before 10 s, show a provisional curve from 10 s, and finalise from 30 s if two interleaved halves agree within about 1 dB. Prefer a whole-song pass. Tune these on our own corpus, since no published music data were found.
6. **Range.** Default ±6 dB, maximum ±12 dB, amount 50 %. Tighter below 100 Hz (±4 dB), where tracks differ most. Use a soft limit so the curve stays smooth.
7. **Low-level bands.**
   - Track: allow boost only where the band is at least 12 dB above its own level in gated-out passages; cuts stay allowed. If the track never pauses, use the 60 dB rule below. Keep it a yes/no mask, not Dolby's SNR-score weighting (dependent claims 10–11).
   - Reference: exclude bands more than 60 dB below the loudest and everything above a codec low-pass. Hold the last valid gain, then fade to 0 dB within an octave.
   - If a band still needs more than 12 dB of boost, set it to 0 dB and warn that the reference does not suit the track.
8. **Level normalisation.** Remove the mean difference over valid bands. Then add one fixed offset so the K-weighted power of the measured spectrum is unchanged by the curve. No running loudness control is needed.
9. **Movement.** Ramp to a new curve over 2–5 s.
10. **Guidance in the interface.** Ask for similar material (voice with voice, similar intensity); let the user pick a section or average two or three references.

### Avoid because of patent X

- Dolby US11430463B2 / EP3821430B1: recomputing band gains per frame from level statistics (quantiles or moments, means included); splitting static and dynamic gain.
- Adobe US8965756B2 / GB2489083B: two averagers with different time constants to estimate the input shape. Do not reuse the resonance detector's averagers here.
- Dolby US8090120B2: matching in specific loudness.
- Soundtheory US11158341B2 / EP3704690B1: solving for bell gains that best fit the curve. In Zero Latency, read the curve at each bell's centre.
- LANDR US9304988B2: choosing references by genre or semantic features.
- Dolby US9621124B2: letting a music/speech classifier steer the amount.
- Sony, Samsung: neural networks deriving the curve.
- oeksound US20260057866A1 (pending): detrending by curve fit, inversion and convolution.
- Bigo CN116259327B (China only): correcting the long-term curve with the short-time spectrum.

## 6. Not verified

- Full texts of Ma 2013 (author's PDF too large for the tool; thesis blocked), Elowsson & Friberg's AES paper, Löfqvist & Mandersson 1987, Li 1969 and Jansson & Sundberg 1975.
- National registers (USPTO, EPO, UKIPO, CIPO). WIPO and Justia refused automated access.
- Whether the frozen-curve design really falls outside Dolby's US claim 1. A patent professional should answer this first.

## Sources

**FT**: [Pestana][P13]; [Adrian & Bitzer][AB14]; [Monson][M12]; [Yilmaz][Y25]; [Master][MA06]; [Perez-Gonzalez][PG09]; [Mockenhaupt][MK24]; [IoSR][IO]; [Matchering][MT]; [BS.1770-5][BS]; all product pages, manuals (smart:EQ 4 from a retailer's copy) and magazine articles in section 3. **FT, relevant sections**: [Elowsson thesis][E18] (summary of the LTAS paper); [Välimäki & Reiss][VR16]; [Reiss chapter][R17]; patents (claims and cited passages). **AB**: [Nordenberg & Sundberg][N03]; [Germain][G16]. **SN**: [Ma 2013][MA13]; [Li 1969][L69]; [Acustica 1975][J75]; [Harman][HA]; [Bose][BO].

[P13]: https://joshreiss.github.io/documents/2013/Pestana%20Ma%20Reiss%20-%20AES135.pdf
[AB14]: https://pub.dega-akustik.de/DAGA_2014/data/articles/000365.pdf
[M12]: https://pmc.ncbi.nlm.nih.gov/articles/PMC3460988
[Y25]: https://cdn.istanbul.edu.tr/file/JTA6CLJ8T5/F8DB290B6FA04D95887F79B0657E49BC
[IO]: https://raw.githubusercontent.com/IoSR-Surrey/MatlabToolbox/master/%2Biosr/%2Bdsp/ltas.m
[MT]: https://raw.githubusercontent.com/sergree/matchering/master/matchering/stage_helpers/match_frequencies.py
[MTc]: https://raw.githubusercontent.com/sergree/matchering/master/matchering/defaults.py
[MTl]: https://raw.githubusercontent.com/sergree/matchering/master/matchering/stage_helpers/match_levels.py
[E18]: http://kth.diva-portal.org/smash/get/diva2:1201904/FULLTEXT01.pdf
[N03]: https://www.speech.kth.se/annualreport/2003/51-54qpsr.pdf
[L69]: https://data.zhenzhi.com/details/1/997772066
[MA06]: https://scielo.br/j/pfono/a/nxDKcHscNKDc3fmSk8z4XKM/?lang=en
[J75]: https://www.ingentaconnect.com/contentone/dav/aaua/1975/00000034/00000001/art00004
[MA13]: https://aes.org/publications/elibrary-page/?id=16792
[VR16]: https://mdpi.com/2076-3417/6/5/129
[R17]: https://joshreiss.github.io/documents/2017/Reiss2017-Chapter%2015-Intelligent%20Systems%20Approach.pdf
[PG09]: https://joshreiss.github.io/documents/2009/PerezReiss-AES1272009-AutomaticEqualisation.pdf
[MK24]: https://arxiv.org/html/2407.16691v1
[G16]: https://research.adobe.com/publication/equalization-matching-of-speech-recordings-in-real-world-environments
[ST]: https://patents.google.com/patent/US20140105418A1/en
[BS]: https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf
[FF]: https://www.fabfilter.com/help/pro-q/using/eqmatch
[LG]: https://help.apple.com/logicpro-effects/mac/10.2/en.lproj/lgcef1edbd51.html
[LG2]: https://help.apple.com/logicpro-effects/mac/10.2/en.lproj/lgcef1edc5c5.html
[LG3]: https://help.apple.com/logicpro-effects/mac/10.2/en.lproj/lgcef1edbfbe.html
[OZ]: https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/match-eq/index.html
[RX]: https://s3.amazonaws.com/izotopedownloads/docs/rx9/en/eq-match/index.html
[TB]: https://www.izotope.com/en/learn/why-izotope-created-the-tonal-balance-control-plug-in.html
[SE]: https://r2.gear4music.com/media/102/1029854/download_1029854.pdf
[VX]: https://www.voxengo.com/files/userguides/VoxengoCurveEQ_en.pdf/getbyname/Voxengo%20CurveEQ%20User%20Guide%20en.pdf
[S98]: https://www.soundonsound.com/techniques/steinberg-freefilter-spectralab
[S00]: https://www.soundonsound.com/reviews/steinberg-mastering-edition
[SM]: https://www.soundonsound.com/techniques/match-mix
[D18]: https://patents.google.com/patent/US11430463B2/en
[D18P]: https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/11430463
[D18E]: https://data.epo.org/publication-server/rest/v1.2/patents/EP3821430NWB1/document.html
[AD]: https://patents.google.com/patent/US8965756B2/en
[ADG]: https://patents.google.com/patent/GB2489083B/en
[D04]: https://patents.google.com/patent/US8090120B2/en
[D04b]: https://patents.google.com/patent/US8488809B2/en
[D04c]: https://patents.google.com/patent/US9608584B2/en
[SO]: https://patents.google.com/patent/US11158341B2/en
[SOE]: https://patents.google.com/patent/EP3704690B1/en
[LS]: https://patents.google.com/patent/US9304988B2/en
[LM]: https://patents.google.com/patent/US9654869B2/en
[LMG]: https://patents.google.com/patent/GB2503867B/en
[DC]: https://patents.google.com/patent/US9621124B2/en
[IZ]: https://patents.google.com/patent/US10635389B2/en
[SA]: https://patents.google.com/patent/US11515853B2/en
[SY]: https://patents.google.com/patent/EP3688756A1/en
[SYU]: https://patents.google.com/patent/US11069369B2/en
[QN]: https://patents.google.com/patent/US9099084B2/en
[BI]: https://patents.google.com/patent/CN116259327B/en
[OE]: https://patents.google.com/patent/US20260057866A1/en
[SH]: https://patents.google.com/patent/US12671941B2/en
[WV]: https://patents.google.com/patent/US11687314B2/en
[LSI]: https://patents.google.com/patent/US6341166B1/en
[D09a]: https://patents.google.com/patent/US8929567B2/en
[D09b]: https://patents.google.com/patent/US8976979B2/en
[MG]: https://patents.google.com/patent/WO2015035492A1/en
[AP]: https://patents.google.com/patent/US20090290725A1/en
[HA]: https://patents.google.com/patent/WO2015010864A1/en
[BO]: https://patents.google.com/patent/EP1580884A1/en
[WC]: https://patents.google.com/patent/US11531519B2/en
[GN]: https://patents.google.com/patent/US11218125B2/en

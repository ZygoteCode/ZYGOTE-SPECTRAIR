# Real-time formant tracking and formant-aware spectral processing (speech and singing): design basis for formant protection in a real-time STFT resonance suppressor

Scope note: compiled 2026-12-21. Every cited finding has an inline source. Where a finding comes only from a search-result abstract or snippet (full text not read), it is marked "(abstract/snippet, full text not read)". Everything under "Inferences" is my own reasoning or arithmetic based on the cited findings. It is labelled as inference and is not a sourced fact.

## Q1. LPC formant estimation inside an STFT processor: autocorrelation and Levinson-Durbin, autocorrelation from the power spectrum, order versus effective sample rate, pre-emphasis, window, root solving versus peak picking, bandwidth estimation and rejection rules

### Takeaway
The reference implementations (Praat, ESPS/Snack/WaveSurfer, MATLAB) all follow the same recipe:
- band-limit the signal to a "formant ceiling": about 5 kHz for men, 5.5 kHz for women and 8 kHz for young children;
- analyse at an effective rate of twice the ceiling;
- pre-emphasise;
- use a 20-50 ms window;
- fit an all-pole model with about two poles per expected formant, plus 0-2 extra;
- convert the roots to frequency F = θ·fs/(2π) and bandwidth B = −(fs/π)·ln r;
- discard roots near 0 Hz, near the band edge, or with very wide bandwidth.

Inside an STFT processor, the autocorrelation that Levinson-Durbin needs is the inverse DFT of the power spectrum. Restricting that inverse transform to the bins below the ceiling is the frequency-domain equivalent of decimating to twice the ceiling. This is an inference, consistent with Makhoul's "selective linear prediction".

### Cited Findings
**Praat, "Sound: To Formant (burg)..." (primary documentation)**
- Formant ceiling: 5500 Hz is the standard value. Suggested averages are 5000 Hz for an adult male, 5500 Hz for an adult female and 8000 Hz for a young child. The values "vary widely between speakers", so experiment on steady vowels. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html)
- Maximum number of formants: 5 for most adult speech. Any multiple of 0.5 is allowed (4, 4.5, 5, 5.5 ...). The number of poles is twice the maximum number of formants. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html)
- Window length 0.025 s is the effective duration. The actual Gaussian-like window is twice as long (0.050 s), falls below 4 % outside the central 0.025 s, and has sidelobes below −120 dB. Its −3 dB frequency resolution is 1.298/0.025 s ≈ 51.9 Hz. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html)
- Time step: the default 0.0 means 25 % of the window length. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html)
- "Pre-emphasis from" 50 Hz: this is the +3 dB point of a +6 dB/octave inverted low-pass. With 50 Hz, about 100 Hz is boosted by 6 dB and about 200 Hz by 12 dB. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html)
- Algorithm:
  1. Resample to twice the formant ceiling.
  2. Pre-emphasise.
  3. Apply the Gaussian-like window.
  4. Compute LPC with Burg's algorithm (Childers 1978; Press et al. 1992).
  5. Find the maximum number of formants between 0 Hz and the ceiling.
  6. Discard formants below 50 Hz and above (ceiling − 50 Hz), because these "usually are LPC artefacts" that model spectral slope.
  — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html)
- Main risk: a wrong ceiling. If it is too high, too few formants remain at low frequency. Example: [u] gets one formant near 500 Hz instead of two near 300 and 600 Hz. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html)
- Pre-emphasis formula: every sample except x1 is changed, going down from the last sample, as x_i = x_i − α·x_(i−1), with α = exp(−2π·F·Δt), where Δt is the sampling period. — [Praat manual, Pre-emphasize](https://www.fon.hum.uva.nl/praat/manual/Sound__Pre-emphasize__in-place____.html)

**ESPS / Snack / WaveSurfer formant tracker (David Talkin's code, `jkFormant.c`)**
- Default analysis settings:
  - LPC order 12 (`lpc_ord = 12`);
  - cos^4 window of 0.049 s;
  - frame interval 0.01 s;
  - pre-emphasis 0.7;
  - downsampling to 10000 Hz (only if that is lower than the input rate);
  - 4 formants.
  Validation requires `nform <= (lpc_ord-4)/2` and at most 7 formants. — [Snack jkFormant.c](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c)
- Poles are computed only when frame RMS exceeds 1.0 (an energy gate). — [Snack jkFormant.c](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c)

**MATLAB "Formant Estimation with LPC Coefficients" example**
- Steps:
  1. Hamming window.
  2. Pre-emphasis `filter(1,[1 0.63],x)`, an all-pole AR(1) high-frequency boost.
  3. Order rule "two times the expected number of formants plus 2", giving `lpc(x1,8)` for 3 formants.
  4. Keep roots with imag ≥ 0.
  5. `frqs = angz*(Fs/(2*pi))` and `bw = -1/2*(Fs/(2*pi))*log(abs(rts))`.
  6. Keep candidates with `frqs > 90` Hz and `bw < 400` Hz.
  The page cites Snell & Milinazzo (1993), "Formant location from LPC analysis data", IEEE Trans. Speech Audio Proc. 1(2):129-134. — [MathWorks](https://www.mathworks.com/help/signal/ug/formant-estimation-with-lpc-coefficients.html)

**Aalto "Introduction to Speech Processing", Linear prediction**
- Normal equations R_x·a = λ·u with a0 = 1, or the Yule-Walker form R′a′ = −r with a Toeplitz R′.
- Solved with Levinson-Durbin in O(M²). The recursion is a_(M+1,k) = a_(M,k) + γ_(M+1)·a_(M,M+1−k), with reflection coefficient γ_M ∈ (−1, +1).
- The autocorrelation is computed as the inverse DFT of the squared-magnitude spectrum, R(z) = |X(z)|².
- The autocorrelation (called "autocovariance" there) method gives a stable but biased predictor. The covariance method is more accurate but potentially unstable.
— [Aalto speech processing book](https://speechprocessingbook.aalto.fi/representations/linear-prediction)
- Model order:
  - physical relation M = 2·fs·L/c, with c ≈ 350 m/s and L = 0.17 m;
  - rule of thumb M ≈ round(1.25·fs/1000);
  - table: 8 kHz → 10, 12.8 kHz → 16, 16 kHz → 20.
  — [Aalto speech processing book](https://speechprocessingbook.aalto.fi/representations/linear-prediction)

**Other sources**
- Makhoul's tutorial states that the spectral-matching formulation "allows for the modeling of selected portions of a spectrum" (selective linear prediction). — [Makhoul 1975, Proc. IEEE 63(4):561-580, abstract](https://www.scilit.net/publications/e8f8ab45b4327ea3d842eec65a5af011) (abstract/snippet, full text not read; the scanned PDF could not be parsed)
- Cepstrum of an all-pole formant model: C_n = (2/n)·Σ_i exp(−π·n·b_i/fs)·cos(2π·n·f_i/fs), with antiformants subtracted analogously. This implies a pole radius r_i = exp(−π·b_i/fs). — [Mehta, Rudoy & Wolfe, KARMA, arXiv:1107.0076 / JASA 132(3) 2012](https://ar5iv.labs.arxiv.org/html/1107.0076)
- Vallabha & Tuller identify four systematic error sources in LPC formant analysis of steady vowels:
  - F0-related signal quantization;
  - incorrect LP order;
  - reliance on root solving;
  - three-point parabolic interpolation of envelope peaks.
  They give a heuristic for the optimal filter order. — [Vallabha & Tuller 2002, Speech Communication 38:141-160](https://www.bohrium.com/paper-details/systematic-errors-in-the-formant-analysis-of-steady-state-vowels/812444602089865218-2586) (abstract/snippet, full text not read)
- Formant bandwidth is defined as the frequency difference between the two half-power (−3 dB) points. — [DPA microphone dictionary](https://www.dpamicrophones.com/dictionary/f/formant-bandwidth)

### Inferences
**Bandwidth formula, and a pitfall in the MATLAB example (inference).** For a pole pair z = r·e^(±jθ), the standard conversions are F = θ·fs/(2π) and B = −(fs/π)·ln r. This follows from the KARMA cepstral term exp(−π·n·b/fs) = r^n. The MATLAB example computes −(fs/(4π))·ln r, which is four times smaller. Its "bw < 400 Hz" rule therefore corresponds to about B < 1600 Hz in the standard convention. Do not copy that threshold together with the standard formula.

**Order versus effective rate (inference).** Data points from the reference implementations:

| Effective rate fs′ | Praat | Snack | MATLAB rule | Aalto rule |
|---|---|---|---|---|
| 10 kHz (5 kHz ceiling) | 10 poles | 12 | 2·Nf + 2 = 12 for Nf = 5 | round(12.5) ≈ 12-13 |
| 11 kHz (5.5 kHz ceiling) | 10 poles, or 11 with "5.5 formants" | – | – | ≈ 14 |
| 16 kHz (8 kHz child ceiling) | still 10 poles | – | – | – |

The Praat child case fits the physical rule M = 2·fs·L/c: what matters is the number of formants below the ceiling, which grows with tract length L, not the sample rate itself. Snack's limit nform ≤ (order−4)/2 reserves two pole pairs for spectral tilt and source shaping. Practical choice: p = 2·Nf + 2, i.e. 10-12, at fs′ = 2·ceiling, with Nf = 4-5.

**Autocorrelation from a band-limited power spectrum, equivalent to decimation (inference, consistent with selective LP).** Notation:
- P[k] = |X[k]|², the one-sided power spectrum of an N_F-point FFT at rate fs;
- f_c, the ceiling;
- K = round(f_c·N_F/fs);
- fs′ = 2·K·fs/N_F ≈ 2·f_c.

Then, for m = 0..p:

r′[m] = (1/(2K))·[ P[0] + (−1)^m·P[K] + 2·Σ_(k=1..K−1) P[k]·cos(π·k·m/K) ]

This is the length-2K inverse DFT of the even extension. It equals, up to scale, the autocorrelation of the frame after ideal low-pass filtering at f_c and resampling to fs′. No time-domain resampler is needed, and the cut is brick-wall rather than a finite anti-alias transition band.

Selective LP of a band [f_A, f_B], for example 2-5 kHz to model the F3-F5 or singer's-formant cluster with a low order, uses bins K_A..K_B mapped to 0..π. Replace P[k] by P[K_A + k] and K by K_B − K_A.

Cost: K ≈ 117-235 bins for a 5.5 kHz ceiling (for example 1024 points at 44.1 kHz gives K ≈ 128; 4096 points at 192 kHz gives K ≈ 117). With p = 12 that is about 13·K ≈ 1.5-3 k multiply-adds per frame, which is negligible next to the FFT.

Time aliasing: 2K spectral samples give a circular autocorrelation with period 2K lags at fs′. With no zero padding (N_F = frame length), lags near 2K − m alias onto lag m. For a tapered window those values are products of window tails and are tiny. With 2× zero padding the aliasing disappears.

**Pre-emphasis applied in the frequency domain (inference).** Multiply P[k] by 1 + α² − 2α·cos(π·k/K), with α = exp(−2π·F_pe/fs′). Praat pre-emphasises after resampling, so its α refers to fs′. Computed values:
- F_pe = 50 Hz: α = 0.9691 at fs′ = 10 kHz, 0.9718 at 11 kHz, 0.9929 if applied at 44.1 kHz before band-limiting.
- Snack's fixed 0.7 at 10 kHz is equivalent to F_pe ≈ 568 Hz.
- KARMA's γ = 0.7 at 7 kHz is equivalent to F_pe ≈ 397 Hz.
Pre-emphasis is a tuning choice. Praat's 50 Hz is mild; Snack and KARMA tilt much more.

**Window and frame length at plugin rates (inference, computed).** The reference trackers analyse 20-50 ms windows every 6-10 ms: Praat 25 ms effective (50 ms actual) every 6.25 ms; Snack 49 ms cos^4 every 10 ms; KARMA 20 ms Hamming every 10 ms. Plugin frame sizes compare as follows:

| Frame | Rate | Duration | Suitability |
|---|---|---|---|
| 1024 | 44.1 kHz | 23.2 ms | suitable |
| 1024 | 48 kHz | 21.3 ms | suitable |
| 2048 | 96 kHz | 21.3 ms | suitable |
| 4096 | 192 kHz | 21.3 ms | suitable |
| 4096 | 44.1 kHz | 92.9 ms | too long: smears formant transitions |
| 1024 | 192 kHz | 5.3 ms | too short: shorter than one glottal period of a 100 Hz voice |

Hops of 256-512 samples are 5.8-11.6 ms at 44.1 kHz and 1.3-2.7 ms at 192 kHz. Recommendation: take the formant analysis from whichever STFT resolution is closest to 20-30 ms, or run a dedicated small FFT for it, independent of the suppressor's own frame size.

**Root solving versus envelope peak picking (inference, with the cited support above).**
- Root solving resolves close pairs that an envelope merges (the low F1/F2 of back vowels; compare Praat's [u] warning) and gives bandwidths directly. It also produces spurious poles that model tilt; Praat drops roots below 50 Hz and above ceiling − 50 Hz. For p ≤ 14 it is cheap: companion-matrix eigenvalues, or Newton/Laguerre warm-started from the previous frame's roots.
- Peak picking on 1/|A(e^jω)|² (a zero-padded FFT of the coefficients) is robust and cheap. However, it misses "shoulder" formants and adds grid and parabolic-interpolation error, which Vallabha & Tuller list as an error source.
- Suggested hybrid: roots provide the candidates, and the envelope provides a prominence and validity check.

**Consolidated rejection rules for candidates (inference).** With the standard bandwidth convention:
1. 50 Hz < F < f_c − 50 Hz (Praat).
2. B below about 400-600 Hz for voiced adult speech. Adult B1-B3 are about 50-223 Hz, and even infant B1 and B2 stay below 400 and 600 Hz (see Q4).
3. F inside per-formant ranges (Snack fmins/fmaxs; see Q3).
4. A minimum Q = F/B, for example ≥ 2-3. Praat's tracker penalises B/F (see Q3), and adult formant Q is about 8-30 (see Q4).

**Proposed per-frame estimation pipeline (inference).**
1. Take the power spectrum of a 20-30 ms frame.
2. Optionally average power over the stereo pair or use the mid signal.
3. Apply frequency-domain pre-emphasis.
4. Compute the band-limited autocorrelation r′[0..p] (formula above), with p = 10-12 and f_c = 5000-5500 Hz. Choose f_c per voice class, or adapt it (see Q4).
5. Run Levinson-Durbin, then root solving.
6. Convert to F and B and apply the rejection rules.
7. Pass the candidates to the tracker (Q3).
8. Produce a confidence score (Q2 and Q3) and a protection mask (Q5).

### Gaps
- Makhoul 1975 full text: the IIT-hosted copy is a scanned PDF that could not be parsed. The selective-LP formulas above are my derivation, not quotations.
- The root-to-frequency/bandwidth routine `formant()` called by Snack is not in the fetched file, so its bandwidth convention is unverified.
- Codec-style conditioning of the autocorrelation (Gaussian lag window, white-noise correction, e.g. in ITU-T speech codecs) was not researched, and no constants were verified.
- I found no published head-to-head comparison of Burg (Praat) and the autocorrelation method specifically for formant accuracy.

## Q2. Failure modes (high-F0 singing, nasals, noise, music mixes) and mitigations (weighted LP, discrete all-pole modelling, true envelope, cepstral smoothing and lifter selection)

### Takeaway
LPC formant estimates are systematically pulled toward strong nearby harmonics ("F0-induced" bias). The best-case error is about f0/4, and it becomes severe for children, for women at high effort, and above all for sopranos. Sopranos also tune R1 to f0 in roughly the 500-1000 Hz range, so "formant" and "harmonic" coincide. All-pole models cannot represent nasal antiresonances, and nothing in LPC tells a vocal tract apart from noise or a mix.

Mitigations with published support:
- DAP: a discrete Itakura-Saito fit to the harmonic samples.
- Cepstral true envelope (TE): iterative max-update cepstral smoothing with a Hamming-shaped lifter.
- TE-LPC: an all-pole fit to the true envelope.
- Weighted LP variants.

For a real-time protector, the practical defence is confidence weighting, plus holding (coasting) the tracks when the analysis is unreliable. This last point is an inference.

### Cited Findings
**High F0**
- The accuracy of formant estimation is "about f0/4" for both spectrographic and LPC methods, described as a best-case estimate: about 60 Hz for a child with an f0 of 250 Hz. "A f0 as high as 500 Hz may occur with high vocal effort in both children and women", and accuracy "would decrease for very young children with a high f0". — [Kent & Vorperian 2018 review, PMC6002811](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)
- LPC bandwidth values are "tentative and potentially highly inaccurate". Estimates for one age-sex group differ by up to a factor of 4. — [Kent & Vorperian 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)
- Chen, Whalen & Shadle synthesised 470,000 stimuli with Praat's default bandwidths. F0-induced formant errors of LPC-based measurement were large and systematic, and a larger sample size does not remove them. — [Chen, Whalen & Shadle 2019, JASA Express Letters, doi 10.1121/1.5103195](https://www.bohrium.com/paper-details/f-0-induced-formant-measurement-errors-result-in-biased-variabilities/812775247039168513-582) (abstract/snippet, full text not read)
- Shadle, Nam & Whalen compared measurement methods on synthetic and natural vowels. All methods except WLP-AME (weighted linear prediction) and the reassigned spectrogram had large errors in the direction of the strongest harmonic. Only manually measured reassigned-spectrogram formants appeared accurate for natural speech. — [Shadle, Nam & Whalen 2016, JASA, record](https://scholar.korea.ac.kr/handle/2021.sw.korea/89679) (abstract/snippet, full text not read)
- Sopranos: when f0 exceeded R1 for normal speech, the tuning line R1 = f0 was followed. — [Joliveau, Smith & Wolfe 2004 (UNSW reprint)](https://www.phys.unsw.edu.au/jw/reprints/Joliveauetal.pdf); [Nature 427:116 abstract](https://www.nature.com/nature/journal/v427/n6970/abs/427116a.html) (abstract/snippet, full text not read)
- Later work by the same group reports R1 raised to about f0 over 500 < f0 < 1000 Hz. R1 adjustment near f0 was seen below C6 in expert and non-expert singers, and some sopranos switch to R2:f0 tuning at higher pitches. — [Garnier et al. 2010 JASA](https://hal.archives-ouvertes.fr/hal-00480078/file/GARNIER-JASA-2010.pdf); [Henrich et al. 2011 JASA](https://hal.archives-ouvertes.fr/hal-00569451/file/Henrich_JASA_2011.pdf) (abstract/snippet, full text not read)

**Discrete all-pole modelling (DAP)**
- DAP fits an all-pole spectrum to a finite set of spectral points, for voiced speech the harmonics, by minimising a discrete Itakura-Saito distance. An iterative algorithm converges to a unique global minimum. DAP gives envelopes "less biased towards the pitch harmonics" than LP. — [El-Jaroudi & Makhoul, "Discrete All-Pole Modeling", IEEE Trans. SP 39(2):411-423, 1991](https://www.scilit.net/publications/bc489254fd19ce6c17b0b60dbd12d391) (abstract/snippet, full text not read)
- DAPHOS, the higher-order-spectra extension, outperformed DAP in additive Gaussian noise (white or coloured) even with unknown noise parameters. — [Akgul & El-Jaroudi, ICASSP 1991](https://research.itu.edu.tr/en/publications/discrete-all-pole-modeling-using-higher-order-spectra/) (abstract/snippet, full text not read)

**True envelope and TE-LPC**
- Röbel & Rodet (DAFx 2005):
  - select the cepstrum-based iterative true-envelope estimator as the most promising algorithm;
  - propose a Hamming window as the cepstral smoothing filter, to remove ringing caused by the rectangular lifter;
  - report "slightly increased computational complexity compared to the standard LPC algorithm" with "significantly improved control over the envelope characteristics";
  - apply it to pitch shifting with envelope preservation in a phase vocoder.
  — [Röbel & Rodet 2005, DAFx archive entry](https://dafx.de/paper-archive/details/EDSTSaO17Gd_0LV03iwDfw); [Open Access copy](https://typeset.io/papers/efficient-spectral-envelope-estimation-and-its-application-30w5wf4s19) (abstract/snippet, full text not read)
- Summaries also report a run-time reduction by a factor of 2.5-11 through sub-sampling and step-size control. Not verified against the paper. — [DAFx archive entry](https://dafx.de/paper-archive/details/EDSTSaO17Gd_0LV03iwDfw)
- How the TE estimator works: it repeatedly smooths the log spectrum and updates it with the maximum of the original spectrum and the current cepstral envelope. — [arXiv:2101.10278 (vocoder survey)](https://arxiv.org/abs/2101.10278) (abstract/snippet, full text not read)
- TE-LPC: first build a band-limited interpolation of the observed spectrum with the true-envelope estimator, then fit an all-pole model to it. This sidesteps all-pole order mismatch and significantly increases spectral flatness for the perceptually important low-order harmonics of voiced speech. — [Villavicencio, Röbel & Rodet, ICASSP 2006](https://hal.archives-ouvertes.fr/hal-01161354) (abstract/snippet, full text not read)
- Röbel, Villavicencio & Rodet (2007, Pattern Recognition Letters):
  - derive upper bounds on the estimator order from the harmonic structure;
  - find LP the weakest estimator;
  - find that the choice between DAP and TE depends on F0 and on the envelope characteristics;
  - report that the TE estimator saturates at about 0.01 dB error.
  — [Röbel, Villavicencio & Rodet 2007](https://www.bohrium.com/paper-details/on-cepstral-and-all-pole-based-spectral-envelope-modeling-with-unknown-model-order/812004242205179905-2594) (abstract/snippet via search, full text not read; the page itself was bot-blocked)

**Nasals, consonants, noise, mixes**
- KARMA models antiformants with ARMA cepstra. Nasals were analysed at fs = 8 kHz with 20 ms Hamming windows, 50 % overlap, ARMA(16,4), N = 20 cepstral coefficients and γ = 0.7. The authors conclude that "antiformant tracking remains challenging". — [KARMA](https://ar5iv.labs.arxiv.org/html/1107.0076)
- Praat's tracker only makes sense where the whole formant contour is meaningful, mainly vowels and diphthongs. Some consonants have fewer than three formant values. — [Praat Formant: Track](https://www.fon.hum.uva.nl/praat/manual/Formant__Track___.html)
- Spectral-envelope estimation for polyphonic (not only monophonic) signals exists as a patented frequency-domain method (title only consulted). — [US5870704A](https://patents.google.com/patent/US5870704A/en)
- Time-varying weighted and quasi-closed-phase LP has been proposed for formant tracking (title only consulted). — [Time-Varying Quasi-Closed-Phase Analysis for Accurate Formant Tracking in Speech Signals, arXiv:2308.16540](https://arxiv.org/abs/2308.16540)

### Inferences
**Lifter selection for cepstral smoothing and TE (inference).** Harmonics sample the envelope every f0 Hz. By the sampling theorem applied along frequency, envelope detail can be recovered only up to a quefrency of 1/(2·f0) seconds, i.e. a lifter cutoff n_c ≈ fs/(2·f0) cepstral samples. A larger n_c lets the harmonic comb leak into the envelope, which is the "locking to harmonics" failure. A much smaller n_c merges formants. Examples at 48 kHz:

| f0 | n_c |
|---|---|
| 110 Hz | ≈ 218 |
| 220 Hz | ≈ 109 |
| 440 Hz | ≈ 55 |
| 880 Hz | ≈ 27 |

Use a Hamming-shaped lifter as Röbel & Rodet propose, and iterate the max-update until the spectrum exceeds the envelope by no more than a small tolerance. I did not verify the stopping value used in the paper. The 2007 order-bound result is the published counterpart of this argument, but I could not read its exact formula.

**High-F0 policy for a protector (inference).**
- Track f0 (see Q3).
- Above roughly f0 ≈ 350-400 Hz, harmonic spacing exceeds adult B1-B3 (50-223 Hz) by more than 2×, and the f0/4 error floor exceeds about 90-100 Hz. Lower the formant-track confidence there, and switch protection from "discrete formant tracks" to "harmonic-envelope protection": limit reduction on harmonic peaks that lie on the TE or DAP envelope.
- Soprano R1 = f0 tuning means the strongest harmonic is a resonance. A resonance suppressor must not treat it as a "static resonance".

**Weighted LP (inference).** Temporally weighted LP (SWLP, QCP, WLP-AME) weights the prediction error in time. Its normal equations need a weighted time-domain covariance, which cannot be obtained from one frame's power spectrum. It therefore needs a parallel time-domain path (decimated buffer, plus glottal-closure estimates for QCP). It reduces harmonic bias but costs more code and CPU than TE-LPC or DAP computed from the existing STFT magnitude.

**Nasals and consonants (inference).**
- All-pole LPC will place poles to approximate zeros, so the tracks jump. Use a low-energy or low-harmonicity gate and coast the Kalman state (Q3) rather than following.
- Optionally use a low-order zero term, ARMA as in KARMA, only if CPU allows; KARMA itself reports antiformant tracking as unreliable.
- During sibilants and fricatives, set formant confidence to 0. A de-essing-like reduction is then not blocked by stale formant protection.

**Noise and full mixes (inference).** The LPC or TE envelope of a mix is not a vocal-tract transfer function. Gate formant protection with voicing strength and harmonicity (Q3). In a "full mix" mode, either disable it or apply it only with a vocal-presence confidence. This failure mode had no direct published quantification in the sources found.

### Gaps
- Full texts of Röbel & Rodet 2005, Villavicencio et al. 2006 and Röbel et al. 2007 could not be retrieved (bot protection, expired certificate, scanned PDF). The exact TE stopping threshold, the exact order rule and the speed-up constants are unverified.
- The original TE source, commonly attributed to Imai & Abe, was not confirmed.
- No numbers were retrieved on formant-tracking accuracy in noise, in reverberant speech or in polyphonic mixes.
- The QCP and time-varying QCP parameters (weighting function shape, quotients) could not be read: the PDF did not parse.

## Q3. Tracking over time: continuity constraints, dynamic programming, Kalman filters, frame-to-frame limits, voicing and speech-presence detection

### Takeaway
There are two families of trackers:
- Candidate selection by DP/Viterbi (Praat, ESPS/Snack). Costs penalise deviation from nominal frequencies, wide bandwidths and frequency jumps. The global optimum needs look-ahead.
- Kalman tracking (KARMA). Causal forward filtering is possible in real time. It uses a process noise of about 320 Hz s.d. per 10 ms frame for frequencies and 100 Hz for bandwidths, and it coasts on prediction alone through silence.

A plugin-friendly hybrid (inference): assign the current frame's root candidates by a Praat/Snack-like cost relative to the Kalman prediction, update the Kalman filter with them, and gate everything with a Praat-style voicing decision.

### Cited Findings
**Praat Viterbi tracker ("Formant: Track...")**
- Suggested references are F1 = 550, F2 = 1650, F3 = 2750, F4 ≈ 3850 and F5 ≈ 4950 Hz (female averages). The worked example uses frequency cost 1.0 per kHz, bandwidth cost 1.0 and transition cost 1.0 per octave. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Formant__Track___.html)
- The cost per track (shown for track 3) is:

  Cost3 = Σ_i frequencyCost·|F3_i − refF3|/1000 + Σ_i bandwidthCost·B3_i/F3_i + Σ_(i=1..N−1) transitionCost·|log2(F3_i/F3_(i+1))|

  The total over all tracks is minimised by a multi-plane Viterbi search. With 5 formants per frame and 3 tracks there are 10 candidate combinations per frame. Three tracks require at least 3 candidates in every frame. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Formant__Track___.html)

**ESPS / Snack DP tracker (code)**
- Nominal frequencies and bounds:
  - `fnom[] = {500,1500,2500,3500,4500,5500,6500}`
  - `fmins[] = {50,400,1000,2000,2000,3000,3000}`
  - `fmaxs[] = {1500,3500,4500,5000,6000,6000,8000}`
  — [Snack jkFormant.c](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c)
- From a nominal F1, the arrays are regenerated as:
  - fnom[i] = (2i+1)·f1
  - fmins[i] = fnom[i] − (i+1)·f1 + 50
  - fmaxs[i] = fnom[i] + i·f1 + 1000
  — [Snack jkFormant.c](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c)
- Cost constants:

  | Constant | Value | Meaning |
  |---|---|---|
  | MISSING | 1 | delta-Hz cost of a missing formant |
  | NOBAND | 1000 | bandwidth cost of a missing formant |
  | DF_FACT | 20.0 | proportional frequency-change cost |
  | DFN_FACT | 0.3 | proportional deviation from nominal |
  | BAND_FACT | 0.002 | cost per Hz of bandwidth |
  | F_BIAS | 0.000 | bias toward low-frequency poles |
  | F_MERGE | 2000.0 | cost of mapping F1 and F2 to the same pole; disabled as written, because merging is turned off when F_MERGE > 1000 |
  | MAXCAN | 300 | maximum candidate mappings |

  A commented-out DF_FACT = 80.0 is meant for use with a "good stationarity function". — [Snack jkFormant.c](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c)
- Cost terms:
  - local cost DFN_FACT·|f − fnom|/fnom per formant;
  - bandwidth cost BAND_FACT·ΣB;
  - transition cost (2·|f_cur − f_prev|/(f_cur + f_prev))², squared so large jumps cost much more, scaled by DF_FACT·(rms/rmsmax). This lowers the cost of jumps in weak frames.
  The factors are normalised by sampling rate and frame interval. — [Snack jkFormant.c](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c)

**KARMA Kalman tracker (Mehta, Rudoy & Wolfe)**
- State: I formant frequency and bandwidth pairs, plus J antiformant pairs.
- Process model: x_(t+1) = F·x_t + w_t. F is estimated per utterance from first-pass WaveSurfer tracks; prior work used the identity, i.e. a random walk.
- Process noise: Q diagonal, with s.d. about 320 Hz for centre frequencies and 100 Hz for bandwidths, "empirically found to follow temporal variations of speech articulation". KARMA sets no hard jump limit.
- Initialisation: μ0 = (500, 1500, 2500, 80, 120, 160) Hz, with Σ0 = Q.
— [KARMA](https://ar5iv.labs.arxiv.org/html/1107.0076)
- Observation model: y_t = h(x_t) + v_t, made of the first N cepstral coefficients excluding C0, using the C_n formula from Q1. Measurement noise is R diagonal with R_nn = 1/n. — [KARMA](https://ar5iv.labs.arxiv.org/html/1107.0076)
- EKF Jacobians:
  - ∂C_n/∂f_i = −(4π/fs)·exp(−π·n·b_i/fs)·sin(2π·n·f_i/fs)
  - ∂C_n/∂b_i = −(2π/fs)·exp(−π·n·b_i/fs)·cos(2π·n·f_i/fs)
  The EKF compared favourably with a particle filter. — [KARMA](https://ar5iv.labs.arxiv.org/html/1107.0076)
- Silence: tracks are "coasted" by zeroing the Kalman gain with a diagonal 0/1 matrix, so only prediction runs. Absent tracks can be dropped and later re-initialised from μ0 and Σ0. Speech/non-speech came from TIMIT labels; there is no built-in voicing detector. — [KARMA](https://ar5iv.labs.arxiv.org/html/1107.0076)
- Real time: "forward filtering alone can be used for real-time processing", at the cost of larger uncertainty. No runtime figures are given. — [KARMA](https://ar5iv.labs.arxiv.org/html/1107.0076)
- VTR configuration: fs = 7 kHz, 20 ms Hamming windows with 50 % overlap, γ = 0.7, ARMA(12,0) via autocorrelation LPC, N = 15, 3 formants. — [KARMA](https://ar5iv.labs.arxiv.org/html/1107.0076)
- The INTERSPEECH 2007 precursor already used a Kalman filter with linear-predictive cepstral coefficients as observations. — [Rudoy et al. 2007](https://www.isca-archive.org/interspeech_2007/rudoy07_interspeech.html) (abstract/snippet, full text not read)

**Voicing and pitch defaults (Praat "Sound: To Pitch (ac)")**
- Standard values:

  | Setting | Value |
  |---|---|
  | Pitch floor | 75 Hz |
  | Pitch ceiling | 600 Hz |
  | Max candidates | 15 |
  | Silence threshold | 0.03 |
  | Voicing threshold | 0.45 |
  | Octave cost | 0.01 per octave |
  | Octave-jump cost | 0.35 |
  | Voiced/unvoiced cost | 0.14 |

  — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Pitch__ac____.html)
- Snack gates LPC analysis by frame RMS > 1.0. — [Snack jkFormant.c](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c)

### Inferences
**Latency (inference).** Viterbi with D frames of look-ahead adds D·hop latency, for example 4 × 256 samples = 1024 samples. A forward Kalman filter, or a greedy per-frame assignment, adds none beyond the STFT. For a plugin, use causal tracking. Optionally run a short fixed-lag smoother only for the display.

**Process noise per hop (inference, computed).** KARMA's s.d. of 320 Hz per 10 ms step scales, for a random walk, as 320·√(hop/10 ms):

| Hop | Hop duration | s.d. |
|---|---|---|
| 256 at 192 kHz | 1.33 ms | ≈ 117 Hz |
| 512 at 192 kHz | 2.67 ms | ≈ 165 Hz |
| 256 at 44.1 kHz | 5.8 ms | ≈ 244 Hz |
| 512 at 44.1 kHz | 11.6 ms | ≈ 345 Hz |

Bandwidth s.d. scales from 100 Hz in the same way.

**Hybrid assignment (inference).**
1. Collect the frame's root candidates and keep them ordered by frequency.
2. Enumerate monotone assignments of 4 tracks to up to 6 candidates: C(6,4) = 15 combinations, the same combinatorics as Praat's 10 for 5 candidates and 3 tracks.
3. Score each assignment with:
   - DFN_FACT·|f − fnom|/fnom, or Praat's |F − ref|/1000;
   - BAND_FACT·B, or Praat's B/F;
   - a transition term measured against the Kalman prediction rather than the previous raw value, e.g. ((f − f̂)/σ_pred)² or Snack's squared relative change;
   - MISSING or NOBAND for unassigned tracks.
4. Feed the winner to the Kalman update. Coast when no candidate passes the gates.

Snack's RMS-relative weighting of the transition term (cheaper jumps in weak frames) is worth copying.

**Voicing and speech-presence gate (inference).** The full-band inverse DFT of the same power spectrum gives the normalised autocorrelation r[τ]/r[0]. Take its maximum for τ in [fs/600, fs/75] as the voicing strength, and compare it with Praat's 0.45. Compare frame peak or energy with 0.03 of a running maximum, Praat's silence threshold, used here as a relative level. Praat's own voiced/unvoiced decision also includes window-autocorrelation normalisation and path costs not documented on the fetched page; see the Gaps.

Confidence:

c_t = voicing × (1 − sibilance indicator) × bandwidth plausibility × innovation consistency

**Bounds and nominals (inference).** Use Snack's regeneration formulas with a voice-class F1 nominal, for example 500 Hz for low voices and 550 Hz for higher voices. Computed for f1 = 500: fnom = 500/1500/2500/3500/4500 Hz; fmins = 50/550/1050/1550/2050 Hz; fmaxs = 1500/3000/4500/6000/7500 Hz.

### Gaps
- No source found for physiological maximum formant velocities (Hz/ms) to set hard per-frame jump limits. Only cost-based (Praat, Snack) and noise-based (KARMA) soft limits were found.
- Talkin (1987, "Speech formant trajectory estimation using dynamic programming with modulated transition costs") was not read. Only the code was inspected; the code modulates transition costs by RMS, not by a stationarity function.
- The exact Praat voiced/unvoiced decision formula (Boersma 1993) is not on the fetched page.

## Q4. Typical formant frequency and bandwidth ranges for men, women, children and singing, including the singer's formant cluster near 2.5-3.5 kHz

### Takeaway
Use these defaults:
- Ceilings of 5000 Hz for men, 5500 Hz for women and 8000 Hz for young children.
- Nominal formants of about (2n−1)×500-550 Hz.
- First-three-formant ranges of roughly F1 270-1200 Hz, F2 900-3600 Hz and F3 2300-4300 Hz across 4-year-olds to adults. These are the child and 18-year-old data below; adult averages were not retrieved.
- Adult bandwidths: B1 50-140 Hz, B2 62-149 Hz, B3 67-223 Hz, wider in women and children.
- Classical male singers, and to a lesser extent altos, show a "singer's formant": a clustered F3-F5 peak near 2.5-3 kHz that rises slightly with voice classification.
- Sopranos instead tune R1 (and sometimes R2) to f0 at high pitch.

### Cited Findings
**Ceilings and references**
- Praat ceilings: male 5000 Hz, female 5500 Hz, young child 8000 Hz, all varying widely between speakers. — [Praat manual](https://www.fon.hum.uva.nl/praat/manual/Sound__To_Formant__burg____.html)
- Praat female reference averages: 550, 1650, 2750, about 3850 and about 4950 Hz. — [Praat Formant: Track](https://www.fon.hum.uva.nl/praat/manual/Formant__Track___.html)
- Snack nominal formants: 500/1500/2500/3500/4500 Hz, with bounds as in Q3. — [Snack jkFormant.c](https://sources.debian.org/src/snack/2.2.10.20090624%2Bdfsg-1/generic/jkFormant.c)

**Children and young adults (Kent & Vorperian review, Table 1; data from S. Lee et al. 1999 and Vorperian & Kent 2007)**

| Group | F1 (Hz) | F2 (Hz) | F3 (Hz) |
|---|---|---|---|
| 4-year-olds | 480-1200 | 1700-3600 | 3400-4300 |
| 6-year-olds | 350-1200 | 1500-3200 | 3300-3700 |
| 12-year-old boys | 325-900 | 1300-2700 | 2700-3300 |
| 12-year-old girls | 375-950 | 1600-3000 | 3000-3500 |
| 18-year-old boys | 270-750 | 900-2300 | 2300-3000 |
| 18-year-old girls | 350-900 | 1300-2800 | 2700-3400 |

F4 "is rarely reported for children". — [Kent & Vorperian 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)

**Measurement spread**
- Cross-study mean differences reach about 500 Hz (men's F2 of /u/), 400 Hz (women's F1 of /æ/) and 700 Hz (women's F2 of /u/). Repeated measurements in Hillenbrand et al. (1995) differed by 12-60 Hz. — [Kent & Vorperian 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)

**Bandwidths (adults; Kent & Vorperian, Table 5)**

| Study | B1 (Hz) | B2 (Hz) | B3 (Hz) |
|---|---|---|---|
| Bogert 1953 (men) | 130 | 100 | 185 |
| Childers & Wu 1993 | 140 | 149 | 223 |
| Dunn 1961 | 50 | 64 | 115 |
| Fant 1962 (Swedish) | 48 | 50 | 98 |
| House & Stevens 1958 | 52 | 62 | 67 |

The English adult range is B1 50-140, B2 62-149 and B3 67-223 Hz. — [Kent & Vorperian 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)

**Bandwidths (children and trends)**
- Ages 4-25 months: B1 falls from 350 to 170 Hz and B2 from 671 to 360 Hz (Robb et al. 1997).
- Ages 6-10: B1 and B2 about 190 Hz, B3 263 Hz (Whiteside & Hodgson 1999).
- Infants: vowel-like sounds have B1 < 400 Hz and B2 < 600 Hz (Oller et al. 2010).
- Tentative trend: about 400 Hz in infants, about 200 Hz at 6-10 years and about 50-200 Hz in adults, with women wider than men. Q is about 8-30 for adult male F1-F3 and 2-7 for infant F1-F2.
— [Kent & Vorperian 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)

**Bandwidth formulas and accuracy**
- Hawks & Miller (1995, JASA 97:1343-1344) give regression equations that estimate vowel formant bandwidth from formant centre frequency only (coefficients not retrieved). — [Praat bibliography entry](https://www.fon.hum.uva.nl/praat/manual/Hawks___Miller__1995_.html); [WUSTL record](https://profiles.wustl.edu/en/publications/a-formant-bandwidth-estimation-procedure-for-vowel-synthesis-4372/) (abstract/snippet, full text not read)
- Bandwidth estimation accuracy is reported as about half that of centre-frequency estimation. — [Mehta et al. 2015 (UCL Discovery PDF)](https://discovery-pp.ucl.ac.uk/id/eprint/1462295/4/1.4906840.pdf) (abstract/snippet, full text not read)

**Singing**
- The singer's formant is "a prominent spectrum envelope peak near 3 kHz" in voiced sounds of classical operatic singers, attributed mainly to a clustering of F3, F4 and F5. Its centre frequency rises slightly with the voice classification's pitch range. Its level relative to the F1 peak varies with vowel, vocal loudness and other factors. — [Sundberg 2001, J. Voice 15(2):176-186, abstract](https://read.qxmd.com/read/11411472/level-and-center-frequency-of-the-singer-s-formant) (abstract/snippet, full text not read)
- Sundberg cautions that with a loose definition ("peak near 3 kHz"), nearly all vowel sounds possess a singer's formant, and that F4 is particularly sensitive to envelope details near 3 kHz. — [Sundberg 1995, STL-QPSR 36(2-3):83-96](https://www.speech.kth.se/qpsr/1995/1995_36_2-3_083-096.pdf) (snippet via search; the PDF is scanned and could not be parsed)
- The singer's-formant frequency differs significantly between male and female voices (p < 0.05). — [ICPhS 1995 paper](https://www.coli.uni-saarland.de/Phonetics/icphs/ICPhS1995/13_ICPhS_1995_Vol_1/p13.1_238.pdf) (abstract/snippet, full text not read)
- LTAS studies of singers report a singer's-formant energy peak around 2,500 Hz, with a second peak around 8,000 Hz. One reports energy concentration at 2.2-3.4 kHz (with a second region at 7.5-8.4 kHz) for tenors and baritones in head register. — [KoreaMed LTAS article](https://synapse.koreamed.org/articles/1158251); [BVS record "The Singer's Formant and Speaker's Ring Resonance: A Long-Term Average Spectrum Analysis"](https://search.bvsalud.org/gim/resource/pt/wpr-62423) (abstract/snippet, full text not read; attribution between these two records not verified)
- Soprano R1 = f0 tuning over about 500-1000 Hz, and R2:f0 tuning at higher pitches: see Q2. — [Joliveau et al. 2004](https://www.phys.unsw.edu.au/jw/reprints/Joliveauetal.pdf); [Garnier et al. 2010](https://hal.archives-ouvertes.fr/hal-00480078/file/GARNIER-JASA-2010.pdf); [Henrich et al. 2011](https://hal.archives-ouvertes.fr/hal-00569451/file/Henrich_JASA_2011.pdf)

### Inferences
**Uniform-tube check (inference, computed).** With Aalto's c ≈ 350 m/s and L = 0.17 m, a uniform quarter-wave tube gives F_n = (2n−1)·c/(4L) = (2n−1)·514.7 Hz, i.e. 515, 1544, 2574, 3603 and 4632 Hz. This is the pattern behind both Snack's (2n−1)·500 and Praat's (2n−1)·550 nominal values. Scale the nominals and ceiling by the voice class: the ceiling ratios are 1.1 for female/male and 1.6 for child/male.

**Track bounds for a protector (inference).** For adult voices, allow:
- F1 in 200-1200 Hz;
- F2 in 550-3000 Hz;
- F3 in 1500-4000 Hz;
- F4 in 2500-5000 Hz.

These are the Snack-style regenerated bounds, widened toward the child data. Expected bandwidths are 50-250 Hz, so the protection-region width should be max(B_i, tracking-error allowance) (see Q5).

**Singer's formant (inference).** For classical male and alto singing, treat 2.2-3.4 kHz as a possible broad cluster region. Because it is defined as a peak near 3 kHz across vowels, a static-versus-moving discriminator would classify it as "static". The protector should therefore exempt, or cap reduction on, a broad stationary peak (several hundred Hz wide) in that region when voicing is high. Truly static narrow resonances (Q well above the formant Q of 8-30) remain reducible.

### Gaps
- Hillenbrand et al. (1995) and Peterson & Barney (1952) per-group mean formant values for men and women were not retrieved. The data set is available at [github.com/santiagobarreda/hillenbrand_et_al_1995](https://github.com/santiagobarreda/hillenbrand_et_al_1995) and the author's site.
- The Hawks & Miller coefficients were not retrieved.
- Singer's-formant centre frequency per voice type (bass, baritone, tenor, alto) in Hz was not retrieved.
- A search summary claimed that sopranos have no singer's formant and altos a weaker one; this was not verified against a primary source.
- No source was retrieved for typical F4 and F5 bandwidths, or for formant ranges in belting or pop singing.

## Q5. How published resonance- and formant-preserving processors (pitch shifters, de-essers, resonance suppressors) protect formants, and measurable criteria

### Takeaway
- Pitch shifters preserve formants by estimating the spectral envelope (true envelope, cepstral or LPC) and keeping it fixed while the harmonics move.
- One vendor de-esser (Waves Sibilance) claims to separate "vowels and formants" from sibilant components.
- The leading resonance suppressor's public manual (oeksound soothe2) does not describe any formant protection. It offers user-shaped sensitivity, frequency-dependent attack, delta and band listen, and M/S linking.

I found no published, measurable formant-protection criterion for resonance suppressors. The closest objective yardsticks come from the formant-tracking and envelope literature: formant RMSE against reference tracks, the f0/4 accuracy floor, envelope error in dB, and spectral flatness at the harmonics.

### Cited Findings
**Pitch shifters**
- Röbel & Rodet's true-envelope estimator is applied to pitch shifting with envelope preservation in a phase vocoder. The paper identifies the main problems of that setting and proposes "a simple yet efficient remedy". — [Röbel & Rodet 2005](https://dafx.de/paper-archive/details/EDSTSaO17Gd_0LV03iwDfw) (abstract/snippet, full text not read)

**De-essers**
- Waves Sibilance: Waves says it uses "Organic ReSynthesis" spectral filters to separate a voice's vowels and formants from the sibilant artifacts, identifying the vocal components rather than just frequency bands. This is vendor material only. — [Waves Sibilance tutorial](https://www.waves.com/how-to-de-ess-vocals-sibilance-plugin-tutorial) (vendor claim; snippet via search)
- By contrast, Logic Pro's DeEsser is described as a frequency-specific compressor acting on a particular band. — [Apple Logic Pro help](https://help.apple.com/logicpro/mac/10.4.5/en.lproj/lgcef1bec850.html) (snippet via search)

**Resonance suppressor (oeksound soothe2 manual)**
- Soothe2 analyses the incoming signal for resonances and applies reduction automatically. The manual does not mention formants. — [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- Band sensitivity "controls the selected band's weight of processing". The process does not strictly follow the user curve but is "more sensitive to the frequency areas that are 'boosted'". — [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- Attack: "a high attack value results in a slower response". "The attack speed is always relatively faster on high frequencies". — [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- Delta monitors the removed signal. "Band listen is essentially the delta of an individual frequency band". — [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- Resolution "eco roughly halves the CPU usage" but can introduce artifacts with fast-changing material. Higher oversampling gives "better frequency resolution for the processor to distinguish resonances". — [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- M/S mode with 100 % link is suggested as a starting point for complex stereo material. At 100 % link the channels are summed for analysis. — [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- Depth can reach up to 60 dB notches at the extreme. Higher sharpness gives deeper, narrower cuts and can sound distorted. Selectivity acts like a threshold that picks only the most prominent resonances. — [soothe2 manual (via search summary)](https://oeksound.com/manuals/soothe2/)
- In soothe 3, Selectivity and Sharpness were merged into a single "Detail" control. — [Sound On Sound review, soothe 3](https://www.soundonsound.com/reviews/oeksound-soothe-3?amp) (snippet via search)

**Objective yardsticks from the literature**
- Formant RMSE on the VTR database (516 utterances, speech frames only):

  | Formant | KARMA | WaveSurfer | Praat |
  |---|---|---|---|
  | F1 | 114 Hz | 170 Hz | 185 Hz |
  | F2 | 226 Hz | 276 Hz | 254 Hz |
  | F3 | 320 Hz | 383 Hz | 303 Hz |
  | Overall | 220 Hz | 276 Hz | 247 Hz |

  — [KARMA, Table III](https://ar5iv.labs.arxiv.org/html/1107.0076)
- On synthetic VTRsynth: KARMA 29/53/64 Hz (overall 48), WaveSurfer 37/60/54 Hz (overall 50), Praat 58/123/130 Hz (overall 104). — [KARMA, Table IV](https://ar5iv.labs.arxiv.org/html/1107.0076)
- On VTRsynthf0: KARMA overall 53 Hz, WaveSurfer 58 Hz, Praat 95 Hz. — [KARMA, Table V](https://ar5iv.labs.arxiv.org/html/1107.0076)
- Formant measurement accuracy floor of about f0/4; repeated-measurement differences of 12-60 Hz. — [Kent & Vorperian 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6002811/)
- TE-LPC evaluated by spectral flatness at the low-order harmonics. — [Villavicencio, Röbel & Rodet 2006](https://hal.archives-ouvertes.fr/hal-01161354) (abstract/snippet, full text not read)
- TE envelope error saturating at about 0.01 dB. — [Röbel et al. 2007](https://www.bohrium.com/paper-details/on-cepstral-and-all-pole-based-spectral-envelope-modeling-with-unknown-model-order/812004242205179905-2594) (abstract/snippet, full text not read)

### Inferences
**Three protection strategies for SPECTRAIR (inference), which can be combined.**
1. **Envelope-referenced detection.** Define "resonance excess" as the short-term spectrum minus a vocal-tract envelope (TE, DAP or TE-LPC of order p). Formants are then part of the reference and produce no excess. Narrow static peaks that the low-order envelope cannot follow still stick out. Risk: an LPC envelope will spend a pole on a strong static resonance, absorbing it. Mitigation: use a fixed low order, a TE lifter tied to f0, or method 3.
2. **Tracked-formant protection mask.** Build
   M(f) = max_i c_t·exp(−(f − F_i)²/(2·σ_i²))
   with σ_i = max(B_i, e_i), where e_i is a tracking-error allowance (for example ≈ 100/200/300 Hz for F1/F2/F3, after the KARMA VTR RMSE, or ≥ f0/4). Scale the suppressor's dB reduction by (1 − ρ·M(f)), with ρ the user "formant protection" amount.
3. **Static-versus-moving discrimination.** Keep a slow (about 1-3 s) average of the log spectrum or envelope over voiced frames. Formants smear out across phonemes, while static resonances (room, microphone, body) stay as stationary narrow peaks. Allow full reduction where short-term excess coincides with long-term excess and the peak frequency has not followed a formant track. Apply the singer's-formant exception (Q4) and the soprano/high-f0 exception (Q2).

**Measurable acceptance criteria to adopt (inference; no published standard found).**
1. **Formant-band level change on clean vocal corpora** (e.g. VocalSet): the mean and worst-case level difference, processed minus dry, within ±σ_i of the reference formant tracks. Target, for example, ≤ 0.5 dB worst-band. Roadmap item A4 states the current worst band is −1.4 dB on VocalSet.
2. **Formant displacement:** run the same tracker on input and output. The median |ΔF1..3| should stay below the tracker's own repeatability (about 12-60 Hz) or below f0/4.
3. **Static-resonance reduction retained:** mix synthetic fixed peaks (e.g. +6 dB, Q 5-30) under vocals. Measure their reduction with protection off and on, and require only a small loss, for example ≤ 10-20 %.
4. **Envelope distance:** log-spectral distance between the TE envelopes of input and output over voiced frames, reported separately per formant region.
5. **CPU and latency:** formant analysis adds zero latency when it is causal (Q3). Estimated cost for p = 12 at about 190 frames/s per channel: about 1.7 k multiply-adds for the autocorrelation, about 144 for Levinson and about 17 k flops for a 12th-order root solve per frame, i.e. a few Mflop/s, small next to the FFTs.

### Gaps
- No technical documentation or paper was found on how commercial resonance suppressors (soothe2/3, Smooth Operator, Gullfoss and others) or de-essers detect or protect formants. Waves' description is marketing only.
- No published objective metric specific to "formant preservation by dynamic resonance suppression" was found. The criteria above are proposals.
- The exact envelope-preservation procedure and the "remedy" in Röbel & Rodet 2005 could not be read.

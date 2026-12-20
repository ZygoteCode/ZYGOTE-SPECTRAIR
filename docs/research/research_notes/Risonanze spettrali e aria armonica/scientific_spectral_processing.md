# Scientific literature: STFT-domain artifacts, spectral gain smoothing and resonance detection for a real-time dynamic resonance suppressor (ZYGOTE SPECTRAIR)

Status: complete research notes (about 40 web searches/fetches, 2026-12-20). They feed `docs/research/scientific_literature.md`.

How to read this file:
- Every work has an ID [Wn]. Tags: [PEER-REVIEWED], [CONFERENCE], [PREPRINT], [THESIS], [BOOK]. Patents are marked [PATENT] (not scientific sources, listed for IP awareness only).
- Each entry says whether the full text was read, only the abstract, or only a search-result summary/reference-list citation ("citation only").
- Sourced facts are under "Cited Findings". Our own real-time (RT) assessments, cost/latency estimates and proposed experiments are under "Inferences", keyed by the same [Wn] IDs. Latency/CPU numbers in "Inferences" are back-of-envelope estimates, not measurements.

---

## 1. Required starting works: verification and technical content

### Takeaway
All five required works were located. The fourth title, "Residual Noise Suppression Using Psychoacoustic Criteria", is a EUROSPEECH 1997 paper by Haulick, Linhard and Schrogmeier (not Virag 1999, not Tsoukalas et al. 1997; both of those were verified separately). Full text was read for Yu-Mallat-Bacry, Lu-Loizou and Grachten-Deruty-Tanguy; only abstracts were available for Lukin-Todd and Haulick et al. The most directly relevant work for SPECTRAIR is Grachten et al. (ISMIR 2019): a published, fully described detector ("resonance = positive deviation of a loudness-weighted spectrum from its smoothed version") with a single attenuation knob, validated with 15 professional engineers.

### Cited Findings

#### [W1] Lukin & Todd (2007) — [CONFERENCE] — abstract only
- Exact reference: Alexey Lukin (Moscow State University) and Jeremy Todd (iZotope), "Suppression of Musical Noise Artifacts in Audio Noise Reduction by Adaptive 2-D Filtering", AES 123rd Convention, New York, October 2007, convention paper 7168 (AES E-Library id 14226). — [AES E-Library](https://www.aes.org/e-lib/browse.cfm?elib=14226); [MSU lab publication list](https://imaging.cs.msu.ru/en/research/audio/noise)
- Problem: musical noise left by spectral-subtraction-type noise reduction; time-smoothing remedies create "noise echoes". — [AES abstract](https://www.aes.org/e-lib/browse.cfm?elib=14226)
- Model (abstract level only): a 2-D (time x frequency) filter on the time-frequency spectrum adapted from the Non-Local Means image denoising algorithm, reported to reduce musical noise without the "noise echo" artifacts of time-smoothing. Patch shape, similarity measure, weights, causality and CPU cost are NOT available to us (paywalled). — [AES abstract](https://www.aes.org/e-lib/browse.cfm?elib=14226)
- Context: the MSU lab describes musical noise as "a series of random energy bursts on a time-frequency plane" and works on 2-D smoothing and multiresolution STFT. Related: Lukin & Todd, "Adaptive Time-Frequency Resolution for Analysis and Processing of Audio", AES 120th Convention, Paris, May 2006, paper 6717; Tkachenko & Lukin, "A multiresolution spectral subtraction algorithm for noise suppression in audio signals", DSPA 2010. — [MSU lab page](https://imaging.cs.msu.ru/en/research/audio/noise)

#### [W2] Yu, Mallat & Bacry (2008) — [PEER-REVIEWED] — full text read
- Exact reference: Guoshen Yu, Stéphane Mallat, Emmanuel Bacry, "Audio Denoising by Time-Frequency Block Thresholding", IEEE Transactions on Signal Processing, vol. 56, no. 5, pp. 1830–1839, May 2008, DOI 10.1109/TSP.2007.912893. — [PDF on Mallat's site](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Problem: "diagonal" estimators (each STFT coefficient's gain computed only from that coefficient: empirical Wiener, power subtraction, hard/soft thresholding) leave isolated coefficients with gain near 1, heard as musical noise; "non-diagonal" estimators (Ephraim-Malah decision-directed, Cohen's non-causal estimator) depend on empirically fixed regularisation parameters. — [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Framework: STFT as a tight frame (square-root Hann window, hop u = K/2, redundancy A = 2); estimate f̂[n] = (1/A) Σ_{l,k} a[l,k] Y[l,k] g_{l,k}[n]. Oracle gain a = 1 − 1/(ξ+1), a-priori SNR ξ = |F|²/σ². Empirical Wiener: a = (1 − 1/(ξ̂+1))₊ with ξ̂ = γ − 1, γ = |Y|²/σ². Generalised power subtraction: a = (1 − λ[1/(ξ̂+1)]^{β1})₊^{β2}. Decision-directed SNR: ξ̂[l,k] = α ξ̃[l−1,k] + (1−α)(γ[l,k] − 1)₊. — [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Block thresholding: one gain per rectangular time-frequency block B_i, a_i = (1 − λ/(ξ̂_i + 1))₊ with ξ̂_i = mean_{B_i}|Y|² / mean_{B_i}σ² − 1 (equivalently a_i = (1 − λ σ̄²_i / Ȳ²_i)₊). λ is set so that the probability of keeping pure noise, Prob{ε̄² > λσ²}, equals δ = 0.1%, because "with a residual noise probability δ ≈ 0.1%, musical noise is hardly perceptible" in their psychoacoustic tests. Table I: block size B# = 4, 8, 16, 32, 64, 128 coefficients gives λ = 4.7, 3.5, 2.5, 2.0, 1.8, 1.5. — [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Adaptivity: 15 block shapes L x W, L ∈ {8, 4, 2} frames and W ∈ {16, 8, 4, 2, 1} bins, inside 8 x 16 macroblocks; per macroblock the shape minimising Stein's Unbiased Risk Estimate (SURE) is chosen. Long fixed blocks spread attenuation over onsets ("pre-echo", muffled attacks); adaptive blocks become short at onsets and narrow-horizontal on harmonics. Statistics: 8x16 most frequent; 8x1 frequent on the oboe recording (narrow harmonics); 2x16 on speech (transients). — [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Post-processing: second, non-diagonal Wiener pass ã = |F̂|²/(|F̂|² + σ²) computed from the block-thresholded estimate (≈ +0.2 dB SNR) and a floor ã_M = max(ã, a0) to keep a masking noise. — [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Results: windows 50 ms (music, 11 kHz) and 20 ms (speech, 16 kHz), half overlap; mean SNR gain over MMSE-LSA ≈ 0.9 dB (partial removal) and 0.8 dB (maximum removal); 200 listeners preferred block thresholding for music; power subtraction got <4% of top-ranking votes, the main complaint being musical noise. — [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Limits (from the model): needs a known/estimated noise variance; SURE assumes Gaussian noise; blocks extend up to 8 frames in time (non-causal). — [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)

#### [W3] Lu & Loizou (2008) — [PEER-REVIEWED] — full text read
- Exact reference: Yang Lu, Philipos C. Loizou, "A geometric approach to spectral subtraction", Speech Communication, vol. 50, no. 6, pp. 453–466, 2008, DOI 10.1016/j.specom.2008.01.003. — [PDF, UT Dallas](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf)
- Problem: power spectral subtraction produces musical noise (isolated random peaks after half-wave rectification, high variance of the a-posteriori SNR) and assumes the cross term 2|X||D|cos(θX − θD) is zero, which is false over 20–30 ms frames. — [Lu & Loizou 2008](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf)
- Model: |Y|² = |X|² + |D|² + 2|X||D|cos(θX − θD). Relative cross-term error ε = |2√ξ c_XD / (1 + ξ + 2√ξ c_XD)|, maximal near ξ = 1 (0 dB), large within roughly [−20, 20] dB. Exact gain H_GA = a_X/a_Y = sqrt((1 − c_YD²)/(1 − c_XD²)) with c_YD = (γ + 1 − ξ)/(2√γ), c_XD = (γ − 1 − ξ)/(2√ξ), i.e. H_GA(ξ, γ) = sqrt{[1 − (γ+1−ξ)²/(4γ)] / [1 − (γ−1−ξ)²/(4ξ)]}. — [Lu & Loizou 2008](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf)
- Estimation (the part that removes musical noise): ξ̂(λ,k) = α (âX(λ−1,k)/âD(λ−1,k))² + (1−α)(√γ̂(λ,k) − 1)², α = 0.98; γ̂_GA(λ,k) = β γ̂_GA(λ−1,k) + (1−β) min(γ̂_I(λ,k), 20), β = 0.6 (cap 13 dB); ξ̂ floored at −26 dB; gain limited to ≤ 1; 20 ms Hamming frames, 50% overlap, overlap-add; minimum-statistics noise tracking. — [Lu & Loizou 2008](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf)
- Results: GA (β = 0.6) significantly better than spectral subtraction in PESQ in all conditions (p < 0.05); classical MMSE-STSA significantly better than GA in most conditions (except babble at 0/5 dB); the unsmoothed "GAi" variant was worst, "suggesting that the smoothing of γ and ξ is necessary"; informal listening: no audible musical noise. Cost: "only a few multiply and add operations", vs Bessel functions or 2-D look-up tables for MMSE (cheap MMSE alternatives: Wolfe & Godsill 2001). — [Lu & Loizou 2008](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf)
- Limits: speech at 8 kHz (NOIZEUS), speech-quality metrics (PESQ, LLR), needs a noise PSD estimate. — [Lu & Loizou 2008](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf)

#### [W4] Haulick, Linhard & Schrogmeier (1997) — [CONFERENCE] — abstract only
- Identification: "Residual noise suppression using psychoacoustic criteria", Tim Haulick, Klaus Linhard, Peter Schrogmeier, Proc. EUROSPEECH 1997, pp. 1395–1398, DOI 10.21437/Eurospeech.1997-389. — [ISCA Archive](https://www.isca-archive.org/eurospeech_1997/haulick97_eurospeech.html)
- Method (abstract): post-processor for spectral subtraction. The auditory masking threshold is computed before and after subtraction; components audible in the output but not in the input are musical-noise candidates and are further processed depending on their spectral bandwidth and duration. Claimed: musical noise inaudible and speech distortion unnoticeable around 0 dB SNR. No equations available to us. — [ISCA Archive](https://www.isca-archive.org/eurospeech_1997/haulick97_eurospeech.html)
- Related, verified: Tsoukalas, Mourjopoulos, Kokkinakis, "Speech enhancement based on audible noise suppression", IEEE Trans. Speech Audio Process. 5(6):497–514, Nov. 1997, DOI 10.1109/89.641296 — suppresses the psychoacoustic "audible noise spectrum" by optimal non-linear filtering of the short-time spectral amplitude; intelligibility gains up to 40% with accurately known parameters, smaller but significant when estimated from noisy data (abstract via search summary). — [index record](https://search.isc.ac/inventory/49/1398694.htm); [ISCA 1993 precursor](https://www.isca-archive.org/eurospeech_1993/tsoukalas93_eurospeech.html)
- Related, verified via reference lists: Virag, "Single channel speech enhancement based on masking properties of the human auditory system", IEEE Trans. Speech Audio Process. 7(3):126–137, 1999 — adapts over-subtraction parameters with a psychoacoustic model so that residual noise becomes inaudible. — [cited in Lu & Loizou 2008](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf). Hu & Loizou, "Incorporating a psychoacoustical model in frequency domain speech enhancement", IEEE Signal Process. Lett. 11(2):270–273, 2004. — [cited in Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Other masking-based residual-noise work seen only as search summaries: Nsabimana, Subbaraman & Zölzer (EUSIPCO 2009, masking-curve weighting, residual noise kept below the masking curve) — [EUSIPCO 2009 PDF](https://new.eurasip.org/Proceedings/Eusipco/Eusipco2009/contents/papers/1569187772.pdf); a JAES 2017 paper adding temporal to simultaneous masking — [DOI 10.17743/jaes.2017.0003](https://doi.org/10.17743/jaes.2017.0003); Thiemann, McGill thesis 2001 [THESIS] — [PDF](https://www.mmsp.ece.mcgill.ca/Theses/2001/ThiemannT2001.pdf); Gustafsson et al. 1998 (RWTH Aachen, masking-threshold-based weighting rule preserving background noise) — [RWTH record](https://www.iks.rwth-aachen.de/publikationen/publications-detail//gustafsson98a/).

#### [W5] Grachten, Deruty & Tanguy (2019) — [CONFERENCE] + [PREPRINT] — full text read
- Exact reference: Maarten Grachten (contractor for Sony CSL Paris), Emmanuel Deruty (Sony CSL Paris), Alexandre Tanguy (Yascore), "Auto-adaptive Resonance Equalization using Dilated Residual Networks", Proc. 20th ISMIR Conference, Delft, 2019, pp. 405–411; arXiv:1807.08636 (v1 July 2018, v2 22 Jul 2026). — [arXiv](https://arxiv.org/abs/1807.08636v1); [ISMIR PDF](http://archives.ismir.net/ismir2019/paper/000048.pdf)
- Problem: automate attenuation of "resonating or salient frequencies, i.e. frequencies that are substantially louder than their neighbors"; the hard part is the amount: too much attenuation "may unmask noise that would otherwise remain unheard, or flatten the spectrum to the point of garbling the original audio". — [arXiv PDF](https://arxiv.org/pdf/1807.08636)
- Detector/attenuator (Fig. 1): DFT power spectrum → equal-loudness-contour weighting (ISO 226:2003) at fixed 80 phon → 400 log-scaled bands → smoothing → resonance = elementwise positive difference (weighted spectrum − smoothed spectrum) → negated, scaled by a user attenuation factor in [0, 1] → transformed back to linear scale and interpolated to DFT bins → per-bin scaling factors in [0, 1] (1 where no resonance) multiplied with the power spectrum → inverse DFT. Overlapping 0.5 s windows. Smoothing kernel and DFT size are not specified. — [arXiv PDF](https://arxiv.org/pdf/1807.08636)
- Listening test: 15 professional engineers (Paris), 150 non-mastered excerpts (pop, rock, film; mean 46 s, SD 16 s), loudness-aligned (EBU R128), 80 dBC in a studio, attenuation factor 0–1 in 17 steps; median of per-subject medians 0.188; weak-to-moderate positive inter-subject correlations. — [arXiv PDF](https://arxiv.org/pdf/1807.08636)
- Prediction: feature network (679 Essentia feature statistics) vs dilated residual network on raw stereo 0.5 s at 22.05 kHz; loss MSBE(35, 65) (zero penalty inside the 35th–65th percentile of ratings). Mean MSBE: baseline 0.237, FFN 0.159, DRN 0.154; repeated-measures ANOVA F(2,72) = 6.55, p = 0.002; Cohen's d vs baseline 0.88 (DRN), 0.82 (FFN); DRN vs FFN not significant. — [arXiv PDF](https://arxiv.org/pdf/1807.08636)
- RT remarks by the authors: causal design required; "maximum observed audio latency in real-time commercial plug-ins is 4096 samples", too low for accurate prediction, so the factor applied at time t is predicted from the 0.5 s window before t; target timescale ≥ 3 s (EBU R128 short-term). — [arXiv PDF](https://arxiv.org/pdf/1807.08636)
- Prior resonance ("salient frequency") work they cite: Bitzer & LeBoeuf, AES 126 (2009); Bitzer, LeBoeuf & Simmer, AES 124 (2008) (see [W17], [W18]); commercial "learn" (Neutron 2) and "Tame" (Gullfoss) functions. Sony CSL lists real-time processors "Profile EQ" and "Resonance EQ" (2018 Open House; page title seen only). — [arXiv PDF](https://arxiv.org/pdf/1807.08636); [Sony CSL](https://csl.sony.fr/?p=4251)

### Inferences
- [W1] RT: NLM on a spectrogram costs O(bins x search window x patch) per frame. A causal version (patches and search region restricted to past frames) adds no latency; cost is the limit. Estimate at 48 kHz, 1025 bins, hop 512, 3x3 patches, 4 x 15 search window: ≈ 50 M ops/s per channel at full resolution, ≈ 6–8x less on a 128-band gain map. Use for SPECTRAIR: smooth the *gain map*, not the audio spectrum, so the gain follows recurring patterns and does not flicker on isolated bins.
- [W2] RT: frequency-only blocks (L = 1) add no latency and cost O(1) per bin with running sums; time-extended blocks need (L−1) hops of look-ahead (L = 8, hop 512 at 48 kHz ≈ 75 ms extra), acceptable only in an offline/"HQ render" mode. SURE and the λ table assume Gaussian additive noise and do not transfer as-is to resonance suppression; the principle "one gain per adaptive TF block, block chosen by a risk criterion" does.
- [W3] RT: closed-form gain, a few FLOPs per bin. The transferable result is not the geometric gain (a noise-reduction rule) but the evidence that unsmoothed a-posteriori quantities cause musical noise while recursively smoothed a-priori quantities do not. In SPECTRAIR the "excess over reference envelope" plays the role of γ and should be smoothed decision-directed-style before mapping to a gain.
- [W4] RT: a per-frame masking threshold (tens of Bark/ERB bands) is cheap; the "audible only after processing" test can be an artifact guard and an offline diagnostic metric.
- [W5] RT: the detector is cheap (one FFT, 400-band weighting and smoothing, interpolation), but its 0.5 s window would imply ~0.5 s latency if applied as described. For a plugin: run the same detector on short frames (1024–4096 samples) for the fast gain, and use long windows only for slow "how much" decisions predicted from the past (as the authors do). Their median preferred factor (≈0.19 on their 0–1 scale) is a calibration anchor for SPECTRAIR's default depth, not a transferable constant.

### Gaps
- [W1] Full text of Lukin & Todd 2007 (NLM patch size, search window, kernel, causality, CPU) is paywalled; not verified.
- [W4] Full text of Haulick et al. 1997 (masking model, bandwidth/duration thresholds) not accessed.
- [W5] Smoothing kernel type/width, DFT size and whether the difference is in dB are not stated in the paper.

---

## 2. Musical noise and spectral-gain smoothing: mechanisms, remedies, objective measures

### Takeaway
Musical noise is the audible result of isolated, short, narrow-band gain outliers in the time-frequency gain map. The literature gives four proven remedies, all usable in real time with no added latency: (1) non-linear recursive ("decision-directed") smoothing of the SNR-like detection variable (Ephraim-Malah, explained by Cappé 1994), (2) gain floors, (3) smoothing of the gain in a domain that separates envelope from fine structure (cepstral smoothing, Breithaupt et al. 2007) or band-level gains interpolated across frequency (RNNoise), and (4) neighbourhood/block averaging (Yu et al. 2008, NLM). Kurtosis-based measures give a cheap objective proxy for musical noise; Torcoli's 2019 variant reached |r| = 0.95 against a listening test.

### Cited Findings

#### [W6] Ephraim & Malah (1984, 1985) — [PEER-REVIEWED] — citation and gain formula via Cappé 1994 (original not read)
- References (verified through reference lists): Y. Ephraim, D. Malah, "Speech enhancement using a minimum mean-square error short-time spectral amplitude estimator", IEEE Trans. Acoust., Speech, Signal Process. 32(6):1109–1121, Dec. 1984; and "... log-spectral amplitude estimator", 33(2):443–445, 1985. — [Cappé 1994 reference list](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf); [Yu et al. 2008 reference list](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Gain (as restated by Cappé): G = (√π/2) sqrt{[1/(1+R_post)] [R_prio/(1+R_prio)]} · M[(1+R_post) R_prio/(1+R_prio)], with M[θ] = exp(−θ/2)[(1+θ) I0(θ/2) + θ I1(θ/2)] (I0, I1 modified Bessel functions); R_post = |X|²/v − 1 (Cappé's definition, slightly different from the original); decision-directed R_prio = (1−α) P[R_post] + α |G(p−1)X(p−1)|²/v, P[x] = max(x, 0), α ≈ 0.98. — [Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)

#### [W7] Cappé (1994) — [PEER-REVIEWED] — full text read (author's self-archived version)
- Exact reference: Olivier Cappé, "Elimination of the musical noise phenomenon with the Ephraim and Malah noise suppressor", IEEE Trans. Speech and Audio Processing 2(2):345–349, April 1994, DOI 10.1109/89.279283 (Lu & Loizou cite pp. 346–349; IEEE record and Yu et al. give 345–349). — [self-archived PDF](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf); [dblp](https://dblp1.uni-trier.de/rec/journals/taslp/Cappe94.html)
- Cause of musical noise: periodogram magnitudes fluctuate strongly in noise-only regions; after attenuation, the surviving maxima form "randomly spaced spectral peaks", i.e. sinusoids of random frequency that "come and go in each short-time frame". — [Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)
- Mechanism 1 (non-linear smoothing): when R_post stays near or below 0 dB, R_prio is "a highly smoothed version" of R_post (much smaller variance), so the attenuation does not vary much across frames; when R_post ≫ 0 dB, R_prio ≈ α R_post(p−1), i.e. it follows the signal with a one-frame delay, which protects non-stationary signals. — [Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)
- Mechanism 2 ("protection from local overtaking"): when R_prio is low, high R_post values receive more attenuation, pulling down outliers above the average noise level. The smoothing works with the EMSR or Wiener gain inside the loop but not with power subtraction, whose attenuation near 0 dB SNR (about −3 dB) is too small. — [Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)
- α trade-off: in noise-only bins, mean and standard deviation of R_prio scale with (1−α) for α > 0.9; an abruptly appearing component gets near-unity gain immediately only if its SNR exceeds 1/(1−α) (Cappé states ≈15 dB for α = 0.98; direct computation of 1/(1−0.98) = 50 gives ≈17 dB); α = 0.998 lowers mean R_prio from ≈ −15 dB to ≈ −25 dB but audibly modifies transients; overlaps of 2/3 or more are sometimes preferred to 50% to shorten the delay. — [Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)
- Floor: constraining R_prio ≥ R_min removes residual low-level musical noise; for α = 0.98, R_min ≈ −15 dB suffices; 1/R_min approximates the average noise-power reduction. — [Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)

#### [W8] Breithaupt, Gerkmann & Martin (2007) — [PEER-REVIEWED] — full text read
- Exact reference: Colin Breithaupt, Timo Gerkmann, Rainer Martin, "Cepstral Smoothing of Spectral Filter Gains for Speech Enhancement Without Musical Noise", IEEE Signal Processing Letters 14(12):1036–1039, Dec. 2007, DOI 10.1109/LSP.2007.906208. — [PDF, Univ. Hamburg](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)
- Idea: musical noise comes from gain peaks that are "spectrally narrow and have a duration much shorter than the salient spectral features of speech"; in the cepstrum of the gain, envelope (low quefrencies), pitch (one or two coefficients) and outliers (remaining high quefrencies) are separated, so only the outlier-carrying coefficients are smoothed over time. — [Breithaupt et al. 2007](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)
- Equations: G^cepst(k′,l) = IDFT{log G(k,l)}; G^cepst_smooth(k′,l) = β G^cepst_smooth(k′,l−1) + (1−β) G^cepst(k′,l) for k′ ∈ {k′_low … D−1} \ K′, where K′ = pitch quefrency ± 1 bin (pitch search 70–500 Hz, i.e. k′ = 16…114 at 8 kHz, only when a VAD signals speech); β = 0.8 generally, β_pitch = 0.4 on K′, no smoothing for k′ < k′_low = 4; G_smooth(k,l) = exp(DFT{G^cepst_smooth(k′,l)}), constrained ≤ 1. The log is "not essential" but "considerably reduces noise shaping". — [Breithaupt et al. 2007](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)
- Setup and results: fs = 8 kHz, DFT 256, 50% overlap, periodic Hann; decision-directed α = 0.94 with smoothing vs 0.97 for the reference; ξ_min = 0.2. Log-histograms show far fewer outliers ("Even for α = 0.92, no musical noise is perceivable in Gaussian noise"). Listening test, 12 non-experts: babble — background 68% vs 5%, overall 75% vs 7% in favour of cepstral smoothing; pink noise — overall 50% vs 22%; 7 experts "clearly favored" it. Side effect: β = 0.8 gives slight noise shaping ("slightly reverberant" word endings) in white/pink noise, absent at β = 0.7. — [Breithaupt et al. 2007](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)
- Follow-up: "A novel a priori SNR estimation approach based on selective cepstro-temporal smoothing" (ICASSP 2008). — [PDF](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-for-conf-pdf/2008-breithaupt-gerkmann-martin-ieee-int-conf-acoustics-speech-signal-processing-lasvegas-nv-usa-apr2008.pdf)
- [PATENT] "Method for bias compensation for cepstro-temporal smoothing of spectral filter gains", US8271271B2 / EP2151820B1 (search-result titles only; status not checked). — [Google Patents](https://patents.google.com/patent/US8271271)

#### [W9] Gustafsson, Nordholm & Claesson (2001) — [PEER-REVIEWED] — abstract via search summary
- Reference: H. Gustafsson, S. E. Nordholm, I. Claesson, "Spectral subtraction using reduced delay convolution and adaptive averaging", IEEE Trans. Speech Audio Process. 9(8):799–807, 2001. — [library record](https://bvbvf1.bib-bvb.de/vufind/PrimoRecord/cdi_proquest_miscellaneous_28621409); also cited in [Breithaupt et al. 2007](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)
- Content (abstract): makes the gain filter causal and ensures that "the circular convolution originating from FFT filtering yields a truly linear filtering"; a spectrum-dependent adaptive averaging of the gain, controlled by a spectral-discrepancy measure (averaged noise spectrum vs current input spectrum), reduces gain variance; ≈10 dB noise reduction for input SNR −6 to 16 dB with fewer artifacts than conventional spectral subtraction. — [library record](https://bvbvf1.bib-bvb.de/vufind/PrimoRecord/cdi_proquest_miscellaneous_28621409)
- [PATENT] Related patent titles: "Signal noise reduction by spectral subtraction using spectrum dependent exponential gain function averaging" (US6459914) and "... using linear convolution and casual [sic] filtering" (US6175602). — [US6459914](https://patents.google.com/patent/US6459914); [US6175602](https://patents.google.com/patent/US6175602)

#### [W10] Other classical remedies — citation only
- Goh, Tan & Tan, "Postprocessing method for suppressing musical noise generated by spectral subtraction", IEEE Trans. Speech Audio Process. 6(3):287–292, 1998 (search and removal of spectral peaks); Linhard & Haulick, "Noise subtraction with parametric recursive gain curves", Eurospeech 1999, pp. 2611–2614; Malah, Cox & Accardi, ICASSP 1999 (speech-presence uncertainty, soft gain). — [Breithaupt et al. 2007 reference list](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)
- Cohen, "Speech enhancement using a noncausal a priori SNR estimator", IEEE Signal Process. Lett. 11(9):725–728, 2004; Matz & Hlawatsch (2000) and Matz, Hlawatsch & Raidl (ICASSP 2001, rectangular TF smoothing of SNR, signal-adaptive STFT window size); Wolfe & Godsill (2001), simple alternatives to the Ephraim-Malah rule. — [Yu et al. 2008 reference list](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)

#### [W11] Kurtosis-based musical-noise measures — [CONFERENCE] — Torcoli full text (HTML) read; Uemura et al. via search summary
- Uemura, Saruwatari et al., "Automatic Optimization Scheme of Spectral Subtraction Based on Musical Noise Assessment via Higher-Order Statistics", IWAENC 2008: kurtosis (4th-order statistics) of power spectra quantifies isolated spectral components; a kurtosis ratio before/after processing correlated highly with subjective musical noise (per an IEICE abstract); follow-ups include Miyazaki et al., "Musical-Noise-Free Speech Enhancement Based on Optimized Iterative Spectral Subtraction", IEEE TASLP 2012. — [IWAENC 2008 PDF (NAIST)](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf); [IEICE abstract](https://www.ieice.org/ken/paper/20080718SaF2/eng/)
- Matteo Torcoli, "An Improved Measure of Musical Noise Based on Spectral Kurtosis", IEEE WASPAA 2019, pp. 90–94 (arXiv:2105.13079). Baselines: Δψ = ln(Ψ_Nout/Ψ_Nin) (Uemura, model-based, Ψ = μ4/μ2²); black-box Δkurt = ln(kurt_Nout/kurt_Nin) with per-frame kurtosis across bins, averaged over frames (Yu & Fingscheidt). Proposed Δkurt^PI: power in dBA, limited and shifted with thr = P_dBA − 20 dB, three bands (50–750 Hz, 0.75–6 kHz, 6–16 kHz), per-band per-frame |ln ratio| capped at 0.5, band with maximum energy-weighted sum selected, energy-weighted temporal pooling. Correlation: |r| = 0.95, |τ| = 0.81 on an audio-coding listening test (≈ APS, r = 0.95); |r| = 0.71 on a source-separation test; baselines "low to no correlation". Cost ≈ 0.1 s vs ≈ 20 s (APS/PEASS) per 5 s of audio in MATLAB. — [arXiv HTML](https://arxiv.org/html/2105.13079v1); [arXiv abstract](https://arxiv.org/abs/2105.13079)

#### [W12] Non-local means and non-local spectrograms in audio — search summaries only (plus [W1])
- A 2008 UCLA CAM report discusses NL-means (and variants) for audio denoising, treating the time-frequency structure as a 2-D object. — [UCLA CAM 08-56](https://ww3.math.ucla.edu/camreport/cam08-56.pdf)
- Galiano & Velasco, "On a non-local spectrogram for denoising one-dimensional signals" (arXiv:1311.3269): non-local filters on spectrogram images, with a faster Neighborhood filter as an approximation of NLM; tested on synthetic and biomedical signals, not music. — [arXiv](https://arxiv.org/pdf/1311.3269)
- FFmpeg `anlmdn` applies NL-means in the time domain (patch radius 1–100 ms). — [FFmpeg filter docs](https://ayosec.github.io/ffmpeg-filters-docs/4.4/Filters/Audio/anlmdn.html)

### Inferences
- [W6]/[W7] The decision-directed estimator is the cheapest proven anti-flicker device (one multiply-add per bin, no latency). Mapping to SPECTRAIR: define a per-bin "excess ratio" E = |X|²/R_ref (R_ref = smooth reference envelope); E plays the role of R_post; a decision-directed E_prio drives the gain. Cappé's 1/(1−α) rule translates into "how strong a new resonance must be to be caught within one hop": α = 0.9 → 10 dB, 0.95 → 13 dB, 0.98 → 17 dB. A resonance suppressor needs fast reaction on loud new resonances and calm behaviour elsewhere, so α should probably depend on level/excess (attack/release-like) — to be tested.
- [W8] RT: cepstral smoothing of the log-gain costs one extra real FFT pair per frame (≈ doubles FFT load, still ≪ 1% of a core at 48 kHz) and adds no latency. It is the most directly transferable "smooth across frequency without killing narrow, persistent structure" tool: low quefrencies (broad gain shapes) react freely, high quefrencies (bin-level spikes) are slowed down; a pitch-protection analogue could protect harmonic combs. Check the Siemens patent before shipping a bias-compensated variant.
- [W9] Linear (non-circular) application of FFT-domain gains is an old, solved engineering issue; its cost is a longer FFT (zero-padding) or constraining the gain's impulse response.
- [W11] Δkurt^PI is cheap enough to run on every build in CI as a regression metric for "watery/musical" artifacts, alongside listening tests. It was validated on coding and separation, not on resonance suppression; its validity for SPECTRAIR must itself be tested.
- [W12] No published music-specific evaluation of NLM on spectrogram patches was found; SPECTRAIR would be doing original work there.

### Gaps
- Ephraim & Malah 1984 and Uemura et al. 2008 originals were not read (only restatements/citations); DOIs for the 1984/1985 papers were not verified in this session.
- No study found that quantifies musical noise specifically for resonance suppressors or dynamic EQs (all evidence is from noise reduction, coding and separation).

---

## 3. STFT analysis-synthesis conditions and artifacts of time-varying spectral gains

### Takeaway
With a COLA window, multiplying each frame's spectrum by a gain is a frame-by-frame time-varying filter whose output is the overlap-add of the filtered frames. Two artifacts follow: (1) time aliasing, because bin-wise multiplication is circular convolution and a gain with fine spectral detail has a long impulse response that wraps around the frame unless the FFT is zero-padded or the gain is smoothed across frequency; (2) temporal smearing and pre-echo when gains are smoothed or blocked over many frames. Latency is set by the synthesis side: dual/asymmetric windows keep long analysis windows (frequency resolution) with short output windows (latency down to a few ms in recent work).

### Cited Findings

#### [W13] Smith, "Spectral Audio Signal Processing" (online book, CCRMA) — [BOOK] — relevant page read
- COLA: the window must sum to a constant at hop R; then the inverse STFT is the sum of the inverse-transformed frames. Multiplying each frame's spectrum by H_m gives a class of time-varying filters; each output frame is x_m convolved with h_m and the output is the sum of the filtered frames; "the frames must overlap, even when the rectangular window is used"; spectral sampling density must be increased (zero-padding) when spectral modifications are performed. — [JOS SASP, OLA STFT processing](https://ccrma.stanford.edu/~jos/sasp/Overlap_Add_OLA_STFT_Processing.html)

#### [W14] Griffin & Lim (1984) — [PEER-REVIEWED] — abstract-level via search summary
- D. Griffin, J. Lim, "Signal estimation from modified short-time Fourier transform", IEEE Trans. Acoust., Speech, Signal Process. 32(2):236–243, 1984, DOI 10.1109/TASSP.1984.1164317: least-squares estimate of a signal whose STFT best matches a modified (possibly invalid) STFT; iterative magnitude-only version decreases the STFT-magnitude MSE at each iteration; main cost is DFTs; "appears to be real-time implementable". Faster variant: Perraudin, Balazs & Søndergaard (2013). — [IEEE Xplore](https://ieeexplore.ieee.org/abstract/document/1164317); [MIT DSpace](https://dspace.mit.edu/handle/1721.1/15584)

#### Circular convolution / time aliasing evidence
- Bin-wise gain multiplication equals circular convolution; a zero-phase gain derived from a full-block estimate has a non-causal impulse response of block length that wraps around (time aliasing). Remedies in the patent literature: constrain the gain's temporal support (which also smooths it), interpolate a length-N gain from a shorter length-M gain (M < N), use 75% overlap, and use well-tapered analysis/synthesis windows ("aliasing ... usually inaudible if a sufficiently tapered analysis and synthesis window are utilized"). [PATENT] sources, search summaries only; no peer-reviewed comparison found. — [US6175602](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6175602); [US6459914](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6459914); [US7359838](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/7359838); [US8045719](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8045719)
- Peer-reviewed confirmation that the issue matters: Gustafsson et al. 2001 explicitly enforce truly linear filtering ([W9]); Holighaus et al. 2013 warn that "blocking effects and time-aliasing may appear when coefficients are modified" in their sliced CQT ([W22]); Yu et al. 2008 document pre-echo from long time blocks ([W2]); Cappé 1994 notes that larger overlap shortens the transient delay of recursive smoothing ([W7]). — [Holighaus et al. (ar5iv)](https://ar5iv.arxiv.org/html/1210.0084); [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf); [Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)

#### [W15] Low-latency STFT processing — [PEER-REVIEWED]/[PREPRINT]
- Z.-Q. Wang, G. Wichern, S. Watanabe, J. Le Roux, "STFT-Domain Neural Speech Enhancement with Very Low Algorithmic Latency", IEEE/ACM TASLP (arXiv:2204.09911, v3 Dec 2022; published year not shown on the arXiv page): a typical 32 ms window implies 32 ms algorithmic latency in online overlap-add; a dual-window approach (regular analysis window, shorter overlap-add output window) plus future-frame prediction keeps strong performance at algorithmic latency "as low as 2 ms". — [arXiv abstract](https://arxiv.org/abs/2204.09911)
- Asymmetric analysis/synthesis window pairs: Wang et al. (Tampere, 2021, arXiv:2106.11794) use analysis length K and synthesis length 2M (K > 2M) sharing a last length-M segment equal to the root of the Hann prototype; the idea is traced to Mauler & Martin's asymmetric windowing for low-latency speech enhancement; Wu & Braun (2024, arXiv:2409.10358) compare low-latency methods and note < 5 ms requirements for hearing devices (search summaries). — [arXiv 2106.11794](https://arxiv.org/abs/2106.11794); [arXiv 2409.10358](https://arxiv.org/html/2409.10358v1)

#### [W16] Valin: RNNoise (2017) and PercepNet (2020) — [PREPRINT] — RNNoise HTML read; PercepNet via search summary
- J.-M. Valin, "A Hybrid DSP/Deep Learning Approach to Real-Time Full-Band Speech Enhancement" (arXiv:1709.08243; published venue not verified here): 20 ms Vorbis windows (Princen-Bradley), 50% overlap (10 ms hop); 22 triangular Bark-like bands (Opus layout, ≥ 4 bins at low frequencies) with weights w_b(k) summing to 1; band energy E(b) = Σ_k w_b(k)|X(k)|²; ideal band gain g_b = sqrt(E_s(b)/E_x(b)); per-bin gain r(k) = Σ_b w_b(k) ĝ_b (band gains interpolated across frequency); gain release limit g̃_b = max(λ g̃_b(prev), ĝ_b), λ = 0.6 (≈ 135 ms "reverberation time", avoids an over-dry output); pitch comb filter between harmonics. Network 87,503 weights; ≈ 40 Mflops in total (the summary we read says "per frame"; check the unit — a per-second reading is consistent with the next figure); ≈ 1.3% of one x86 core (non-vectorised C) at 48 kHz. — [ar5iv](https://ar5iv.labs.arxiv.org/html/1709.08243)
- PercepNet ("A Perceptually-Motivated Approach for Low-Complexity, Real-Time Enhancement of Fullband Speech", arXiv:2008.04259): 10 ms frames, 40 ms look-ahead, 48 kHz real time with 4.1% of an x86 core. — [arXiv](https://arxiv.org/abs/2008.04259v2)

### Inferences
- Latency (estimates at 48 kHz, symmetric windows, latency ≈ window length N): N = 1024 → 21 ms, 2048 → 43 ms, 4096 → 85 ms (4096 is the maximum Grachten et al. observed in commercial plugins). Asymmetric/dual windows (analysis 2048, synthesis 256) → ≈ 5 ms plus block buffering, at the cost of more synthesis-side time aliasing because the effective synthesis window is short; this needs measurement (Experiment E7).
- Time aliasing control: a gain whose log-magnitude contains only the first Q quefrency coefficients has a correspondingly short impulse response; band-interpolated gains (RNNoise style), cepstral liftering of the gain ([W8]) and minimum-width constraints on notches all bound it. Rule of thumb to verify: zero-pad by at least the gain's impulse-response length, or restrict gain detail so that its response fits in the padding.
- [W16] The RNNoise design is a complete, documented low-latency template: band gains on ~22–40 smooth overlapping bands, interpolation to bins, a max-with-decay release rule. For a resonance suppressor, band resolution must be much finer (resonances can be 1/6–1/3 octave or narrower), so a hybrid is indicated: fine-resolution detection, gain smoothed in a cepstral/band domain to a controlled minimum width.
- [W14] Griffin-Lim is not needed in SPECTRAIR's main path (the input phase is kept); it is relevant only if a magnitude-only "air reconstruction" path synthesises new components.

### Gaps
- Allen & Rabiner (1977, "A unified approach to short-time Fourier analysis and synthesis", Proc. IEEE) and Crochiere (1980, weighted overlap-add) could NOT be verified in this session (one search, no hit); cite them only after checking.
- No peer-reviewed quantitative study was found that relates gain-map spectral detail to audible time aliasing in music processing (patents only).

---

## 4. Resonance detection: spectral envelopes, salient-frequency detection, harmonic/percussive structure

### Takeaway
Academic work on automatic resonance ("salient frequency") detection is small: Bitzer & LeBoeuf (AES 2008/2009), Dewey & Wakefield (AES 2015) and Grachten et al. (ISMIR 2019). It shows that (a) engineers agree on salient frequencies only coarsely (few agree at ≤ 1/3-octave tolerance), (b) simple FFT-maximum pickers work for some instruments (electric guitar) and fail on others, and (c) "positive deviation from a smoothed, loudness-weighted spectrum" is a workable, published definition. Envelope estimators from voice processing (cepstral "true envelope", Röbel & Rodet) and median filtering across frequency (FitzGerald 2010) give robust reference envelopes against which peaks can be measured.

### Cited Findings

#### [W17] Bitzer, LeBoeuf & Simmer (2008) — [CONFERENCE] — abstract via search snippet
- "Evaluating perception of salient frequencies: Do mixing engineers hear the same thing?", AES 124th Convention, 2008 (Grachten et al. ref. [10]). Twenty-two mixing engineers swept a high-Q, high-gain EQ through sixteen tracks and reported the most salient frequencies; most agreed within a wide frequency range, but only a few agreed when the matching bandwidth was ≤ 1/3 octave. — [AES E-Library (id from search listing, page not opened)](https://www.aes.org/e-lib/browse.cfm?elib=14592); [Grachten et al. reference list](https://arxiv.org/pdf/1807.08636)

#### [W18] Bitzer & LeBoeuf (2009) — [CONFERENCE] — program listing only
- Joerg Bitzer (University of Applied Science Oldenburg), Jay LeBoeuf (Imagine Research), "Automatic Detection of Salient Frequencies", AES 126th Convention, Munich, 2009, paper P9-7. The AES E-Library returned HTTP 403 to automated access; method not verified. — [AES Munich 2009 session P9](https://www.aes.org/events/126/papers/session.cfm?code=P9)

#### [W19] Dewey & Wakefield (2015) — [CONFERENCE] — search summary only
- "Evaluation of an algorithm for the automatic detection of salient frequencies in individual tracks of multitrack musical recordings", AES 138th Convention (Warsaw), 2015: each FFT bin's maximum across an audio region is taken, peaks of these maxima are picked and the top five are deemed the most salient; it worked for electric guitars but struggled with other instruments and with secondary salient frequencies. The repository PDF blocked automated access. — [Huddersfield Pure record](https://pure.hud.ac.uk/en/publications/evaluation-of-an-algorithm-for-the-automatic-detection-of-salient/); [AES E-Library](https://www.aes.org/e-lib/browse.cfm?elib=17767)

#### [W20] Röbel & Rodet (2005) — [CONFERENCE] — abstract via search summary
- Axel Röbel, Xavier Rodet, "Efficient Spectral Envelope Estimation and Its Application to Pitch Shifting and Envelope Preservation", DAFx-05, Madrid, 20–22 Sept. 2005: after comparing estimators, "the cepstrum based iterative true envelope estimator is selected"; to remedy ringing caused by the rectangular cepstral smoothing filter they "propose the use of a Hamming window as smoothing filter". A follow-up, "Real Time Signal Transposition with Envelope Preservation in the Phase Vocoder", reports run-time reductions by a factor of 2 to 9 "such that real time processing becomes feasible". — [DAFx archive](https://dafx.de/paper-archive/details/EDSTSaO17Gd_0LV03iwDfw); [HAL hal-01161347](https://hal.archives-ouvertes.fr/hal-01161347)

#### [W21] FitzGerald (2010) — [CONFERENCE] — abstract via search summary
- Derry FitzGerald, "Harmonic/Percussive Separation using Median Filtering", DAFx-10, Graz, 2010 (pp. 246–253 per the AudioLabs FMP notebook): median filtering across successive frames enhances harmonic components, median filtering across frequency bins enhances percussive events; the two enhanced spectrograms yield harmonic/percussive masks (binary in the simplest form). Extended with kernel additive modelling (FitzGerald, Liutkus, Rafii, Pardo, Daudet, ISSC 2014); implemented in librosa with a margin-based extension. — [DAFx archive](https://dafx.de/paper-archive/details/DsmIVcydPX66AuaqEmKyTQ); [PDF (AudioLabs mirror)](https://www.audiolabs-erlangen.com/resources/aps-w23/papers/2010_FitzGerald_HarmonicPercussiveSep_DAFx.pdf); [FMP notebook](https://audiolabs-erlangen.de/resources/MIR/FMP/C8/C8S1_HPS.html)

#### Supporting evidence from other sections
- Grachten et al. define resonances against a smoothed ELC-weighted spectrum on 400 log bands ([W5]); Yu et al.'s adaptive blocks pick 8x1 (long, 1-bin) blocks on sustained harmonics and 2x16 on transients ([W2]), i.e. TF-shape adaptivity distinguishes tonal from transient content. — [Grachten et al.](https://arxiv.org/pdf/1807.08636); [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)

### Inferences
- Detector design space for SPECTRAIR (all no-latency, per frame): reference envelope R_ref by (a) moving average in a log-frequency/ERB domain (Grachten-like), (b) running median across frequency (robust to the peaks being measured; the "percussive" median of FitzGerald used as an envelope), (c) cepstral liftering with a Hamming lifter, or (d) iterative true envelope (an upper envelope through peaks; useful for "character" preservation, e.g. formants should not count as resonances). Excess = weighted spectrum − R_ref, positive part. Our understanding of the TE iteration (upper envelope obtained by repeatedly taking the maximum of the log spectrum and its cepstrally smoothed version until convergence) must be checked against the paper before implementation.
- Time-direction median (FitzGerald's harmonic enhancement) separates sustained ringing (a typical "harsh resonance") from transient broadband events; centred medians need (k−1)/2 hops of look-ahead, causal medians add none but lag.
- Given Bitzer et al.'s finding, evaluation of resonance detection should use tolerances of 1/3 octave (and report 1/6 octave), not single bins.
- Cost estimates (48 kHz, 2048-point FFT, hop 512): running median over 31 bins ≈ 1025 x log2(31) comparisons/frame, negligible; true envelope with ~5–10 cepstral iterations ≈ 10–20 extra FFTs/frame (≈ 100–200 Mflop/s per channel), feasible but the most expensive option.

### Gaps
- Full texts of Bitzer & LeBoeuf 2009 and Dewey & Wakefield 2015 were not accessible; detection thresholds, smoothing and accuracy numbers unknown.
- Röbel & Rodet's exact iteration, stopping threshold and cepstral-order rule were not verified (DAFx archive timed out; IRCAM documentation page had an expired certificate).
- No academic dataset of engineer-labelled resonances was found apart from the small sets in [W5], [W17], [W19].

---

## 5. Multiresolution, constant-Q and nonstationary Gabor representations

### Takeaway
Invertible constant-Q transforms exist (nonstationary Gabor frames, Holighaus et al. 2013) and can run with bounded delay (sliCQ), but the delay is tied to the slice length, modified coefficients can produce blocking and time-aliasing, and one component spreads over adjacent filters (phasing). For a low-latency plugin, multi-FFT-size STFT schemes or analysis-only constant-Q detection with STFT-domain application are more practical; full NSGT fits an offline/"HQ" mode.

### Cited Findings

#### [W22] Holighaus, Dörfler, Velasco & Grill (2013) — [PEER-REVIEWED] — full text (HTML) read for the sliCQ part
- "A framework for invertible, real-time constant-Q transforms", IEEE Trans. Audio, Speech, Lang. Process. 21(4):775–785, 2013 (arXiv:1210.0084): invertible CQT from nonstationary Gabor frames; perfect reconstruction "up to numerical precision". sliCQ: signal cut into slices of length 2N by a Tukey slicing window (essential length N, transition M ≪ N), half-overlap, partition of unity; "bounded delay" and linear O(L) time, versus O(L log L) for the full transform; slicing limits the finest frequency resolution. Experiments: 48 bins/octave, 50 Hz–22 kHz at 44.1 kHz. Limits: "blocking effects and time-aliasing may appear when coefficients are modified" (e.g. de-noising, transposition); phasing because one component contributes to several adjacent filters; time-frequency adaptivity left to future work. — [ar5iv](https://ar5iv.arxiv.org/html/1210.0084); [arXiv](https://arxiv.org/abs/1210.0084)
- Precursor: Velasco, Holighaus, Dörfler, Grill, "Constructing an invertible constant-Q transform with nonstationary Gabor frames", DAFx 2011. — [DAFx archive](https://dafx.de/paper-archive/details/Arqzq2voolasngYBj1UckA)
- Other multiresolution work (citation only): Lukin & Todd 2006 (adaptive TF resolution, AES 120, paper 6717) and Tkachenko & Lukin 2010 (multiresolution spectral subtraction) — [MSU lab page](https://imaging.cs.msu.ru/en/research/audio/noise); Matz, Hlawatsch & Raidl 2001 (signal-adaptive STFT window size) — [Yu et al. 2008 reference list](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)

### Inferences
- [W22] RT: sliCQ latency ≥ slice length; with low-frequency resolution comparable to a 4096–8192-point STFT, the delay is ~0.1–0.2 s or more at 44.1/48 kHz: unsuitable for tracking/monitoring, possible for an offline render mode. A practical hybrid: constant-Q or multi-resolution *analysis* (detection only) driving gains that are applied in a single STFT/filterbank path, avoiding NSGT coefficient-modification artifacts.
- Multi-FFT detection (e.g. 4096 below ~300 Hz, 2048 mid, 512–1024 above ~4 kHz) costs about 2–3x a single STFT and keeps latency set by the application path.

### Gaps
- Latency in ms of sliCQ for specific settings is not stated in the paper (only "bounded delay").
- Liuni, Röbel et al. on automatic adaptation of time-frequency resolution, and Dressler's multi-resolution FFT, were not checked (budget).

---

## 6. Equalisation, dynamic/automatic EQ, intelligent music production and "harshness"

### Takeaway
There is a solid review of EQ filter design (Välimäki & Reiss 2016) and a body of intelligent-mixing work (Reiss, De Man, Ma, Hafezi), but almost no academic literature specifically on dynamic resonance suppression or on a validated "harshness" metric for music production. Grachten et al. 2019 remains the only directly relevant peer-reviewed system found. Recent work (2024–2026) is on differentiable EQs and neural control of multiband processors, not on resonance suppression.

### Cited Findings

#### [W23] Välimäki & Reiss (2016) — [PEER-REVIEWED] — abstract via search summary
- Vesa Välimäki, Joshua D. Reiss, "All About Audio Equalization: Solutions and Frontiers", Applied Sciences 6(5):129, May 2016, DOI 10.3390/app6050129 (open access, CC BY): survey focused on digital equalising-filter design (history, parametric and shelving filters, graphic EQs) closing with open challenges; source code at a public project page. — [MDPI](https://mdpi.com/2076-3417/6/5/129); [Aalto PDF](https://acris.aalto.fi/ws/portalfiles/portal/9936551/applsci_06_00129.pdf); [code](https://code.soundsoftware.ac.uk/projects/allaboutaudioeq)

#### Intelligent EQ / mixing literature — citation only (from Grachten et al.'s reference list)
- Ma, Reiss & Black, "Implementation of an intelligent equalization tool using Yule-Walker for music mixing and mastering", AES 134 (2013); Hafezi & Reiss, "Autonomous multitrack equalization based on masking reduction", JAES 63(5):312–323 (2015); De Man & Reiss, "A knowledge-engineered autonomous mixing system", AES 135 (2013); Cartwright & Pardo, "Social-EQ", ISMIR 2013; Reed, "A Perceptual Assistant to Do Sound Equalization", IUI 2000; Reiss & Brandtsegg, "Applications of cross-adaptive audio effects", Frontiers in Digital Humanities 5:17 (2018). — [Grachten et al. reference list](https://arxiv.org/pdf/1807.08636)

#### [W24] Recent (2024–2026) adjacent work — search summaries only
- DAFx25 paper 81 ("Neural-Driven Multi-Band Processor"): a differentiable framework in which a neural network sets a six-band parametric EQ with per-band dynamic range compression; general tonal/dynamic shaping, not resonance suppression. — [DAFx25 PDF](https://dafx25.dii.univpm.it/wp-content/uploads/2025/07/DAFx25_paper_81.pdf)
- "Automatic Equalization for Individual Instrument Tracks Using Convolutional Neural Networks" (arXiv:2407.16691, 2024): CNN with a differentiable parametric-EQ matching network. — [arXiv HTML](https://arxiv.org/html/2407.16691v1)
- "A DDSP Framework for Adaptive Room Equalization" (DAFx26 paper 48; arXiv:2606.22563): modular differentiable EQ pipeline; neural extensions left to future work. — [DAFx26 PDF](https://www.dafx.de/paper-archive/2026/papers/DAFx26_paper_48.pdf)
- One targeted search found no 2024–2025 paper combining differentiable, dynamic, neural and resonance-focused processing. Commercial context only: a Sound On Sound review (Dec 2024) describes Waves Curves Equator as a "smart" dynamic EQ similar in concept to soothe. — [Sound On Sound](https://www.soundonsound.com/reviews/waves-curves-equator)

#### "Harshness" and related perceptual descriptors — search summaries only
- Reymore et al. (2022, Frontiers in Psychology, DOI 10.3389/fpsyg.2022.796422) modelled three noise-related timbre dimensions (shrill/harsh/noisy, raspy/grainy, airy/breathy) from audio features; Random Forest models outperformed PLS regression. — [PMC](https://pmc.ncbi.nlm.nih.gov/articles/PMC9010607); [Frontiers PDF](https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2022.796422/pdf)
- In a DAGA 2025 timbre-rating study (Czedik-Eysenberg & Reuter), sharpness implementations from AudioCommons and MATLAB Audio Toolbox correlated with perceived brightness. — [DAGA 2025 PDF](https://homepage.univie.ac.at/christoph.reuter/unterwegs/DAGA2025_Czedik-Eysenberg_Reuter_PAPER.pdf)
- No study modelling perceived harshness specifically for music production was found.

### Inferences
- SPECTRAIR cannot cite an established "harshness" metric; it must build and validate a proxy (Experiment E10). Candidate ingredients: sharpness (acum), roughness, resonance-excess energy in 2–8 kHz from the [W5] detector, and the "shrill/harsh/noisy" feature set of Reymore et al.
- Differentiable parametric EQ work ([W24]) is a route to learning detector/gain parameters offline from engineer preferences (Grachten-style data) while running a closed-form DSP engine in real time.

### Gaps
- Välimäki & Reiss 2016 full text not read (dynamic EQ coverage in it unknown); Hafezi & Reiss, Ma et al., De Man & Reiss not read.
- Authors and details of DAFx25 paper 81 and arXiv:2407.16691 not verified beyond search summaries.

---

## 7. Implications for ZYGOTE SPECTRAIR

### Takeaway
Everything needed for a stable, low-artifact real-time resonance suppressor is documented and cheap: a short-frame STFT detector with a robust reference envelope, a decision-directed (non-linearly smoothed) excess variable, gain smoothing in a domain that separates broad shapes from bin-level spikes (cepstral or band-interpolated), gain floors and release limits, and linear (zero-padded or detail-limited) gain application. What is not real-time-friendly: long time blocks or medians with look-ahead, full NSGT/CQT, NLM with future frames, and 0.5 s-window learned predictors used for the instantaneous gain. Nothing in the literature validates a "harshness" metric or resonance-suppression quality directly; SPECTRAIR must create its own benchmark.

### Cited Findings
- Decision-directed smoothing removes musical noise; its reaction threshold is 1/(1−α); floors (R_min ≈ −15 dB at α = 0.98) remove residual flicker. — [Cappé 1994](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf)
- Unsmoothed SNR variables produce the worst results; smoothing of both SNR variables is "necessary". — [Lu & Loizou 2008](https://ecs.utdallas.edu/loizou/speech/spcom_ga_june08.pdf)
- Cepstral smoothing (β = 0.8, k′_low = 4, pitch protected) strongly reduces outliers and is preferred in listening tests. — [Breithaupt et al. 2007](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf)
- Band gains interpolated across frequency with a max-with-decay release (λ = 0.6 per 10 ms hop) run at ≈ 1.3% of an x86 core at 48 kHz. — [Valin, RNNoise](https://ar5iv.labs.arxiv.org/html/1709.08243)
- Non-diagonal (block) gains beat diagonal ones for music; long time blocks cause pre-echo at onsets. — [Yu et al. 2008](https://www.di.ens.fr/~mallat/papiers/AudioBlock.pdf)
- Dual/asymmetric windows reach algorithmic latency as low as 2 ms in STFT-domain enhancement. — [Wang et al.](https://arxiv.org/abs/2204.09911)
- A published resonance definition (positive deviation from a smoothed ELC-weighted spectrum) and a one-knob depth calibrated by 15 engineers exist; plugin latency ceiling observed: 4096 samples. — [Grachten et al.](https://arxiv.org/pdf/1807.08636)
- Engineers agree on salient frequencies only coarsely (few at ≤ 1/3 octave). — [Bitzer, LeBoeuf & Simmer 2008 (snippet)](https://www.aes.org/e-lib/browse.cfm?elib=14592)
- A cheap objective musical-noise proxy exists (Δkurt^PI, |r| = 0.95 on a coding test, 0.71 on separation). — [Torcoli 2019](https://arxiv.org/html/2105.13079v1)

### Inferences

#### Usable in real time (estimates at 48 kHz, per channel; to be measured)
| Method | Added latency | Cost estimate | Verdict |
|---|---|---|---|
| STFT 2048, hop 512, symmetric windows | ≈ 43 ms (≈ N) | 2 FFTs/hop ≈ 20–25 Mflop/s | Baseline "HQ" mode |
| STFT with asymmetric windows (analysis 2048, synthesis 256) | ≈ 5–6 ms + buffering | similar | Candidate "low-latency" mode; aliasing to measure (E7) |
| Decision-directed excess smoothing [W6/W7] | 0 | O(1)/bin | Core component |
| Gain floor / max depth, max-with-decay release [W7/W16] | 0 | O(1)/bin | Core component |
| Cepstral smoothing of log-gain [W8] | 0 | +1 FFT pair/hop | Core candidate (check patent) |
| Band-interpolated gains, 40–120 ERB bands [W16] | 0 | O(bins) | Core candidate (resolution vs width trade-off) |
| Causal block averaging (W ≤ 8 bins, past frames only) [W2] | 0 | O(1)/bin (running sums) | Candidate |
| Causal 2-D NLM on gain map [W1/W12] | 0 | ≈ 10–50 M ops/s | Research option |
| Reference envelope by running median across frequency [W21] | 0 | negligible | Core candidate |
| Grachten-style detector on short frames [W5] | 0 beyond STFT | negligible | Core candidate |
| True envelope (iterative cepstrum) [W20] | 0 | ≈ 10–20 FFTs/frame | Optional ("character" protection) |
| Masking-threshold artifact guard [W4] | 0 | tens of bands | Optional / diagnostic |
| Learned depth predictor from past 0.5 s windows [W5] | 0 (causal prediction) | NN inference a few times/s | Optional, later phase |

#### Not usable in the real-time path (or only in an offline/"render" mode)
- Time-extended blocks or centred time medians (look-ahead of (L−1) hops, e.g. ≈ 75 ms at L = 8, hop 512) [W2]/[W21]; SURE-adaptive blocks as published (Gaussian-noise model) [W2].
- Full-length NSGT/CQT (needs the whole signal) and sliCQ with fine LF resolution (≥ 0.1–0.2 s delay; coefficient-modification artifacts) [W22].
- NLM using future frames; Cohen-style non-causal SNR estimation [W10].
- Applying the 0.5 s-window detector/predictor directly to the instantaneous gain (≈ 0.5 s latency) [W5].
- Griffin-Lim iterations (not needed while the input phase is kept) [W14].
- APS/PEASS-type metrics (≈ 20 s per 5 s of audio) — offline evaluation only [W11].

#### Concrete experiments (reproducible; synthetic stimuli + real stems, fixed seeds, scripts in the repo)
- E1 — Gain-smoothing shoot-out (musical noise/flicker): raw per-bin excess→gain vs decision-directed (α = 0.9/0.95/0.98) vs cepstral smoothing (β = 0.7/0.8, k′_low = 2/4/8) vs band interpolation (24/48/96 ERB bands) vs causal 2-D NLM. Stimuli: pink noise + slowly sweeping +12 dB resonant peak; vocal, guitar and full-mix stems. Metrics: Δkurt^PI input→output, frame-to-frame gain variance, flicker rate (% bins with |ΔG| > 3 dB per hop), resonance reduction at the true peak (dB), CPU per block. Pass criterion: target reduction reached with minimum flicker and Δkurt^PI.
- E2 — Time-aliasing vs gain detail: static and time-varying Gaussian notches of width 1 bin … 1/3 octave, depth 6/12/18 dB, applied with N = 2048, hop N/4, with and without 2x zero-padding, on impulses and click trains. Metrics: energy before the impulse (pre-echo, dB re peak) and after the expected filter tail. Output: minimum notch width / padding giving pre-echo < −60 dB.
- E3 — Transient preservation vs reaction speed: drum hits and plucks with an embedded ringing mode; sweep α and overlap (50/75/87.5%). Metrics: onset attenuation in the first 10 ms (should be ≈ 0 dB where no resonance exists), resonance attenuation after 50 ms; check Cappé's 1/(1−α) reaction threshold.
- E4 — Resonance-detector accuracy: detectors Grachten-style (ELC 80 phon + log-band smoothing), running median across frequency, Hamming-lifter cepstral envelope, true envelope, FFT-bin-max (Dewey & Wakefield style). Ground truth: synthetic stems with planted resonances (known f, Q, gain) and engineer-marked salient frequencies on real stems. Metrics: precision/recall/F at 1/3- and 1/6-octave tolerance; temporal stability (frames between detection on/off toggles).
- E5 — Depth calibration replication (Grachten protocol): ≥ 10 engineers, ≥ 30 loudness-aligned excerpts, depth 0–1 in 17 steps, option "none acceptable"; analyse medians, inter-rater correlation, MSBE(35, 65) of SPECTRAIR's auto-depth vs mean-baseline.
- E6 — Psychoacoustic artifact guard (Haulick-inspired): compute masking thresholds of input and output per frame; count components audible only after processing, per smoothing method of E1; correlate the count with listener ratings of artifacts.
- E7 — Latency/quality trade-off: symmetric 1024/2048/4096 vs asymmetric pairs (analysis 2048/4096, synthesis 128/256/512). Metrics: reported latency, E2 pre-echo, E4 F-score, CPU; choose "low-latency" and "HQ" presets from the Pareto front.
- E8 — Multiresolution detection: single 2048 STFT vs three-resolution analysis (4096/2048/1024 by band) vs sliCQ offline; metrics: LF (< 300 Hz) detection accuracy, HF transient smearing, CPU, latency.
- E9 — Causal block gains (Yu-Mallat-inspired): W ∈ {1, 2, 4, 8} bins x L ∈ {1, 2, 4} past frames; metrics as E1 plus spectral "flattening" of the output (change in spectral flatness and in the tonal/noise balance) to verify that character is preserved.
- E10 — Harshness proxy validation: listeners rate harshness of 40+ excerpts before/after processing; correlate candidate proxies (sharpness in acum, roughness, 2–8 kHz resonance-excess energy from E4, Reymore-style shrill/harsh feature model). Output: the objective proxy to use in benchmarks, with its measured correlation, or a documented "no reliable proxy" result.

### Gaps
- No academic benchmark or listening-test protocol exists for resonance suppressors (soothe-like processors); SPECTRAIR's benchmark will be original and must be documented as such.
- No source documents the internal algorithms of commercial resonance suppressors; any comparison must be black-box (another research note's scope).
- Exact latency of asymmetric-window schemes and sliCQ for SPECTRAIR's settings must be measured, not taken from papers.
- Patent status (US8271271B2 / EP2151820B1 cepstro-temporal smoothing bias compensation; US6175602 and US6459914 gain averaging/linear convolution) was not checked; this is an IP-review item, not a legal conclusion.

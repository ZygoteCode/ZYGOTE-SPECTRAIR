# Objective measures of musical noise in STFT gain processing (spectral kurtosis focus)

## Q1. Kurtosis ratio / log kurtosis ratio (Uemura, Takahashi, Saruwatari et al., 2008-2012)

### Takeaway
The measure is kurt(noise power spectrum after processing) / kurt(noise power spectrum before processing), usually as a natural log. "Kurtosis" here is mu4 / mu2^2 with RAW moments (no mean removed) of POWER-spectrum values, taken where only noise is present, so white Gaussian noise gives 6. A ratio of 1 (log ratio 0) means no added musical noise. In the 2008 listening test the musical-noise score (0 = natural, 4 = harmful) followed 2.235 x log ratio, with r = 0.84.

### Cited Findings
Sources, all read in full: Uemura et al., IWAENC 2008 — [NAIST PDF](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf); Takahashi, Uemura et al., ICASSP 2009, pp. 229-232 — [NAIST PDF](https://naist.repo.nii.ac.jp/record/4644/files/ICASSP_2009_229.pdf); Takahashi, Miyazaki, Saruwatari, Kondo, APSIPA 2012 (review of the method by its authors) — [NAIST PDF](https://naist.repo.nii.ac.jp/record/4896/files/APSIPA2012_256.pdf); Kanehara, Saruwatari, Miyazaki, Shikano, Kondo, APSIPA 2012 — [NAIST PDF](https://naist.repo.nii.ac.jp/record/4898/files/APSIPA2012_171.pdf).

Definition:
- kurt = mu_4 / mu_2^2 (Eq. 4), with mu_n = integral from 0 to infinity of x^n P(x) dx (Eq. 5). x is a power-spectrum value and P its probability density — [Uemura 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf).
- The moments are raw: the authors state that mu_n is "not a central moment but a raw moment", so this is a modified kurtosis, not the strict statistical one — [Takahashi 2012](https://naist.repo.nii.ac.jp/record/4896/files/APSIPA2012_256.pdf).
- Where to measure: only in time-frequency regions that contain noise alone, for example the silences of speech. The reason given is that musical noise is heard mainly there and is not noticeable where the target dominates — [Kanehara 2012](https://naist.repo.nii.ac.jp/record/4898/files/APSIPA2012_171.pdf).
- kurtosis ratio = kurt_proc / kurt_input (Eq. 3). Much larger than 1 implies more musical noise; close to 1 implies less — [Takahashi 2012](https://naist.repo.nii.ac.jp/record/4896/files/APSIPA2012_256.pdf). The 2008 paper uses log[kurt_ss / kurt_org] (Eq. 21) because kurtosis grows exponentially with subtraction strength — [Uemura 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf).
- A variant, the kurtosis DIFFERENCE, is kurt(n_proc(f,tau)) - kurt(n_org(f,tau)) (Eq. 24). n_proc is the power spectrum of the residual noise after processing and n_org that of the noise before processing — [Takahashi 2009](https://naist.repo.nii.ac.jp/record/4644/files/ICASSP_2009_229.pdf).
- Why a ratio, and why on noise: the kurtosis of unprocessed speech is also high but is not heard as musical noise, so only the CHANGE caused by processing counts, and genuine tonal components should be left out — [Uemura 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf).
- In the 2008 scheme a voice activity detector separates the pauses, and the noise estimate is the average power spectrum of the pause intervals (Fig. 3, Table 1) — [Uemura 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf).

Reference values:
- Gaussian noise has kurtosis 6 in the power-spectral domain (a chi-square law with two degrees of freedom), not 3 — [Takahashi 2009](https://naist.repo.nii.ac.jp/record/4644/files/ICASSP_2009_229.pdf).
- Gamma model with shape alpha: kurt = (alpha+2)(alpha+3) / (alpha(alpha+1)) (Eq. 14). Real noises in the JEITA database have alpha of about 0.1-0.6 and kurtosis of about 10-50 — [Uemura 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf).
- Shape estimate from data: alpha = (3 - g + sqrt((g-3)^2 + 24 g)) / (12 g), with g = log(E[x]) - E[log x] (Eq. 10) — [Uemura 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf).

Link with audibility:
- Listening test 2008: 9 listeners, 10 s signals, 4 real noises plus 4 sentences, power-domain spectral subtraction with coefficient 0 to 2.0 and no floor, five-step scale (0 natural ... 4 harmful). Correlation of the score with the log kurtosis ratio: 0.84. Regression: score = 2.235 x log kurtosis ratio. Average score variance is 0.58 when grouped by log ratio, against 1.01 when grouped by subtraction coefficient — [Uemura 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf).
- Second check, 2012: at equal noise reduction on white noise, three estimators with log ratios of about 0.6, 2.45 and 2.65 got listener preference scores (least musical noise, 11 listeners) of about 98, 49 and 3 % (values read off Figs. 5-6). The ranking agrees with the measure — [Kanehara 2012](https://naist.repo.nii.ac.jp/record/4898/files/APSIPA2012_171.pdf).
- For the same subtraction strength, noise with low kurtosis (close to Gaussian) gets MORE musical noise than noise with high kurtosis — [Uemura 2008](https://naist.repo.nii.ac.jp/record/4778/files/IWAENC_2008_9080.pdf).
- Theory for Gaussian noise at 12 dB of noise reduction (values read off Fig. 7): log ratio about 2.8 for power-domain subtraction, 2.4 for amplitude-domain, 1.6 for exponent 0.5, 0.35 for exponent 0.1. Ten listeners picked the exponent-0.1 version as having the least musical noise almost always (Fig. 8) — [Takahashi 2012](https://naist.repo.nii.ac.jp/record/4896/files/APSIPA2012_256.pdf).
- "Musical-noise-free" condition: noise reduction above 0 dB with a kurtosis ratio of exactly 1. It is reached by weak subtraction with a high floor, repeated. Example for Gaussian noise: oversubtraction 2.4 with amplitude floor 0.9 per pass (Fig. 10). Iterating keeps the ratio near 1 up to 10 dB of reduction, and 10 listeners preferred it to one-shot subtraction, Wiener and MMSE-STSA on five noise types (Figs. 11-12) — [Takahashi 2012](https://naist.repo.nii.ac.jp/record/4896/files/APSIPA2012_256.pdf).
- Closed form with a floor (power-domain subtraction, oversubtraction b, amplitude floor r, noise shape a; Eqs. 32-34): kurt = (S(4) + r^8 F(4)) / (S(2) + r^4 F(2))^2, with F(m) = lower_gamma(a+m, b a) / Gamma(a) and S(m) = sum_{l=0..m} (-b a)^l C(m,l) upper_gamma(a+m-l, b a) / Gamma(a) — [Takahashi 2012](https://naist.repo.nii.ac.jp/record/4896/files/APSIPA2012_256.pdf). (The paper writes C(m,l) with gamma functions.)
- Analysis settings in the 2012 evaluation: 16 kHz, FFT 1024, hop 256, 7 s signals, white Gaussian noise at 0 dB SNR — [Takahashi 2012](https://naist.repo.nii.ac.jp/record/4896/files/APSIPA2012_256.pdf).

### Inferences
- (inference, my arithmetic) The log is natural: Eq. 20 to Eq. 21 only works with ln. The 12 dB point agrees too, since ln(10^1.2) = 2.76. Fig. 4 of the 2008 paper stops at 0.8 while Figs. 6 and 8 reach 2.0, so Fig. 4 looks like log10. Do not mix its values with the regression.
- (inference, my arithmetic) Inverting the regression: score 1 is ln ratio 0.45 (ratio 1.56), score 2 is 0.89 (2.4), score 3 is 1.34 (3.8), score 4 is 1.79 (6.0). A first limit for a mastering-type tool is ln ratio < 0.2 (ratio < 1.22), which keeps the predicted score under half a step. It is extrapolated from 9 listeners and four noises, so it needs a listening check.
- (inference, my arithmetic) Watch the sign. Spectral subtraction raises kurtosis; a resonance suppressor cuts the strongest bins, so on noise it LOWERS it. A cut of only 1 dB on the 5 % of white-noise bins above 3 times the mean power already gives ln ratio = -0.34. Report the signed value. The published scores cover positive values only, so on the negative side use the ratio to rank settings, not as a pass/fail limit, until a listening test sets one.
- (inference, my arithmetic) Self-test for the harness. White Gaussian noise must read 6.0. Power subtraction with no floor on white Gaussian noise must give ratio = e^b and noise reduction = 4.34 b dB, i.e. ratio = 10^(reduction in dB / 10). Check it on the modified STFT, before resynthesis.
- (inference, my arithmetic) Trap: scipy.stats.kurtosis with default settings (excess, central) also reads 6 on Gaussian-noise power, by coincidence. Tell them apart with b = 1 and no floor: the raw kurtosis must be 16.3 (6e), while the scipy default gives 14.0.
- (inference, my arithmetic) The statistic is 8th order in amplitude, so it is noisy. For exponential data the relative standard error of mu4 is about sqrt(69/N): 8 % with 10^4 independent bins, 0.8 % with 10^6. Pool all bins and use about 60 s of noise (2048-point FFT, 50 % overlap, 48 kHz gives about 2.9 million bins, partly correlated). Do not average per-bin kurtoses of short files.
- (inference, my arithmetic) Two ways of computing the kurtosis behave very differently. Compute both, and never mix them in one ratio:
  - Direct moments are dominated by the largest bins and hardly see a gain floor. In the closed form above, for Gaussian noise and b = 2, the kurtosis is 44.3 with no floor, 44.0 with a floor of 0.2 (-14 dB), 39.4 with 0.4 (-8 dB) and 12.1 with 0.8 (-2 dB).
  - The gamma fit (shape from Eq. 10, then Eq. 14) uses the mean of the log, so it reacts to holes and floors. The same case gives 23.6, 15.5, 8.9 and 5.6 for floors of 0.1, 0.2, 0.4 and 0.8. It is calmer on small cuts: the 1 dB example above moves its ln ratio by -0.04 instead of -0.34. It reads 6.05 on white Gaussian noise, and it is undefined if any bin is exactly zero.
- (inference) Pooling bins with different long-term levels raises raw kurtosis on both sides. Use white noise, or normalise each bin by its long-term mean before pooling, as Yu and Fingscheidt do (Q2, Eq. 5).

### Gaps
- Source conflict: Torcoli (Q2, Eq. 1) restates this ratio with CENTRAL moments, while the original authors use RAW moments. For Gaussian-noise power spectra the two give 9 and 6 (my arithmetic). State which one the harness uses and use it on both sides of the ratio.
- The papers give no "just audible" threshold. The regression is the only published link between ratio and score that was found. The 2008 paper does not say whether its listening-test ratios came from direct moments or from the gamma fit, so check the 0.2 limit with both.
- Fig. 6a of the 2009 paper (coefficient 2, white noise) shows kurtosis increases of about 9, 6, 2 and 0.3 for floors of 0.1, 0.2, 0.4 and 0.8. Direct moments cannot give that floor dependence; the gamma fit can (17.6, 9.5, 2.9 and -0.4, my arithmetic). The paper does not say which route it used, or whether it measured resynthesised audio, so this explanation is a guess.
- The journal versions (Inoue et al. 2011; Miyazaki et al. 2012, IEEE TASLP) were not read; their results are taken from the authors' 2012 review. The EURASIP 2010 article by Takahashi et al. (ID 431347) did not load.

## Q2. Torcoli (WASPAA 2019), "An improved measure of musical noise based on spectral kurtosis"

### Takeaway
Torcoli's measure (Delta-kurt-PI) is an intrusive, frame-wise, sub-band log-kurtosis ratio computed on an A-weighted dB spectrogram that is floored 20 dB below the signal's overall level. The absolute ratio is capped at 0.5 per frame, only the worst of three bands is kept, and frames are averaged with energy weights. It reached Pearson r = 0.95 on an audio-coding listening test and r = 0.71 on the PEASS source-separation test. The baseline kurtosis ratios did much worse, and the measure costs about 1/200 of PEASS APS.

### Cited Findings
Bibliographic: M. Torcoli, "An Improved Measure of Musical Noise Based on Spectral Kurtosis", IEEE WASPAA 2019, pp. 90-94, DOI 10.1109/WASPAA.2019.8937195; arXiv 2105.13079 (May 2021) — [arXiv](https://arxiv.org/abs/2105.13079). Formulas below come from the ar5iv HTML rendering of the arXiv version — [ar5iv](https://ar5iv.labs.arxiv.org/html/2105.13079).

Baselines restated in the paper (notation: X(k,l) is the spectrogram value at bin k and frame l, K bins, L frames; N_in is the signal before processing, N_out after) — [ar5iv](https://ar5iv.labs.arxiv.org/html/2105.13079):
- Eq. 1, kurtosis (probability theory): Psi_X = mu_4 / mu_2^2 = E{(X - mu)^4} / (E{(X - mu)^2})^2.
- Eq. 2, log-kurtosis ratio of Uemura et al.: Delta-Psi = ln( Psi_Nout / Psi_Nin ).
- Eq. 3, "black-box" instantaneous kurtosis across frequency for each frame l: kurt_X(l) = [ (1/K) * sum_k (X(k,l) - mean_k X(k,l))^4 ] / [ (1/K) * sum_k (X(k,l) - mean_k X(k,l))^2 ]^2.
- Eq. 4, black-box log-kurtosis ratio: Delta-kurt = ln( kurt_Nout / kurt_Nin ), averaged over time in the baselines.
- Eq. 5, weighted kurtosis of Yu & Fingscheidt: same as Eq. 3 but on X_alpha(k,l) = alpha_X(k) * X(k,l), with alpha_X(k) = ( (1/L) * sum_l X(k,l) )^-1, so each bin is normalised by its long-term mean. Delta-kurt-W is Eq. 4 with kurt-W in place of kurt.
- Yu & Fingscheidt's Delta-kurt-W had reached r = 0.95, but on only 12 scores (the paper's ref. [14]).

Proposed measure, Delta-kurt-PI ("perceptually improved") — [ar5iv](https://ar5iv.labs.arxiv.org/html/2105.13079):
1. Perceptual pre-processing: the power spectrogram is converted to dB with A-weighting (X_dBA), giving logarithmic compression and frequency weighting. Then it is floored and shifted: X+(k,l) = max( X_dBA(k,l), thr ) - thr, with thr = P_dBA - 20, where P_dBA is the overall RMS level of X_dBA. Everything more than 20 dB below the overall level therefore becomes 0.
2. Frames where N+_out(k,l) = 0 for all k (silent after flooring) are discarded.
3. Bands (anything outside 50 Hz-16 kHz is ignored): low 50-750 Hz, central 0.75-6 kHz (3 octaves), high 6-16 kHz.
4. Per-band frame energy weight: w_B(l) = 10*log10( (1/K_B) * sum_{k in B} 10^(N+_out(k,l)/10) ).
5. Per-band absolute instantaneous log-kurtosis ratio: Delta-kurt_B(l) = | ln( kurt_B_Nout(l) / kurt_B_Nin(l) ) |, with kurt_B computed as in Eq. 3 on the bins of band B only. Each Delta-kurt_B(l) is capped at 0.5.
6. Band selection: keep the band b that maximises sum_l w_B(l) * Delta-kurt_B(l), i.e. the worst-sounding band.
7. Energy-weighted temporal mean: Delta-kurt-PI = (1/W) * sum_l w_{B=b}(l) * Delta-kurt_{B=b}(l), with W = sum_l w_{B=b}(l). For evaluation it is rescaled linearly to 0-100.

STFT parameters: 48 kHz sampling (inputs resampled to 48 kHz), sine window of 1024 samples, 50 % overlap, DFT length 2048 (twice the window) — [ar5iv](https://ar5iv.labs.arxiv.org/html/2105.13079).

Handling of signal types and of the reference — [ar5iv](https://ar5iv.labs.arxiv.org/html/2105.13079):
- The measure is intrusive: it needs the signal before processing (N_in) and after it (N_out), time-aligned.
- Speech and music get no separate treatment. Choosing the worst band stands in for "the worst-sounding band".
- Non-stationarity is handled by keeping Delta-kurt_B(l) frame-wise and averaging it with energy weights. The baselines use a plain time mean.
- In the source-separation test, the kurtosis measures used only frames where the target is inactive (only interferers present), about 15 % of the frames available to APS. In the audio-coding test, the whole signal was used.
- Baseline output ranges used in the paper's controlled test: Delta-kurt limited to [0, 1.4] and Delta-kurt-W to [0, 2.2], both rescaled to 0-100. In the audio-coding test, Delta-kurt was clipped at 0 ("Delta-kurt_lim").

Validation — [ar5iv](https://ar5iv.labs.arxiv.org/html/2105.13079):
The values below were checked against the arXiv PDF, figures included — [PDF](https://arxiv.org/pdf/2105.13079):
- Why the baseline fails: on a harp arpeggio with randomly zeroed bins, which gives clearly audible musical noise, Delta-kurt (Eq. 4) is 0. The paper's reason: the spectral kurtosis calculation "is dominated by the large number of bins with zero or negligible magnitude".
- Test 0, controlled distortion. A percentage of randomly selected STFT bins (0 to 99.8 %) is zeroed on 11 ten-second mixtures of stereo backgrounds (music, environmental, direct signals) with centre-panned male and female speech. The response score rho rewards monotonicity, low inter-item deviation and range spanning. Results (Fig. 2): Delta-kurt rho = 0.69, Delta-kurt-W 0.84, Delta-kurt-PI 0.96, APS 0.95.
- Test 1, audio-coding listening test (S. Dick, N. Schinkel-Bielefeld, S. Disch, AES 143rd Convention 2017). 16 subjects rated 8 items processed by a simulation of sub-optimal audio coding at 5 coarse quality levels (monaural artefacts). The whole input and output signals serve as N_in and N_out. Hidden references were excluded from r and t because they bias the coefficients upward.
- Fig. 3 (audio coding): APS r = 0.95, t = 0.83; Delta-kurt r = 0.01, t = -0.07; Delta-kurt_lim r = -0.32, t = -0.09; Delta-kurt-W r = -0.24, t = -0.21; Delta-kurt-PI r = 0.95, t = 0.81. Delta-kurt-PI also outperformed all the other tools assessed in Torcoli and Dick (AES 144th, 2018) for this task.
- Test 2, PEASS training listening test (Emiya et al., 2011). 23 listeners (3 excluded) rated "absence of additional artificial noise" for 10 signals from 4 separation algorithms. The items were heterogeneous (overlapping speakers, ensembles with or without voice) at 16 or 44.1 kHz, resampled to 48 kHz. Items 1, 2 and 4 were excluded and anchors were not used. 10 of the 20 retained listeners failed to identify the hidden reference. APS was trained on these scores.
- Fig. 4 (source separation): APS r = 0.90, t = 0.73; Delta-kurt r = 0.29, t = 0.17; Delta-kurt_lim r = 0.11, t = 0.12; Delta-kurt-W r = -0.46, t = -0.33; Delta-kurt-PI r = 0.71, t = 0.55.
- Timing: the PEASS Matlab code took about 20 s for 5 s of audio (Matlab 2016, i7-3770 at 3.4 GHz). The author's non-optimised Matlab Delta-kurt-PI took about 0.1 s.
- The paper names three countermeasure and measure references. Esch and Vary, "Efficient Musical Noise Suppression for Speech Enhancement Systems" (ICASSP 2009), is a countermeasure. Hamon et al. (ICASSP 2017, isolated-peak localisation) is a measure. Its ref. [15] says ITU-T P.1130 (2015), Appendix I, recommends Delta-kurt-W.
- On audio coding, Delta-kurt-PI is nearly as good as PEASS APS — [arXiv abstract](https://arxiv.org/abs/2105.13079).
- Cost for 5 s of audio: APS about 20 s, Delta-kurt-PI about 0.1 s ("two orders of magnitude" less) — [ar5iv](https://ar5iv.labs.arxiv.org/html/2105.13079).
- Code: the paper gives no URL for Delta-kurt-PI. The only URL is for PEASS 2.0.1 (http://bass-db.gforge.inria.fr/peass/) — [ar5iv](https://ar5iv.labs.arxiv.org/html/2105.13079).

### Inferences
- (inference) The 20 dB floor below overall level is what makes the measure work on music and speech, not only on stationary noise. Low-level bins, where kurtosis is dominated by numerical noise or by the noise floor of quiet passages, no longer count.
- (inference) Because the per-frame value is the absolute log ratio, both peakier output (isolated bins, i.e. musical noise) and flatter output (smearing) raise the score. The cap at 0.5 stops single extreme frames from dominating.
- (inference) For SPECTRAIR, Delta-kurt-PI can be computed on the whole processed signal versus the dry input. That fits a resonance suppressor and an enhancer, which have no "noise-only" segment.

### Gaps
- Exact A-weighting implementation (per-bin A-weight curve in dB added to 10*log10 power? any spectral power offset?) not stated in the rendered text; the dB conversion formula is described in words only.
- Values of the baselines and of APS on the two tests are only in the figures, so they could not be read from the HTML.
- No official code for Delta-kurt-PI was found in the paper.

## Q3. Other objective musical-noise / artefact measures and their limits

### Takeaway
PEASS APS is the best-validated artefact predictor (r = 0.95 on musical noise in audio coding). It is fully intrusive, though: it needs the separated reference sources, which a mastering-type processor does not have, and it costs about 4 s of computation per second of audio. The isolated-spot count of Hamon et al. (2017) is reference-free and physically intuitive, but it has only preliminary validation. Simple histogram-tail and kurtosis checks are cheap, but without perceptual pre-processing they are unreliable. For SPECTRAIR (inference): use Delta-kurt-PI on whole programme files, dry against processed, plus the Q1 kurtosis ratio on test noise that the harness supplies.

### Cited Findings
PEASS APS (Artifact-related Perceptual Score). Source: V. Emiya, E. Vincent, N. Harlander, V. Hohmann, "Subjective and objective quality assessment of audio source separation", IEEE TASLP 19(7), 2011, pp. 2046-2057; PEASS 2.0.1.
- r = 0.95 with perceived musical noise in an audio-coding test, per Torcoli and Dick (AES 144th, 2018) as cited in — [Torcoli 2019](https://arxiv.org/pdf/2105.13079).
- r = 0.90 on the PEASS training test, on which it was trained; response score rho = 0.95 on random bin zeroing — [Torcoli 2019](https://arxiv.org/pdf/2105.13079).
- It is fully intrusive: it uses "the reference target and interfering sources". About 20 s of Matlab time per 5 s of audio — [Torcoli 2019](https://arxiv.org/pdf/2105.13079).

Isolated time-frequency "spot" count. Source: R. Hamon, V. Emiya, L. Rencker, W. Wang, M. Plumbley, "Assessment of Musical Noise Using Localization of Isolated Peaks in Time-Frequency Domain", ICASSP 2017, pp. 696-700 — [PDF](https://personalpages.surrey.ac.uk/w.wang/papers/HamonERWP_ICASSP_2017.pdf). The paper says that:
- An isolated peak in a modified STFT is not consistent. After resynthesis, its energy spreads into a time-frequency "spot" whose shape is fixed by the analysis window, the synthesis window and the hop (their Eq. 7). Musical noise can therefore be measured on the output signal alone, "regardless of the spectral technique that generated it".
- Algorithm 1, step 1: detect small local minima of the output spectrogram (stand-ins for STFT zeros), below a maximum value tau_0 so that they lie only in low-energy regions.
- Step 2: build a Delaunay triangulation over the minima.
- Step 3: keep triangles with at least one edge longer than a threshold along the frequency axis, set from the expected spot size.
- Step 4: group adjacent triangles into domains and keep those whose duration and bandwidth match the expected spot. The measure is "simply taking the number of detected spots".
- Settings: the detection STFT uses a Hamming window of 128 samples with hop 1. The test generators resynthesise with a 256-sample sine window and hop 128. Test material: the first 2 s of the SiSEC 2011 mix dev1_bearlin_roads_snip_85_99.
- Experiment 1, artificial peaks: S~ = S + mu*M, where M is a Bernoulli(p) mask. The spot count rises as p goes from 1e-4 to 1e-2 (peaking at about 55 domains near p of a few 1e-3 in Fig. 4), then falls as the spots merge into a white-noise-like texture. The count is therefore not monotonic in damage.
- Experiment 2, OMP denoising at 10 dB SNR: the spot count falls from about 90 to about 25 as the stopping error goes from 1.00 to 1.15 sigma^2 (Fig. 5).
- Limits: the work is preliminary. Results were checked by informal listening only, "need to be confirmed with formal listening tests", and were not compared with other measures.
- On Derakhshan, Rahmani, Akbari, Ayatollahi (ICASSP 2009, pp. 4429-4432), the paper says: that earlier objective measure combines distinctiveness and non-harmonicity of isolated peaks with similarity between consecutive frames, and "The complexity of each step makes this measure difficult to interpret and to implement".

Other indicators and notes:
- Log-histogram tails of the processed noise spectrum magnitude are used as an informal musical-noise indicator by Breithaupt et al. 2007 — [PDF](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf).
- Yu and Fingscheidt's weighted log-kurtosis ratio (Delta-kurt-W) is recommended in ITU-T P.1130 (2015), Appendix I — [Torcoli 2019](https://arxiv.org/pdf/2105.13079). In Torcoli's tests it did not correlate (r = -0.24 coding, -0.46 separation).
- A 2006 EUSIPCO paper proposes a measure for harsh, musical-noise-like residuals based on an image-processing technique and an auditory-loudness filter. This comes from a search snippet only; the full text was not read — [EUSIPCO 2006](https://new.eurasip.org/Proceedings/Eusipco/Eusipco2006/papers/1568982169.pdf).
- Gerrits et al. (2013) report that the amount of musical noise and speech quality or intelligibility cannot be optimised together with a single instrumental measure. Search snippet only — [Gerrits 2013](https://www.commsp.ee.ic.ac.uk/~ndg/papers/Gerrits2013.pdf).
- Goh, Tan and Tan (IEEE TSAP 6(3), 1998, pp. 287-292) detect musical noise on the output alone. For each cell they take the variance of 20 log10(|S| + 1) along 7-point line segments in 16 positions and orientations, and keep the lowest. A low value means a speech ridge or patch; a high value (threshold 200, with 32 ms frames and an 8 ms hop) means musical noise. They note that musical noise also forms short ridges, not only isolated peaks — [PDF](https://phyweb.physics.nus.edu.sg/~phytanb/postprocessing.pdf).
- Esch and Vary (ICASSP 2009) apply the gains computed for the noisy mixture separately to the speech and to the noise, so the processed noise is available on its own for measurement — [PDF](https://www.iks.rwth-aachen.de/fileadmin/publications/esch09.pdf).

### Inferences
Which measures suit SPECTRAIR, which has no separated stems and no noise-only passages in real programme:
- (inference) Only stem-based measures are ruled out. An offline harness always has the dry input, aligned to the output, so before/after measures work.
- (inference) On programme, use Delta-kurt-PI (Q2) on the whole file, dry against processed. Of the measures found, it is the only cheap one validated on whole signals with no noise-only part (audio coding, r = 0.95).
- (inference) Its zero point needs a control. It responds to any change of spectral peakiness inside three wide bands, so a harmless static EQ also scores above zero. Render the long-term average of the applied gain curve as a fixed EQ, and judge "processed minus control".
- (inference) To tune the gain smoother, use the Q1 kurtosis ratio on noise you supply, which restores the noise-only condition. Run two variants:
  - white and pink noise as the main input;
  - noise as the main input with programme as the sidechain key, so gains computed from programme act on a known noise. This is Esch and Vary's separation in another form. The render tool already accepts `--sc` with `--set sc=key`, and `zsp.render.render()` has a `sidechain` argument (checked in the source tree on 2026-12-21).
- (inference) Before pooling, divide each bin by its own long-term mean, separately in the dry and the processed file. A static EQ then gives a ratio of 1, so only time-varying gain counts.
- (inference) For debugging, add a gain-domain index on stationary noise from the render tool's `--curves` output: the RMS frame-to-frame change of the cut in dB per ERB band, and the share of cells whose cut exceeds the local median (about 1 ERB by 60 ms) by more than 1 dB. It shows where the smoother fails, but no listening data supports it.
- (inference) Low priority: the isolated-spot count and the line-segment variance. Both look for peaks surrounded by near-empty cells. Cuts of a few dB leave few such cells, and music has natural isolated peaks. If used, take the processed-minus-dry difference.
- (inference) Leave PEASS APS out of the routine harness: it needs stems and about 4 s of computing per second of audio. It could serve as an occasional cross-check on synthetic mixtures.
- (inference) Measure the gain stage with the harmonic exciter off. Added harmonics change spectral kurtosis without being musical noise.

Harness recipe (inference; functions are those in `Research/Python/zsp`):
1. Signals: `white_noise(60)` and `pink_noise(60)`, plus the programme set. Use Soft detection: Hard has an absolute gate at -48 to -36 dBFS per bin, and noise at -20 dBFS RMS sits near -46 dBFS per bin at N = 2048 (my arithmetic).
2. Render every quality mode, compensate the latency and drop the first 5 s, so the slow references settle.
3. Noise files: power STFT, per-bin normalisation, pooled kurtosis (direct moments and gamma fit, see Q1), signed ln ratio, in the three bands of Q2.
4. Programme files: Delta-kurt-PI, processed minus static-EQ control.
5. Compare two settings only at equal mean cut (adjust Depth until the mean cut matches). Otherwise the setting that simply does less looks better. The Saruwatari group also compares methods at equal noise reduction (Q1).
6. Calibrate once by ear on SPECTRAIR's own output, for example with the 0-4 scale of Uemura 2008, and refit the limits.

### Gaps
- None of these measures was validated on resonance suppressors, dynamic EQs or enhancers. All listening data come from noise reduction, audio coding and source separation.
- No published audibility threshold was found for Delta-kurt-PI.
- BSS Eval SAR and PEAQ-type measures were not examined, so nothing is claimed about them.
- The EUSIPCO 2006 and Gerrits 2013 items above rest on search snippets only.

## Q4. Practical guidance: smoothing strategies that reduce musical noise

### Takeaway
Musical noise comes from short, spectrally isolated outliers in the gain. The strongest documented fix is to smooth the gain's fine structure over time while leaving its coarse envelope fast: cepstral smoothing. Classic levers are also documented: decision-directed recursive smoothing of the SNR (alpha 0.92-0.98 in common use, 0.97-0.99 by kurtosis analysis) and a gain or SNR floor near -15 dB. For SPECTRAIR (inference): published settings convert to about 45-75 ms for narrow gain features, while the attack is 8 ms, so the first thing to test is a slower attack where the evidence is weak. The 400 dB/s slew limit hardly ever acts on typical cuts.

### Cited Findings
Breithaupt, Gerkmann, Martin, "Cepstral Smoothing of Spectral Filter Gains for Speech Enhancement Without Musical Noise", IEEE Signal Processing Letters 14(12), Dec. 2007, pp. 1036-1039 — [PDF](https://www.inf.uni-hamburg.de/en/inst/ab/sp/publications/paper-in-journals-pdf/2007-breithaupt-gerkmann-martin-ieee-signal-process-lett.pdf):
- Setup: fs = 8 kHz, DFT length M = 256, overlap M/2, periodic Hann window. Wiener gain G(k,l) = xi(k,l) / (1 + xi(k,l)), with decision-directed a priori SNR xi(k,l) = alpha * |S^(k,l-1)|^2 / P^_n(k,l-1) + (1 - alpha) * (gamma(k,l) - 1), where gamma is the a posteriori SNR |Y|^2 / P^_n.
- "Typical values for the smoothing factor are in the range 0.92 to 0.98." Flooring xi at xi_min = 0.2 "alleviates musical noise to some extent", which is the same as a gain floor G_min = xi_min / (1 + xi_min). (My arithmetic: 0.167, about -15.6 dB.)
- A lower alpha gives heavier tails in the histogram of the filtered noise spectrum (more outliers), hence more audible musical noise. For babble noise, the histogram hardly changes with alpha, so recursive SNR smoothing alone cannot control musical noise in non-stationary noise.
- Algorithm. Step 1, cepstrum of the gain: G_cep(k',l) = IDFT{ log G(k,l) }.
- Step 2, recursive smoothing: G_cep_s(k',l) = beta * G_cep_s(k',l-1) + (1 - beta) * G_cep(k',l), applied to cepstral bins k' in {k'_low ... D-1} minus K', with D = M/2 + 1.
- Step 3, envelope protection: no smoothing for k' < k'_low = 4, which keeps the spectral envelope, onsets and plosives intact.
- Step 4, pitch protection: the pitch bins K' = {k'_p - 1, k'_p, k'_p + 1} use beta_pitch = 0.4. k'_p is the argmax of G_cep over quefrencies corresponding to 70-500 Hz (k' = 16...114 at 8 kHz), searched only when a VAD signals speech.
- Step 5: all other bins use beta = 0.8, with alpha = 0.94 in the decision-directed estimator.
- Step 6, back to the spectrum: G_smooth(k,l) = exp( DFT{ G_cep_s(k',l) } ), constrained to be <= 1.
- The log in step 1 is "not essential" for selective smoothing, but it "considerably reduces noise shaping" in stationary Gaussian noise.
- With beta = 0.8, white or pink noise shows slight noise shaping at word ends (speech sounds slightly reverberant). This does not happen with beta = 0.7.
- With cepstral smoothing, "Even for alpha = 0.92, no musical noise is perceivable in Gaussian noise."
- Listening test: pairwise preference by 12 non-expert listeners, 10 sentences per noise type, 0 dB segmental SNR; cepstral smoothing (CS) vs the conventional soft-gain filter. Babble: background 68 % for CS vs 5 % (27 % equal), speech 54 % vs 8 %, overall 75 % vs 7 %. Pink noise: background 18 % vs 18 % (64 % equal), speech 52 % vs 23 %, overall 50 % vs 22 %. Seven expert listeners also clearly favoured CS.
- Earlier musical-noise countermeasures the letter lists: soft gain with speech-presence uncertainty (Malah, Cox, Accardi 1999); parametric recursive gain curves (Linhard and Haulick 1999); post-processing that removes spectral peaks (Goh, Tan and Tan 1998); adaptive recursive averaging of the gain (Gustafsson, Nordholm, Claesson 2001). On plain temporal gain smoothing, the authors note it "would also severely affect speech components", so its constant "has to be carefully adapted".
- The letter itself uses the log-histogram of the filtered spectrum magnitude as an objective musical-noise indicator: heavier tails mean more outliers and more musical noise.

Decision-directed smoothing. Cappé, "Elimination of the musical noise phenomenon with the Ephraim and Malah noise suppressor", IEEE Trans. Speech and Audio Processing 2(2), April 1994, pp. 345-349, read in full — [author's PDF](https://www.di.ens.fr/olivier.cappe/Publications/Self-archive/ephma94.pdf):
- Rule: R_prio(p) = (1 - alpha) * max(R_post(p), 0) + alpha * |G(p-1) X(p-1)|^2 / v, with R_post = |X|^2 / v - 1 and v the noise power. Ephraim and Malah set alpha to about 0.98 from simulations.
- Weak evidence is smoothed and strong evidence is not. With R_post near or below 0 dB, R_prio is a heavily smoothed R_post with much lower variance. Far above 0 dB it follows R_post with one frame of delay. The paper names this non-linear smoothing as the main reason musical noise disappears.
- In noise, the mean and standard deviation of R_prio are proportional to (1 - alpha) for alpha above 0.9. The mean is about -15 dB at 0.98 and -25 dB at 0.998. The second value audibly alters transients.
- A new component gets a gain near 1 at once only if its SNR exceeds 1 / (1 - alpha). The paper quotes 15 dB for 0.98 (my arithmetic: 17 dB).
- Floor: some low-level musical noise stays audible unless R_prio is limited from below. A limit of about -15 dB is enough at alpha = 0.98, and the average noise reduction is then about 1 / R_min.
- Overlap of 2/3 or more shortens the onset delay, with only slight perceptual differences from 50 %.

Kurtosis against alpha. Kanehara et al., APSIPA 2012 (16 kHz, FFT 1024, hop 256 = 16 ms; values read off the figures) — [NAIST PDF](https://naist.repo.nii.ac.jp/record/4898/files/APSIPA2012_171.pdf):
- Ephraim-Malah amplitude estimator on Gaussian noise: log kurtosis ratio about 1.4 for alpha from 0.80 to 0.90, 1.1 at 0.96, 0.6 at 0.98 and 0.1 at 0.99. The drop starts after 0.97, while noise reduction keeps rising (about 7 dB at 0.80, 14 dB at 0.98).
- Log-spectral estimator: about 2.1 at 0.80, 2.4 at 0.94, 1.8 at 0.98, 1.0 at 0.99.
- Speech distortion (cepstral distance) grows steadily with alpha, so the authors place the useful range at 0.97-0.99.

Gain floors:
- Esch and Vary use 20 log10(G_min) = -15 dB together with decision-directed smoothing — [PDF](https://www.iks.rwth-aachen.de/fileadmin/publications/esch09.pdf).
- Spectral subtraction with coefficient 2 on white noise: the kurtosis increase falls from about 12.5 with no floor to 9, 6, 2 and 0.3 with amplitude floors of 0.1, 0.2, 0.4 and 0.8 (-20, -14, -8 and -2 dB; values read off Fig. 6a). A high floor also reduces the noise reduction — [Takahashi 2009](https://naist.repo.nii.ac.jp/record/4644/files/ICASSP_2009_229.pdf).
- Audacity's default range is 6 dB, and its manual advises the lowest value that gives acceptable results — [Audacity manual](https://manual.audacityteam.org/man/noise_reduction.html).

Smoothing over frequency:
- Esch and Vary, "Efficient Musical Noise Suppression for Speech Enhancement Systems", ICASSP 2009, pp. 4409-4412: a post-filter that works on any gain rule. The frame ratio zeta is output power / input power. With zeta >= 0.4 there is no smoothing; below that, the gains get a moving average over N = 2 * round((1 - zeta/0.4) * 10) + 1 bins, so up to 21 bins. Setup: 8 kHz, FFT 256 (31.25 Hz per bin), 20 ms frames, 50 % overlap — [PDF](https://www.iks.rwth-aachen.de/fileadmin/publications/esch09.pdf).
- In their informal test (13 experienced listeners, 208 votes) 71.6 % preferred the version with the post-filter, 17.3 % the one without, and 11.1 % had no preference. The reason given was less musical noise — [PDF](https://www.iks.rwth-aachen.de/fileadmin/publications/esch09.pdf).
- Audacity averages the logs of the gains over +/-6 bins by default, with a 2048-sample Hann window and 4 steps per window — [Audacity source](https://doxy.audacityteam.org/_noise_reduction_base_8cpp_source.html). The manual suggests 1-6 bands when artefacts remain, and warns that the wanted audio may become less clear — [Audacity manual](https://manual.audacityteam.org/man/noise_reduction.html).

Limits on the speed of the gain:
- Lukin and Todd (AES 123, 2007, paper 7168): limiting the speed of change of the gain, like attack and release in a multiband gate, reduces musical noise but suppresses transients and leaves tails of weakly suppressed noise after them. The Ephraim-Malah rule leaves similar tails; shortening its smoothing shortens them but brings musical noise back — [PDF](https://imaging.cs.msu.ru/pub/MusicalNoise07.pdf).
- Their alternative is non-local-means smoothing of the spectrogram: 50 ms Hann window, 75 % overlap, 8x8 blocks, search range +/-8 bins and 16 blocks back to 4 ahead. PSNR gain at 15 dB SNR: 6.69 dB for plain subtraction, 5.98 for Ephraim-Malah, 6.79 for their hybrid. It ran slightly slower than real time on a 3 GHz Pentium 4 (mono, 44.1 kHz) — [PDF](https://imaging.cs.msu.ru/pub/MusicalNoise07.pdf).
- Audacity fixes a 20 ms attack and a 100 ms release, applied as a constant slope in dB per block: range / (1 + int(time * rate / step)) — [Audacity source](https://doxy.audacityteam.org/_noise_reduction_base_8cpp_source.html). At 44.1 kHz with the 6 dB default that is 258 dB/s up and 57 dB/s down (my arithmetic).
- Audacity's default detector treats a band as signal only if at least two of the five overlapping windows around the frame exceed the threshold, so a peak in a single window is ignored — [Audacity source](https://doxy.audacityteam.org/_noise_reduction_base_8cpp_source.html).
- US 6,088,668 (filed 1998) smooths each channel gain with a forgetting factor that depends on SNR: high at low SNR against musical noise, low at high SNR for fast updates, between 1.0 and 0.01 over a 30 dB range. Google Patents lists it as expired in 2018; the legal status was not checked further — [Google Patents](https://patents.google.com/patent/US6088668A/en).
- Goh, Tan and Tan choose 7-point line segments at an 8 ms hop because most musical-noise ridges are shorter than that and speech ridges are longer — [PDF](https://phyweb.physics.nus.edu.sg/~phytanb/postprocessing.pdf).

SPECTRAIR's smoother today (read from the source tree on 2026-12-21; it was being edited by others, so re-check before use):
- At 48 kHz the main FFT / hop is 2048/512 (Balanced), 2048/256 (High Quality), 4096/512 (Ultra), 1024/512 (Eco) and 256/64 (Low Latency) — `Source/Engine/SpectrairEngine.cpp`.
- The target cut in dB is smoothed over frequency by a Gaussian with sigma = 0.125 ERB (0.25 ERB wide), never below 0.8 bins — `Source/Engine/ZTCE/ErbKernel.h`, `GainSmoother.h`.
- Then one-pole smoothing per bin in dB, 8 ms attack and 120 ms release at 1 kHz, multiplied by (1000/f)^0.35 limited to 0.5-2. So 16/240 ms below about 140 Hz and 4/60 ms above about 7.2 kHz — `GainSmoother.h`, `Source/Engine/EngineSettings.h`.
- Slew limit 400 dB/s for the cut and 200 dB/s for the lift. The lift uses 40 ms / 250 ms — `SpectrairEngine.cpp`.
- Upstream, levels are averaged over 40 ms, and the detector mixes instant evidence (weighted by tonality) with evidence smoothed over 0.15 to 1.2 s, according to Selectivity — `docs/mathematics/dsp_formulation.md`.
- Typical cuts in Soft detection: median 0.5 dB, 90th percentile 1.4 dB on the project's validation material — comment in `SpectrairEngine.cpp`.

### Inferences
Time scales:
- (inference, my arithmetic) Three independent sources point to about 45-75 ms as the time scale that separates musical noise from real components:
  - cepstral smoothing with a 16 ms hop: beta = 0.8 is a 72 ms time constant and beta = 0.7 is 45 ms;
  - the decision-directed rule at alpha = 0.98 with a 16 ms hop: about 61 ms in noise (next item);
  - Goh's line segments: 7 frames of 8 ms, 56 ms.
- (inference, my arithmetic) alpha = 0.98 is not a 50-frame average. For small SNR the Ephraim-Malah gain gives |G X|^2 / v = (pi/4) R_prio, so the recursion is a one-pole with coefficient alpha * pi/4 = 0.77, a memory of 3.8 hops. This reproduces Cappé's averages (-15.0 dB at 0.98, -24.7 dB at 0.998), which supports it. Convert to milliseconds from 3.8 hops, not from ln(0.98).

What the current settings do (my arithmetic, 48 kHz):
- (inference) The 8 ms attack is 6 to 9 times faster than those time scales. In Balanced one hop is 10.7 ms, so a random peak that reaches the smoother is followed by 74 % within one frame at 1 kHz and 93 % above 7.2 kHz, then held by the 120 ms release. The upstream averaging and persistence hide part of this. The risk is highest at low Selectivity, where instant evidence dominates.
- (inference) The slew limit is not an anti-flutter device today. At 1 kHz it acts only when the target jumps by more than 5.8 dB (Balanced, Eco, Ultra), 4.4 dB (High Quality) or 3.5 dB (Low Latency), against typical cuts of 0.5-1.5 dB. The release never reaches it for cuts below about 24 dB.
- (inference) At low frequencies the frequency smoothing sits at its 0.8-bin minimum: below about 1.2 kHz in Balanced and High Quality, 0.47 kHz in Ultra, 2.6 kHz in Eco and 10.9 kHz in Low Latency. There it is narrower than the main lobe of the analysis window (3 bins), so it cannot average an isolated peak with independent neighbours. Its half-height width is 44 Hz at 1 kHz and 134 Hz at 4 kHz in Balanced, against 280 Hz in Audacity and up to 656 Hz in Esch and Vary. Time smoothing has to do the work there.

Tuning plan. Measure first with the Q3 recipe: with cuts this small the engine may already pass, and then the smoother should be left alone.

| Lever | Now | From the literature | Values to sweep |
|---|---|---|---|
| Attack when evidence is weak | 8 ms | 45-75 ms (converted, see above) | 8, 20, 40, 60, 90 ms |
| Slew limit for the cut | 400 dB/s | 258 up, 57 down (Audacity, 6 dB) | 50, 100, 200, 400 dB/s |
| Frequency smoothing when evidence is weak | 0.25 ERB, sigma >= 0.8 bin | 280-656 Hz | 0.25, 0.5, 1 ERB; sigma >= 0.8, 1.5, 2.5 bins |
| Largest cut on noise-like bins | Max Cut (12 dB) | 15 dB; 6 dB (Audacity) | 3, 6, 12 dB |
| Release | 120 ms | 100 ms (Audacity) | 60, 120, 240 ms |

1. (inference) Attack first, and only for weak evidence. Keep 8 ms where the excess is at least 6 dB above the detection threshold, use 60 ms at the threshold, and interpolate on a log scale. This is Cappé's principle (smooth weak evidence, pass strong evidence) and that of US 6,088,668. The existing "peak does not persist" variable (`mov` in `dsp_formulation.md`) could drive it instead. A cheaper variant is Audacity's rule: allow the fast attack only if the excess was also present in an earlier frame.
2. (inference) Slew limit next. Going from 400 to 200 dB/s should change nothing measurable at default settings; if it does, cuts are larger than assumed. At 100 dB/s the limit starts to act on 1.5 dB jumps in Balanced, and at 50 dB/s on 0.7 dB jumps. Use the low value only for weak evidence, otherwise real resonances are caught late: 12 dB at 100 dB/s takes 120 ms.
3. (inference) Widen the frequency smoothing only where evidence is weak, as Esch and Vary do. Widening it everywhere would blur the narrow cuts that are the product's purpose. Drive it per ERB band from tonality or persistence, not from Esch and Vary's frame power ratio: with cuts of about 1 dB that ratio stays near 1. Keep averaging in dB, as Audacity and Breithaupt do.
4. (inference) Limit the cut on noise-like bins to 6 dB or less, and allow the full Max Cut only for persistent evidence. Do not judge this lever with direct-moment kurtosis alone, which hardly sees deep floors (Q1); add the gamma-fit variant, Delta-kurt-PI or the gain-domain index.
5. (inference) Leave the release for last. It is already close to Audacity's 100 ms, and a longer one mainly lengthens the tail after a resonance stops. After a 12 dB cut the bin returns to within 1 dB in 298 ms at 1 kHz, 596 ms below 140 Hz and 149 ms above 7.2 kHz.
6. (inference) If this is not enough, try cepstral smoothing of the log gain on the instant-evidence part only, so that persistent resonances keep their speed. Protect quefrencies below 0.5 ms (gain shapes wider than about 2 kHz). For a 45 ms time constant, the milder setting that showed no reverberant side effect, beta is 0.79 at a 10.7 ms hop, 0.89 at 5.3 ms and 0.97 at 1.33 ms. Cost: one extra FFT pair per frame and channel. The project's earlier notes list a related patent (US 8,271,271, status not checked; see [W8] in `scientific_spectral_processing.md`), so check it before shipping.
7. (inference) Repeat every sweep in each quality mode. The time constants are in milliseconds, but the share of a jump taken in one frame ranges from 15 % (Low Latency) to 74 % (Balanced).

Starting limits, to be confirmed by listening (proposals, not literature values unless noted):
- Test noise: ln kurtosis ratio below +0.2 at default settings and below +0.45 at the most aggressive settings (from the Uemura regression, Q1). For negative values, only require that a change brings the ratio closer to 0 at equal mean cut.
- Programme: Delta-kurt-PI at most 0.05 above the static-EQ control (10 % of its 0.5 cap).
- Stationary input: gain modulation below 0.5 dB between 1 and 20 Hz and below 0.1 dB between 20 and 300 Hz. These are the targets already set in `docs/research/reports/Risonanze spettrali e aria armonica.md`.
- Guard rails, on a +12 dB, Q 15 resonance in pink noise: final cut not more than 0.5 dB smaller than now, and time to 90 % of the cut not more than one hop longer than now.

### Gaps
- Berouti, Schwartz and Makhoul (1979, spectral floor and oversubtraction) and Boll (1979) could not be read: no accessible copy loaded. Their parameter values are not reported here.
- Ephraim and Malah (1984) and the adaptive gain averaging of Gustafsson, Nordholm and Claesson (2001) were not read. The first is quoted through Cappé; the second is only named in Breithaupt's letter.
- No publication was found that ties a slew limit in dB/s to audible musical noise. Lukin and Todd discuss the idea without numbers; Audacity's constants are software defaults with no listening data.
- No study of musical noise in resonance suppressors or dynamic EQs was found. The 60 ms, 6 dB and 0.05 values above are starting points to be tested.
- The figures for the current settings describe the smoother alone, one bin at a time. They do not include the 40 ms averaging, the persistence filter or the reduction budget of the real engine, and nothing here was run or measured.

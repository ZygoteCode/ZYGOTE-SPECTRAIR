# Objective measures of musical noise in STFT gain processing (spectral kurtosis focus)

STATUS: PARTIAL (first save, 2026-12-21). Items below are NOT yet verified against sources unless they carry a link.
They come from prior knowledge and are kept here as placeholders, all in the Gaps sections. They are replaced as the research goes on.

## Q1. Kurtosis ratio / log kurtosis ratio (Uemura, Takahashi, Saruwatari et al., 2008-2009)

### Takeaway
(pending) The measure compares the kurtosis of the power-spectrum distribution of noise-only time-frequency bins after processing with the kurtosis before processing.

### Cited Findings
- (pending)

### Inferences
- (pending)

### Gaps
- UNVERIFIED (prior knowledge): kurtosis is computed on POWER spectral components of noise-only segments, kurt = mu4 / mu2^2 with raw moments mu_m = integral of x^m P(x) dx (not central moments); Gaussian-noise power spectra are exponential (gamma shape alpha = 1), whose kurtosis on that definition is 6.
- UNVERIFIED: kurtosis ratio = kurt_proc / kurt_org; log kurtosis ratio = log(kurt_proc / kurt_org); a strong correlation with subjective musical noise was reported.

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
- Test 1: audio-coding listening test (Dick et al., AES 143rd Convention, 2017), monaural coding artefacts, 16 subjects. The rendered page gave the items and quality levels as "8 items, 5 coarse quality levels", but the digits looked garbled in conversion, so these counts are unconfirmed. Hidden references were excluded from the correlations.
- Test 2: PEASS training listening test (Emiya et al., 2011), "absence of artificial noise" ratings by 23 listeners (3 excluded), 10 signals from 4 separation algorithms. Items 1, 2 and 4 were excluded and anchors were not used. 10 of the 20 retained listeners failed to identify the hidden reference.
- Delta-kurt-PI: Pearson r = 0.95 and Kendall tau = 0.81 on audio coding; r = 0.71 and tau = 0.55 on source separation. The baselines (Delta-kurt, Delta-kurt_lim, Delta-kurt-W) showed low or no correlation on audio coding and clearly lower correlation on source separation. Their exact values appear only in the paper's figures.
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
(pending)

### Cited Findings
- (pending)

### Inferences
- (pending)

### Gaps
- UNVERIFIED candidates to check: PEASS artefact-related perceptual score (APS), BSS Eval SAR, isolated time-frequency peak counts, PEAQ-based measures.

## Q4. Practical guidance: smoothing strategies that reduce musical noise

### Takeaway
(partial) Musical noise comes from short, spectrally isolated outliers in the gain. The strongest documented fix is to smooth the gain's fine structure over time while leaving its coarse envelope fast: cepstral smoothing. Classic levers are also documented: decision-directed recursive smoothing of the SNR (alpha 0.92-0.98) and a gain or SNR floor.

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

### Inferences
- (pending)

### Gaps
- UNVERIFIED candidates to check: decision-directed a priori SNR (Ephraim-Malah, alpha around 0.98), Cappe 1994 analysis, gain floors / spectral flooring (Berouti), cepstral smoothing of gains (Breithaupt, Gerkmann, Martin), temporal/frequency gain smoothing, slew limits.

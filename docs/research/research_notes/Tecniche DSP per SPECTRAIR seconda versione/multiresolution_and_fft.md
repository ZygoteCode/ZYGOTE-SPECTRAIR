# Multi-resolution spectral analysis and a fast real FFT for SPECTRAIR v2

These notes cover roadmap items A1 (multi-resolution analysis for the bass) and G32 (SIMD and a faster FFT). Written 2026-12-21.

**Source labels.** Every finding carries its source:

- **[PAPER]**: a paper or preprint whose full text I read.
- **[DOC]**: an official documentation page I read in full.
- **[README] / [LICENCE]**: a repository README or licence file I read directly.
- **[MANUAL]**: a vendor manual page I read directly.
- **[SEARCH]**: taken only from a search-result summary; I did not open the page, so treat it as weaker.
- **[PROJECT NOTE]**: relayed from the earlier SPECTRAIR research notes, which cite the original URL. I did not re-fetch these.
- **[CODE]**: read from the SPECTRAIR source tree.

**Inference labels.** In the Inferences sections:

- **[INFERENCE]**: my own reasoning.
- **[OWN CALC]**: a small numerical check I ran with numpy. The scripts are in the session scratchpad, not in the repo.
- **[OWN DERIVATION]**: textbook maths I worked out myself.

**Current SPECTRAIR geometry, used throughout [CODE]:**

- `SpectrairEngine::qualityGeometry()` (`Source/Engine/SpectrairEngine.cpp`, lines 27-33) sets the FFT size and overlap per mode:

  | Mode | FFT size N | Overlap |
  |---|---|---|
  | Eco | 2^10 | 2 |
  | Low Latency | 2^8 | 4 |
  | Balanced | 2^11 | 4 |
  | High Quality | 2^11 | 8 |
  | Ultra | 2^12 | 8 |

  The code then applies `fftOrder += rateSteps`, with `rateSteps = clamp(round(log2(fs / 48000)), 0, 2)` (line 24). That is 0 at 44.1/48 kHz, 1 at 88.2/96 kHz and 2 at 176.4/192 kHz. So N in samples doubles per sample-rate octave, the bin spacing in Hz stays roughly constant, and the largest main N is 16384 (Ultra at 176.4/192 kHz).
- The analysis and synthesis windows are sqrt-Hann (`Source/Engine/ZAPE/SpectralAnalyzer.cpp`, comment at line 39: "sqrt-Hann window (mean 2/pi)").
- The FFT is `spectrair::RealFft` (`Source/DSP/Core/Fft.h`, `Fft.cpp`):
  - a real FFT of size N, computed as an N/2-point complex radix-2 transform;
  - a separate bit-reversal pass driven by a table;
  - interleaved `std::complex<float>` data;
  - twiddles computed in double and stored as float (`Fft.cpp`, lines 16-25);
  - no allocation in `forward()` or `inverse()`.
- FTZ/DAZ is already set on the audio thread: `Source/DSP/Core/Denormals.h` calls `_mm_setcsr(previous | 0x8040u)`, and `Source/Plugin/PluginProcessor.cpp` line 96 uses `juce::ScopedNoDenormals`.

## 1. Frequency-dependent time-frequency resolution: approaches, combination rules, commercial practice, latency and time lag

### Takeaway
Several transforms give frequency-dependent resolution with exact reconstruction: NSGT/sliCQ constant-Q, Audlet/ERBlet filter banks, and Liuni's adaptive Gabor frames. Warped STFTs vary resolution too. But all of them either replace or split the synthesis path, and all pay in delay at low frequencies.

The precedents that fit SPECTRAIR's single main STFT synthesis path are analysis-only schemes:
- Dressler's multi-resolution FFT;
- Liuni's variant where band weighting affects only the adaptation step;
- oeksound, which documented using finer frequency resolution "to be more accurate in the low end", and whose patent decouples the analysis length from the application block.

A causal long window lags (L − N)/2 samples behind the main frame. For L = 4N that is 1.5 N, or 64 ms in Balanced at 48 kHz. An asymmetric, analysis-only window cuts the lag to about 0.55-1.0 N, but at a large cost in leakage.

### Cited Findings

#### 1a. Analysing several window lengths at the same instant (analysis-only multi-resolution)
- [SEARCH] Dressler, DAFx-06, "Sinusoidal Extraction Using an Efficient Implementation of a Multi-Resolution FFT":
  - It is the spectral front end of a melody-extraction system.
  - Its evaluation found that multi-resolution analysis improves sinusoid extraction in polyphonic audio.
  - Source: [DAFx paper archive](https://dafx.de/paper-archive/details/yV2YSOcVlH_fBuWZHz6OYw)
- [SEARCH] A DAFx-11 comparison of melody-extraction front ends:
  - It describes the MRFFT as computing a frame's spectrum with different window sizes at once, so either frequency or time resolution can be favoured.
  - I could not fetch the full text (server timeout).
  - Source: [DAFx-11 paper 14_e](https://www.dafx.de/paper-archive/2011/Papers/14_e.pdf)
- [PAPER] Liuni, Röbel, Romito, Rodet, "Sound analysis and synthesis adaptive in time and two frequency bands", DAFx-11 ([ar5iv](https://ar5iv.labs.arxiv.org/html/1109.6651)):
  - **Bands.** Two bands, split at "a cut frequency of 300Hz" at 44.1 kHz.
  - **Resolution choice.** In each band and time segment, the window scale with minimum Rényi entropy is chosen. α = 0.7 is recommended for speech and music; α from 0 to 3 was tested.
  - **Segments.** An entropy segment spans four frames of the largest window, with an overlap of three frames.
  - **Split method.** The "analysis-weighting" variant applies a binary mask to the analysis coefficients. It does not use a time-domain filter bank.
  - **Resynthesis.** Each band is resynthesised (SuperVP phase vocoder) and the bands are summed. Reconstruction is only approximate (max abs error 0.0568, RMS 0.0099). The error "is concentrated at the cut frequency".
  - **Perceptual claim.** The authors call the effect perceptually negligible but did not run listening tests.
  - **Proposed fix.** Smooth, overlapping band weights are proposed to reduce this error, but were not implemented.
  - **Adaptation-only variant.** When the weighting affects only the adaptation step and not synthesis, reconstruction stays perfect (errors around 1e-16).
- [SEARCH] Liuni et al., DAFx-10, "reduced multiple Gabor frame":
  - It keeps one frame per analysis segment, so a dual frame is easy to derive.
  - Resynthesis then uses the usual phase-vocoder scheme, and reconstruction is perfect.
  - Source: [DAFx-10 PDF](https://www.dafx.de/paper-archive/2010/DAFx10/LiuniRoebelRomitoRodet_DAFx10_P70.pdf)
- [MANUAL] iZotope RX 8 Spectral De-noise ([RX 8 manual page](https://s3.amazonaws.com/izotopedownloads/docs/rx8/en/spectral-de-noise/index.html)):
  - On FFT size: "Higher FFT sizes give you more frequency bands allowing you to cut noise between closely spaced signal harmonics".
  - Also on FFT size: "Lower FFT sizes allow for faster response to changes in the signal and produce fewer noisy echoes around transient events."
  - On Multi-res: "the signal is analyzed in real-time and the most appropriate FFT size is chosen for each segment of the signal", which "is done to minimize the smearing of transients".
  - So Multi-res adapts over time segments, not per frequency band.
- [SEARCH] The RX spectrogram's multi-resolution display mode gives better frequency resolution at low frequencies and better time resolution at high frequencies. — [RX 9 spectrogram help](https://s3.amazonaws.com/izotopedownloads/docs/rx9/en/spectrogram-waveform-display/index.html)

#### 1b. Constant-Q and nonstationary Gabor transforms with perfect reconstruction
All findings in this subsection come from one source, Holighaus, Dörfler, Velasco, Grill, "A framework for invertible, real-time constant-Q transforms", arXiv:1210.0084, journal DOI 10.1109/TASL.2012.2234114. [PAPER] — [arXiv abstract](https://arxiv.org/abs/1210.0084), [PDF](https://arxiv.org/pdf/1210.0084)

- **Perfect reconstruction.** The CQ-NSGT, a constant-Q transform built on nonstationary Gabor frames, "guarantees perfect invertibility", meaning reconstruction is exact up to numerical precision. It uses "painless" frames, for which a dual frame is easy to compute.
- **Main drawback.** "The main drawback of the CQ-NSGT is the inherent necessity to obtain a Fourier transform of the entire signal". A slicing step, which keeps perfect reconstruction, removes this limitation.
- **Trade-offs of slicing.**
  - "blocking effects and time-aliasing may be observed if the coefficients are modified".
  - "slicing the signal naturally introduces a trade-off between delay and finest possible frequency resolution".
- **Slicing method.**
  - The signal is cut into overlapping slices of length 2N by translates of a slicing window.
  - The implementation uses a Tukey-window partition of unity with "essential length N and transition areas of length M" (usually M ≪ N).
  - The windows are zero-padded symmetrically to 2N, "reducing time-aliasing significantly"; Figure 2 calls this a half-overlap situation.
  - For a fixed slice length, complexity is O(L).
- **How close sliCQ gets to the full-length transform.**
  - Experimental setup: 48 bins per octave, 50 Hz to 22 kHz, at 44.1 kHz; slice lengths 4096 to 65536; Blackman-Harris windows.
  - Results depend mainly on a lower bound on filter length: below 8 samples the coefficients are "visibly different", and above 16 samples they are "largely equivalent" to a constant-Q transform. Slice length itself has "rather small influence".
- **Open issues.** The conclusion lists two:
  - phase issues "in analogy to the classical phase vocoder";
  - "undesired phasing effects, mainly due to the contribution of a signal component to several adjacent filters".
- **Earlier work.** The paper calls earlier constant-Q inversion "approximate", including the "octave-wise processing" of Schörkhuber & Klapuri (SMC 2010, its reference [18]).

Other sources:
- [SEARCH] Schörkhuber and Klapuri, SMC 2010: a fast CQT structure based on octave-wise resampling. A later toolbox by Schörkhuber, Klapuri, Holighaus and Dörfler gives "perfect reconstruction ... with log-frequency resolution". — [Zenodo record](https://zenodo.org/record/849741); [nnAudio 2, arXiv 2606.05394](https://arxiv.org/html/2606.05394v1)
- [SEARCH] MathWorks' NSGF-based `icqt` example reports a reconstruction error of about 1e-16. — [MathWorks icqt](https://www.mathworks.com/help/wavelet/ref/icqt.html)

#### 1c. Auditory-scale filter banks and frequency warping
- [SEARCH] Necciari et al., "Audlet Filter Banks", Applied Sciences 2018:
  - It is an oversampled filter bank whose filters are built in the frequency domain and spaced linearly on ERB, Bark or Mel scales.
  - It gives perfect reconstruction at arbitrary redundancy. For redundancy of 3 or more, the canonical dual is computed analytically.
  - Earlier gammatone banks allowed only partial reconstruction.
  - Source: [MDPI](https://mdpi.com/2076-3417/8/1/96); [arXiv 1601.06652](https://www.arxiv.org/pdf/1601.06652)
- [SEARCH] ERBlet transform (ICASSP 2013): Gaussian windows equidistant on the ERB scale. Perfect reconstruction is possible by iterative methods even with one filter per ERB at redundancy 1.08. — [ÖAW companion page](https://www.oeaw.ac.at/isf/forschung/hoeren/icassp-2013-the-erblet-transform)
- [SEARCH] Smith and Abel, "Bark and ERB bilinear transforms", IEEE TSAP 1999 ([CCRMA](https://ccrma.stanford.edu/~jos/bbt/); [IEEE](https://ieeexplore.ieee.org/document/799695/metrics)):
  - A first-order allpass conformal map approximates the Bark scale very well.
  - There is a closed-form fit for the optimal allpass coefficient as a function of sampling rate.
  - Warping to ERB is worse: peak error grows from 0.64 to 1.9 Bark, because ERB has more low-frequency resolution.
  - Note on the formula: the search snippet gave it as 0.8517·sqrt(arctan(0.06583·fs)) − 0.916, with fs in kHz. That constant gives an implausible ρ ≈ 0.03 at 44.1 kHz. With −0.1916, ρ ≈ 0.756, which matches the commonly quoted Bark value for 44.1 kHz. Check the constant in [bbt.pdf](https://ccrma.stanford.edu/~jos/bbt/bbt.pdf) before using it.

#### 1d. How commercial processors document bass resolution
- [PROJECT NOTE] soothe and soothe2 ([oeksound FAQ: oversampling](https://oeksound.com/support/oversampling-in-soothe); [soothe2 manual](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)):
  - Oversampling served for "'opening up' the lower frequencies for the processing to be more accurate in the low end".
  - In soothe3, "due to the complete redesign of the algorithm, oversampling is not needed at all".
  - The soothe2 manual says "Oversample calculates the reduction filter in higher frequency resolution".
- [PROJECT NOTE] oeksound patent FI131506B1 (US20260057866A1, "adaptive tonality control"; it does not mention resonance suppression) ([Google Patents FI131506B1](https://patents.google.com/patent/FI131506B1/en)):
  - Analysis runs on N samples and convolution on M samples (example: N = 1024, M = 256).
  - The smoothed spectrum may be resampled across frequency: interpolated at low frequencies and decimated at high ones.
  - Using the previous block's analysis adds an adaptation delay. The project note gives it as "N/M samples", which looks garbled; check against the patent.
- [PROJECT NOTE] FabFilter Pro-Q 4 ([Pro-Q 4 spectral dynamics](https://www.fabfilter.com/help/pro-q/using/spectral-dynamics); [Pro-Q 4 processing mode](https://www.fabfilter.com/help/pro-q/using/processingmode)):
  - Spectral bands force linear-phase processing.
  - The Very High and Maximum resolutions are not available for spectral or dynamic bands.
  - "Low/Medium are usually enough above 1000 Hz".
  - Linear-phase latency at 44.1 kHz ranges from 3072 samples (~70 ms, Low) to 66560 samples (~1509 ms, Maximum).
- [PROJECT NOTE] Gullfoss "requires knowledge of a 20 milliseconds time-frame", about 21 ms of latency. Its Live mode reaches about 2 ms but "has to try to predict the future". The manual acknowledges the KFR DSP library. — [Gullfoss manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- [PROJECT NOTE] No vendor in the competitor set publishes FFT size, hop, window, band count or gain smoothing. — `docs/research/research_notes/Risonanze spettrali e aria armonica/competitors_extended.md`

#### 1e. Latency and time lag with long analysis windows
- [SEARCH] Asymmetric windowing (Mauler and Martin), as summarised by later papers ([RT-GCC-NMF, arXiv 1904.03130](https://arxiv.org/pdf/1904.03130); [asymmetric-window DNN separation, arXiv 2106.11794](https://arxiv.org/abs/2106.11794)):
  - The analysis window is long and the synthesis window is short. Their product is a Hann window of size 2M < N.
  - Overlap-add latency is set by the synthesis window.
  - Example: a 1024-sample analysis window with a 32-sample synthesis window gives about 3 ms at 16 kHz.
- [SEARCH] Su and Wu, arXiv 1606.09047, give a formal definition of the intrinsic latency of asymmetric windows. They apply it to the STFT, synchrosqueezing and reassignment. — [ar5iv 1606.09047](https://ar5iv.arxiv.org/html/1606.09047)
- [MANUAL] iZotope RX 8: the Advanced and Extreme de-noise algorithms "have higher latency and computational complexity". — [RX 8 manual page](https://s3.amazonaws.com/izotopedownloads/docs/rx8/en/spectral-de-noise/index.html)
- [PAPER] sliCQ: slicing trades delay against the finest frequency resolution (quoted in 1b). The test slices are 4096-65536 samples, which is 93-1486 ms at 44.1 kHz. — [arXiv 1210.0084](https://arxiv.org/abs/1210.0084)

### Inferences

#### Which approaches fit SPECTRAIR
- [INFERENCE] Two families:
  - **Analysis-only multi-resolution:** a long window used only for detection, while gains are still applied in the single main STFT. This leaves reconstruction, latency and the synthesis path untouched. It is the low-risk option for v2, and Dressler, Liuni's adaptation-only variant and oeksound are precedents.
  - **Exact multi-resolution synthesis:** NSGT/sliCQ, Audlet, or a two-band STFT with a crossover. These would replace or split the synthesis. They need slices of thousands of samples (delay) and suffer blocking or time-aliasing when coefficients are modified, plus phasing across adjacent filters (the sliCQ authors' own caveats). Liuni's binary split shows a third risk: errors concentrated at the crossover. Not recommended for v2.
- [INFERENCE] A plausible reading of the bug "boom at 220 Hz: −0.05 dB in Balanced, −1.0 dB in Ultra". At 48 kHz, Balanced bins are 23.4 Hz apart, so 220 Hz is bin 9.4. A resonance narrower than about 2 bins (under ~47 Hz, Q above ~4.7) is absorbed into the smoothed envelope. Ultra's 11.7 Hz bins resolve it. A 4N analysis in Balanced (5.9 Hz bins) should resolve it too. This is a hypothesis to test with the existing measurement harness.

#### Time lag of a causal long window
- [OWN CALC] A causal window of length L, made only of past samples, is centred (L − 1)/2 samples before the newest sample. The main frame is centred about N/2 before it. With L = 4N, the long analysis therefore lags the main frame by 1.5 N:

  | Mode (48 kHz) | N | 4N | Lag (samples) | Lag (ms) | Main bin spacing | Long bin spacing |
  |---|---|---|---|---|---|---|
  | Low Latency | 256 | 1024 | 384 | 8.0 | 187.5 Hz | 46.9 Hz |
  | Eco | 1024 | 4096 | 1536 | 32.0 | 46.9 Hz | 11.7 Hz |
  | Balanced / HQ | 2048 | 8192 | 3072 | 64.0 | 23.4 Hz | 5.86 Hz |
  | Ultra | 4096 | 16384 | 6144 | 128.0 | 11.7 Hz | 2.93 Hz |

  Because `rateSteps` doubles N per sample-rate octave, the lags in ms stay the same at 88.2/96 kHz and 176.4/192 kHz. A 4N window would then reach 32768 samples (Ultra at 96 kHz) or 65536 (Ultra at 192 kHz), beyond the planned 16384 FFT maximum. So either cap the long window or use decimation (see below). The 4N window also spans 171 ms in Balanced and 341 ms in Ultra.
- [OWN CALC] An asymmetric, analysis-only window has no synthesis constraint, so any shape is allowed. I tested a long half-Hann rise over the older samples plus a short half-Hann fall over the newest R samples, total length 4N = 8192 (N = 2048). Leakage is in dB relative to the peak, at offsets in long bins:

  | Window | Lag vs main frame | Leakage at 4 bins | at 8 | at 16 |
  |---|---|---|---|---|
  | Symmetric Hann 4N | 1.50 N (64 ms) | −42 | −62 | −81 |
  | Symmetric Blackman-Harris 4N | 1.50 N (64 ms) | −55 | −93 | −112 |
  | Asymmetric, R = 1.0 N | 0.96 N (41 ms) | −28 | −50 | −70 |
  | Asymmetric, R = 0.5 N | 0.69 N (29 ms) | −22 | −36 | −57 |
  | Asymmetric, R = 0.25 N | 0.55 N (24 ms) | −21 | −29 | −43 |

  Lag is the power-centroid lag minus the main frame's 0.5 N. In Balanced, 4 long bins is 23 Hz and 8 is 47 Hz. Halving the lag (R = 0.5 N) raises leakage at 4-16 long bins by 20-26 dB against symmetric Hann, and by 33-57 dB against Blackman-Harris. That matters next to strong bass partials. R ≈ 1.0 N is a reasonable middle ground. Its −3 dB main-lobe width (1.44 long bins) is no wider than symmetric Hann's (1.50); the cost is in the skirt.
- [INFERENCE] Ways to handle the remaining lag:
  1. Delaying the main path by 1.5 N to align the two analyses: not acceptable (+64 ms in Balanced).
  2. Use the long analysis only to decide where and how strong the stationary resonances are. The main-resolution detector stays responsible for when, by gating the long-window excess with energy present now in the corresponding main bins. This avoids reduction "tails" after a bass note stops, and fits roadmap item 3 (event-related persistence).
  3. Use the asymmetric window from the table above.
  4. Crossfade toward the main detector during detected onsets.

#### Cheap computation
- [OWN CALC] Running a 4N real FFT every hop costs 4·(log2 N + 2)/log2 N times one main FFT. That is 4.7× at N = 2048 and 4.7× at N = 4096. The main path does one forward and one inverse FFT per channel per hop, so the extra analysis would cost about 2.4× the main path's FFT work. Computing the 4N FFT only every 4th hop (overlap back to the main overlap) brings it to about 0.6×.
- [INFERENCE] A cheaper option: decimate first, then run a short FFT, which is the octave-wise resampling idea of Schörkhuber and Klapuri.
  - Example: at 48 kHz, decimating by 16 gives fs' = 3 kHz, usable up to about 1.2-1.4 kHz. The 8192-sample span becomes 512 decimated samples, so a 512-point FFT gives the same 5.86 Hz resolution.
  - With N = 2048 and a 512-point FFT every hop (H/16 = 32 new samples), FFT cost is about 0.2× one main FFT.
  - Cost of the decimator: a cascade of polyphase half-band stages costs a few multiply-adds per input sample.
  - Delay of the decimator: assuming ~31-tap FIR stages, about 5 ms; this is my assumption, not measured. That is small next to the 64 ms lag. An IIR half-band would delay less, and its phase nonlinearity does not matter for magnitude analysis.
  - This also removes the 4N > 16384 problem at high sample rates: decimate by 32 at 88.2/96 kHz and by 64 at 176.4/192 kHz.
- [INFERENCE] The long analysis does not have to use sqrt-Hann. It feeds no synthesis, so use a window chosen for detection. Blackman-Harris resists leakage from the strong bass partials; Hann resolves better.

#### Combining the two detectors across frequency
- [INFERENCE] Crossfade, never switch. Blend the detector outputs (excess in dB) with a raised-cosine weight over about one octave. Liuni's binary 300 Hz cut put all the reconstruction error at the cut frequency, and smooth weights were the proposed fix.
- [INFERENCE] Where to put the crossover:
  - The ERB criterion barely helps, because the main sqrt-Hann ENBW is already below 1 ERB above 50 Hz. At 48 kHz, N = 2048 gives 28.8 Hz against ERB(100 Hz) ≈ 35.5 Hz, ERB(220 Hz) ≈ 48.4 Hz and ERB(1 kHz) ≈ 133 Hz ([OWN CALC] with ERB = 24.7·(4.37 f/1000 + 1)).
  - The real criterion is telling a resonance apart from the harmonics of a bass note, and estimating its Q. Harmonic spacing equals f0: 41-110 Hz for bass notes E1-A2, which is only 1.8-4.7 Balanced bins.
  - Suggested starting points, to tune: crossfade 300-600 Hz in Balanced/HQ, 150-300 Hz in Ultra, 600-1200 Hz in Eco. The FabFilter remark that Low/Medium resolution "are usually enough above 1000 Hz", and Liuni's 300 Hz split, point to the same region.
- [OWN DERIVATION] Why a warped STFT is not a shortcut for the bass. A first-order allpass with coefficient λ has a group delay of (1+λ)/(1−λ) samples at DC and (1−λ)/(1+λ) at Nyquist. At λ ≈ 0.756 (Bark warping at 44.1 kHz) that is about 7.2 samples per stage at DC. An N-tap warped frame therefore spans about 7N samples for the bass: the same latency and smearing as a long window, plus a harder resynthesis.

### Gaps
- **Dressler's MRFFT internals:** how the resolutions are computed from one FFT, which window sizes, and the rule for combining them across frequency. The full texts on dafx.de timed out.
- **Härmä et al. (JAES 2000), frequency-warped signal processing:** not retrieved. Warped-STFT properties beyond the allpass group-delay derivation are unverified.
- **CQT inverse quality:** I found no verified reconstruction SNR for the Schörkhuber-Klapuri 2010 inverse. I did not open the 2014 perfect-reconstruction toolbox paper.
- **Mauler and Martin (EUSIPCO 2007):** the original was not opened. The asymmetric-window facts come from search summaries of later papers.
- **Commercial details:** no published per-band FFT sizes or crossover frequencies for any commercial resonance processor (soothe3, Smooth Operator, Gullfoss, Pro-Q 4 spectral).

## 2. Mapping fine-resolution results onto the coarser main grid, and the limits of narrow gain changes with sqrt-Hann windows

### Takeaway
A 4N analysis improves the detection: where a resonance is, how prominent, and whether it is a resonance at all. It cannot make the applied cut narrower than the main sqrt-Hann WOLA allows.

My own check (N = 2048, overlap 4) shows the limit:
- a −12 dB gain on a single bin gives only −8.1 dB on a sinusoid centred in that bin, and −4.1 dB on one half a bin away;
- a 3-bin cut reaches the full −12 dB within ±0.5 bin but spreads to ±2 bins.

So the smallest full-depth cut is about 3 main bins: roughly 61 Hz at half depth in Balanced at 48 kHz. Map fine results to main bins with an energy-weighted projection, smooth fine spectra over time before any max, and remember that a max over fine bins is biased up by 1-3 dB on noise.

### Cited Findings
- [DOC] JOS on the MLT sine window ([JOS SASP, MLT Sine Window](https://ccrma.stanford.edu/~jos/sasp/MLT_Sine_Window.html)):
  - The sine window serves as both analysis and synthesis window.
  - Applied twice, it is "squared" in practice, "rendering it equivalent to a Hann window".
  - The synthesis window tapers distortions from spectral modifications "gracefully to zero".
  - Its side lobes are "24 dB down".
- [DOC] JOS on weighted overlap-add ([JOS SASP, Weighted Overlap-Add](https://ccrma.stanford.edu/~jos/sasp/Weighted_Overlap_Add.html)):
  - The output window "helps to suppress artifacts caused by nonlinear spectral modifications".
  - In plain FFT convolution, "a synthesis window would 'pinch off' the 'filter ringing' from each block, yielding incorrect results".
  - Filter-like effects belong to the filter-bank summation method instead.
- [PAPER] The sliCQ authors flag "undesired phasing effects, mainly due to the contribution of a signal component to several adjacent filters". The same effect applies whenever one narrow component spreads over several coarse bins. — [arXiv 1210.0084](https://arxiv.org/abs/1210.0084)
- [PAPER] In Liuni et al., the binary band mask concentrated the error at the cut frequency, and smooth weights were the proposed fix. — [ar5iv 1109.6651](https://ar5iv.labs.arxiv.org/html/1109.6651)
- [SEARCH, formula from background knowledge] Glasberg-Moore ERB: ERB(f) ≈ 24.7 + 0.108 f Hz, equivalent to 24.7·(4.37 f/1000 + 1). Search found the JOS ERB page in the Smith-Abel material, but I did not open it to confirm the formula. — [JOS, ERB page](https://ccrma.stanford.edu/~jos/bbt/Equivalent_Rectangular_Bandwidth.html)
- [CODE] SPECTRAIR already smooths gains across frequency. `GainSmoother::prepare()` builds an `ErbKernel` with width 0.25 ERB and a minimum sigma of 0.8 bins (`Source/Engine/ZTCE/GainSmoother.h`, line 27).

### Inferences
- [OWN CALC] Window main lobes, for periodic windows of length N measured in N-point DFT bins:

  | Window | First null | −3 dB width | −6 dB width | Highest side lobe | ENBW |
  |---|---|---|---|---|---|
  | sqrt-Hann | ±1.50 | 1.22 | 1.66 | −23.0 dB | 1.23 |
  | Hann (the WOLA product) | ±2.00 | 1.47 | 2.03 | −31.5 dB | 1.50 |
  | 4-term Blackman-Harris | ±4.00 | 1.91 | 2.69 | −92.0 dB | 2.00 |

  JOS states "24 dB down" for the sine window; my periodic-window figure is −23.0 dB, and the difference is rounding or definition.
- [OWN CALC] Steady-state sqrt-Hann WOLA response (N = 2048, hop 512) to a −12 dB gain applied to 1, 3 or 5 bins centred on bin k0. Each value is the attenuation of a stationary sinusoid at offset d main bins from k0, in dB:

  | d (bins) | 0 | 0.25 | 0.5 | 1 | 1.5 | 2 | 2.5 | 3 |
  |---|---|---|---|---|---|---|---|---|
  | 1-bin cut | −8.11 | −6.74 | −4.07 | −0.61 | 0.00 | −0.02 | 0.00 | 0.00 |
  | 3-bin cut | −11.76 | −11.86 | −12.00 | −9.82 | −4.07 | −0.64 | 0.00 | −0.03 |
  | 5-bin cut | −11.95 | −11.97 | −12.00 | −11.87 | −12.00 | −9.84 | −4.07 | −0.64 |

  The effective response behaves like the gain curve smoothed over about ±1.5-2 bins, which matches the main lobe of the Hann product window.
- [INFERENCE] What this means in Hz:
  - The narrowest full-depth cut is about 3 main bins. Its half-depth width is about 2.6 bins, with skirts out to ±2 bins.
  - Balanced at 48 kHz: about 61 Hz wide, skirts ±47 Hz, so roughly Q ≈ 3.6 at 220 Hz. Ultra: about 30 Hz, Q ≈ 7.
  - The existing GainSmoother minimum (sigma 0.8 bins) is consistent with this floor.
- [INFERENCE] Ways to cut narrower in the bass, if the v2 tests show it is needed:
  - A longer main N only for a low band, via a band split. This breaks the single-path design and adds latency.
  - Analysis-driven minimum-phase IIR peak or notch filters for the lowest band. These add no latency and allow any Q, and they connect to roadmap item 7. The competitor research documents the same pattern in oeksound spiff (spectral detection, filter-based processing).
- [INFERENCE] Rules for projecting fine-resolution results onto main bins:
  1. **Energy-weighted projection (recommended).** For main bin k, compute G_k² = Σ_j |W_k(ν_j)|²·P_j·g_j² / Σ_j |W_k(ν_j)|²·P_j. Here ν_j are the fine-bin frequencies, P_j the fine-bin power (time-smoothed), g_j the gain decided at fine resolution, and |W_k|² the main analysis window's power response for bin k. The sqrt-Hann main lobe is ±1.5 bins wide, so each fine bin feeds about 3 main bins. Each main bin then loses the energy it would lose if the fine gains were applied to what it actually sees. For one dominant resonance, this automatically produces the roughly 3-bin cut that is the effective minimum anyway.
  2. **Max rule (simple, conservative for detection, biased).** [OWN CALC] The ratio E[max of 4 fine bins] / E[mean of 4] for windowed white noise at 4N = 8192, where K is the number of independent spectra averaged before taking the max:

     | Window | K = 1 | K = 4 | K = 16 |
     |---|---|---|---|
     | Hann | +2.72 dB | +1.62 dB | +0.89 dB |
     | Blackman-Harris | +2.35 dB | +1.41 dB | +0.76 dB |

     Independent exponential bins would give +3.19 dB (H_4 = 25/12); adjacent windowed bins are correlated, which lowers the bias. Heavily overlapped frames (a 4N window with the main hop overlaps 15/16) count as far fewer than K independent averages. So either smooth the fine power over time before taking the max, or raise the long-band threshold by the measured bias.
  3. **Mean of dB values:** biased low (Jensen's inequality). **Mean of power:** gives back roughly the coarse-bin energy and throws away the resolution gain. Do not use either alone.
  4. **Decide "resonance or partial?" at fine resolution, then project.** Measure peak prominence against a fine-resolution envelope and estimate the −3 dB width, which gives Q. At 4N, harmonics of a low bass note (41-110 Hz spacing, 7-19 long bins in Balanced) separate cleanly. At N (1.8-4.7 bins with a 1.66-bin −6 dB width) they do not. This discrimination is the main benefit of the long window.
  5. **Smoothing in time.** Make the fine decisions persistent (slow release), but let the gate described in Question 1 (main-resolution energy present now) control when they apply.
- [INFERENCE] The projected gains must still pass through the existing frequency smoother. Abrupt gain steps between adjacent bins mean long implied impulse responses, which the circular convolution in WOLA wraps (time-aliasing). The synthesis window only partly masks this (JOS).

### Gaps
- I found no published source that treats "fine-resolution analysis, coarse STFT application" as such. The projection rules above are my own derivation and should be checked by measurement: the synthetic resonance tests plus listening.
- My WOLA check used stationary sinusoids only. I did not quantify pre-echo or time-aliasing for transients under steep gain curves.

## 3. Writing a fast real FFT (sizes 256-16384) with SIMD, without third-party code

### Takeaway
Keep the current "real FFT through a half-size complex FFT" structure, and replace the scalar radix-2 core plus bit-reversal pass with:
- radix-4 Stockham stages (plus one radix-2 or radix-8 stage when log2(N/2) is odd);
- vectorisation across independent butterflies, 8 floats per AVX2 register, with split real/imaginary arrays inside the transform;
- per-stage twiddle tables computed in double;
- a vectorised real post-processing pass;
- dispatch chosen once at initialisation, checking CPUID and XGETBV.

FFTW's authors found that arithmetic counts no longer predict speed: memory access, strides and data reordering do. Among the libraries, pffft (BSD-like) aims for "at least 50% as fast as the fastest FFT" and beats PocketFFT and KISS FFT at nearly every length; FFTW and vDSP are often faster.

### Cited Findings

#### Algorithms
- [PAPER] Frigo and Johnson, "The Design and Implementation of FFTW3", Proc. IEEE 93(2), 2005 ([FFTW3 paper](https://www.fftw.org/fftw-paper-ieee.pdf)):
  - **Split radix:** "proposed to minimize the count of arithmetic operations", but "minimal-arithmetic, fixed-factorization implementations tend to no longer be optimal on recent computer architectures".
  - **Radix choice:** FFTW is mixed-radix with radices "adapted to the hardware" and often much larger than the classic ones ("radix-32 is typical"). One step of a radix of about √n (a "four-step FFT") helps for large sizes.
  - **Reordering:** the transpositions compose into a digit-reversal (bit-reversal) permutation. A separate reversal pass takes only O(n) time but "can still be non-negligible, especially if the data is out-of-cache".
  - **Stockham:** the Stockham auto-sort FFT "transforms back and forth between two arrays with each butterfly, transposing one digit each time". It was popular on vector computers.
  - **Recursion:** FFTW's recursive out-of-place style does the reversal implicitly at the leaves. Traditional breadth-first code makes "log2 n passes over the whole array".
  - **Operation counts:** "there is no longer any clear connection between operation counts and FFT speed".
  - **Winograd:** the Winograd FFT is not used, because trading multiplications for many additions does not pay on processors with hardware multipliers.
  - **Real data:** Hermitian symmetry saves "roughly a factor of two in storage" and, by eliminating redundant operations, "roughly a factor of two in time". FFTW uses a mixed-radix generalisation of Sorensen, Jones, Heideman and Burrus, "Real-valued fast Fourier transform algorithms" (its reference [45]).
- [README] KissFFT: "The real (i.e. not complex) optimization code only works for even length ffts. It does two half-length FFTs in parallel (packed into real&imag), and then combines them via twiddling." It returns nfft/2+1 bins; SPECTRAIR's `RealFft` uses the same scheme. — [KissFFT README](https://github.com/mborgerding/kissfft)
- [README] muFFT ([muFFT README](https://github.com/Themaister/muFFT)):
  - "muFFT implements the Stockham autosort algorithm to avoid any explicit permutation of FFT coefficients".
  - Radix-2, radix-4 and radix-8 butterflies; SSE, SSE3 and AVX-256; power-of-two sizes only.
  - Real-to-complex and complex-to-real transforms.
  - "Detects SIMD support for your hardware in runtime".
  - "usually competitive with highly optimized libraries like FFTW3 and FFmpeg/libavcodec FFT" (no figures given).
- [README] pffft, marton78 fork ([pffft README](https://github.com/marton78/pffft)):
  - Sizes N = 2^a·3^b·5^c, multiple of 32 for real and 16 for complex transforms.
  - `pffft_transform()` is the unordered variant that skips the output reordering; `pffft_transform_ordered()` returns ordered output. Z-domain convolution helpers are included.
  - The transform functions do not allocate (they take a work array), which suits real-time use.
  - x86 alignment: 16 bytes for float, 32 bytes for double. SSE for float, SSE2/AVX for double. FMA3 "with -march=haswell or /arch:AVX2".
  - Design goal: "at least 50% as fast as the fastest FFT".
- [README] pocketfft ([pocketfft README](https://github.com/mreineck/pocketfft)):
  - Complex codelets for 2, 3, 4, 5, 7, 8 and 11; real codelets for 2, 3, 4 and 5.
  - Bluestein's algorithm for large prime factors, with N·log N worst case.
  - Vector instructions only for 2-D and higher transforms.

#### SIMD
- [PAPER] FFTW3, Section IX ([FFTW3 paper](https://www.fftw.org/fftw-paper-ieee.pdf)):
  - "the SIMD vector length is small and fixed (usually 2 or 4)". SIMD is "better seen as a restricted form of instruction-level parallelism than as a degenerate flavor of vector parallelism".
  - **2-way scheme:** FFTW computes DFT(A + iB) = DFT(A) + i·DFT(B), that is, two real DFTs in parallel. With interleaved complex storage, SIMD loads and stores stay aligned and contiguous, and DFTs of any size parallelise.
  - **4-way machines:** vectors hold two complex numbers, and each codelet runs two loop iterations in parallel. "Four-way SIMD instructions are problematic, because the input or the output are not generally stride-1". FFTW's planner minimises arbitrary-stride accesses.
  - **Auto-vectorisation:** the authors knew of no compiler "effective at vectorizing FFTW".
- [PAPER] FFTW3, Section III ([FFTW3 paper](https://www.fftw.org/fftw-paper-ieee.pdf)):
  - In the 2005 benchmarks, only FFTW, MKL, IPPS and Takahashi exploited SSE/SSE2, and FFTW was the only one doing so for non-power-of-two sizes.
  - Performance drops for large sizes, "reflecting the cache hierarchy", and for small sizes because of call overhead.
  - "MFLOPS" is defined as (5 n log2 n)/t, with t in µs. The authors call it "a convenient scaling factor rather than ... an absolute indicator".

#### Runtime CPU dispatch on Windows/MSVC
- [DOC] `__cpuid` and `__cpuidex` are in `<intrin.h>` ([MS Learn, __cpuid/__cpuidex](https://learn.microsoft.com/en-us/cpp/intrinsics/cpuid-cpuidex)):
  - The sample class reads leaf 1 ECX (FMA bit 12, OSXSAVE bit 27, AVX bit 28) and leaf 7 EBX (AVX2 bit 5, AVX512F bit 16).
  - Its `AVX()` and `AVX2()` getters test only the CPU bits. The sample never calls `_xgetbv`, so it does not confirm that the OS saves YMM state.
- [README/code] vectorclass `instrset_detect.cpp` ([instrset_detect.cpp](https://github.com/vectorclass/version2/blob/master/instrset_detect.cpp)):
  - It checks, in order: OSXSAVE (leaf 1 ECX bit 27); then `if ((xgetbv(0) & 6) != 6) return iset; // AVX not enabled in O.S.`; then AVX (bit 28); then leaf 7 EBX bit 5 for AVX2.
  - On Microsoft and Intel compilers it uses the `_xgetbv` intrinsic.
- [DOC] Agner Fog, "Optimizing software in C++", last updated 2026-09-10 ([Agner Fog manual](https://www.agner.org/optimize/optimizing_cpp.pdf)):
  - AVX code "can run only if AVX is supported by both the CPU and the operating system".
  - Going from AVX to non-AVX code carries a penalty on some Intel processors. Call `_mm256_zeroupper()` "before any transition from AVX code to non-AVX code", including in functions compiled in several versions for CPU dispatch.
  - **Dispatch strategies:**
    - on every call;
    - on first call, through a function pointer that first points to the dispatcher;
    - "make pointer at initialization", which keeps "the response time ... consistent";
    - one DLL per version, among others.
  - Detection options: `IsProcessorFeaturePresent` (Windows), CPUID directly, or `instrset_detect()`.
  - **Pitfalls:** dispatching on brand or model number instead of features; mishandling unknown CPUs.
  - Arrays perform best aligned to the vector size (16, 32 or 64 bytes).
  - "It is strongly recommended to set the flush-to-zero mode", plus denormals-are-zero.

#### Accuracy (float or double)
- [PAPER] FFTW's methods "achieve the same O(√log n) L2 error as the Cooley-Tukey FFT", citing Schatzman, SIAM J. Sci. Comput. 1996. Algorithms that multiply by a "bare cosine" instead of a unit-magnitude twiddle showed rms errors growing as O(√n). — [FFTW3 paper](https://www.fftw.org/fftw-paper-ieee.pdf)
- [README] pocketfft: "More accurate twiddle factor computation". Angles are reduced to [0, π/4]. The trig functions are called about 2√n times; the remaining values come from angle-addition theorems "evaluated in a numerically accurate way". — [pocketfft README](https://github.com/mreineck/pocketfft)

#### Typical speeds
- [README] pffft ([pffft README](https://github.com/marton78/pffft)):
  - On nine machines it "beat PocketFFT, KISS FFT, FFTPACK, Green FFT and Ooura's FFT at nearly every length". "Only FFTW and Apple's vDSP are often faster".
  - The fork is 55-56% faster than Pommier's original below n = 4096 and 52-69% faster at larger n on Intel x86.
  - The detailed tables are in `docs/benchmarks.md`, which I did not open.
- [README] KissFFT ([KissFFT README](https://github.com/mborgerding/kissfft)):
  - "FFT_BRANDX is roughly twice as fast as KISS FFT in default mode". The library is not named.
  - An old figure: 10000 complex 1024-point FFTs in 0.63 s on an Athlon XP 2100+.
- [PAPER] FFTW 2005 measured speed with the 5 n log2 n metric on a 2.8 GHz Pentium IV, and also plotted FFTW with SIMD disabled ("fftw, no simd"). I could not read the plotted values from the extracted text. — [FFTW3 paper](https://www.fftw.org/fftw-paper-ieee.pdf)

### Inferences
- [INFERENCE] Proposed design for `RealFft` v2:
  1. **Keep the structure:** a real FFT of size N via an N/2 complex FFT plus an O(N) "split" pass. This is already implemented, and it is the scheme of KissFFT and of FFTW's factor-of-two saving.
  2. **Core:** radix-4 Stockham passes, ping-ponging between `work` and a second N/2 buffer, plus one radix-2 or radix-8 pass when log2(N/2) is odd. This removes the bit-reversal table and pass (FFTW and muFFT give the reasons above). It also halves the number of passes over memory compared with radix-2. Complex sizes run from 128 (real 256) to 8192 (real 16384).
  3. **Layout inside the transform:** split real and imaginary arrays (SoA), so one AVX2 register holds 8 real parts of 8 independent butterflies. Each complex twiddle multiply is then 2 multiplies plus 2 FMAs per 8 values, with no shuffles. Convert to and from the public interleaved `std::complex<float>` bins inside the real split pass, which touches every bin anyway. Where a Stockham pass has contiguous runs shorter than 8 floats (the first and last one or two passes), use a dedicated in-register codelet: load 8, apply a radix-8/16 butterfly, transpose.
  4. **Twiddles:** per-pass tables stored in the exact order the inner loop reads them, so loads are unit-stride. Compute in double and round to float, as the current code already does. Never use trig recurrences in float.
  5. **Real split pass:** vectorise it too. It pairs X[k] with X[N/2 − k], which needs reversed loads (`_mm256_permutevar8x32_ps` or `_mm256_permute2f128_ps` plus an in-lane reverse).
  6. **Order:** Stockham naturally produces ordered output, which the per-bin detector needs. pffft's unordered mode shows the reorder pass is worth skipping where order does not matter. With Stockham there is nothing to skip.
  7. **Precision:** stay in float. The O(ε·√log n) rms error, with ε = 2^−24 ≈ 6e−8, is far below audio needs at n ≤ 16384; it is roughly in the −130 to −140 dB range, but the constant is unknown. Verify against a double reference: a unit test on random and sinusoidal input with max relative error below about −120 dB, across all sizes and both code paths.
  8. **Cache:** at real N = 16384, two complex buffers of 8192 × 8 bytes are 128 KB, plus twiddles. That exceeds a typical L1 but fits L2 (cache sizes vary by CPU). Run each channel's forward FFT, gain multiply and inverse FFT back to back so the data stays hot. For the largest size, a four-step or recursive split into L1-sized sub-FFTs is optional (FFTW).
- [INFERENCE] Dispatch on MSVC:
  - Put the kernels in `Fft_avx2.cpp`, compiled with `/arch:AVX2` (which gives FMA3 code, as pffft's README notes), next to a baseline SSE2 path; SSE2 is the x86-64 baseline.
  - At `prepare()`, select function pointers (Agner's "pointer at initialization"). The AVX2+FMA path requires all of: OSXSAVE, `(_xgetbv(0) & 6) == 6`, AVX (leaf 1 ECX bit 28), FMA (bit 12) and AVX2 (leaf 7 EBX bit 5).
  - Call `_mm256_zeroupper()` before returning from AVX kernels into SSE-compiled code (Agner).
  - Do not share inline or template helpers between translation units compiled with different `/arch` settings. The linker may keep the AVX2 copy for every caller, an ODR trap. This is a known risk but not sourced here; verify in the build.
  - Add a "force SSE2" debug switch so both paths can be tested in CI.
- [INFERENCE] Profile before promising speed. The "Ultra at 96 kHz ≈ 33% of a core" figure includes analysis, smoothing and the exciter. Measure the FFT share first (an Ultra frame at 96 kHz is a real 8192-point transform). Report old and new speeds with FFTW's 5 n log2 n metric, so they can be compared with published numbers. A move from scalar radix-2 with a bit-reversal pass to an AVX2 radix-4 Stockham core should give a multi-fold gain, but I found no source with a number, so treat that as a hypothesis.
- [INFERENCE] With decimation, the long analysis of Question 1 adds only a small 512-1024-point FFT per hop. That matters more for CPU than micro-optimising the large FFT.

### Gaps
- **Absolute timings:** none retrieved for current CPUs (Zen 4/5, Raptor Lake) with pffft, FFTW or IPP at N = 256-16384. pffft's `docs/benchmarks.md` and FFTW's benchFFT pages were not opened.
- **Split-radix operation counts:** the exact counts, and the later Johnson-Frigo "modified split radix" counts, were not retrieved.
- **MSVC behaviour, unverified:**
  - whether MSVC inserts `vzeroupper` automatically at AVX function exits;
  - whether AVX intrinsics compile without `/arch:AVX2`;
  - which `IsProcessorFeaturePresent` constants exist for AVX2 in the current SDK.
- **AVX-512:** whether it is worth a path, including frequency-throttling effects on some CPUs, was not researched.

## 4. Licences of reference FFT libraries (facts only; nothing will be linked without approval)

### Takeaway
- **Permissive:** pocketfft (BSD-3-Clause), KissFFT (BSD-3-Clause), muFFT (MIT), and pffft (a BSD-style licence derived from FFTPACK/UCAR, non-SPDX).
- **Copyleft or paid:** FFTW (GPL v2 or later, or a paid non-free licence from MIT) and KFR (GPLv2+ or a commercial licence).
- **Proprietary but free:** Intel IPP, under the Intel Simplified Software License (royalty-free redistribution).
- **Apple vDSP:** not verified in this session.

### Cited Findings
- [LICENCE] pffft (marton78 fork) ([pffft LICENSE.txt](https://raw.githubusercontent.com/marton78/pffft/master/LICENSE.txt); [pffft README](https://github.com/marton78/pffft)):
  - Copyright notices: Dario Mambro (2020), Hayati Ayguen (2019), Julien Pommier (2013), and UCAR/NCAR (2004).
  - Redistribution and use in source and binary forms, with or without modification, is permitted if:
    - the copyright notices, conditions and disclaimer are kept in source;
    - they are reproduced in the documentation for binaries;
    - the NCAR/UCAR names are not used to endorse derived products.
  - The README calls it "BSD-like", says it is derived from FFTPACK v4, and says it is "compatible with proprietary projects".
  - The GitHub API reports the licence as "Other" (NOASSERTION).
- [LICENCE] pocketfft: BSD 3-Clause, SPDX `BSD-3-Clause` (GitHub API and README: "3-clause BSD"). — [pocketfft README](https://github.com/mreineck/pocketfft)
- [LICENCE] KissFFT: the `COPYING` file reads "Copyright (c) 2003-2010 Mark Borgerding ... KISS FFT is provided under: SPDX-License-Identifier: BSD-3-Clause". The GitHub API shows NOASSERTION because the file is non-standard. — [KissFFT COPYING](https://raw.githubusercontent.com/mborgerding/kissfft/master/COPYING)
- [LICENCE] muFFT: "The muFFT library is licensed under the permissive MIT license". The `muFFT-bench` and `muFFT-test` binaries are GPL-2.0 because they link FFTW3 for verification. — [muFFT README](https://github.com/Themaister/muFFT)
- [LICENCE] FFTW ([FFTW License and Copyright](https://www.fftw.org/doc/License-and-Copyright.html)):
  - GNU GPL, "either version 2 of the License, or" (any later version).
  - "Non-free versions of FFTW are available under terms different from those of the General Public License ... For these alternative terms you must purchase a license from MIT's Technology Licensing Office".
  - The GitHub mirror reports GPL-2.0.
- [LICENCE] KFR: "KFR is dual-licensed under GPLv2+ and a commercial license". Distributing GPL-linked software requires releasing the complete corresponding source; proprietary distribution needs the commercial licence. KFR 7 requires C++20; KFR 6 supports C++17. — [KFR README](https://github.com/kfrlib/kfr)
- [SEARCH] Intel IPP ([Intel IPP licensing FAQ](https://www.intel.com/content/www/us/en/developer/articles/tool/intel-integrated-performance-primitives-faq.html); [ISSL PDF](https://www.intel.com/content/dam/develop/external/us/en/documents/pdf/intel-simplified-software-license.pdf)):
  - IPP is provided under the Intel Simplified Software License and is "redistributable under the terms of that license", "free of charge and free of any royalties".
  - The licence permits use and redistribution "without modification", in binary form in later versions.
  - The licence bundled with the download is the controlling one.

### Inferences
- [INFERENCE] SPECTRAIR's sibling projects are AGPL-3.0, so SPECTRAIR probably is too. On that assumption:
  - The permissive licences (BSD-3, MIT, BSD-like FFTPACK) only require keeping the notices.
  - The "or later" clause in FFTW's and KFR's GPL is what makes combining with (A)GPLv3 plausible. GPLv3 explicitly allows combining with AGPLv3 code. Confirm before relying on it.
  - IPP's proprietary binary licence together with AGPL needs a legal check.
  - None of this is needed if the FFT stays in-house, as planned.
- [INFERENCE] For clean in-house code, implement from papers and textbooks (FFTW3 paper, the Stockham formulation, Sorensen et al. for real data) rather than from reading GPL source.

### Gaps
- **Apple vDSP:** I fetched no licence or availability text this session. It belongs to Apple's Accelerate framework on Apple platforms (background knowledge, unverified), so it is not relevant to a Windows build.
- **Intel ISSL:** I did not read the current full text; the IPP facts above come from a search summary of Intel's FAQ.
- **KissFFT's `LICENSES/` directory:** I read only `COPYING`, not the directory it refers to.

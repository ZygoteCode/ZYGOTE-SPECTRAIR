# Perceptual and objective metrics for distortion and aliasing of harmonic exciters / nonlinear waveshapers (ANMR, Rnonlin, DS, Gm, twin-tone IMD)

Compiled 2026-12-21. Every claim carries its source. "[INF]" marks my own inference or derivation. "Snippet-level" means the claim was only seen through a search-engine summary because the page itself could not be fetched (AES E-Library and Stereophile returned HTTP 403, gedlee.com has a broken TLS certificate, ni.com renders client-side). Formulas are written in plain-text maths.

## 1. ANMR: A-weighted noise-to-mask ratio (Kahles, Esqueda and Välimäki, JAES 2019), its psychoacoustic model and threshold

### Takeaway
In Kahles et al. 2019, "ANMR" means **A-weighted noise-to-mask ratio**, not "aliasing-to-noise ratio". The aliasing residual is the output minus an additively resynthesised ideal harmonic series. It is compared, after A-weighting, with a simplified masking threshold computed from the alias-free signal. **ANMR below -10 dB counts as inaudible.** Kahles et al. do not restate the masking model. Its constants come from the same Aalto group's 2012 JASA papers: the Terhardt threshold in quiet, the Bosi spreading function, a 10 dB downshift for tonal maskers, a full-scale sine taken as 96 dB SPL, and a 1024-point Hann FFT with critical-band integration. A-weighting comes from Lehtonen et al. 2012.

### Cited Findings

**Definition and threshold (Kahles et al. 2019, Sec. 3)**
- Paper: J. Kahles, F. Esqueda, V. Välimäki, "Oversampling for Nonlinear Waveshaping: Choosing the Right Filters", J. Audio Eng. Soc. 67(6):440-449, June 2019, DOI 10.17743/jaes.2019.0012. It is open access (CC BY) on the Aalto repository. — [Kahles et al. 2019 (Aalto PDF)](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- The NMR is the energy ratio between two quantities: (a) a filtered version of the distorted signal that contains only the aliased components (the "noise"), and (b) the simplified masking threshold of the distorted sequence without aliasing. Applying A-weighting to the signals before computing the NMR gives the A-weighted NMR (ANMR). The authors cite Lehtonen et al. 2012 for this, and Brandenburg 1987 (AES 82nd Conv., paper 2433), Herre et al. 1992 (AES 11th Int. Conf., paper 11-021) and Brandenburg and Sporer 1992 (paper 11-020) for NMR. — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- Threshold: the NMR was designed so that positive values flag audible disturbances and negative values mean inaudible. Later listening tests moved the audible/inaudible boundary for aliasing to **-10 dB**. The paper's figures draw this as a dashed line, and results below it are called perceptually sufficient. — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- The authors choose NMR because plain SNR generally does not correlate with perceived aliasing. — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)

**How the aliasing is isolated (Kahles et al. 2019, Eq. 12)**
1. Take a 1-second fragment of the distorted output.
2. Window it with a Chebyshev window of 120 dB attenuation.
3. Read the magnitude and phase at integer multiples of f0.
4. Additively synthesise an ideal sequence that contains only the harmonics.
5. Scale the ideal sequence so that its first-harmonic magnitude equals that of the distorted signal.
6. Subtract it from the distorted signal. The residual is the aliased content.
7. Compute energies with Parseval's theorem: E = (1/N) * sum_{n=0}^{N-1} |x[n]|^2.
— [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)

**Test signals, chain and filter constants (Kahles et al. 2019)**
- Stimuli are sinusoids with f0 across the piano range, 27.5-4186 Hz. The nonlinearity is a hard clipper with threshold 0.1, chosen to maximise spectral enrichment. fs = 44.1 kHz and the oversampling factor is M = 8. — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- Filter specification:
  - The cascaded interpolation and decimation passband is 0-16 kHz within ±1 dB, with each filter within ±0.5 dB.
  - Stopband attenuation is at least 40 dB from 28.1 kHz, the frequency that folds to 16 kHz when decimating to 44.1 kHz.
  - The 16 kHz edge is justified by the steep loss of hearing sensitivity above 16 kHz.
  — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- Interpolators. Both are equalised with a first-order high shelf, H_HS(z) = (b0 + b1 z^-1)/(1 + a1 z^-1), with:
  - b0 = (sqrtG tan(wc/2) + G)/(sqrtG tan(wc/2) + 1)
  - b1 = (sqrtG tan(wc/2) - G)/(sqrtG tan(wc/2) + 1)
  - a1 = (sqrtG tan(wc/2) - 1)/(sqrtG tan(wc/2) + 1)

  Parameters per interpolator:
  - Zero-order hold (ZOH): G = 1.242, fc = 16 kHz, g = 1.059, giving b0 = 1.071, b1 = 0.345, a1 = 0.416.
  - Linear interpolator, h[n] = 1 - |n|/M for |n| < M: G = 1.941, g = 1.059, giving b0 = 1.234, b1 = 0.270, a1 = 0.504.

  The interpolator passband gain is 8 (18.06 dB) for M = 8. — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- Decimators:
  - IFIR: interpolation factor 4, band edges 16/28.1 kHz, N1 = 11, N2 = 13, g = 1.023.
  - Elliptic IIR of order 3: fc = 16 kHz, Rp = 1 dB, Rs = 28 dB, g = 1.059.
  - Leaky CIC: D = 1, ε = 2^-15, order N = 6 per Table 1, followed by a high shelf with G = 12.710, g = 3.861e-6, b0 = 0.892e-5, b1 = -0.216e-5, a1 = 0.651.

  Operation counts at M = 8 are 177 for the IFIR, 104 for the elliptic filter and 113 for the CIC. — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- Results:
  - With ZOH interpolation, oversampling gave no ANMR improvement over the trivial case, and aliasing became audible above f0 = 554 Hz.
  - With linear interpolation, all three decimators improved on the trivial case. Only linear interpolation + CIC stayed below -10 dB over the whole piano range.
  - Values read from Fig. 11 (approximate): the trivial case runs from about -40 dB at 27.5 Hz to about +25…+30 dB near 4 kHz. IFIR and elliptic reach about -5…-10 dB at 3-4 kHz.
  — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- The authors suggest that milder nonlinearities may tolerate M = 2 or 4. The decimator design for those cases is left to future work. — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)

**Masking model used by the same group for aliasing NMR (Välimäki, Pekonen and Nam, JASA 131(1):974-986, 2012)**
- Threshold in quiet in dB SPL (Terhardt 1979, Eq. 21): T(f) = 3.64 (f/1000)^-0.8 - 6.5 exp(-0.6 (f/1000 - 3.3)^2) + 10^-3 (f/1000)^4. — [Välimäki, Pekonen, Nam 2012](https://mac.kaist.ac.kr/pubs/ValimakiPeknenNam-jasa2012.pdf)
- Spreading function (after Bosi 2003, Eq. 22): S(L_M, Δz) = L_M + (-27 + 0.37 max{L_M - 40, 0} θ(Δz)) |Δz| in dB.
  - L_M is the masker SPL and Δz is the masker-maskee distance in Bark.
  - θ is the unit step: 0 for Δz < 0 and 1 for Δz ≥ 0.
  - The slope is therefore -27 dB/Bark on one side and becomes shallower with level on the other.
  — [Välimäki, Pekonen, Nam 2012](https://mac.kaist.ac.kr/pubs/ValimakiPeknenNam-jasa2012.pdf)
- Spreading curves are shifted down by 10 dB because the maskers are nearly tonal (after Lagrange and Marchand 2001). Level calibration: a full-scale sinusoid (±1) corresponds to 96 dB SPL. — [Välimäki, Pekonen, Nam 2012](https://mac.kaist.ac.kr/pubs/ValimakiPeknenNam-jasa2012.pdf)
- NMR algorithm:
  1. Error = corrupted signal minus an alias-free reference, additively synthesised from estimated harmonic amplitudes and phases.
  2. Compute 1024-point FFT magnitude spectra with a Hann window, for both the error and the reference.
  3. Split the spectra into critical-band segments, average the energy per band and convert it to dB.
  4. Copy a fraction of each band's energy to neighbouring bands with an interband spreading function.
  5. Add the hearing threshold as an additive term.
  6. Sum the band energies. The single NMR value is the ratio of the error to the mask threshold.

  fs = 44.1 kHz, and the choice of fs changes the critical bands and spreading functions. NMR below -10 dB is considered free of audible artefacts, citing Brandenburg and Sporer 1992. — [Välimäki, Pekonen, Nam 2012](https://mac.kaist.ac.kr/pubs/ValimakiPeknenNam-jasa2012.pdf)
- PEAQ (ITU-R BS.1387) gave results that did not agree with the masking analysis of aliasing; for example, a sawtooth predicted alias-free scored about two grades lower. It was therefore dropped, while NMR agreed with the masking analysis. — [Välimäki, Pekonen, Nam 2012](https://mac.kaist.ac.kr/pubs/ValimakiPeknenNam-jasa2012.pdf)

**Origin and validation of ANMR (Lehtonen, Pekonen and Välimäki, JASA 132(4):2721-2733, 2012)**
- According to PubMed:
  - Listening tests used sawtooth tones at f0 = 415, 932, 1480, 2093, 3136 and 3951 Hz, presented at 60 dB SPL with fs = 44.1 kHz.
  - To be inaudible, aliased components above f0 had to be attenuated by 0, 19, 26, 27, 32 and 41 dB respectively; components below f0 needed only 0, 3, 6, 11, 12 and 11 dB.
  - Masking is stronger above the fundamental than below it. The A-weighted NMR was proposed as the quality measure.
  - BLIT, DPW and 4th-order polyBLEP oscillators were perceptually alias-free up to 1, 2 and 4 kHz respectively.
  — PubMed abstract, [DOI 10.1121/1.4748964](https://doi.org/10.1121/1.4748964)

**Companion objective metric: harmonic-to-aliasing SNR (Esqueda, Bilbao and Välimäki, IEEE TSP 64(20), 2016)**
- SNR = 10 log10( sum_{n=0}^{P-1} c_id[n]^2 / sum_{n=0}^{P-1} ε[n]^2 ), with ε[n] = c[n] - c_id[n].
  - The alias-free c_id is built from DTFT magnitudes and phases at the (odd) harmonics up to Nyquist, then additive synthesis.
  - For time-varying signals they used the BSS_EVAL signal-to-distortion ratio against a reference oversampled ×100 before clipping.
  — [Esqueda, Bilbao, Välimäki 2016 (accepted manuscript)](https://www.pure.ed.ac.uk/ws/files/26997332/07499828.pdf)
- Reference numbers, averaged over f0 = 400-3100 Hz for hard clipping at L = 0.45 and 44.1 kHz:

  | Method | Sinusoid | Triangle |
  |---|---|---|
  | Oversampling ×2 | 9.2 dB | 9.5 dB |
  | Oversampling ×4 | 11.9 dB | 12.5 dB |
  | 2-point polyBLAMP | 11.8 dB | 13.2 dB |
  | 4-point polyBLAMP | 19.5 dB | 20.4 dB |

  The oversampling used H2(z) = 0.5 + z^-1 + 0.5 z^-2 and a 7-tap H4(z). — [Esqueda et al. 2016](https://www.pure.ed.ac.uk/ws/files/26997332/07499828.pdf)
- A closed-form Fourier series of an ideally band-limited hard-clipped cosine is given in Eqs. 3-6, after Mapes-Riordan 1999, with τ(L) = 1/2 - asin(L)/π. It can serve as an analytic reference. — [Esqueda et al. 2016](https://www.pure.ed.ac.uk/ws/files/26997332/07499828.pdf)

### Inferences
- [INF] **Harness recipe for an approximate ANMR of a harmonic exciter (sine input):**
  1. Sweep f0 over the piano range (Kahles) or extend it to about 10 kHz. Use a 1-second steady-state segment after the plug-in's latency and warm-up.
  2. Estimate the amplitude and phase of k·f0 for k·f0 < fs/2. Use a 120 dB Chebyshev window, or a coherent f0 that puts every harmonic on an exact bin, then resynthesise the ideal output. Residual = output - ideal (aliasing + noise + numerical floor).
  3. A-weight both the residual and the ideal signal.
  4. Run a 1024-point Hann FFT; group the bins into critical bands; mask(b) = max(threshold in quiet T(f), spread energy of the ideal signal - 10 dB). Spreading uses the Bosi slopes; full-scale sine = 96 dB SPL.
  5. ANMR = 10 log10( sum_b E_res,A(b) / sum_b M_A(b) ). Pass if ANMR ≤ -10 dB.
  6. Average over frames, or report the worst frame.
- [INF] **Calibration check:** reproduce Kahles Fig. 11, trivial case (hard clip at 0.1, 44.1 kHz, no oversampling). The curve should rise from about -40 dB at 27.5 Hz to about +25…+30 dB around 4 kHz and cross -10 dB near 0.8-1 kHz. A constant offset would point to a different SPL calibration or a different placement of the A-weighting.
- [INF] **Reference for richer inputs:** with twin-tone or music input, "ideal" means every p·f1 + q·f2 component below Nyquist, or a ×64-×100 oversampled render as in Esqueda 2016. ANMR should be computed on the full plug-in output (dry + wet), because the dry signal provides most of the masking. Reporting a wet-only ANMR as a worst case is also useful.
- [INF] **Corrected clipped-cosine coefficients** (my own derivation, not checked against the published typeset formula). The coefficients of the band-limited clipped cosine (odd m) are C(m) = δ(m-1) + 2τ(L)[2L sinc(mτ) - sinc((m-1)τ) - sinc((m+1)τ)], with sinc(x) = sin(πx)/(πx). Sanity checks: L = 1 gives a pure cosine, and L → 0 gives C(1) → 0. The text extracted from the Esqueda PDF shows τ(L) instead of 2τ(L) and a "+" before the last sinc, which fails the L → 0 check; this may be a PDF-extraction artefact. Verify numerically before using it.
- [INF] **Status of the threshold:** the -10 dB criterion comes from sawtooth listening tests and from audio-coding practice. For exciters on music it should be treated as a screening threshold, not a validated audibility limit.

### Gaps
- The full text of Lehtonen et al. 2012 was not retrieved, so these ANMR implementation details are unverified:
  - whether A-weighting is a time-domain filter or spectral weights;
  - frame length, overlap and averaging;
  - critical-band edges and the Bark formula;
  - absolute calibration: the listening tests ran at 60 dB SPL, while the 2012 model assumes a full-scale sine = 96 dB SPL.
- Kahles 2019 does not state the input amplitude of the clipped sine or the FFT and banding parameters of its NMR stage.
- It is not resolved whether the Aalto NMR is (sum of noise)/(sum of mask), as the Välimäki wording suggests, or a mean of per-band ratios as in PEAQ-style "Total NMR".

## 2. Rnonlin (Tan, Moore, Zacharov and Mattila, JAES 2004) and its predecessor DS (Tan, Moore and Zacharov, JAES 2003)

### Takeaway
Rnonlin is a time-averaged, level-weighted, maximum normalised cross-correlation between the outputs of an auditory front end for the reference and for the distorted signal. The front end is an outer/middle-ear filter followed by 40 gammatone filters 1 ERB_N wide, spanning 50 Hz-19.7 kHz. Analysis uses 30 ms frames and a lag search. The value lies between 0 and 1, where 1 means identical. Ratings are predicted with a three-parameter sigmoid, (a + b R^c)/(a + R^c). The exact constants below come from a 2007 Aalborg MSc thesis that re-implemented the metric. The primary 2004 paper could not be read, so the constants should be checked against it.

### Cited Findings

**Papers and headline claims**
- C.-T. Tan, B.C.J. Moore, N. Zacharov, V.-V. Mattila, "Predicting the perceived quality of nonlinearly distorted music and speech signals", JAES 52(7):699-711 (2004).
- C.-T. Tan, B.C.J. Moore, N. Zacharov, "The effect of nonlinear distortion on the perceived quality of music and speech signals", JAES 51(11):1012-1030 (2003).
— [de Santis and Henin 2007, bibliography](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- Abstract summary (snippet-level): the method uses an array of gammatone filters driven by the original and by the distorted signal. The weighted cross-correlation of the outputs gives Rnonlin, which predicts subjective ratings. A further listening experiment that mixed artificial and real distortions confirmed it. — [AES E-Library 13013 (snippet-level)](https://aes2.org/publications/elibrary-page/?id=13013)
- In the 2003 predecessor, listeners rated perceived distortion on a ten-point scale. A multitone-based objective measure predicted the perceptual effects reasonably well. — [AES E-Library 12197 (snippet-level)](https://aes2.org/publications/elibrary-page/?id=12197)
- A combined linear + nonlinear quality model (Moore, Tan, Zacharov, Mattila 2004) reached correlations above 0.85 for speech and above 0.90 for music. — [AES E-Library 13034 (snippet-level)](https://aes2.org/publications/elibrary-page/?id=13034)

**Rnonlin algorithm as re-implemented by de Santis and Henin (Aalborg University MSc thesis, 2007, MATLAB)**
1. Time-align the reference x and the distorted y. — [thesis Sec. 2.6/3.2](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
2. Apply the outer/middle-ear (OME) filter to both signals: a 4097-tap FIR designed with MATLAB fir2 to approximate the OME response of Glasberg and Moore 2002 (JAES 50:331-342). It attenuates below about 500 Hz and above about 5 kHz. — [thesis](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
3. Pass both through 40 fourth-order gammatone filters, each 1 ERB_N wide, centred from 50 to 19739 Hz.
   - ERB_N = 0.108 fc + 24.7, written as fc/Q + BW_min with Q = 9.26 and BW_min = 24.7 Hz.
   - Centre frequencies are equally spaced on the ERB scale: 50, 82, 118, 158, 203, 253, 309, 371, 441, 518, 605, 701, 809, 929, 1063, 1213, 1379, 1566, 1773, 2005, 2264, 2552, 2874, 3233, 3634, 4081, 4580, 5136, 5757, 6450, 7223, 8085, 9048, 10121, 11319, 12656, 14147, 15811, 17668 and 19739 Hz.
   - The filters were built with MakeERBFilters from Malcolm Slaney's Auditory Toolbox.
   — [thesis Table 3.1](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
4. Split the signals into 30 ms frames (L = 1323 samples at 44.1 kHz). — [thesis](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
5. For frame i and band j, compute the normalised cross-correlation of the output frame against the reference frames i-1, i and i+1 concatenated, for lags η from -441 to +441 samples (±10 ms) (thesis Eq. 3.9):
   r(i,j,η) = sum_{n=(i-1)L+1+η}^{iL+η} x(n;j) y(n-η;j) / sqrt( [sum x(n;j)^2] · [sum y(n-η;j)^2] ), with both sums over the same range.
   X_max(i,j) = max over η of r(i,j,η). — [thesis](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
6. Level weighting (thesis Eq. 3.10): Level(i,j) = 10 log10( (1/L) sum_{n=(i-1)L+1}^{iL} y(n;j)^2 ).
   - Bands within 40 dB of the frame's maximum band level get full (equal) weight.
   - Bands more than 80 dB below the maximum get weight 0.
   - Weights fall linearly, in dB, between 40 and 80 dB below the maximum.
   - The thesis attributes this empirically fitted weighting to Tan et al. 2004.
   — [thesis](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
7. Sum the weighted X_max across the 40 bands for each frame. The weighting keeps the per-frame value between 0 and 1. Rnonlin is the average over frames. — [thesis](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
8. Range: 1 means undistorted. A MATLAB tool description adds that 0 means totally decorrelated signals (snippet-level). — [thesis Sec. 5.3](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf); [MathWorks File Exchange 50230](https://www.mathworks.com/matlabcentral/fileexchange/50230-rnonlin_calc)
9. Mapping to ratings (thesis Eq. 3.11, attributed to Tan et al. 2004): Predicted rating = (a + b·Rnonlin^c) / (a + Rnonlin^c), with a, b and c fitted to listening data.
   - The scale is 1-10, where 10 is undistorted.
   - The rating tends to 1 as Rnonlin → 0 and equals (a+b)/(a+1) at Rnonlin = 1.
   - The thesis states that Tan et al. reached correlations up to 0.98.
   — [thesis](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)

**Fitted constants and replication results (thesis, one SQAM guitar excerpt, 9 listeners, 50 stimuli)**

| Fit | a | b | c | Statistic |
|---|---|---|---|---|
| Overall | 0.1674 | 9.063 | 10.1 | adjusted R² = 0.9295; observed vs predicted r = 0.9547 |
| Cubic | 0.3671 | 11.59 | 9.775 | r = 0.9817 |
| Quadratic | 0.1505 | 9.169 | 10.48 | r = 0.9642 |
| Asymmetric clip | 0.03996 | 8.101 | 12.79 | r = 0.9874 |
| Symmetric clip | 2.201 | 22.26 | 5.624 | r = 0.9658 |

— [thesis Fig. 4.7, App. C](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- In the same experiment, THD correlated with ratings at r = -0.4845 and CCIF IMD (14 + 15 kHz) at r = -0.4466. — [thesis Sec. 4.5](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- Audibility thresholds (thesis Experiment 2):
  - Method: 2AFC transformed up-down with mid-run estimates (X70.7), 6 listeners per group, jazz and classical excerpts, loudness-normalised to about 15 sones (Zwicker ISO 532B), presented at about 70 dBA on DT990 headphones.
  - Mean thresholds in Rnonlin (DS in brackets):

    | Distortion | Classical | Jazz |
    |---|---|---|
    | Cubic | 0.974 (DS 71.8) | 0.985 (48.3) |
    | Quadratic | 0.958 (91.0) | 0.992 (37.7) |
    | Asymmetric hard clip | 0.999 (5.3) | 0.998 (11.2) |
    | Symmetric hard clip | 0.999 (6.8) | 0.996 (14.5) |

  - The authors propose 0.992 (37.7 DS) as the minimum audible threshold for non-clipping devices under their conditions.
  — [thesis Table 5.2, Ch. 6](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)

**DS, the "distortion score" of the 2003 predecessor (as re-implemented in the thesis)**
- Procedure:
  1. Time-align input and output and cut them into 30 ms frames.
  2. Take a 1323-point DFT per frame and scale the output so its spectral peak equals the input's.
  3. Group the power into 40 non-overlapping rectangular 1-ERB_N bands from 50 to 19739 Hz and convert to dB.
  4. DS(i) = sum_j |P_y(i,j) - P_x(i,j)|. DS is the average over frames.
  — [thesis Sec. 3.1](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- The stimulus is a 10-component multitone spaced about 1.88× apart in frequency (log-spaced, non-harmonic); per the thesis, this gave the best correlation in Tan et al. 2003. — [thesis Sec. 3.1](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- Reported performance: correlation -0.95 for artificial distortion applied to music in Tan et al. 2003, and only 0.60-0.67 for real transducers. Tan et al. 2004 attributed the weakness to the crude auditory model, which motivated Rnonlin. The thesis replication found -0.9486. — [thesis Sec. 2.6, 4.3](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)

### Inferences
- [INF] **Porting to Python:**
  - Use a 4th-order gammatone bank (Patterson/Slaney-style) with ERB-number spacing between 50 Hz and about 19.7 kHz.
  - Scale the frame length and lag range with fs: L = 0.030·fs and lags = ±0.010·fs.
  - Normalise the band weights by their sum so each frame value stays in [0, 1].
  - Above 44.1 kHz, cap the top band at about 19.7 kHz so results stay comparable.
- [INF] **What Rnonlin measures for an exciter:** it penalises every nonlinear product, including the harmonics the exciter is meant to add. Comparing the plug-in output against its dry input measures how distorted the result sounds, which is useful for mapping Drive to perceived distortion. To target artefacts such as aliasing, compare the real-time exciter (2×/4×/ADAA) against an ideal render of the same nonlinearity (×64-×100 oversampled). This "Rnonlin_artifacts" value should be at least about 0.996-0.999 to be safe, by analogy with the thesis clipping thresholds. That analogy is not validated.
- [INF] **Latency:** the ±10 ms lag search tolerates small latency mismatches, for example from linear-phase oversampling filters. Still align by integer latency first, because the reference window covers only frames i-1 to i+1.

### Gaps
- The primary 2004 paper was not read (AES paywall/403). These points are taken from the thesis and are unverified against it:
  - the exact OME filter;
  - the gammatone implementation and whether it is level-independent;
  - frame overlap;
  - the lag range (the thesis uses ±10 ms);
  - the 40/80 dB weighting break-points;
  - the use of concatenated reference frames;
  - Tan et al.'s own fitted a, b, c values.
- The predecessor's DS details (DFT window, peak normalisation) also come only from the thesis.

## 3. Gm, the "GedLee" metric (Geddes and Lee, AES 115th Convention, 2003)

### Takeaway
Gm is a static, memoryless metric computed from a normalised input/output transfer function T(x) on x ∈ [-1, 1]. As restated in the literature, Gm = sqrt( ∫_{-1}^{1} cos^2(πx/2) · (T''(x))^2 dx ). The second derivative removes gain and offset, and the cos² weight emphasises nonlinearity at low signal levels. Gm is not an aliasing metric and ignores frequency dependence. Its published worked example and its reported correlation could not be reconciled, so the primary paper is needed before Gm numbers are quoted as comparable.

### Cited Findings
- Papers, AES 115th Convention, New York, 2003:
  - E.R. Geddes and L.W. Lee, "Auditory perception of nonlinear distortion - theory", preprint 5890.
  - L.W. Lee and E.R. Geddes, "Auditory perception of nonlinear distortion", preprint 5891.
  — [thesis bibliography](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf); [AES E-Library 12465 (snippet-level)](https://aes2.org/publications/elibrary-page/?id=12465)
- Definition (as restated, thesis Eq. 2.15): Gm = sqrt( ∫_{-1}^{1} (cos(xπ/2))^2 · (d²T(x)/dx²)^2 dx ). Here x is the normalised input and T(x) the nonlinear transfer function.
  - The second derivative removes gain and offset terms and weights higher-order terms more.
  - The cos² weight tends to 1 for small inputs and to 0 near ±1, so low-level nonlinearity counts more, because masking is weaker at low levels.
  — [thesis Sec. 2.6](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- Worked example in the thesis: T(x) = x + x³ gives T'' = 6x, and the thesis states Gm = 1.5. — [thesis Eq. 2.16](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- Limitation: Gm assumes T(x) is valid at all frequencies, so it does not apply to frequency-dependent nonlinearities. Tan et al. 2004 recommended applying it band by band. — [thesis](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- Computation has two steps: (1) derive a differentiable normalised T(x), for example a polynomial fit; (2) evaluate the Gm integral. — snippet-level summary of a diyAudio thread, [GedLee metric demystified](https://www.diyaudio.com/forums/software-tools/287291-gedlee-metric-demystified.html)
- Validation, conflicting:
  - The AES abstract of preprint 5891 (snippet-level): 34 listeners rated 21 stimuli on a 7-point scale. THD and IMD showed no significant relation to the ratings, while Gm correlated at r = 0.95 (p < .001). — [AES E-Library 12465 (snippet-level)](https://aes2.org/publications/elibrary-page/?id=12465)
  - The Aalborg thesis instead reports a "moderate" correlation of 0.67 for artificially applied distortion, citing the same paper. — [thesis Sec. 2.6](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- Interpretation scale (snippet-level only):
  - Geddes's slides reportedly say Gm works very well for Gm < 10. — [Scribd slides (snippet-level)](https://www.scribd.com/doc/38159643/Distortion-Perception)
  - A Stereophile follow-up reports Geddes saying the metric was not developed for very low-level, benign nonlinearities, and that distortion should be at most mildly audible for Gm ≤ 2. — [Stereophile follow-up, July 2006 (snippet-level; page returned 403)](https://stereophile.com/content/euphonic-distortion-naughty-nice-follow-july-2006)

### Inferences
- [INF] **Numerical check of the thesis example:** with the thesis formula, T = x + x³ gives Gm² = 36 ∫ x² cos²(πx/2) dx = 36 (1/3 - 2/π²) ≈ 4.705, so Gm ≈ 2.17, not 1.5. A factor 1/2 under the root (the mean over an interval of length 2) gives Gm ≈ 1.53. The original definition therefore probably includes a normalisation constant, or the thesis example is wrong. Resolve this before publishing Gm values.
- [INF] **Polynomial closed form:** for T(x) = sum_n a_n x^n, Gm² = sum_n sum_m n(n-1) m(m-1) a_n a_m I_{n+m-4}, with I_k = ∫_{-1}^{1} x^k cos²(πx/2) dx. I_k = 0 for odd k, I_0 = 1, I_2 = 1/3 - 2/π² ≈ 0.13069, and I_4 = 1/5 - 4/π² + 24/π⁴ ≈ 0.04109. Gaussian quadrature also works for any smooth shaper, including tanh and Chebyshev sums.
- [INF] **Applying Gm to an exciter:** for a Chebyshev or polynomial harmonic generator, T(x) is known exactly. Two caveats: the drive setting changes the effective x range (normalisation to full scale), and a band-split exciter needs per-band evaluation. Gm says nothing about aliasing or oversampling quality, so use it only to rank shaper curves (Timbre/odd-even settings) by expected perceived harshness.

### Gaps
- The primary papers were not read (gedlee.com certificate mismatch; AES 403). Unverified:
  - the exact normalisation and the definition of a "normalised" T(x);
  - the frequency-dependent Gm(f) variant hinted at in the slides;
  - the official perceptual scale (the Gm value that corresponds to threshold);
  - the true reported correlation (0.95 vs 0.67).

## 4. Twin-tone and two-tone IMD standards: CCIF/ITU-R (19+20 kHz; 11+12 kHz variant), DFD (IEC 60268/IEC 60118), SMPTE RP120, DIN, AES17

### Takeaway
There are two families:
- **Modulation distortion (SMPTE/DIN):** a strong LF tone plus a weak HF tone at 4:1. Sidebands at f2 ± n·f1 are referenced to the HF tone.
- **Difference-frequency distortion (CCIF/ITU-R, IEC DFD, AES17 DFD):** two equal HF tones. The products f2 - f1 (2nd order) and 2f1 - f2, 2f2 - f1 (3rd order) are referenced to the sum of the tone amplitudes.

CCIF and DFD differ only in calibration: CCIF reads 6.02 dB higher. Results depend on level and definition, so the method, frequencies, ratio and peak level must always be reported.

### Cited Findings

**SMPTE**
- Audio Precision bases its SMPTE measurement on SMPTE RP120-1983; Wikipedia cites RP120-1994. — [Audio Precision, More about IMD](https://www.audioprecision.com/news/more-about-imd); [Wikipedia: Intermodulation](https://en.wikipedia.org/wiki/Intermodulation)
- Stimulus: a strong LF tone f1 (60 Hz) plus a weak HF tone f2 (7 kHz) at 4:1, i.e. 12 dB. — [Audio Precision](https://www.audioprecision.com/news/more-about-imd); [Rane Note 145](https://www.ranecommercial.com/legacy/note145.html)
- Classic analysis: remove f1, band-pass around f2, AM-demodulate, and express the rms of the modulation products as a ratio to the rms level of f2. — [Audio Precision](https://www.audioprecision.com/news/more-about-imd)
- Rane's wording: sidebands at multiples of f1 around f2 are rms-summed and expressed as a percentage of the upper tone. The peak level must be stated, for example 60 Hz at +4 dBu and 7 kHz at -8 dBu; an example spec is "IMD (SMPTE) < 0.01 %, 60 Hz/7 kHz, 4:1, +4 dBu". — [Rane Note 145](https://www.ranecommercial.com/legacy/note145.html)
- AP's "MOD" variant uses the same stimulus but measures the 2nd- and 3rd-order products individually and combines them arithmetically. It equals SMPTE when only AM distortion is present and noise is negligible. — [Audio Precision](https://www.audioprecision.com/news/more-about-imd)
- REW FFT definitions for SMPTE, DIN and any signal with f2/f1 > 7:
  - IMD_DIN = rms sum of the d2 and d3 components, referenced to f2.
  - MD2 = d2L + d2H and MD3 = d3L + d3H.
  - Analog AM demodulation also integrated the noise in its passband; FFT measurement of individual components reduces that contribution.
  — [REW help, RTA window](https://www.roomeqwizard.com/help/help/html/spectrum.html)

**DIN**
- The DIN method is similar (strong LF tone, weak HF tone) and favours 250 Hz and 8 kHz. — [Rane Note 145](https://www.ranecommercial.com/legacy/note145.html); [Audio Precision](https://www.audioprecision.com/news/more-about-imd)
- The 4:1 ratio for DIN appears in National Instruments' standards table, seen only via search summary. — [NI LabVIEW S&V Toolkit, IMD standards (snippet-level)](https://www.ni.com/docs/en-US/bundle/labview-sound-and-vibration-toolkit/page/intermodulation-distortion-standards.html)

**CCIF / ITU-R and DFD**
- AP bases CCIF on CCIF/UIR document no. 11 (March 1937); CCIF is now the ITU-R. — [Audio Precision](https://www.audioprecision.com/news/more-about-imd)
- Stimulus: two equal-level HF tones. AP measures the 2nd- and 3rd-order products, combines them arithmetically and divides by twice the voltage of f2, which equals the sum of the two equal tones. AP also reports the 4th- and 5th-order products. CCIF and DFD differ only in amplitude calibration: CCIF reads 6.02 dB higher than DFD. — [Audio Precision](https://www.audioprecision.com/news/more-about-imd)
- AP cites IEC 60118 and IEC 60268 for DFD, without giving the part. The APx default difference frequency is 80 Hz, with the tones centred on (f1+f2)/2. — [Audio Precision](https://www.audioprecision.com/news/more-about-imd)
- Rane: two equal tones 1 kHz apart (ratio 1:1), typically 13/14 kHz or 19/20 kHz. Usually the first two or three components are measured; for 19/20 kHz often only the 1 kHz product. — [Rane Note 145](https://www.ranecommercial.com/legacy/note145.html)
- REW CCIF definitions:
  - DFD2 comes from f2 - f1.
  - DFD3 comes from 2f1 - f2 and 2f2 - f1.
  - The reference is the sum of the f1 and f2 levels.
  - IMDpwr = (rms sum of IMD components) / (rms sum of f1, f2 and the IMD components).
  — [REW help](https://www.roomeqwizard.com/help/help/html/spectrum.html)
- REW TDFD: rms sum of the 2nd- and 3rd-order components, referenced to the sum of the f1 and f2 levels. "TDFD Phono" uses d2L and d3L; "TDFD Bass" uses d2H and d3H. — [REW help](https://www.roomeqwizard.com/help/help/html/spectrum.html)
- The 11/12 kHz 1:1 variant is listed by National Instruments under CCIF/ITU-R, in the context of ADC/DAC slope-induced distortion; one search summary attached that context to the 19/20 kHz row instead. Seen only via search summaries. — [NI IMD standards (snippet-level)](https://www.ni.com/docs/en-US/bundle/labview-sound-and-vibration-toolkit/page/intermodulation-distortion-standards.html)
- The Aalborg thesis implemented CCIF with 14 + 15 kHz at 44.1 kHz, removed the tones with cascaded FIR notches and took the rms of the products relative to the input rms. It notes that most applications measure only the lower even-order product. — [thesis Sec. 2.4, 3.3](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)

**AES17-2015 (as implemented in REW)**
- AES17 DFD (IMD_AES) uses f2 - f1, 2f1 - f2 and 2f2 - f1, referenced to f1. Levels are measured over a 500 Hz bandwidth centred on each component.
- AES17 MD = rms sum of the 2nd-order (d2) components, referenced to f2.
- The REW help page does not list the preset tone frequencies.
— [REW help](https://www.roomeqwizard.com/help/help/html/spectrum.html)

**Component frequencies (REW)**

| Component | DFD (twin-tone) | MD (SMPTE/DIN) |
|---|---|---|
| d2L | f2 - f1 | f2 - f1 |
| d2H | f2 + f1 | f2 + f1 |
| d3L | 2f1 - f2 | f2 - 2f1 |
| d3H | 2f2 - f1 | f2 + 2f1 |
| d4L | 3f1 - 2f2 | f2 - 3f1 |
| d4H | 3f2 - 2f1 | f2 + 3f1 |
| d5L | 4f1 - 3f2 | f2 - 4f1 |
| d5H | 4f2 - 3f1 | f2 + 4f1 |

REW also defines TD+N as sqrt((noise + distortion power) / tone power). — [REW help](https://www.roomeqwizard.com/help/help/html/spectrum.html)

### Inferences
- [INF] **FFT-domain formulas for the harness** (A(f) = rms amplitude of the bin at f; use coherent frequencies so each product falls on an exact bin):
  - MOD (SMPTE/DIN type):
    - d2 = (A(f2-f1) + A(f2+f1)) / A(f2)
    - d3 = (A(f2-2f1) + A(f2+2f1)) / A(f2)
    - SMPTE-like total = sqrt( sum_{n=1}^{N} [A(f2-n·f1)² + A(f2+n·f1)²] ) / A(f2)
  - DFD/CCIF type:
    - d2 = A(f2-f1) / (A(f1)+A(f2))
    - d3 = (A(2f1-f2) + A(2f2-f1)) / (A(f1)+A(f2))
    - CCIF figure = DFD figure + 6.02 dB (i.e. referenced to one tone)
  - AES17-DFD-like = sqrt(A(f2-f1)² + A(2f1-f2)² + A(2f2-f1)²) / A(f1), integrating each component over 500 Hz.
- [INF] **Alias map for the exciter IMD test.** Aliased frequency f_a = |f - fs·round(f/fs)|.

  For f1 = 11 kHz, f2 = 12 kHz:
  - In-band "legitimate" products: d2L = 1 kHz, d3L = 10 kHz, d3H = 13 kHz, plus 2f1 = 22 kHz.
  - At fs = 44.1 kHz:
    - 2nd order: f1+f2 = 23 → 21.1 kHz; 2f2 = 24 → 20.1 kHz.
    - 3rd order: 3f1 = 33 → 11.1 kHz; 2f1+f2 = 34 → 10.1 kHz; 2f2+f1 = 35 → 9.1 kHz; 3f2 = 36 → 8.1 kHz.
    - The aliases sit 100 Hz off the 1 kHz IMD grid, so 1 s analysis windows separate them cleanly.
  - At fs = 48 kHz:
    - 3f2 = 36 → 12 kHz (exactly on f2).
    - 2f2+f1 = 35 → 13 kHz (exactly on d3H).
    - 2f2 = 24 kHz lands at Nyquist.
    - Because 12 kHz = fs/4, aliasing cannot be separated from legitimate IMD at 48 kHz. Use 44.1 kHz or detuned tones (for example 11.017/12.013 kHz) so every order lands on its own bin.
  - At 96 kHz, all 2nd- and 3rd-order products are in band, which gives an alias-free comparison condition.

  For CCIF 19/20 kHz at 44.1 kHz: 2f1 → 6.1 kHz, f1+f2 → 5.1 kHz, 2f2 → 4.1 kHz, 3f1 → 12.9 kHz and 3f2 → 15.9 kHz, while d2L = 1, d3L = 18 and d3H = 21 kHz.
- [INF] **Reporting for a harmonic exciter:**
  - Report legitimate in-band products and aliased products separately, both in dB relative to one tone.
  - Also report the excess over an oversampled ×16 or higher render of the same nonlinearity.
  - State tone level (for example each tone at -12 dBFS, peak -6 dBFS), drive and mix, because IMD depends on level (as Rane stresses).

### Gaps
- The standards were not accessed (paywalled): IEC 60268-3, AES17-2015 and SMPTE RP120. Unverified:
  - exact filter bandwidths;
  - the number of SMPTE sidebands included;
  - the official IEC DFD formula and default difference frequency (AP's 80 Hz is an instrument default);
  - the DIN standard number, commonly given as DIN 45403 but not confirmed by any fetched source;
  - AES17 preset frequencies: 18 + 20 kHz for DFD is only inferred from REW's product list, and "41 Hz + 7993 Hz, 4:1" for AES17 MD is from memory.
- The NI standards table (11/12 kHz variant) was only seen through search summaries.

## 5. Open-source and reference implementations (names and licences; nothing was downloaded)

### Takeaway
No public implementation of ANMR or Gm was found. Rnonlin has one MATLAB File Exchange app, whose licence text was not captured, and one thesis implementation distributed on CD. Python gammatone filterbanks and the GPL BSS_EVAL toolbox exist as building blocks. IMD definitions are best taken from REW's help and Audio Precision's documentation. A licence-clean harness should implement all four metrics from the formulas in this note.

### Cited Findings
- "Rnonlin_calc", MATLAB Central File Exchange #50230, by Simon Durbridge, v1.0.0, 25 March 2015.
  - It computes Rnonlin between clean and distorted versions of a track (left and right) and also outputs lag values.
  - It requires the DSP System Toolbox, the Signal Processing Toolbox and Malcolm Slaney's Auditory Toolbox.
  - The licence is behind a "View License" link that was not captured.
  — [MathWorks File Exchange](https://www.mathworks.com/matlabcentral/fileexchange/50230-rnonlin_calc)
- The de Santis and Henin (2007) MATLAB implementations of DS and Rnonlin shipped on a CD with the thesis. Their gammatone stage used MakeERBFilters from Slaney's Auditory Toolbox v2 (Interval Research Tech. Report 1998-010); loudness normalisation used a Zwicker ISO 532B MATLAB port by Aaron Hastings (Purdue). — [thesis Preface, Sec. 3.2, App. B](https://projekter.aau.dk/projekter/files/9852082/07gr1061_Thesis.pdf)
- Python gammatone filterbanks exist, for example detly/gammatone and the PyPI package melizalab-gammatone. Licences were not verified. — [detly/gammatone](https://github-redirect.dependabot.com/detly/gammatone); [PyPI melizalab-gammatone](https://pypi.org/project/melizalab-gammatone)
- BSS_EVAL (Vincent, Gribonval, Févotte), used by Esqueda et al. to score SDR against an oversampled reference, is distributed under the GNU GPL. — [Esqueda et al. 2016, ref. 39-40](https://www.pure.ed.ac.uk/ws/files/26997332/07499828.pdf)
- REW implements SMPTE, DIN, CCIF, TDFD, AES17 DFD and AES17 MD analysis with the definitions documented above; its licence and source availability are not stated on the help page. — [REW help](https://www.roomeqwizard.com/help/help/html/spectrum.html)

### Inferences
- [INF] Because no permissive-licensed reference implementation was verified, implement the metrics in the Python harness from the formulas in Sections 1-4:
  - ANMR: masking model of Section 1.
  - Rnonlin: algorithm of Section 2, on a self-written or permissively licensed gammatone bank.
  - Gm: quadrature.
  - IMD: REW-style component table.

  Validate them against published numbers:
  - Kahles Fig. 11 trivial curve, for ANMR.
  - Thesis Table 5.2 orders of magnitude, for Rnonlin.
  - Esqueda Table IV, for SNR with oversampling ×2/×4.

### Gaps
- Not identified or verified:
  - any ANMR/NMR code from the Aalto group;
  - the licences of Rnonlin_calc and of the Python gammatone packages;
  - PEAQ implementations that output a "Total NMR" (for example GstPEAQ, peaqb, Kabal's PQevalAudio), because the search attempt failed;
  - an ADAA analysis notebook by J. Chowdhury (ccrma.stanford.edu/~jatin/Notebooks/adaa.html), which appeared in search results but was not examined.

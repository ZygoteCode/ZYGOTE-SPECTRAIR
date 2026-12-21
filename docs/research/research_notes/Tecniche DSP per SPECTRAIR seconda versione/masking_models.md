# Psychoacoustic simultaneous-masking models for audibility-weighted resonance detection

Notes from 2026-12-21. How these were checked: the fetch tool could not extract text from the Painter & Spanias (2000) or Kabal (2003) PDFs, because they use compressed or scanned streams. The MPEG-1 and PEAQ constants below were therefore checked against open reference code: toolame's ISO-derived psychoacoustic models, and GstPEAQ, which cites BS.1387 and Kabal equation numbers in its comments. They were also checked against patent text. Anything taken from a search-result snippet rather than a fetched page is labelled that way. Anything I could not verify is listed only under Gaps, marked "unverified". Lines marked *(derived)* are my own arithmetic on the cited formulas.

## 1. Spreading functions, tonal/noise masking offsets and tonality estimation (Schroeder, Terhardt-type, MPEG-1 models 1 and 2, Johnston)

### Takeaway
There are three families of spreading function:
- **Schroeder's level-independent function**, used by Johnston and by ISO model 2. Model 2 adds a ×1.05 Bark scaling and an extra dip of up to 8 dB.
- **MPEG model 1's piecewise, level-dependent function**, with masker-type indices of −6.025−0.275z dB for tonal maskers and −2.025−0.175z dB for noise maskers.
- **The PEAQ slopes**: 27 dB/Bark on the low side and −24−230/f+0.2L dB/Bark on the high side.

Tonality sets the offset by interpolating between a tone-masking-noise offset and a noise-masking-tone offset of 5.5 dB. The tone-masking-noise offset is 14.5+i dB in Johnston and max(24.5, 15.5+z) dB in model 2. Tonality is estimated in one of three ways: from the spectral flatness (Johnston), from the unpredictability of frame-to-frame magnitude and phase (model 2: tb = −log10(2·cb)), or by picking local maxima with a 7 dB test (model 1).

### Cited Findings

**Schroeder-type spreading function (Johnston-style; ISO model 2)**
- `SF_dB(Δz) = 15.81 + 7.5·(Δz + 0.474) − 17.5·√(1 + (Δz + 0.474)²)`, with Δz in Bark (maskee minus masker) — [B. Lincoln, "An Experimental High Fidelity Perceptual Audio Coder", CCRMA 1998, eq. 9, citing Painter & Spanias 1997](https://ccrma.stanford.edu/~jos/bosse/Implemented_Model_Spreading_Function.html).
- The same constants (15.811389, 7.5, .474, 17.5) appear in the `sprdngf` routine listed in US 5,040,217. Its argument is the difference between band indices, and the output is turned into a linear weight with exp/10^(x/10) — [US5040217A, Google Patents](https://patents.google.com/patent/US5040217A/en).
- Lincoln's coder uses a level-dependent variant: `SF(z) = (15.81 − i) + 7.5(z + 0.474) − (17.5 − i)·√(1 + (z + 0.474)²)` with `i = min(5·|F(f)|·BW(f), 2.0)`. A larger i gives a flatter function, which models the decreasing slope at high masker amplitude. The cap of 2.0 was needed for some test sounds — [Lincoln, spreading page](https://ccrma.stanford.edu/~jos/bosse/Implemented_Model_Spreading_Function.html).

**ISO/IEC 11172-3 psychoacoustic model 2 (as implemented in toolame `psycho_2.c` and the revised `psycho_4.c`)**
- Spreading between partitions:
  - `t = 1.05·(z_i − z_j)`
  - `x = 8·((t − 0.5)² − 2(t − 0.5))` for 0.5 ≤ t ≤ 2.5, otherwise 0
  - `y = 15.811389 + 7.5(t + 0.474) − 17.5·√(1 + (t + 0.474)²)`
  - weight = 0 if y ≤ −100 dB, otherwise `10^((x + y)/10)`

  Source: [toolame psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c). The `psycho_4.c` variant uses the same function with a −60 dB cutoff. In a `#ifdef LAME` block it multiplies the Bark distance by 3 on one side and 1.5 on the other, and divides by 0.6609193; that block is off in the default build — [toolame psycho_4.c](https://sources.debian.org/src/toolame/02l-3/psycho_4.c).
- Analysis uses a 1024-point FFT with a Hann window. FFT lines are grouped into partitions that are closed when their width exceeds 0.33 Bark (about ⅓ critical band). The number of partitions is computed at init; toolame's CBANDS was changed from 63 to 64 — [psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c); [psycho_4.c](https://sources.debian.org/src/toolame/02l-3/psycho_4.c).
- Unpredictability per FFT line uses the two previous frames:
  - `r̂ = 2r(t−1) − r(t−2)`
  - `φ̂ = 2φ(t−1) − φ(t−2)`
  - `c = √((r·cosφ − r̂·cosφ̂)² + (r·sinφ − r̂·sinφ̂)²) / (r + |r̂|)`

  Sources: [psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c); [psycho_4.c](https://sources.debian.org/src/toolame/02l-3/psycho_4.c).
- c is weighted by energy within each partition and spread, giving cb. cb is clipped to [0.05, 0.5], and the tonality index is `tb = −0.301029996 − 0.434294482·ln(cb)` — [psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c); [psycho_4.c](https://sources.debian.org/src/toolame/02l-3/psycho_4.c).
  - Patents restate a rounded form, `tb = −0.299 − 0.43·ln(cb)`, limited to [0, 1] — [US 11,145,317 (search-result snippet)](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/11145317).
  - US 5,040,217 gives the same mapping with 0.43 and 0.299 after clamping C(j) to [0.05, 0.5]. The OCR text has lost the minus sign — [US5040217A](https://patents.google.com/patent/US5040217A/en).
- Required SNR (the offset) per partition: `SNR = max(minval, TMN·tb + NMT·(1 − tb))`, with **NMT = 5.5 dB** and **TMN = max(15.5 + z, 24.5) dB**. The minval (bmax) table starts at 20, 20, 20, 20, 20, 17, … dB — [psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c); [psycho_4.c](https://sources.debian.org/src/toolame/02l-3/psycho_4.c).
  - US 5,040,217 has the same rule: `snr_db(j) = max(max(24.5, 15.5 + j)·t(j) + 5.5·(1 − t(j)), fmin(j))` — [US5040217A](https://patents.google.com/patent/US5040217A/en).
- The SNR is turned into a linear factor `bc = 10^(−SNR/10)`. The per-line threshold is `nb = ecb·bc / (rnorm·numlines)`, where ecb is the spread partition energy and rnorm is the sum of the spreading weights (normalisation for spreading gain). The final threshold is `thr = max(nb, absthr)` — [psycho_4.c](https://sources.debian.org/src/toolame/02l-3/psycho_4.c); [psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c).
- US 5,040,217 adds a temporal limit: `thr(j) = min(lthr(j), 2·othr(j))`, so the threshold can rise by at most 2× (3 dB) over the previous block — [US5040217A](https://patents.google.com/patent/US5040217A/en). toolame's model 2 applies limiting against the previous block only for Layer I — [psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c).

**ISO/IEC 11172-3 psychoacoustic model 1 (toolame `psycho_1.c`)**
- The window is a Hann window scaled by √(8/3)/N. Level in dB is `10·log10(energy) + POWERNORM`, with `10^(0.1·POWERNORM) = 1073741824` — [toolame psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c).
- A tonal masker is a local maximum with P(k) > P(k−1) and P(k) ≥ P(k+1), where P(k) − 7 dB is not below any neighbour up to ±run bins. The value of run depends on the bin:
  - k < 3 or k > 500: no tonal test (run = 0)
  - 3 ≤ k < 63: run = 2
  - 63 ≤ k < 127: run = 3
  - 127 ≤ k < 255: run = 6
  - 255 ≤ k ≤ 500: run = 12

  Tonal power is the power sum of bins k−1, k and k+1 — [psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c).
- A noise masker is the remaining power in each critical band. It is placed at a power-weighted position inside the band; the code comment calls this a geometric mean — [psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c).
- Pruning: maskers below the threshold in quiet are removed, and of two tonal maskers closer than 0.5 Bark the weaker is dropped — [psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c).
- Masking index, with z the masker position in Bark — [psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c):
  - tonal: `−1.525 − 0.275z − 4.5 = −6.025 − 0.275z dB`
  - noise: `−1.525 − 0.175z − 0.5 = −2.025 − 0.175z dB`
- Spreading `vf(dz, X)`, with dz = z_maskee − z_masker and X the masker level in dB — [psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c):

  | dz range | vf (dB) |
  |---|---|
  | −3 ≤ dz < −1 | 17(dz + 1) − (0.4X + 6) |
  | −1 ≤ dz < 0 | (0.4X + 6)·dz |
  | 0 ≤ dz < 1 | −17·dz |
  | 1 ≤ dz < 8 | −(dz − 1)(17 − 0.15X) − 17 |
  | outside [−3, 8) | no contribution |
- The individual threshold is X + index + vf. The global threshold is the power sum of all individual thresholds and the threshold in quiet. toolame adds ATH − 12 dB instead of ATH at ≥ 96 kbit/s, and does dB addition with a lookup table `10·log10(1 + 10^(x/10)) − x` — [psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c).
- Per-subband SMR is (subband level from the scale factor, `20·log10(scale·32768) − 10`) minus the minimum global threshold in that subband — [psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c).

**Johnston (1988)-style offsets**
- Offset for the signal: `O = α_SFM·(14.5 + cb) + (1 − α_SFM)·5.5 dB`, where cb is the critical-band index; offset for a noise-only masker: `O = 5.5 dB`. The threshold is the spread band energy lowered by O. The extracted patent text garbles signs and exponents, e.g. "(1+αSFM)" and "10log10(C) − (O/10)" — [US8509450B2 "Dynamic audibility enhancement" (Sun, CSR, 2010)](https://patents.google.com/patent/US8509450B2/en). The original paper is only a scan, which could not be read here — [Johnston 1988 scan](https://ee.columbia.edu/%7Edpwe/papers/Johns88-audiocoding.pdf).
- A search over several patents found the same interpolation, between 14.5 + n dB (tone masking noise) and 5.5 dB (noise masking tone), weighted by a flatness index — [search-result snippet; e.g. US 5,341,457](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/5341457).

**Other implemented offset and tonality schemes**
- Lincoln's coder uses `M(z) = P(z_m) + SF(z − z_m) − k(t)·z_m − l(t)`, with `k(t) = 0.3t + 0.5(1 − t)` and `l(t) = 34t + 20(1 − t)`, an idea taken from MPEG-1 Layer I — [Lincoln, masking-threshold page](https://ccrma.stanford.edu/~jos/bosse/Implemented_Model_Masking_Threshold.html).
- Lincoln's per-bin tonality predicts phase from the two previous frames and magnitude from the previous frame, then takes `t = 1 − max(phase errors, magnitude error)`. This averages about 0.9 for highly tonal string music and about 0.3 for white noise, so the offsets were tuned to these non-ideal values — [Lincoln, tonality page](https://ccrma.stanford.edu/~jos/bosse/Implemented_Model_Tonality.html).
- In a coder only the tonality of the *masker* has to be estimated, because quantisation error is treated as noise — [Lincoln, tonality maskers page](https://ccrma.stanford.edu/~jos/bosse/Tonality_Maskers.html).
- The PEAQ FFT model uses slopes that do not depend on tonality:
  - lower slope 27 dB/Bark: `a_L = 10^(−2.7·ΔZ)` per band step
  - upper slope `−24 − 230/f_c + 0.2·L` dB/Bark: `a_U = 10^((−2.4 − 23/f_c)·ΔZ)·Pp^(0.2·ΔZ)`, where Pp is the masker band's power and f_c is in Hz

  The mask offset is `m(k) = 3 dB` for k·ΔZ ≤ 12 Bark and `0.25·k·ΔZ` dB above that — [GstPEAQ fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).

### Inferences
- *(derived)* The Schroeder function peaks at about 0 dB near Δz = 0 (it gives −0.002 dB at Δz = 0). Its slopes approach +25 dB/Bark on the low side (7.5 + 17.5) and −10 dB/Bark on the high side (7.5 − 17.5). It is fixed and much shallower above the masker than below.
- *(derived)* Model 1's high-side slope beyond 1 Bark is (17 − 0.15X) dB/Bark: 11, 8 and 5 dB/Bark for X = 40, 60 and 80 dB. Just below the masker the slope is (0.4X + 6) dB/Bark, which is 30 dB/Bark at X = 60; further down it is 17 dB/Bark.
- *(derived)* PEAQ's high-side slope at 1 kHz is −16.2, −12.2 and −8.2 dB/Bark for L = 40, 60 and 80 dB SPL. Loud maskers spread upward much further, which is the "upward spread of masking".
- *(derived)* `tb = −0.30103 − 0.43429·ln(cb) = −log10(2·cb)`. So cb = 0.05 gives tb = 1 (tonal) and cb = 0.5 gives tb = 0 (noise). The rounded constants −0.299 and −0.43 approximate this.
- *(inference)* Model 2's `max(15.5 + z, 24.5)` is Johnston's `14.5 + i` with a 1-based band index i ≈ z + 1, floored at 24.5 dB.
- *(derived)* Offsets differ hugely between implementations:

  | Scheme | Tonal masker offset | Noise masker offset |
  |---|---|---|
  | Model 1 (z = 0…24) | 6–12.6 dB | 2–6.2 dB |
  | Johnston / model 2 | 24.5 to ≈40 dB | 5.5 dB |
  | PEAQ (no tonality) | 3–6.75 dB | 3–6.75 dB |
  | Lincoln | 34–41 dB | 20–32 dB |

  The offset table and the tonality estimator are therefore the main calibration knobs. They should be tuned by listening, not copied.
- *(inference)* Codec offsets assume the maskee is noise (quantisation error). For a resonance the maskee is narrow-band or tonal. When the masker near a peak is noise-like, the noise-masking-tone value (≈5.5 dB) is the matching case. When the maskers are tonal (harmonics), tone-on-tone masking is less well defined; using the larger tone-masker offset is the conservative choice, giving a lower threshold and less credit for masking.
- *(inference)* Model 1's peak test (local maximum, 7 dB above neighbours within a band-dependent ±run) is already close to a resonance detector. It can be reused to sort the "rest of the signal" into tonal and noise maskers.

### Gaps
- **Unverified:** Johnston's SFM-based tonality coefficient. It is commonly cited as `SFM_dB = 10·log10(GM/AM)` and `α = min(SFM_dB / SFM_dBmax, 1)` with `SFM_dBmax = −60 dB`. The 1988 paper was only a scan, and the patents I read do not state the −60 dB value.
- **Unverified:** attribution of the spreading function to Schroeder, Atal & Hall (1979, JASA 66:1647), and of the PEAQ slope form to Terhardt (1979) or Terhardt, Stoll & Seewann (1982). Both are background knowledge.
- I could not access the text of ISO/IEC 11172-3 Annex D itself. Values such as TMN = 29 dB / NMT = 6 dB (model 2), or 18 dB / 6 dB (AAC), appear in some secondary descriptions I remember but could not confirm. The ISO-derived code uses max(15.5+z, 24.5) and 5.5.
- I did not retrieve model 1's subsampled threshold grid (toolame `critband.h` / `freqtable.h`); line counts of roughly 100–130 per table are unverified.

## 2. Excitation-pattern approaches on the ERB scale (Moore & Glasberg, roex), level-dependent slopes, and simplifications in real-time codecs

### Takeaway
Excitation-pattern models replace a fixed spreading function with the output of an auditory filter bank on the ERB-number scale:
- `ERB = 24.7(0.00437f + 1)` Hz
- `Cam = 21.4·log10(0.00437f + 1)`

The low side of each filter broadens as level rises, which produces shallower upper slopes of the excitation pattern. Real-time systems approximate this with Bark or ERB band energies at 0.25–0.5 Bark (or 0.25–0.33 Cam) spacing, exponential level-dependent slopes, ear weighting and internal noise, as PEAQ's FFT model does.

### Cited Findings
- `ERB_N = 24.7·(0.00437·f_c + 1)` Hz, and `ERB_N-number (Cam) = 21.4·log10(0.00437·f_c + 1)`. One Cam is about 0.89 mm along the basilar membrane — [Moore 2014, Trends in Hearing 18 (PMC4227665)](https://pmc.ncbi.nlm.nih.gov/articles/PMC4227665).
- The Cambridge models compute excitation patterns by the method of Glasberg & Moore (1990), with filter shapes that depend on centre frequency and level and are fitted to notched-noise data. The low-frequency side of the auditory filter is assumed to broaden as level rises — [Moore 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4227665).
- Filter spacing — [Moore 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4227665):
  - 1996 time-varying model: about 0.33 Cam
  - 2002 time-varying model: 0.25 Cam
  - The 1996 model saved computation by adding adjacent FFT bins above about 1 kHz into composite bins, leaving about 120 bins.
- Threshold-related quantities — [Moore 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4227665):
  - Loudness at threshold is usually taken as 0.003 sone (about 2 phon).
  - E_THRQ is the peak excitation produced by a sinusoid at absolute threshold.
  - Partial loudness of a signal in a background is the sum of partial specific loudness across the ERB_N-number scale.
  - The 2006 model changed the middle-ear transfer function to better predict the ISO 389-7 (2005) thresholds.
- PEAQ's FFT ear model is a codec-like simplification of an excitation pattern:
  - Frames and window: 2048-sample frames at 48 kHz, 50% overlap, Hann window scaled by √(8/3) — [GstPEAQ fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).
  - Outer and middle ear weighting: `W_dB(f) = −0.6·3.64·f^−0.8 + 6.5·e^(−0.6(f − 3.3)²) − 10^−3·f^3.6`, with f in kHz, applied as the amplitude factor 10^(W/20) — [GstPEAQ earmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/earmodel.c).
  - Bands: grouped on `z = 7·asinh(f/650)` between 80 Hz and 18 kHz, with `ΔZ = 27/(N_bands − 1)`. That is 0.25 Bark for 109 bands (basic PEAQ) or 0.5 Bark for 55 bands. Band centre is `f_c = 650·sinh(z/7)` — [fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).
  - Internal noise `E_IN = 10^(0.4·0.364·(f_c/kHz)^−0.8)` is added to the band powers to give "pitch patterns" — [earmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/earmodel.c); [fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).
  - Spreading uses a 27 dB/Bark lower slope and a level-dependent upper slope of `−24 − 230/f_c + 0.2L` dB/Bark. Contributions are combined with exponent 0.4 and normalised by the spread of an all-ones pattern — [fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).
- Problems with the PEAQ spec text:
  - GstPEAQ follows Kabal's interpretation, but notes that Kabal's eq. (24) is wrong (it gives A(l,E)) — [fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).
  - A 2006 auditory-list post says the BS.1387 spreading description is incomplete and its upward-spreading pseudocode has an error (search-result snippet) — [auditory.org 2006](https://auditory.org/mhonarc/2006/msg00292.html).
  - Kabal's report reconciles two independent C and Matlab implementations — [Kabal 2003 report](https://www.mmsp.ece.mcgill.ca/Documents/Reports/2002/KabalR2002v2.pdf) (table of contents per search snippet; the body could not be read here).

### Inferences
- *(derived)* PEAQ's ear weighting plus internal noise approximately reproduces Terhardt's threshold in quiet. A tone is at threshold when its weighted level equals the internal noise level, i.e. at `E_IN,dB − W_dB = 0.4·3.64·f^−0.8 + 0.6·3.64·f^−0.8 − 6.5e^(−0.6(f−3.3)²) + 10^−3·f^3.6 = 3.64·f^−0.8 − 6.5e^(…) + 10^−3·f^3.6`. That is Terhardt's formula with f^3.6 in place of f^4. A PEAQ-style excitation model therefore includes the threshold in quiet without a separate floor. This holds only approximately, because the internal noise is added in the power domain.
- *(inference)* When the filters' low sides broaden with level, the excitation pattern's upper side becomes shallower. This is the physiological basis for the "+0.2L" term (PEAQ) and the "(17 − 0.15X)" term (model 1). Model 1 additionally makes the slope just below the masker steeper at high level.
- *(inference)* For weighting a resonance detector, a full roex excitation model at 0.1–0.25 Cam (about 150–400 channels) would be affordable but adds little. A Bark-band model in the PEAQ style, about 60–115 bands with level-dependent slopes, captures the relevant asymmetry at a small fraction of the cost.

### Gaps
- **Unverified:** the roex(p) shape `W(g) = (1 + p·g)·e^(−p·g)`, with `g = |f − f_c|/f_c` and `p = 4·f_c/ERB`. Also unverified: the level rule `p_l(X) = p_l(51) − 0.38·(p_l(51)/p_l(51, 1 kHz))·(X − 51)` from Glasberg & Moore (1990), where X is the input level per ERB in dB and the coefficient is 0.35 in Moore–Glasberg–Baer 1997, with the upper slope independent of level. This is background knowledge: the part of Moore (2014) I could read does not reproduce these equations.
- I found no published real-time resonance processor that uses a roex excitation model.

## 3. Absolute threshold of hearing and mapping dBFS to dB SPL when playback level is unknown

### Takeaway
The standard formula is Terhardt's (1979): `ATH(f) = 3.64·f^−0.8 − 6.5·e^(−0.6(f−3.3)²) + 10^−3·f^4` dB SPL, with f in kHz. Codecs and PEAQ avoid the unknown playback level by fixing a convention:
- ISO 11172: a full-scale sine is 96 dB, so 0 dB SPL is 96 dB below full scale.
- PEAQ: the default is 92 dB SPL for a full-scale sine.

For a mixing tool, the defensible choice is a user-set monitoring level with a loud default *(inference)*.

### Cited Findings
- Terhardt's formula: `ATH(f) = 3.64·(f/kHz)^−0.8 − 6.5·exp(−0.6·(f/kHz − 3.3)²) + 10^−3·(f/kHz)^4` dB SPL — [Lincoln, ATH page (search-result snippet)](https://ccrma.stanford.edu/~jos/bosse/Implemented_Model_ATH.html). The same formula is quoted from Bosi & Goldberg, who cite E. Terhardt, "Calculating virtual pitch", Hearing Research 1:155–182 (1979) — [auditory.org 2014 post](https://auditory.org/mhonarc/2014/msg00216.html).
- The curve represents a young listener with acute hearing (search-result snippet of Spanias, Painter & Atti, *Audio Signal Processing and Coding*, §5.2) — [O'Reilly](https://oreilly.com/library/view/audio-signal-processing/9780471791478/ch005-sec002.html).
- toolame and LAME use a variant: `3.64·f^−0.8 − 6.8·e^(−0.6(f−3.4)²) + 6.0·e^(−0.15(f−8.7)²) + 0.6·10^−3·f^4`. Frequency is clamped to 0.01–18 kHz, and a user offset in dB raises or lowers the curve — [toolame ath.c](https://sources.debian.org/src/toolame/02l-3/ath.c).
- ISO 11172 convention: 0 dB in the threshold calculation is 96 dB below the energy of a sine of amplitude 32760, i.e. a full-scale sine is 96 dB — [toolame ath.c, citing ISO 11172](https://sources.debian.org/src/toolame/02l-3/ath.c). The energy conversion uses an offset of 41.837375 dB, which the comment itself says it cannot explain — [ath.c](https://sources.debian.org/src/toolame/02l-3/ath.c). US 5,040,217 likewise subtracts 96 dB for a ±32000 reference level — [US5040217A](https://patents.google.com/patent/US5040217A/en).
- PEAQ: the playback level defaults to 92 dB SPL, with an allowed range of 0–130 dB — [GstPEAQ earmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/earmodel.c).
- The model 1 implementation lowers the threshold in quiet by 12 dB at ≥ 96 kbit/s, which is more conservative — [toolame psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c).
- A masking-based gain system can avoid absolute calibration by relying on ratios. US 8,509,450 assumes that the ratio of echo to noise energy at the microphone approximates the ratio at the ear — [US8509450B2](https://patents.google.com/patent/US8509450B2/en).

### Inferences
- *(derived)* Terhardt's ATH at selected frequencies:

  | Frequency | ATH (dB SPL) |
  |---|---|
  | 20 Hz | 83.2 |
  | 50 Hz | 40.0 |
  | 100 Hz | 23.0 |
  | 1 kHz | 3.4 |
  | 3.3 kHz | −5.0 |
  | 12 kHz | 21.2 |
  | 14 kHz | 38.9 |
  | 16 kHz | 65.9 |
  | 17 kHz | 83.9 |
  | 18 kHz | 105.3 |
  | 20 kHz | 160 |

  The f^4 term makes the ATH reach 96 dB SPL at about 17.6 kHz, and 92 dB at about 17.4 kHz. Under either convention, content above about 17.5–18 kHz is modelled as inaudible even at full scale. This is a property of the model, not a hearing fact.
- *(inference)* Normalising the STFT to SPL:
  1. Use the one-sided power `P[k] = 2·|X[k]|² / (N·Σw²)`. For a Hann window (Σw² = 3N/8), a bin-centred sine of amplitude A then sums to A²/2 over its 3-bin main lobe. This is the same √(8/3) power normalisation used in model 1 and PEAQ.
  2. Convert with `L[k] = 10·log10(2·P[k]) + C_cal`, where C_cal is the assumed SPL of a full-scale sine: 96 dB under the ISO convention, 92 dB as the PEAQ default.

  Model 1's `POWERNORM` of 10·log10(2^30) ≈ 90.31 dB is a scaling of this kind: it converts power on a ±1 sample scale to 16-bit integer units *(derived)*.
- *(inference)* If the playback level is overestimated, the ATH sits lower relative to the signal, more peaks count as audible, and the processor cuts more; it behaves more like the plain detector. If the level is underestimated, quiet resonances can be wrongly treated as inaudible and left alone. For a resonance suppressor the second error is worse, so a loud default is safer, e.g. 0 dBFS sine = 96 dB SPL, or a "monitor level" parameter defaulting to 92–100 dB.
- *(derived)* The calibration also moves the level-dependent spreading. A 10 dB calibration error changes PEAQ's upper slope by 2 dB/Bark and model 1's by 1.5 dB/Bark.
- *(inference)* The ATH is a threshold for pure tones. Two ways to use it against band energies, both used in model 1 code: take the ATH at the band centre, or the minimum over the band (as for the subband minima). In practice the ATH matters mainly at the spectral extremes (below about 60 Hz and above about 12 kHz) and in quiet passages such as fades and reverb tails.
- *(inference)* An alternative needs no calibration: drop the ATH and keep only masking between components, which depends only on relative levels if fixed slopes are used. This gives up audibility checks in quiet passages.

### Gaps
- Studio calibration conventions could not be verified in this session and are not cited here. Examples are cinema reference levels of the form "−20 dBFS pink noise = 85 dB(C)" and K-system levels.
- I did not retrieve ISO 389-7 threshold tables, or the reason for toolame's 41.837375 offset.
- I could not confirm Painter & Spanias' commonly cited normalisation constant PN = 90.302 dB, because the PDF was unreadable.

## 4. Leave-self-out masking threshold for a peak, and additivity of masking (power law, Lutfi)

### Takeaway
Masking from several maskers adds up to more than intensity summation would predict ("excess masking"). The excess was 10–17 dB in Lutfi 1983 and 3–5 dB once combination products were controlled. Summing the transformed maskers with a power-law exponent α models this; PEAQ uses α = 0.4, while MPEG uses plain intensity addition (α = 1).

A leave-self-out threshold for each peak costs little. Spread the whole masker pattern once per frame in the α-domain, then for each peak subtract only its own resonant contribution, at a cost of O(1) to O(reach) per peak *(inference)*.

### Cited Findings
- Lutfi (1983), JASA 73(1):262–267: a 2 kHz tone was masked by single maskers and by pairs. The pairs produced 10–17 dB more masking than the simple sum of the individual maskings predicts, and this extra masking did not depend on masker level. It was explained by summing the maskers' effects after independent compressive transformations, i.e. a power-law model (abstract via search-result snippet) — [Lutfi 1983 (Scilit)](https://scilit.com/publications/4bd9d1914fac798830798848b3f6630b).
- "Additivity of simultaneous masking, revisited" (1985) argued that combination-product detection inflated the excess. With stimuli chosen to minimise that cue, excess masking was only 3–5 dB (search-result snippet) — [Scilit](https://scilit.com/publications/6d210eebb1a535e55ba4ed02ea62d7f3).
- Humes & Jesteadt (1989), "Models of the additivity of masking", JASA 85(3):1285–94, PMID 2651498, doi:10.1121/1.397459: a review of three additivity models, including a "high-compression model", with further assumptions about how two maskers interact before their effects add — [PubMed search listing](https://pubmed.ncbi.nlm.nih.gov/?term=Humes+Jesteadt+models+of+the+additivity+of+masking). A search summary attributes to this review the finding that most additivity data are well described by the modified power-law model, whatever the maskers — [Scilit record (search-result snippet)](https://scilit.com/publications/15dcaa9ce0332db7ab996b613a39547e).
- Additivity of nonsimultaneous masking was best fitted with a compressive exponent below one, 0.5–0.7 (search-result snippet) — [U. Minnesota, "Modeling the additivity of nonsimultaneous masking"](https://experts.umn.edu/en/publications/modeling-the-additivity-of-nonsimultaneous-masking/).
- Rodriguez, Lee & Lutfi (2021) restate the general point: two equally effective maskers combine to more than their simple sum, yet the result is described by a power-law transformation that keeps additivity — [JASA 149:82, PMC7787694](https://pmc.ncbi.nlm.nih.gov/articles/PMC7787694).
- PEAQ's frequency spreading combines contributions non-linearly: band energies and slope factors are raised to 0.4, summed, raised to 1/0.4, and divided by the spread of a flat pattern computed the same way — [GstPEAQ fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).
- MPEG model 1 sums individual thresholds and the threshold in quiet as powers — [toolame psycho_1.c](https://sources.debian.org/src/toolame/02l-3/psycho_1.c). Model 2 convolves partition energies linearly and normalises by rnorm — [psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c).

### Inferences
- *(derived)* With α-power summation, two equal thresholds T combine to `T_tot = 2^(1/α)·T`, which is +3.01/α dB:

  | α | Combined rise | Excess over intensity sum |
  |---|---|---|
  | 1 | +3 dB | 0 dB |
  | 0.4 | +7.5 dB | 4.5 dB |
  | 0.33 | +9.1 dB | 6.1 dB |
  | 0.2 | +15 dB | 12 dB |

  PEAQ's α = 0.4 therefore implies about 4.5 dB of excess masking, inside the 3–5 dB range of the "revisited" study. α = 1 gives the lowest threshold, i.e. the most cutting, and is the conservative choice for a tool that must not miss audible resonances.
- *(inference)* Including a peak's own energy (self-masking) makes the question meaningless. In model 1 a tonal masker's own threshold sits only 6–13 dB below it, so including the peak would always rate an isolated peak as only 6–13 dB "above threshold", whatever the background. The threshold that decides whether a peak is audible must exclude the peak, while it still counts as a masker for other components.
- *(inference)* A resonance should not be removed as a whole bin. It sits on a background: the spectral envelope, or noise under the peak, which also masks. Split the energy into a background part `I_env` (the detector's smoothed envelope, or the level the peak would have without the resonance) and a resonant excess `R = max(I − I_env, 0)` summed over the peak's main-lobe bins. Only R is left out of the masker pattern.
- *(inference)* This matches PEAQ's noise-to-mask ratio. Treat the resonant excess as the "noise" and the de-resonated signal as the reference that masks it. If R stays below the mask of the de-resonated signal, a listener cannot tell the two versions apart, so the resonance is inaudible as such. It is also Tsoukalas' "audible noise" idea (section 6) applied to resonances.

#### Per-frame recipe (inference: assembled from the cited components above)
**Pre-computed tables**
- A Bark grid with ΔZ = 0.25–0.5 on `z = 7·asinh(f/650)`, up to f_max = min(fs/2, about 18–20 kHz).
- Weights mapping STFT bins to bands, using fractional weights at band edges as PEAQ does.
- ATH_b in dB SPL from Terhardt's formula, or PEAQ's ear weighting plus internal noise.
- Lower slope factor 10^(−2.7·ΔZ).
- Time constants `τ_b = 8 ms + (100 Hz/f_b)·22 ms`.

**Per frame**
1. **Calibrate.** Compute `I[k] = 2·P[k]·10^(C_cal/10)` with P[k] normalised as in section 3, so a full-scale sine reads C_cal dB SPL.
2. **Split.** For each detected peak p, with main-lobe bins K_p (±1–2 bins for Hann): `R_p = Σ_{k∈K_p} max(I[k] − I_env[k], 0)`.
3. **Band energies.** `E_b = Σ_k w_bk·I[k]`, which includes all resonances.
4. **Forward masking on the masker pattern** (PEAQ form). `Ē_b[n] = max(E_b[n], a_b·Ē_b[n−1] + (1 − a_b)·E_b[n])`, with `a_b = exp(−H/(fs·τ_b))`, where H is the hop in samples.
5. **Masker tonality and offset.**
   - Tonality: `t_b ∈ [0,1]` from the band SFM, model 2 unpredictability, or the share of band energy inside detected peaks.
   - Offset: `O_b = t_b·max(15.5 + z_b, 24.5) + (1 − t_b)·5.5` dB (model 2). A cheaper option is PEAQ's `m_b` (3 dB up to 12 Bark, then 0.25·z).
6. **Spread in the α-domain.**
   - Spreading in dB: `S_dB(b←j) = −27·(z_j − z_b)` for b < j; `(−24 − 230/f_j + 0.2·L_j)·(z_b − z_j)` for b > j; 0 dB at b = j. Here `L_j = 10·log10 Ē_j`.
   - Sum: `A_b = Σ_j (Ē_j·S(b←j))^α`.
   - Mask: `M_b = A_b^(1/α) / Nrm_b`, where Nrm_b is the same operation applied to an all-ones pattern.
   - Threshold: `T_b = max(ATH_b, M_b·10^(−O_b/10))`, or the α-sum with ATH_b.
7. **Leave self out.** `A_b^(−p) = max(A_b − (R_p·S(b←b_p))^α, ε)`. This only needs evaluating at the peak's own band b_p, or over the peak's spreading reach if wanted. Then `T^(−p) = max(ATH_{b_p}, (A_{b_p}^(−p))^(1/α)/Nrm_{b_p}·10^(−O_{b_p}/10))`.

   For a stationary resonance Ē ≈ E, so subtracting R_p is enough. With strong forward smoothing, also track a smoothed R̄_p with the same recursion and subtract that.
8. **Audible excess.** `AE_p = 10·log10(R_p / T^(−p))` dB. The peak is audible as a resonance only if AE_p > 0.
9. **Cut.** `cut_p = clamp(AE_p − margin, 0, min(detector_cut_p, MaxCut))`, then apply the usual attack and release. Expose α (0.4–1) and the margin as tuning constants.

### Gaps
- I did not retrieve Lutfi's fitted exponent. My unverified recollection is an intensity exponent of about 0.33.
- I did not retrieve the exact form of Humes & Jesteadt's modified power-law model. My unverified recollection is that intensities are transformed relative to the threshold in quiet, as `(I^α − I_q^α)`.
- I found no published resonance suppressor or dynamic EQ that computes a leave-self-out threshold. The recipe above is a design proposal built from cited parts.
- No tone-on-tone masking offsets were found in accessible sources.

## 5. Computational cost, grid choices for 44.1–192 kHz, and forward (temporal) masking

### Takeaway
On a 0.25–0.5 Bark grid capped at about 20 kHz (about 58–115 bands), the cost of masking does not depend on sample rate and is small next to the FFT. A direct O(B²) spread costs about 13k multiply-adds per frame *(derived)*. Forward masking can be modelled cheaply with PEAQ's per-band first-order smoothing, `τ = 8 ms + (100 Hz/f)·22 ms`, combined with max(smoothed, current).

### Cited Findings
- Grids used in practice:
  - PEAQ: 109 bands at 0.25 Bark (basic version) or 55 bands at 0.5 Bark, over 80 Hz–18 kHz, with 2048-point frames at 48 kHz and 50% overlap — [GstPEAQ fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).
  - Model 2: partitions of about ⅓ Bark from a 1024-point FFT (63/64 partitions in toolame) — [psycho_2.c](https://sources.debian.org/src/toolame/02l-3/psycho_2.c); [psycho_4.c](https://sources.debian.org/src/toolame/02l-3/psycho_4.c).
  - Cambridge models: 0.25–0.33 Cam spacing, and about 120 composite bins after merging FFT bins above 1 kHz — [Moore 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4227665).
- In GstPEAQ, spreading to lower bands is a single O(N) backward recursion, `E[i−1] = a_L^0.4·E[i] + E^0.4[i−1]`. Spreading to higher bands is an O(N²) double loop, because the upper slope depends on each masker band's level — [fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c).
- PEAQ's time-domain spreading — [GstPEAQ earmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/earmodel.c); [fftearmodel.c](https://raw.githubusercontent.com/HSU-ANT/gstpeaq/master/src/fftearmodel.c):
  - Time constant: `τ = τ_min + (100 Hz/f_c)·(τ_100 − τ_min)`, with τ_min = 0.008 s and τ_100 = 0.030 s.
  - Coefficient: `a = exp(−StepSize/(48000·τ))`.
  - Smoothing: `E_f[n] = a·E_f[n−1] + (1 − a)·E[n]`.
  - The excitation used is the maximum of E_f and E.
- Temporal masking happens both before a sound (pre-masking, a few ms) and after it (post-masking, tens to hundreds of ms) (search-result snippet) — [Wikipedia, Auditory masking / temporal masking](https://www.wikipedia.org/wiki/Temporal_masking).
- Codecs limit how fast the threshold can rise between blocks (at most 2× the previous block in US 5,040,217) to control pre-echo — [US5040217A](https://patents.google.com/patent/US5040217A/en).
- Temporal masking also shapes filter design in a masking-aware EQ. Gullfoss's developer is reported as saying that linear-phase pre-ringing is much more audible than post-ringing because of temporal masking (search-result snippets of reviews) — [Sound On Sound](https://www.soundonsound.com/reviews/soundtheory-gullfoss-v110); [KVR forum](https://www.kvraudio.com/forum/viewtopic.php?p=7343107).

### Inferences
- *(derived)* On PEAQ's Bark formula, 20 Hz–20 kHz spans about 28.6 Bark: about 115 bands at 0.25 Bark and about 58 at 0.5 Bark. Per frame:
  - A direct O(B²) spread costs about 13k multiply-adds; computing only the upper triangle halves that.
  - Leave-self-out costs O(peaks × reach), e.g. 30 × 40 = 1.2k operations.
  - About B `pow()` calls are needed for the level-dependent slopes and the α powers.

  At a 512-sample hop and 48 kHz (94 frames/s) this is about 1–2 M operations per second per channel, negligible next to the FFTs.
- *(inference)* At 96–192 kHz the band count stays the same if the grid is capped at about 18–20 kHz, which the ATH justifies (section 3). Only the bin-to-band mapping, O(N), grows with fs. Bins above about 20 kHz can be marked inaudible for the masking weight, but the detector may still treat them for other reasons, such as protecting later non-linear stages.
- *(derived)* At low frequency, 1 Bark on PEAQ's scale is about 93 Hz, so 0.25 Bark is about 23 Hz. That equals the bin spacing of a 2048-point FFT at 48 kHz (23.4 Hz). Below about 300 Hz, a 0.25 Bark grid needs a longer analysis window; this ties in with multi-resolution analysis of the bass. Otherwise use 0.5 Bark there.
- *(inference)* An O(B) approximation for the upper spread: quantise each masker's upper slope into K classes, e.g. 4 classes of 2 dB/Bark each, and run K recursions. This costs O(K·B). At B ≈ 100 the exact O(B²) is already cheap, so this matters only for a very fine grid or per-bin spreading.
- *(derived)* PEAQ smoothing coefficients for different hops:

  | Hop | τ = 30 ms (100 Hz) | τ ≈ 10.2 ms (1 kHz) |
  |---|---|---|
  | 1024 samples at 48 kHz (21.3 ms) | 0.49 | 0.12 |
  | 256 samples at 48 kHz (5.3 ms) | 0.84 | 0.59 |

  PEAQ's 8–30 ms constants model the smearing of excitation, not the full 100–200 ms tail of forward masking. They are a deliberately short, conservative credit for forward masking: they underestimate masking, so the processor cuts somewhat more.
- *(inference)* For drum rings, a forward-masking-aware threshold credits the first tens of ms after the hit as masked. The cut then starts as the forward masking decays, which fits event-linked persistence of the reduction.
- *(inference)* Pre-masking (backward masking, a few ms) can only be exploited with lookahead. In a zero- or low-latency mode it should be ignored.
- *(inference)* The threshold changes more slowly than the spectrum. In an Eco mode it could be computed every other frame and interpolated, at little perceptual risk. This has not been validated.

### Gaps
- **Unverified:** the forward-masking equation of Jesteadt, Bacon & Lehman (1982), commonly given as `M = a·(b − log10 Δt)·(L_m − c)`. The PubMed pages were behind a cookie wall and the last search timed out.
- I did not retrieve how simultaneous and forward masking combine; only nonsimultaneous additivity exponents (0.5–0.7) were found.

## 6. Use of masking models in resonance suppressors, dynamic EQs and noise reduction (Tsoukalas, Virag, others)

### Takeaway
Weighting by masking is well established in single-channel noise reduction:
- **Tsoukalas et al. (1997)** suppress only the "audible noise spectrum" defined by a masking threshold. With accurately known parameters they report intelligibility gains of up to 40%.
- **Virag (1999)** adapts spectral subtraction to the masking threshold, to balance noise reduction, speech distortion and musical residual noise.

In dynamic gain control, a patent bounds per-band gain between "audio just audible" and "noise just masked". For commercial resonance suppressors I found no public technical documentation of a masking model; Gullfoss only claims a perception model, through reviews.

### Cited Findings
- Tsoukalas, Mourjopoulos & Kokkinakis, "Speech enhancement based on audible noise suppression", IEEE Trans. Speech Audio Processing 5(6):497–514, 1997, doi:10.1109/89.641296. Sources: [typeset.io record](https://typeset.io/pdf/speech-enhancement-based-on-audible-noise-suppression-4cmz54isc2.pdf); [index record](https://acnpsearch.tweb-dev.unibo.it/singlejournalindex/10829925) (abstract via search-result snippets).
  - The method defines an "audible noise spectrum" from an estimate of the auditory masking threshold of the clean signal.
  - It suppresses that spectrum by optimal non-linear filtering of the short-time spectral amplitude.
  - With accurately known parameters, intelligibility gains reach up to 40%.
- Related work by the same group — [AES e-library](https://aes.org/publications/elibrary-page/?id=7870); [ISCA archive](https://www.isca-archive.org/eurospeech_1993/tsoukalas93_eurospeech.html):
  - "Perceptual filters for audio signal enhancement" (AES, 1997)
  - A 1993 Eurospeech neural-network enhancer that uses masking properties
- Virag, "Single channel speech enhancement based on masking properties of the human auditory system", IEEE Trans. Speech Audio Processing 7(2):126–137, 1999, doi:10.1109/89.748118. Sources: [dblp](https://dblp.org/rec/journals/taslp/Virag99); [EPFL Infoscience record](https://infoscience.epfl.ch/record/86677) (abstract metadata via search-result snippet).
  - It targets very low SNR (< 10 dB) and adds an auditory model to subtractive enhancement.
  - It frames the problem as a trade-off between noise reduction, speech distortion and musical residual noise.
  - It was evaluated with subjective listening tests and objective measures.
- Follow-up descriptions — [Saha & Shimamura, Interspeech 2011](https://www.isca-archive.org/interspeech_2011/saha11_interspeech.pdf); [Nsabimana, Subbaraman & Zölzer, Adv. Radio Sci. 8:95, 2010](https://ars.copernicus.org/articles/8/95/2010/ars-8-95-2010.pdf) (via search-result snippets):
  - Later work describes Virag's rationale as computing a masking threshold and using it in the enhancement rule.
  - A Hamburg group reused Virag's masking-curve approach in deriving a gain function.
- US 8,509,450 B2, "Dynamic audibility enhancement" (X. Sun, Cambridge Silicon Radio, priority 2010-08-23) — [Google Patents](https://patents.google.com/patent/US8509450B2/en):
  - Masking thresholds of the playback signal and of ambient noise are computed with Johnston offsets: 14.5 + cb interpolated with 5.5 dB, and 5.5 dB for noise.
  - Per frequency, `G_max = max(1, P_k/T_Y,k)` (noise just masked by the audio) and `G_min = max(1, T_N,k/|Y_k|²)` (audio just audible over the noise) are combined as `G = α_G·G_max + (1 − α_G)·G_min`.
  - The rationale: the audio need not be raised above the noise, and total masking of the environment is not always wanted (e.g. sirens).
- Gullfoss (Soundtheory) — [Sound On Sound review](https://www.soundonsound.com/reviews/soundtheory-gullfoss-v110); [KVR forum](https://www.kvraudio.com/forum/viewtopic.php?p=7343107); [Mix](https://www.mixonline.com/?p=130250) (claims as summarised by search snippets; which source made each claim was not checked):
  - Reviewers and the developer describe an EQ driven by a computational model of auditory perception that addresses frequency masking.
  - It derives its EQ by finding masking among audible elements and correcting it.
  - The model is said to be built from first principles with few free parameters.
  - It works by changing the perceived sound in the model and working backwards to the filter.
  - Version 1.10 introduced a more precise auditory model.

### Inferences
- *(inference)* Tsoukalas' "audible noise" maps directly onto a resonance suppressor: the resonant excess plays the role of the noise, and only the part above the masking threshold of the rest of the signal is suppressed. This is the leave-self-out test of section 4.
- *(inference)* Virag's key move is to adapt the depth of suppression to the local masking threshold: more masking means less suppression, which reduces artefacts. The equivalent here is to scale the cut by audible excess instead of raw excess. This should also cut down unnecessary gain movement, the resonance-suppressor version of musical noise, but that is not tested.
- *(inference)* The patent's bounded-gain design suggests a robust control law. Bound the cut between 0 (no audible excess) and the detector's raw target, and interpolate with a user "Masking awareness" amount (0 = current behaviour, 1 = cut only audible excess). Users then get a continuous blend instead of a hard switch.

### Gaps
- I found no public technical documentation that soothe2 or similar dynamic resonance suppressors use a masking model.
- Virag's exact parameter-adaptation rules were not retrieved. My unverified recollection is that the over-subtraction factor α is mapped into about [1, 6] and the spectral floor β into about [0, 0.02], according to the masking threshold. Quantitative musical-noise results were not available either: only the IEEE abstract metadata was reachable.
- Masking-reduction work on multitrack mixing (e.g. arXiv 1803.09960, "Automatic minimisation of masking in multitrack audio using subgroups") appeared in searches but was not examined. Whether it uses MPEG-style thresholds is unverified.

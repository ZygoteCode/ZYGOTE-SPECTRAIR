# Zero-latency dynamic EQ (TPT filter bank driven by a parallel STFT analysis) and BS.1770 loudness, true-peak and lookahead true-peak limiting

Research date 2026-12-21. Method notes: the ITU, EBU, Cytomic, Zavalishin and Wishnick PDFs were fetched and converted to text locally (pdftotext); all quotes and numbers come from that text. Lines marked "own calculation" are the researcher's numerical checks (local Python on the cited formulas, no third-party code). They are inferences, not sources. No software was downloaded or run.

## 1. TPT state-variable filters for modulated bell and shelf bands: formulas, behaviour under fast modulation, coefficient smoothing, cost per sample

### Takeaway
The trapezoidal (TPT / "zero-delay feedback") state-variable filter is the right building block for a zero-latency dynamic bell/shelf bank:
- Bell and shelf responses are simple output mixes of its HP/BP/LP outputs.
- It costs about 4 multiplies and 6 adds per band per sample.
- It is provably time-varying stable for any positive cutoff and damping (Wishnick 2014).
- Cutoff modulation cannot break its stability (Zavalishin).

The one caveat that matters for a dynamic EQ: stepped gain or Q changes of an SVF peaking filter were rated clearly worse than stabilized TDF-II in a listening test. The dynamic gain must therefore be smoothed per sample. The audibility criterion is sideband energy.

### Cited Findings

**Sources and their status**
- Andrew Simper (Cytomic), "SvfLinearTrapOptimised2". © 2013; last updated 23 Nov 2013; typo corrected 3 Aug 2016; allpass added 20 Nov 2016. The prose and the nodal equations are extractable, but the code listings use Mathematica fonts and are not recoverable as text — [Cytomic PDF](https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf)
- Vadim Zavalishin, "The Art of VA Filter Design", rev. 2.1.2 (February 14, 2020). The copyright note allows free copying of the complete, unmodified book. The Native Instruments URLs for 2.1.0 and 2.1.2 returned HTTP 404 on 2026-12-21, so a mirror was used — [Zavalishin 2.1.2 mirror](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf)
- Aaron Wishnick (iZotope), "Time-Varying Filters for Musical Applications", Proc. DAFx-14, Erlangen, 2014 — [Wishnick DAFx-14](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf)

**Analog SVF and its TPT discretization**
- Normalized analog SVF outputs (unit cutoff):
  - `H_HP(s) = s²/(s²+2Rs+1)`
  - `H_BP(s) = s/(s²+2Rs+1)`
  - `H_LP(s) = 1/(s²+2Rs+1)`
  - State-space form: `ẋ1 = u − 2R·x1 − x2`, `ẋ2 = x1`.
  - Source: [Wishnick DAFx-14, eqs. 2 and 10](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf)
- Prewarped integrator gain: `g = tan(π·T·fc)`, i.e. `g = tan(π·fc/fs)` (Wishnick eq. 6). Zavalishin writes this as `g = ωc·T/2`, with ωc the prewarped cutoff — [Wishnick](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf); [Zavalishin §4.4](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf)
- TDF-II trapezoidal integrator update: `x_n = g·ẋ_n + s_{n−1}`, `s_n = s_{n−1} + 2g·ẋ_n` (eq. 5). Wishnick notes that the bilinear transform equals trapezoidal integration, preserves stability, and maps the whole analog frequency axis onto the digital one — [Wishnick](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf)
- TPT SVF, solved for the highpass (Zavalishin eq. 4.14): `yHP = (x − (2R + g)·s1 − s2) / (1 + 2Rg + g²)`.
  - The denominator is always positive for `g > 0` and `R > −1`, because `1 + 2Rg + g² > (1 − g)² ≥ 0`. The filter therefore never becomes "instantaneously unstable".
  - Source: [Zavalishin §4.4](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf)
- Zavalishin's per-sample routines with operation counts (verbatim; s1 and s2 are the TDF-II integrator states) — [Zavalishin §4.4](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf):
  - Full multimode, 4 multiplies and 6 adds/subtracts:
    `HP := (x-g1*s1-s2)*d; // g1=2R+g, d=1/(1+2Rg+g^2)`
    `v1 := g*HP; BP := v1+s1; s1 := BP+v1;`
    `v2 := g*BP; LP := v2+s2; s2 := LP+v2;`
  - BP/LP only, 3 multiplies and 6 adds:
    `BP := (g*(x-s2)+s1)*d; v1 := BP-s1; s1 := BP+v1; v2 := g*BP; LP := v2+s2; s2 := LP+v2;`
  - BP only, 3 multiplies and 5 adds:
    `BP := (g*(x-s2)+s1)*d; BP2 := BP+BP; s1 := BP2-s1; v22 := g*BP2; s2 := s2+v22;`
- Simper's derivation of the same filter — [Cytomic PDF](https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf):
  - Each trapezoidal capacitor is a conductance plus an "equivalent current" source: `ic_{n+1} = gc·vc_{n+1} − iceq_n`, updated by `iceq_{n+1} = 2·gc·vc_{n+1} − iceq_n`.
  - Nodal equations: `0 = g(v0 − k·v1 − v2) − (gc·v1 − ic1eq)` and `0 = g·v1 − (gc·v2 − ic2eq)`, with gc set to 1.
  - Solutions: `v1 = (ic1eq + g·v0 − g·v2)/(1 + g·k)` and `v2 = ic2eq + g·v1`.
  - The paper notes that its bounded form computes v1 and v2 directly from v0, so these and the state and output updates can run in parallel. A sequential variant saves two operations but may be slower; it recommends profiling.

**Bell and shelf shapes from SVF outputs**
- Simper on the bell and shelves — [Cytomic PDF](https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf):
  - The bell is formed by adding the bandpass output to the input, with target `H(s) = (s² + (k·A)·s + 1)/(s² + (k/A)·s + 1)` and `k = 1/Q`. "From the denominator we can see the k term is divided by A."
  - m0, m1 and m2 are the scales of the input, the bandpass output and the lowpass output respectively.
  - The low shelf divides the cutoff by `Sqrt[A]`, and the high shelf multiplies it by `Sqrt[A]`, so that the half-gain frequency stays constant.
- RBJ cookbook (W3C Working Group Note, 08 June 2021, ed. R. Toy, adapted from R. Bristow-Johnson) — [W3C Audio EQ Cookbook](https://www.w3.org/TR/audio-eq-cookbook/):
  - `A = sqrt(10^(dBgain/20)) = 10^(dBgain/40)` for peaking and shelving filters.
  - Analog prototypes:
    - peakingEQ `H(s) = (s² + s·(A/Q) + 1)/(s² + s/(A·Q) + 1)`
    - lowShelf `H(s) = A·(s² + (√A/Q)·s + A)/(A·s² + (√A/Q)·s + 1)`
    - highShelf `H(s) = A·(A·s² + (√A/Q)·s + 1)/(s² + (√A/Q)·s + A)`
  - Digital peakingEQ: `b0 = 1 + α·A`, `b1 = −2cos ω0`, `b2 = 1 − α·A`, `a0 = 1 + α/A`, `a1 = −2cos ω0`, `a2 = 1 − α/A`, with `ω0 = 2π·f0/Fs` and `α = sin(ω0)/(2Q)`.
- Wishnick writes any target as `y[n] = cHP·ẋ1[n] + cBP·x1[n] + cLP·x2[n]` (eq. 12), after fixing 2R and a frequency scaling k of the cutoff (eq. 11).
  - His Table 1 uses the same peaking and shelf prototypes, with `A = 10^(G/40)`.
  - In Table 2, the shelf rows scale the cutoff by √A or 1/√A and use output weights (1, A/Q, A²) for the low shelf and (A², A/Q, 1) for the high shelf.
  - He also derives closed-form g, R, cHP, cBP and cLP that realize any biquad (eq. 16).
  - Source: [Wishnick §4](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf)
- Zavalishin's band-shelving forms — [Zavalishin §4.7 and §10.6](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf):
  - Naive band-shelving: `H = 1 + K·H_BP1(s) = 1 + 2RK·H_BP(s)`, with `GdB = 20·log10(K+1)`. Its bandwidth changes with the boost K (Fig. 4.20).
  - Naive 2-pole shelves `1 + K·H_LP` and `1 + K·H_HP` show a spurious dip or peak (Fig. 4.21).
  - "Properly built" band-shelving (eq. 10.19): `H(s) = (s² + 2R·M⁻¹·s + 1)/(s² + 2R·M·s + 1) = 1 + (M⁻² − 1)·H_BP1(s)`. The SVF damping is R·M, and the gain at the cutoff is `M⁻²`. The bandpass is simply mixed into the input.

**Behaviour under time variation**
- Zavalishin §2.16 — [Zavalishin](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf):
  - Cutoff modulation is equivalent to warping the time axis, provided all cutoff gains precede the integrators and share one value.
  - Under that condition, cutoff modulation cannot destroy the stability of the continuous-time system.
  - Footnote 29: after discretization this must be proven again, though a stability-preserving discretization should preserve it at least approximately.
  - Parameters outside feedback loops, such as the mix gain of a shelving filter, cannot destabilize the filter.
  - For parameters inside feedback loops there is no simple criterion, and modulation-induced instability does occur in practice.
- Zavalishin §3.11 — [Zavalishin](https://www.discodsp.net/VAFilterDesign_2.1.2.pdf):
  - A direct-form implementation of the same transfer function has an output gain roughly proportional to the cutoff, so cutoff jumps produce unsmoothed output jumps. In the TPT structure the integrator smooths them.
  - TPT explicitly emulates the analog structure's time-varying behaviour.
  - Direct forms also lose precision, and even 2nd-order direct forms can suffer noticeably.
- Wishnick on stability — [Wishnick §2 and §5](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf):
  - Direct-Form II, lattice and normalized ladder are not necessarily stable under coefficient changes; coupled form is.
  - The TDF-II trapezoidal SVF is time-varying BIBO stable by Laroche's Criterion 2 (change of basis). His Criterion 1 fails because the transition matrix has norm 1.
  - The result holds for any range `0 < gmin < g < gmax`, `0 < Rmin < R < Rmax`.
- Wishnick's DC-step test — [Wishnick §6.1](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf):
  - The SVF was the only per-sample-updatable structure with an ideal response.
  - For DC input, the state is `s_n = [0 k]ᵀ` regardless of the parameters, so parameter changes cause no switching transient.
  - DF-II shows a large transient and ripple.
- Wishnick's MUSHRA test (21 experienced listeners, single stepped parameter changes on a 100 Hz sine) — [Wishnick §6.2, Table 5](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf):
  - SVF beat stabilized TDF-II on the lowpass trials and was similar for peaking-frequency changes.
  - It was "significantly worse when the peaking filter resonance or gain are changed".
    - Trial 4, peaking 100 Hz, Q 6, gain −4→+4 dB: SVF 43, TDF2 95, TDF2RC 94.
    - Trial 5, peaking 120 Hz, Q 0.6→4: SVF 25, TDF2 64, TDF2RC 59.
  - Perceived quality correlated with sideband energy, not with transient-signal variance (Pearson r = 0.11).
  - The "high-quality reference" was a gain envelope smoothed with a 10 ms Hann kernel.
  - Interpolating SVF coefficients gives sensible intermediate shapes; interpolating TDF-II coefficients may not.
  - Rabenstein–Czarnach stabilization needs several more trigonometric evaluations.
- Simper: when cutoff, Q and output mix are interpolated, the filter "will remain stable and smooth even with audio rate modulation". Aliasing results only if the modulation sidebands exceed Nyquist — [Cytomic PDF](https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf)
- Caveats seen only in search snippets, not read in full:
  - A KVR forum thread argues that Wishnick's result does not make every SVF variant stable under modulation, and notes that it rests on Laroche (2007) — [KVR thread](https://kvraudio.com/forum/viewtopic.php?p=8873937)
  - A DAFx-26 paper (McClellan, "Stability Analysis of Time-Varying Virtual Analog Filters") proposes a continuous-time route to stability proofs for trapezoidal-discretized VA filters — [DAFx26 paper 28](https://www.dafx.de/paper-archive/2026/papers/DAFx26_paper_28.pdf)

### Inferences

**Simper's optimised form equals Zavalishin's BP/LP routine (own derivation, checked algebraically)**
- Set `k = 2R`, `a1 = 1/(1 + g·(g + k))`, `a2 = g·a1`, `a3 = g·a2`, and identify `ic1eq ≡ s1`, `ic2eq ≡ s2`, `v1 ≡ BP`, `v2 ≡ LP`. Per sample:
  `v3 = v0 − ic2eq; v1 = a1·ic1eq + a2·v3; v2 = ic2eq + a2·ic1eq + a3·v3; ic1eq = 2·v1 − ic1eq; ic2eq = 2·v2 − ic2eq; y = m0·v0 + m1·v1 + m2·v2`
- This is the same as Zavalishin's `BP = (g(x − s2) + s1)·d`, `LP = g·BP + s2`, `s1 ← 2BP − s1`, `s2 ← 2LP − s2`.
- This is the form commonly attributed to Simper. The exact listing could not be extracted from the Cytomic PDF.

**Per-band coefficient formulas for SPECTRAIR (own derivation)**
- Method: match the RBJ prototypes to the SVF using Zavalishin's identity `x = HP + k·BP + LP`, so the output is `y = m0·x + m1·BP + m2·LP`. Signs and weights agree with Wishnick's Table 2 output weights and with Simper's prose (bell k divided by A; shelf cutoff divided or multiplied by √A).
- Bell (peaking): `A = 10^(G_dB/40)`, `g = tan(π·fc/fs)`, `k = 1/(Q·A)`, `m0 = 1`, `m1 = k·(A² − 1)`, `m2 = 0`. This is Zavalishin's eq. 10.19 with `M = 1/A`. The centre gain is `A² = 10^(G_dB/20)`. Only BP is needed, so Zavalishin's BP-only routine applies.
- Low shelf: `g = tan(π·fc/fs)/√A`, `k = 1/Q`, `m0 = 1`, `m1 = k·(A − 1)`, `m2 = A² − 1`.
- High shelf: `g = tan(π·fc/fs)·√A`, `k = 1/Q`, `m0 = A²`, `m1 = k·(1 − A)·A`, `m2 = 1 − A²`.

**Boost/cut symmetry (derivation)**
- For the RBJ bell, replacing A with 1/A swaps numerator and denominator, so `H_{−G}(s) = 1/H_{+G}(s)`. Cuts and boosts are exact mirror images in dB, and depth maps linearly to dB.
- The bell's damping `k = 1/(Q·A)` lies inside the feedback loop, so a dynamic gain moves both the in-loop damping and the out-of-loop mix m1. Wishnick's proof covers arbitrary positive variation of g and R, so stability holds. Audibility does not follow from that; the listening test above shows stepped gain changes are audible.

**Smoothing strategy (inference)**
- Generate per-sample band-gain trajectories in dB, never steps. Examples: one-pole smoothing, or linear-in-dB ramps across each STFT hop with an additional one-pole.
- A practical target is ≥ 2–10 ms effective smoothing. Wishnick's artifact-free reference used a 10 ms Hann-smoothed gain envelope, and audibility tracks sideband energy.
- Smooth cutoff in log-frequency and Q in log-Q, then recompute g, k and m per sample or per small sub-block.
- When interpolating per sub-block, interpolate the SVF-domain quantities (g, k, m1). Wishnick reports that interpolated SVF coefficients give sensible intermediate shapes.

**Alternative topology for the dynamic gain (inference)**
- Keep the damping fixed at a design Q and modulate only the mix: `y = x + c·BP_norm` with `c ∈ (−1, 0]`.
- Benefit: the recursive part becomes time-invariant (only an out-of-loop gain varies), which by Zavalishin's argument cannot destabilize the filter and creates no coefficient/state mismatch.
- Cost: the bandwidth varies with depth (Zavalishin Fig. 4.20), and `c = −1` is a full notch.
- It is worth A/B testing against the constant-Q (RBJ) bell for resonance suppression.

**Cost per sample (inference from Zavalishin's operation counts)**
- A bell band is about 3 multiplies + 5 adds (BP-only routine) plus 1 multiply + 1 add for `y = x + m1·BP`: about 4 multiplies and 6 adds per band per channel per sample.
- 16 bands × 2 channels at 96 kHz is about 12 M multiplies/s, negligible next to an STFT.
- The real cost is the coefficient update: one `tan`, one division `d = 1/(1 + k·g + g²)` and a few multiplies per band. Options:
  - Update every 8–32 samples and interpolate linearly.
  - Use a polynomial or rational `tan` approximation with per-sample updates.
  - With stereo link, compute coefficients once for both channels.
- In a cascade, band n+1 needs band n's output for the same sample, so SIMD across bands of one channel is not possible. Vectorize across channels or instances instead.
- A parallel "x + Σ c_i·BP_i" structure would vectorize across bands (AVX2: 4 doubles or 8 floats), but it is not equivalent to a cascade of bells. Overlapping cuts sum linearly rather than multiplying.

**Precision (inference)**
- Zavalishin's direct-form precision warning is most relevant for low-frequency bands at high sample rates (e.g. 30 Hz at 192 kHz, `g ≈ 4.9e-4`). The SVF structure should be preferred there, and states should be kept in double precision.

### Gaps
- Simper's exact code listing, including his m0/m1/m2 tables, could not be extracted (the PDF text layer uses Mathematica symbol fonts). The formulas above are derived and cross-checked against Zavalishin, Wishnick and RBJ, not quoted from Simper.
- Other Cytomic technical papers were not retrieved. The researcher recalls one on "dynamic smoothing" of control signals with a self-modulating filter; it is unverified here and worth checking for parameter smoothing.
- No source found that measures SVF-bell artifacts under smoothed, as opposed to stepped, audio-rate gain modulation. Wishnick tested single discontinuous changes only.
- Zavalishin §7.12 (time-varying case, state-space equivalence) was located but not studied in detail.

## 2. Allocating a limited number (8–16) of dynamic bands to resonances detected by a parallel STFT: matching and continuity, Q from the reduction curve, minimum phase, and commercial zero-latency tools

### Takeaway
No public source describes exactly how commercial zero-latency resonance suppressors map their analysis onto filters. Their official descriptions do confirm the trade-offs:
- oeksound soothe3's low-latency mode runs at 0 samples at 44.1/48 kHz, is forced to minimum-phase "normal" quality, and loses lookahead.
- Waves calls Curves Equator Live a "real-time, zero-latency variant".

A workable design combines three proven pieces:
- Sinusoidal-track style frame-to-frame matching (nearest frequency, maximum deviation, conflict resolution, hysteresis, ramped birth and death).
- Q estimated from the half-depth bandwidth of each reduction peak, which is exactly the RBJ definition of bell bandwidth.
- Greedy subtraction in the dB domain, so overlapping bands do not double-count.

### Cited Findings
- **Track continuation rules** (J.O. Smith III, *Spectral Audio Signal Processing*, "Peak Matching (Step 5)") — [CCRMA SASP](https://ccrma.stanford.edu/~jos/sasp/Peak_Matching_Step_5.html):
  - Each track takes the peak closest in frequency to its current value.
  - The frequency change must stay below a maximum, which may depend on frequency.
  - In a conflict the peak goes to the closer track. The loser looks for another match; a displaced track is reassigned recursively.
  - An unmatched track is matched to itself with zero magnitude and ramps to zero over one frame hop.
  - Unused peaks start new tracks at zero magnitude and ramp up over one hop.
  - Hysteresis in turning tracks on and off prevents "burbling".
- **Bandwidth to Q** — [W3C Audio EQ Cookbook](https://www.w3.org/TR/audio-eq-cookbook/):
  - For peakingEQ, BW is the bandwidth in octaves between the midpoint-gain (dBgain/2) frequencies. For BPF and notch it is between the −3 dB frequencies. Shelves use the slope S instead of BW.
  - Analog relation: `1/Q = 2·sinh((ln 2/2)·BW)`.
  - Bilinear-transform relation: `1/Q = 2·sinh((ln 2/2)·BW·ω0/sin ω0)`.
  - For peakingEQ, `A·Q` (not Q) is "the classic EE Q".
- **Minimum phase and latency in commercial tools**:
  - soothe3: the dynamic filter curves are minimum phase by default regardless of quality setting, and enabling linear phase increases latency — [oeksound soothe3 manual](https://oeksound.com/manuals/soothe3)
  - Wishnick: the bilinear transform preserves stability — [Wishnick DAFx-14](https://www.dafx14.fau.de/papers/dafx14_aaron_wishnick_time_varying_filters_for_.pdf)
- **oeksound soothe3, official manual** — [oeksound soothe3 manual](https://oeksound.com/manuals/soothe3):
  - Low latency mode is intended e.g. for tracking.
  - It "forces the quality mode to normal with minimum phase processing", and its trade-off is "the loss of lookahead in processing".
  - Added latency in that mode (44.1 / 48 / 88.2 / 96 / 174.4 [sic] / 192 kHz): 0 / 0 / 96 / 96 / 192 / 192 samples, about 1 ms at high rates.
  - Regular modes: 2304 / 2304 / 4704 / 4704 / 9408 / 9408 samples.
  - Instances with low latency mode engaged also render offline in that mode.
  - Detection: it adaptively detects resonant peaks. Soft mode uses an adaptive threshold based on relative prominence, so it is level-independent; hard mode reacts to absolute levels of harmonics.
  - "Higher detail results in deeper and narrower cuts."
  - Attack and release values are displayed as constants but are frequency-dependent.
  - Tilt controls act separately below about 500 Hz.
  - Up to eight user bands can be placed on the reduction curve.
  - Quality modes (normal/high/ultra) mainly change time resolution.
- **Waves Curves Equator / Equator Live, official article** — [Waves article](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression):
  - Equator splits the sound into "many individual bands, way more than a multiband device would".
  - "Learn" builds a threshold curve in seconds.
  - Sensitivity controls how gradually reduction starts around the threshold.
  - Attack and release work like a compressor's but act across many bands.
  - Equator Live is a "real-time, zero-latency variant" that keeps the studio version's precision and functionality and adds Freeze Curve.
  - The article publishes no band count, analysis method or latency numbers.
- **Three-Body Technology SpecCraft** (retailer copy only, seen via search results; not an official vendor page) — [Plugin Boutique listing](https://www.pluginboutique.com/products/14724):
  - Linear-phase filters by default.
  - "Zero Latency Mode" switches to minimum-phase filters.
  - Oversampling 2×/4×/8×.
  - The official Plugin Alliance page returned 404.

### Inferences

**Detection lag in a zero-latency path (own reasoning and calculation)**
- With analysis window N and hop H applied to the undelayed signal, the gains used at time t come from a frame centred about N/2 samples earlier, plus up to H samples of waiting and any block-processing delay. Examples: N = 2048 at 48 kHz gives about 21.3 ms; N = 1024 about 10.7 ms; N = 512 about 5.3 ms.
- This is what soothe3 calls "loss of lookahead".
- Mitigations:
  - Shorter windows, or multi-resolution analysis (long windows only for low bands), in the zero-latency mode.
  - Faster attack.
  - Accept that a transient's first few ms pass unprocessed.

**Proposed allocation loop per STFT hop (researcher's design, not from a source)**
1. Take the target reduction curve R(f) in dB (≤ 0) from the existing SPECTRAIR detector, smoothed in log-frequency.
2. Find local minima deeper than a floor (e.g. −0.3 dB). For each one, estimate:
   - centre fc by parabolic interpolation in (log2 f, dB);
   - depth D;
   - the frequencies f_lo and f_hi where R = D/2.
3. Compute `BW_oct = log2(f_hi/f_lo)` and `Q = 1/(2·sinh(ln2/2·BW_oct))`. The inverse is `BW_oct = (2/ln 2)·asinh(1/(2Q))`.
   - Examples (own calculation): 1/3 oct → Q ≈ 4.32; 1 oct → Q ≈ 1.414; 2 oct → Q ≈ 0.667.
   - The estimate is exact for RBJ-style bells because their midpoint bandwidth does not depend on depth (see the cookbook definition).
   - Near Nyquist, convert a measured digital bandwidth with the BLT form `1/Q = 2·sinh(ln2/2·BW·ω0/sin ω0)`.
4. Greedy matching pursuit:
   - Take the deepest candidate.
   - Subtract the dB magnitude of a bell with (fc, D, Q) from the residual. Magnitudes of cascaded filters multiply, so the dB values add exactly.
   - Repeat until N bands are used or the residual is below tolerance.
   - Any remaining broad, shallow residual can go to one low shelf and one high shelf.
5. Continuity:
   - Match candidates to existing bands by nearest log2 frequency within a maximum deviation (e.g. 1/12–1/6 octave, possibly frequency-dependent).
   - Resolve conflicts by closeness, recursively, following the SASP rules.
   - Glide a continuing band's frequency and Q smoothly (one-pole, tens of ms, in the log domain).
   - An unmatched band keeps its frequency frozen and releases its gain to 0 dB with its release time. It becomes free only when |gain| < ε (e.g. 0.05 dB), so no frequency jumps occur under gain.
   - New candidates take a free band, starting at 0 dB at the new frequency and attacking to target.
   - Steal a band only if the candidate is deeper than the weakest active band by a hysteresis margin, and only after that band has ramped out. This is the SASP hysteresis and ramp idea applied to EQ bands.
6. Interpolate per-band dB targets from hop rate to sample rate (Section 1 smoothing).

**Minimum-phase consequences (inference)**
- The IIR bank is minimum phase by construction. Bell zeros lie in the left half-plane because the numerator coefficients A/Q and 1 are positive, and the BLT maps the left half-plane inside the unit circle.
- Consequences:
  - No pre-ringing.
  - Group-delay and phase deviations concentrate around band centres.
  - Post-ringing grows with Q.
  - A linear-phase response is impossible at zero latency, consistent with soothe3's latency increase for linear phase.

**Expected fidelity (inference)**
- A bank of 8–16 bells can only approximate a fine STFT gain curve. Report the approximation error (e.g. RMS dB error of the bell cascade against R(f) over 20 Hz–20 kHz) as a test metric.
- Present the mode as a "Live / zero-latency" option, as competitors do, rather than as a replacement for the STFT mode.

### Gaps
- No official technical description was found of how soothe3, Curves Equator Live or SpecCraft realize zero latency (bell bank, FIR/IIR designed from the spectrum, or other), nor their band counts.
- SpecCraft was seen only through retailer copy. A zero-latency claim for quietformat "PURGE Plus" appeared only in a KVR news snippet and was not verified.
- Literature on fitting a few parametric bells to a target curve (e.g. iterative peak-picking plus optimisation in loudspeaker-EQ papers) was not retrieved. The greedy algorithm above is a proposal.

## 3. ITU-R BS.1770-5 / EBU R 128 (Tech 3341, Tech 3342): K-weighting at 48 kHz and at any sample rate, momentary / short-term / integrated loudness with gating, channel weights, LRA

### Takeaway
BS.1770-5 (11/2023) fixes the K-filter only as two 48 kHz biquads. Other rates must reproduce that response, and the standard notes the algorithm is not sensitive to small coefficient variations.

libebur128's analog-style parameters reproduce the 48 kHz table to machine precision (own check) and give coefficients at any rate, with deviations of at most about 0.03 dB from 192 kHz down to 44.1 kHz. The deviation can be removed with one scale factor on stage 2.

Loudness is −0.691 + 10·log10(Σ G_i·z_i). Integrated loudness gates 400 ms blocks with 75 % overlap, first at −70 LKFS absolute and then at −10 LU relative. EBU Mode defines M (0.4 s sliding window, ungated), S (3 s, ungated, live update ≥ 10 Hz) and I (gated, live update ≥ 1 Hz), and LRA uses 3 s values with a −20 LU relative gate and the 10th–95th percentiles.

### Cited Findings
- **BS.1770-5 scope** (11/2023, history 2006-2007-2011-2012-2015-2023) — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf):
  - Annex 1: up to 5 main channels (mono, stereo, 3/2).
  - Annex 2: true-peak.
  - Annex 3: advanced (BS.2051) loudspeaker layouts.
  - Annex 4: object-based content, measured after rendering; the loudspeaker configuration and rendering algorithm used should be reported.
- **Algorithm stages**: K-weighting, mean square per channel, channel-weighted sum (LFE excluded), and gating of 400 ms blocks with 75 % overlap at −70 LKFS and then −10 dB relative — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
- **Stage 1 (spherical-head shelving pre-filter), Table 1, fs = 48 kHz**: `b0 = 1.53512485958697`, `b1 = −2.69169618940638`, `b2 = 1.19839281085285`, `a1 = −1.69065929318241`, `a2 = 0.73248077421585` — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
- **Stage 2 (RLB high-pass), Table 2, fs = 48 kHz**: `b0 = 1.0`, `b1 = −2.0`, `b2 = 1.0`, `a1 = −1.99004745483398`, `a2 = 0.99007225036621` — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
- **Other sample rates**: implementations need different coefficients that "provide the same frequency response" as the 48 kHz filter. Coefficients may be quantized, and the algorithm is not sensitive to small variations — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
- **Formulas, eqs. (1)–(7)** — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf):
  - Mean square: `z_i = (1/T)∫₀ᵀ y_i² dt`.
  - Loudness: `L_K = −0.691 + 10·log10(Σ_i G_i·z_i)` LKFS.
  - Gating blocks: `T_g = 400 ms` (to the nearest sample), overlap 75 %, `step = 1 − overlap`.
  - Block mean square: `z_ij = (1/T_g)∫_{T_g·j·step}^{T_g·(j·step+1)} y_i² dt`, for `j ∈ {0, 1, …, (T − T_g)/(T_g·step)}`.
  - Block loudness: `l_j = −0.691 + 10·log10(Σ_i G_i·z_ij)`.
  - Gated loudness: `L_KG = −0.691 + 10·log10(Σ_i G_i·(1/|J_g|)·Σ_{j∈J_g} z_ij)`.
  - Relative threshold: `Γ_r` = (gated loudness over `J_g = {j : l_j > Γ_a}`, with `Γ_a = −70 LKFS`) − 10.
  - Final block set: `J_g = {j : l_j > Γ_r and l_j > Γ_a}`.
  - The measurement interval ends at the end of a gating block, and incomplete blocks are not used.
- **Reference levels**: a 0 dBFS 997 Hz sine in L, C or R reads −3.01 LKFS. The −0.691 cancels the K-weighting gain at 997 Hz. The algorithm is "not, in general, suitable" for the loudness of pure tones — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
- **Channel weights** — [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf):
  - Table 3: L, R, C = 1.0 (0 dB); Ls, Rs = 1.41 (about +1.5 dB).
  - Annex 3, Table 4: G_i = 1.41 (+1.5 dB) for |elevation| < 30° and 60° ≤ |azimuth| ≤ 120°, otherwise 1.00.
  - LFE channels are excluded.
  - The surround weight was originally proposed as 4 dB and changed to 1.5 dB without significant effect on the results.
- **libebur128 K-filter parameters**, quoted from FFmpeg's `ebur128.c`. The file is LGPL-2.1+, © 2011 Jan Kokemüller, and states it is based on libebur128 (MIT; github.com/jiixyj/libebur128) — [FFmpeg doxygen ebur128.c](https://www.ffmpeg.org/doxygen/trunk/ebur128_8c_source.html):
  - Stage 1 (high shelf):
    `f0 = 1681.974450955533; G = 3.999843853973347; Q = 0.7071752369554196;`
    `K = tan(π·f0/fs); Vh = 10^(G/20); Vb = Vh^0.4996667741545416;`
    `a0 = 1 + K/Q + K²;`
    `pb0 = (Vh + Vb·K/Q + K²)/a0; pb1 = 2(K² − Vh)/a0; pb2 = (Vh − Vb·K/Q + K²)/a0;`
    `pa1 = 2(K² − 1)/a0; pa2 = (1 − K/Q + K²)/a0;`
  - Stage 2 (high-pass):
    `f0 = 38.13547087602444; Q = 0.5003270373238773; K = tan(π·f0/fs);`
    `ra1 = 2(K² − 1)/(1 + K/Q + K²); ra2 = (1 − K/Q + K²)/(1 + K/Q + K²);`
    The numerator `rb = {1, −2, 1}` is not normalized.
  - The two biquads are convolved into one 5-tap (4th-order) filter.
  - Gating constants:
    - Absolute gate energy `10^((−70 + 0.691)/10)`.
    - Optional histogram of 1000 bins with edges `10^((i/10 − 70 + 0.691)/10)`, i.e. 0.1 LU bins from −70 LUFS.
    - `RELATIVE_GATE −10.0`.
    - Loudness `10·log10(energy) − 0.691`.
    - The code contains an empty-gate fallback that outputs −70.0 (as summarized by the fetch tool; not re-read line by line).
    - 400 ms gating blocks advance in 100 ms steps; the short-term window is 30 × 100 ms.
    - LRA: −20 dB relative, percentile indices `(n−1)·0.1 + 0.5` and `(n−1)·0.95 + 0.5`.
- **EBU Tech 3341 V4** (Nov 2023; V2 Aug 2011 changed the relative gate from −8 to −10 LU) — [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf):
  - Momentary: sliding rectangular window of 0.4 s, not gated.
  - Short-term: sliding rectangular window of 3 s, not gated; live-meter update ≥ 10 Hz.
  - Integrated: gated per BS.1770; live update ≥ 1 Hz.
  - No further attack or release slow-down after the windows.
  - BS.1771's 1st-order IIR "momentary" (τ = 0.4 s, applied to the squared samples) is not EBU Mode, and maximum momentary readings can differ by up to 2 LU.
  - A live meter recomputes the relative gate from all stored block loudnesses at every update.
  - Maxima of M and S must be displayable, and are reset with I.
  - LRA must be flagged as unstable during its first 60 s.
- **Tech 3341 units, scales and display** — [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf):
  - Units: LUFS (absolute) and LU (relative).
  - Scales: "EBU +9" covers −18…+9 LU (−41…−14 LUFS) and is the default; "EBU +18" covers −36…+18 LU (−59…−5 LUFS).
  - Target: −23.0 LUFS = 0.0 LU.
  - At most 1 decimal place in readouts.
- **Tech 3341 calibration and tests** — [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf):
  - Calibration: a 1 kHz stereo sine with peak level −18 dBFS should read −18.0 LUFS.
  - Test cases 1–14 (tones, gating cases, 5.0 weights, authentic programmes, M/S window timing) must read within ±0.1 LU.
  - If LFE were included it should be weighted +10 dB, but then the meter is not EBU Mode.
- **EBU Tech 3342 V4** (Nov 2023; V3 set the minimum calculation rate to ≥ 10 Hz) — [EBU Tech 3342](https://tech.ebu.ch/docs/tech/tech3342.pdf):
  - LRA uses ungated short-term loudness (3 s sliding window) computed at ≥ 10 Hz, i.e. a minimum overlap of 2.9 s.
  - Cascaded gate: `ABS_THRES = −70` LUFS, then `REL_THRES = −20` LU below the absolute-gated integrated level. That level is computed as `10·log10(mean(10.^(stl/10)))`.
  - `LRA = stl_perc_high − stl_perc_low`, using `PRC_LOW = 10` and `PRC_HIGH = 95` with indices `round((n−1)·PRC/100 + 1)` on the sorted values.
  - LRA test cases have ±1 LU tolerance.

### Inferences

**Analog prototypes behind the libebur128 code (derivation, verified numerically)**
- The stage-1 formula is the bilinear transform, prewarped at f0 (`K = tan(π·f0/fs)`), of `H1(s) = (Vh·s² + (Vb/Q)·ω0·s + ω0²)/(s² + (ω0/Q)·s + ω0²)`, with `ω0 = 2π·1681.974450955533` rad/s.
  - DC gain 1.
  - HF gain `Vh = 1.584864701131` (+3.9998 dB).
  - `Vb = 1.258720930233`, slightly below √Vh = 1.258914.
- Stage 2 is the BLT of `s²/(s² + (ω0/Q)·s + ω0²)`, with `ω0 = 2π·38.13547087602444` rad/s and `Q = 0.5003270373238773`.
  - Because the numerator is kept at (1, −2, 1) instead of (1, −2, 1)/a0, the digital passband gain is `d(fs) = 1 + K/Q + K²`.

**Own calculation (local Python) of the libebur128 formulas**
- They reproduce Table 1 with a maximum absolute difference of 8.9e-16 and Table 2 with 2.2e-16.
- The ITU 48 kHz cascade has a gain of 0.6910 dB at 997 Hz, confirming the −0.691 constant.
- Tech 3341 test case 1 (stereo 1000 Hz at −23 dBFS) computes to −22.993 LUFS.

**Coefficients at other rates (own calculation from the libebur128 formulas; stage-2 numerator (1, −2, 1) unnormalized)**
| fs | stage 1 b0, b1, b2 | stage 1 a1, a2 | stage 2 a1, a2 |
|---|---|---|---|
| 44100 | 1.53084123005035, −2.65097999515473, 1.16907907992159 | −1.66365511325602, 0.71259542807323 | −1.98916967362980, 0.98919903578704 |
| 88200 | 1.55751537557965, −2.90562707992635, 1.36133397747221 | −1.83091998796233, 0.84414226108785 | −1.99457751545034, 0.99458487587805 |
| 96000 | 1.55971422897580, −2.92674157825108, 1.37826120231582 | −1.84460946989011, 0.85584332293064 | −1.99501754472472, 0.99502375904092 |
| 176400 | 1.57111531774185, −3.03654450240465, 1.46887161198976 | −1.91532931683305, 0.91877174416001 | −1.99728692242381, 0.99728876502607 |
| 192000 | 1.57222721509128, −3.04728305156155, 1.47797134097961 | −1.92220223060749, 0.92511773511683 | −1.99750722284070, 0.99750877835551 |

**Sample-rate dependence (own calculation)**
- The deviation from the 48 kHz response is almost a constant offset from the unnormalized stage-2 numerator: `d` = +0.0471 dB at 44.1k, +0.0433 at 48k, +0.0217 at 96k and +0.0108 at 192k.
- Resulting K-weighting differences versus 48 kHz, roughly flat from 20 Hz to 20 kHz: about +0.004 dB (44.1k), −0.022 dB (96k) and −0.032 dB (192k). This is well inside the ±0.1 LU tolerances.
- For exact 48 kHz equivalence, scale the stage-2 numerator by `d48/d(fs)`, where `d48 = 1.0049949`.
- Stage-2 poles sit very close to z = 1 at high rates (a2 = 0.99750878 at 192 kHz). Run the K-filter in double precision, or as a TPT SVF high-pass (Section 1).

**Meter implementation plan (inference)**
- Accumulate the channel-weighted K-filtered energy in 100 ms sub-blocks.
- M = mean of the last 4 sub-blocks; S = mean of the last 30.
- I: keep each 400 ms block energy (hop 100 ms), or a libebur128-style 0.1 LU histogram for bounded memory, and recompute both gates on every ≥ 1 Hz update.
- LRA: 10 Hz short-term values, absolute gate −70, relative gate −20, 10th/95th percentiles.
- Stereo uses G = 1 for L and R. A plugin on a stereo bus never needs the 1.41 weights unless it supports surround.

**Loudness-based gain match (inference)**
- Run the same K-weighting on the latency-aligned dry input and on the wet output, and compare their windowed mean squares over the same window (e.g. S = 3 s or M = 0.4 s).
- `makeup_dB = L_dry − L_wet` (LU = dB). Smooth it, clamp it (e.g. ±12 dB), and freeze it while the dry loudness is below −70 LUFS (BS.1770 absolute gate) to avoid boosting silence.
- Because SPECTRAIR mostly cuts, makeup will be ≥ 0. Gating against the absolute threshold avoids pumping on pauses.
- An "integrated" (gated) variant suits offline or bounce use.

### Gaps
- EBU R 128 itself was not fetched. The −23 LUFS target is confirmed via Tech 3341, but R 128's maximum permitted true-peak level was not verified in this session.
- BS.1770-5 has no change log. That revision 5 added Annex 4 (object-based audio) and the corresponding "recommends 3" is an inference from the text; the filters, gating and Annex 2 match the values widely used from earlier revisions (libebur128).
- Alternative open-source parametrizations of the K-filter (e.g. RBJ-shelf approximations) were not verified.

## 4. True-peak measurement (BS.1770 Annex 2) and lookahead true-peak limiter design (gain computer, attack = lookahead, release, smoothing, latency)

### Takeaway
BS.1770 Annex 2 specifies the measurement pipeline: attenuate 12.04 dB (only for integer arithmetic), oversample 4× at 48 kHz with a 48-tap, 4-phase FIR (coefficients below), take the absolute value and convert to dB TP. Higher input rates need proportionally less oversampling (2× at 96 kHz), and the oversampled rate should be at least 192 kHz.

The worst-case under-read is `20·log10(cos(π·f_norm/n))`, which is 0.688 dB for 4× at f_norm = 0.5. EBU Mode accepts +0.2/−0.4 dB.

A robust lookahead true-peak limiter (Signalsmith design) works as follows:
- Compute the required gain from the true-peak estimate.
- Apply a moving minimum over the lookahead, then exponential release, then a finite moving-average smoothing no longer than the minimum window.
- Delay the audio by the lookahead. The latency equals the attack and lookahead time, so it cannot run in a zero-latency mode.

### Cited Findings
- **Pipeline** — [ITU-R BS.1770-5 Annex 2](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf):
  - Stages: (1) attenuate 12.04 dB; (2) 4× oversample; (3) low-pass; (4) absolute value; (5) convert to dB TP.
  - The 12.04 dB (2-bit) attenuation only provides headroom for integer arithmetic and "is not necessary" in floating point.
  - 4× takes 48 kHz to 192 kHz. Higher rates and ratios are preferred, and higher input rates need proportionally less oversampling ("for an incoming signal at 96 kHz sample rate a 2 × over-sampling would be sufficient").
  - Meters using an oversampled rate of at least 192 kHz report dB TP as `20·log10(attenuated, oversampled, filtered, absolute value) + 12.04 dB`. "dB TP" means decibels relative to 100 % full scale, true-peak measurement.
- **Example interpolator** ("order 48, 4-phase, FIR interpolating"), each column read top to bottom — [ITU-R BS.1770-5 Annex 2](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf):
  - Phase 0: 0.0017089843750, 0.0109863281250, −0.0196533203125, 0.0332031250000, −0.0594482421875, 0.1373291015625, 0.9721679687500, −0.1022949218750, 0.0476074218750, −0.0266113281250, 0.0148925781250, −0.0083007812500
  - Phase 1: −0.0291748046875, 0.0292968750000, −0.0517578125000, 0.0891113281250, −0.1665039062500, 0.4650878906250, 0.7797851562500, −0.2003173828125, 0.1015625000000, −0.0582275390625, 0.0330810546875, −0.0189208984375
  - Phase 2: Phase 1 reversed (−0.0189208984375, 0.0330810546875, …, 0.0292968750000, −0.0291748046875)
  - Phase 3: Phase 0 reversed (−0.0083007812500, 0.0148925781250, …, 0.0109863281250, 0.0017089843750)
- **Informative attachment from AES SC-02-01** — [ITU-R BS.1770-5 Annex 2, Attachment 1](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf):
  - Maximum under-read (dB) = `20·log(cos(π·f_norm/n))`.
  - Tabulated maxima for f_norm = 0.45 / 0.5:
    - n = 4: 0.554 / 0.688
    - n = 8: 0.136 / 0.169
    - n = 10: 0.087 / 0.108
    - n = 12: 0.060 / 0.075
    - n = 14: 0.044 / 0.055
    - n = 16: 0.034 / 0.042
    - n = 32: 0.008 / 0.010
    - The researcher recomputed these with the formula; they match the printed numbers, whose row labels were shifted in text extraction.
  - The usual implementation is zero-stuffing followed by a symmetric FIR low-pass. Since the output is only metered, fewer taps are acceptable, and the attachment suggests Remez-type design tools.
  - Keep DC if the goal is overload prevention; otherwise a low-order IIR high-pass may precede the meter.
- **EBU Mode true-peak tests** — [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf):
  - The meter must pass test signals 15–23 within +0.2/−0.4 dBTP, including passband ripple and under-read.
  - Signals 15–19: sines at fs/4, fs/6 and fs/8 with various phases at 0.50 FFS, expecting −6.0 dBTP; fs/4 at 45° with 1.41 FFS, expecting +3.0 dBTP.
  - Signals 20–23: one fs/4 period embedded in an fs/6 tone, synthesized at 4·fs and downsampled with 0–3 sample offsets, expecting 0.0 dBTP.
- **Signalsmith lookahead limiter** (Geraint Luff, 2022-04-08) — [Signalsmith Audio](https://signalsmith-audio.co.uk/writing/2022/limiter/):
  - User parameters: ceiling, attack, hold, release.
  - Per sample, compute the maximum gain that keeps the sample within the limit. Applying it directly is a hard clipper.
  - A moving minimum ("peak-hold upside-down") guarantees the next N outputs are ≤ that sample's required gain.
  - Smooth with a finite (e.g. cascaded box) moving average no longer than the moving minimum, so the result stays at or below the required gain.
  - Delay the audio by the min-hold plus smoothing length, which is the "attack". Latency equals the attack.
  - Hold extends only the moving minimum.
  - Release comes before smoothing. Exponential form: `releaseSlew = 1/(releaseSamples + 1)`, with the exact value `1 − exp(−1/releaseSamples)`. Linear and constant-time alternatives exist, and cascades give smoother curves: `r_M(t) = H(t)·(1 − e^(−t)·Σ_{m=0}^{M−1} t^m/m!)`.
  - For true-peak, the most straightforward approach is to upsample, check those values, and use them in the maximum-gain calculation.
- **Compressor design reference** (Giannoulis, Massberg, Reiss, "Digital Dynamic Range Compressor Design — A Tutorial and Analysis", JAES vol. 60 no. 6, pp. 399–408, July 2012) — [AES E-Library](https://www.aes.org/e-lib/browse.cfm?elib=16354):
  - Bibliographic data and topic come from search results; the full text could not be retrieved (the QMUL PDF link returned 404).
  - Search snippets indicate the paper recommends placing the (smooth) peak detector in the log domain after the gain computer, for a smooth envelope, no attack lag and a variable knee width.
  - A JUCE forum user reports that in the smooth decoupled detector the attack envelope adds to the release, so the measurable release is about attack plus release — [JUCE forum](https://forum.juce.com/t/peak-follower-with-independent-attack-release-and-level/55455). Secondary and unverified.

### Inferences

**Properties of the ITU example FIR (own calculation)**
- Built as one 48-tap prototype `h[4k+p] = phase_p[k]` at 192 kHz.
- Magnitude relative to the passband: ripple about ±0.1 dB up to 20 kHz; −0.67 dB at 21 kHz; −1.77 dB at 22 kHz; −6.2 dB at 24 kHz; stopband about −40 dB above 28 kHz.
- Per-phase DC gains: 1.0016 (phases 0 and 3) and 0.9730 (phases 1 and 2, about −0.24 dB).
- Group delay is 23.5 samples at 4×, i.e. 5.875 input samples. The four output phases therefore fall at 1/8, 3/8, 5/8 and 7/8 of an input interval, and none coincides with an input sample.
- Taking `max(|x[n]|, |four interpolated values|)` is a cheap safety measure.
- The detector delay of about 6 input samples must be covered by the limiter's lookahead.

**Rates (own calculation from the under-read formula)**
- At 44.1/48 kHz, reuse the same normalized coefficients.
- At 88.2/96 kHz, use 2× (or keep 4× for margin).
- At 176.4/192 kHz, no oversampling meets the "≥ 192 kHz" rule. For content up to 20 kHz the worst case is then about 0.47 dB, the same as 4× at 48 kHz for 20 kHz content.
- A dedicated longer FIR (e.g. 8× with a flatter passband) would improve accuracy for limiting. Whatever design is used should be verified against Tech 3341 signals 15–23.

**True-peak limiter for SPECTRAIR item 20 (inference)**
- Detector: tp[n] = maximum over the oversampled values for each input sample.
- Required gain: `g_req = min(1, ceiling/tp)`.
- Moving minimum over L = attack samples (+ hold).
- Exponential release toward 1 with coefficient `1 − exp(−1/(τ_rel·fs))`.
- Two cascaded box filters of length L/2 each (total ≤ L).
- Audio delayed by L, aligned for the detector's FIR delay.
- Reported plugin latency = L (+ the oversampler's delay if oversampling sits in the audio path).
- Typical values: L ≈ 1–5 ms, release ≈ 50–200 ms. These are general practice, not taken from a cited source.

**Residual overshoot (inference)**
- The gain is applied at the base rate, so the product of a smooth gain and the signal can still overshoot slightly between samples.
- Options: a ceiling margin (e.g. 0.1–0.3 dB), a final oversampled soft clipper, or verifying the output with the BS.1770 meter.

**Zero-latency mode (inference)**
- No lookahead is possible. Offer an oversampled memoryless soft clipper instead; a minimum-phase IIR or polyphase oversampler keeps its latency to a few samples.
- Alternatively, disable the TP limiter and report the true latency honestly.

**Gain computer for the limiter (standard form, not verified against the paper)**
- Hard knee with ratio ∞: `g_dB = min(0, T − x_dB)`.
- With knee width W, the commonly reproduced Giannoulis soft knee is:
  - `y = x` for `2(x − T) < −W`
  - `y = x + (1/R − 1)·(x − T + W/2)²/(2W)` for `|2(x − T)| ≤ W`
  - `y = T + (x − T)/R` above the knee
- Time constants: `α = exp(−1/(τ·fs))`.
- Treat these as recollection to be checked against the paper. The `1 − exp(−1/samples)` coefficient itself is confirmed by Signalsmith.

### Gaps
- The full text of Giannoulis, Massberg & Reiss (2012) could not be retrieved. Its detector equations (decoupled, branching and smooth variants) and the soft-knee formula above are not verified in this session.
- No authoritative source was found that quantifies the residual inter-sample overshoot after base-rate gain application in lookahead TP limiters. The margin values above are inferences.
- R 128's maximum true-peak level, and streaming-platform true-peak or loudness targets, were outside what was verified here.
- Dario Sanfilippo's "IFC-22" cascaded one-pole limiter is mentioned only through Signalsmith; it was not read.

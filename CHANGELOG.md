# Changelog

All notable changes to ZYGOTE SPECTRAIR are documented here. Versions follow
[Semantic Versioning](https://semver.org/); while the major version is 0 the software is in initial
development and parameters or presets may still change.

## [0.2.0] — 2026-12-21

Bass, wide resonances, rings and body resonances; tracked formants; a masking model; bands in the display;
Zero Latency; restoration; 271 presets; about half the CPU.

> **Sound change:** in Hybrid Intelligence and on instruments the same settings now cut about twice as much:
> lower Depth in sessions saved with v0.1 to get the old amount. In Vocal Integrity the amount is about the same.

### Added
- **Low-band analysis** (8192 points at 48 kHz, no added latency): resonances between the partials of bass
  notes, in every quality mode. A +9 dB boom at 220 Hz on a 55 Hz bass: −3.6 dB (v0.1: −0.05 dB).
- **Long-term detection** of fixed resonances: wide ones (Detail below 50 %) and, with Selectivity above 50 %,
  drum rings that return with every hit and a **note profile** that compares the notes of a melody to find
  body, cabinet and room resonances.
- **Audible Only:** a masking model leaves alone the resonances that the rest of the signal covers.
- **Formant tracking** (LPC on its own 43 ms frame) and a detector regime of its own for voices in Vocal
  Integrity, and in Hybrid as far as a voice is recognised (shown in the display). On speech a resonance is cut
  more and the clean voice changes less than in v0.1; on singing the two versions are on a par.
- **Bands:** six bands with sensitivity, depth, focus, attack and release, edited in the display, with
  band listen. **Max Cut Tilt.**
- **Zero Latency** quality mode: 0 samples; twelve state-variable bells follow the reduction curve, a bell
  and a shelf the air.
- **Timbre** (odd to even harmonics) and **Restore** (new content above the cutoff of band-limited
  recordings, found automatically or set by hand).
- **M/S Depth, M/S Air** (for example air on the sides only) and an **adaptive stereo link** that follows
  the coherence of the channels.
- **Gain match at equal loudness** (BS.1770), **LUFS** meters (momentary, short-term, integrated), soft
  clip or **true-peak limiter** (+88 samples at 48 kHz).
- **Learn:** proposes Depth, Sensitivity, De-Ess and air from eight seconds of programme, by fixed rules.
- **Display:** resonance markers with frequency and note, history of the reduction, zoom, draggable limits
  and nodes, full keyboard control, colour-blind safe palette.
- **Preset browser** with search, categories, tags, audition and compare; A/B slots that survive closing
  the window; **morphing** between A and B.
- **16 new presets** (271 in all) and tags on every preset.
- **Research:** a report on the v0.2 techniques, musical-noise indicators, perceptual distortion metrics
  (ANMR, Rnonlin), a ten-second regression suite, a harm-and-catch measurement on real speech and singing with
  held-out people, and a preset tuner.

### Changed
- The harmonic generator runs at 4× the sample rate (2× in v0.1).
- All presets re-measured on material of their family, voices spoken and sung; 113 got a new Depth or
  Sensitivity so that their intensity means the same everywhere. Tuned by measurement, not by listening.
- CPU: AVX2 + FMA kernels with a portable fallback, a generator that works in blocks and rests when it is
  silent, Eco that analyses every other frame and every onset, silence that rests completely. Balanced at
  48 kHz: 3.9 % of one core (v0.1: 7.9 %).
- Latency at 48 kHz: Eco 1060, Low Latency 292, Balanced and High Quality 2116, Ultra 4164 samples
  (+6 or +38: longer, alias-free filters of the generator).
- 91 parameters; the 37 of v0.1 keep their identifiers and order.

### Fixed
- The evidence at a peak's own bin was lost when the peak lay just above its bin: a table was read with a
  negative index (v0.1 too).
- Reduction Only and Enhancement Only changed what the harmonic generator and the spectral budget heard, so the
  processing depended on the monitoring. Input − removed + added now equals the output.
- Coordination: the air came back on a resonance whenever its cut rested, between two notes or two partials. A
  confirmed resonance is no longer lifted at all while resonance control is on.
- The detector's neighbour line was extrapolated below the lowest partial: the fundamental of a bass could look
  9 dB too strong.
- Loud high tones aliased into the audible band at −50 to −61 dB (now −78 to −88 dB).

### Corrected claims
- The v0.1 pages stated non-harmonic components below −104 dB, measured at 1, 3.5, 6 and 12 kHz. At 1, 6 and
  12 kHz (48 kHz sample rate) the aliases coincide with harmonics and do not show: at 12.007 kHz v0.1 measures
  −67 dB with the same settings. See the validation report.

## [0.1.0] — 2026-12-21

First public release: resonance control, spectral air and harmonics in one coordinated engine.

### Added
- **Z-SPECTRA engine** (C++20, deterministic, no allocation, lock or I/O on the audio thread):
  - **ZAPE analysis**: time-smoothed spectrum, peak picking with a soft quality, a leave-one-out
    excess of every peak over its neighbours within ±1.5 ERB (weighted by tonality class and level
    similarity), tonality, presence against the noise floor, persistence, onsets, sibilance, HF level
    and brightness.
  - **ZRCS resonance control**: soft (level-independent) or hard (absolute threshold) detection,
    Depth, Sensitivity, Detail, Selectivity, Tilt, Max Cut, Low/High Limit, De-Ess, character,
    transient and range protections.
  - **ZTCE**: 0.25 ERB frequency smoothing, frequency-dependent attack/release, slew limits.
  - **ZHRE**: dynamic Mid Air / High Air lift (weak detail lifted more than strong peaks, nothing on
    the noise floor or on sibilants) and a band-limited harmonic generator above 3 kHz (2×
    oversampling, first-order ADAA, output decorrelated from its input so that it only adds
    harmonics).
  - **ZSCI coordination** (no lift where the engine cuts, no harmonics over suppressed regions) and
    **ZSB spectral budget** (one cost over resonance, brightness, harmonics, transients and stereo;
    enhancement is scaled down before reduction).
  - Seven modes: Spectral Control, Spectral Enhance, Hybrid Intelligence, Vocal Integrity,
    Instrument, Mix Bus, Creative Spectral.
  - Five quality modes with measured, reported latency: Eco (1054 samples at 48 kHz), Low Latency
    (286), Balanced (2078), High Quality (2078, finer time steps), Ultra (4126); the same times at
    88.2/96 and 176.4/192 kHz.
  - Stereo L/R or M/S, stereo link, sidechain Key (detect on the key, cut the main signal) and
    Unmask (cut the main signal where the key competes with it), Output / Delta / Reduction Only /
    Enhancement Only monitoring, automatic gain match.
- **Plug-in** (VST3 and standalone, Windows x64): 37 parameters, optional stereo sidechain bus,
  click-free bypass that keeps the latency, quality changes applied safely off the audio thread.
- **User interface** in the ZYGOTE visual style: spectral display (input, output, reduction and
  lift, hover read-out), engine activity panel, five pages, A/B, undo/redo, copy/paste, scalable
  window.
- **255 factory presets** in 36 categories, each with a description, intended source, objective,
  intensity, limitations and usage notes.
- **Research and validation**: competitive, scientific and user-pain-point research
  (`docs/research/`), architecture, mathematics, benchmark strategy and roadmap documents, a Python
  measurement harness that runs the production DSP, a validation report
  (`Research/Reports/VALIDATION_v0.1.md`) and a CPU report (`Research/Reports/PERF_v0.1.md`).
- **31 automated test cases**: FFT, STFT reconstruction and latency, fast math accuracy, exact
  latency in every mode and sample rate, resonance selectivity, level independence, Max Cut,
  block-size invariance, zero allocations, harmonic generator (aliasing, orthogonality to its
  input), budget, M/S mono compatibility, keyed sidechain, delta monitoring, plug-in parameters,
  state, bypass, bus layouts, every factory preset, and hosting of the built VST3.

### Fixed during development (before this release)
- The harmonic generator held a component in phase with its input (the compressive part of the
  shaper), so Harmonic Density lowered the existing high frequencies instead of only adding
  harmonics (up to −4 dB on a loud 12 kHz tone, −1.9 dB at 9–14 kHz on vowels). Its output is now
  decorrelated from its input.
- Coordination: the lift was blocked only where the engine cut 0.5-3 dB, while typical cuts are
  0.5-1.5 dB, and the block acted before the lift was smoothed, so the air gave back most of a cut
  (0.81 of 1.32 dB where the engine cut more than 1 dB). The rule now works from 0.2 to 1.5 dB and on
  the smoothed gains as well (0.05 dB left).
- The validation harness zero-padded the latency-compensated output, which filled deep spectral
  valleys in the measurements; renders now append silence and use the complete output. The
  non-harmonic measure now counts a harmonic that falls on Nyquist as a harmonic and reports the
  audible band separately.

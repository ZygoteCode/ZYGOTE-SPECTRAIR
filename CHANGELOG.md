# Changelog

All notable changes to ZYGOTE SPECTRAIR are documented here. Versions follow
[Semantic Versioning](https://semver.org/); while the major version is 0 the software is in initial
development and parameters or presets may still change.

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

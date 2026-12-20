# Changelog

All notable changes to ZYGOTE SPECTRAIR are documented here. Versions follow
[Semantic Versioning](https://semver.org/); while the major version is 0 the software is in initial
development and parameters or presets may still change.

## [Unreleased]

### Added
- Build system (CMake, MSVC + Ninja), pinned dependencies (JUCE 9.0.7, Catch2 3.16.1).
- DSP foundation: real FFT (half-size complex radix-2 factorisation), streaming STFT with weighted overlap-add
  (sqrt-Hann analysis and synthesis, N - 1 samples of latency, perfect reconstruction for 50/75/87.5 % overlap),
  ERB / Bark / Mel frequency scales.
- Tests: FFT against a direct DFT, STFT reconstruction and latency at several sizes, overlaps and block sizes,
  spectral gain, zero allocations while processing, scale reference values.

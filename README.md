# ZYGOTE SPECTRAIR

**Intelligent spectral processor — dynamic resonance control, perceptual enhancement and harmonic air
reconstruction in one coordinated architecture (VST3, C++20 / JUCE).**

*Control the harsh. Preserve the character. Reconstruct the air.*

> **Status: early development (milestones M0–M2).** The repository currently contains the build system, the
> JUCE-independent DSP foundation (real FFT, streaming STFT with weighted overlap-add, perceptual frequency
> scales) and its tests. The research phase (competitors, scientific literature, user pain points) is in progress.
> There is no usable plug-in yet: this README will describe features only once they exist and are measured.

## What it aims to be

ZYGOTE SPECTRAIR is an original spectral processor built around **Z-SPECTRA** (ZYGOTE Spectral Perception,
Evaluation, Control & Transformation Architecture). Instead of treating every spectral peak as a problem and every
high-frequency region as an opportunity, it estimates what each region contributes to the source and decides how
much to intervene:

- detect the spectral components that are actually problematic (narrow resonances, harsh build-ups, mud);
- tell unwanted resonances apart from the harmonics, formants and consonants that give a source its identity;
- reduce harshness without dulling the sound, with explicit limits on how much is removed;
- rebuild presence and air with controlled, band-limited enhancement that does not re-create what was removed or
  exaggerate sibilance;
- coordinate suppression and enhancement under a measurable **spectral budget**, so the processor knows when not
  to intervene;
- show exactly what it is doing (input/output spectra, reduction, enhancement, delta monitoring).

It is not a clone of any existing product and contains no third-party proprietary code. Claims of quality will be
made only when supported by reproducible measurements and level-matched listening tests.

## Building from source (Windows)

Requirements: Visual Studio 2022 or later with the C++ workload (MSVC, CMake and Ninja are taken from it), Git,
PowerShell.

```powershell
.\scripts\fetch_dependencies.ps1   # JUCE 9.0.7 and Catch2 3.16.1 at pinned versions into External/
.\scripts\build.ps1                # Release build, then runs all tests
```

## Project structure

```
Source/DSP/            JUCE-independent DSP library (core, analysis, psychoacoustics, ...)
Tests/                 Catch2 tests (FFT accuracy, STFT perfect reconstruction and latency, scales, real-time safety)
docs/                  research, architecture, mathematics, validation, decisions (in Italian)
scripts/               dependency fetch, build and packaging scripts
```

## License

GNU Affero General Public License v3.0 only (see `LICENSE`). JUCE is used under its AGPLv3 option. Third-party
components and trademarks: `THIRD_PARTY_NOTICES.md`.

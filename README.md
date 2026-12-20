# ZYGOTE SPECTRAIR

**An original intelligent spectral processor — VST3, C++20, JUCE.**
Resonance control, spectral air and harmonic enhancement in **one coordinated engine**: it finds the
peaks that stick out of their neighbourhood and reduces them dynamically, lifts presence and air
where the source lacks them, adds band-limited harmonics, and keeps the three from fighting each
other under a single spectral budget.

![ZYGOTE SPECTRAIR user interface](docs/images/spectrair_ui_v0.1.png)

> **Status: v0.1.0, first public release.** The engine is verified by 31 automated test cases and by
> objective measurements on labelled synthetic material and on six spoken excerpts of a public
> singing-voice dataset ([validation report](Research/Reports/VALIDATION_v0.1.md)). It has **not
> yet** been validated with listening tests, tested in a wide range of DAWs, or benchmarked against
> other products. Feedback is welcome.

---

## Why ZYGOTE SPECTRAIR

Two families of processors are routinely chained on vocals, instruments and mixes:

- **resonance suppressors** remove harsh, ringing or boxy peaks, but used generously they make a
  source dull and lifeless;
- **exciters and air enhancers** bring back brightness and presence, but they also brighten the
  very resonances that were just removed, and they push sibilants and noise.

Chained, they work against each other: the enhancer re-creates what the suppressor took away, and
the user ends up balancing two plug-ins that do not know about each other. ZYGOTE SPECTRAIR treats
the spectrum once, with one analysis, and decides **per frequency and per moment** whether to cut,
to lift, to add harmonics, or to leave it alone:

- no lift where the engine is reducing a resonance;
- no harmonics generated over regions that are being suppressed;
- no air on sibilants or on the noise floor;
- a **spectral budget** that limits the total transformation, scaling the enhancement down before
  the reduction when the settings ask for too much.

## Highlights

- **Relative resonance detection.** Each spectral peak is compared with the line through its
  neighbouring peaks (excluding itself) within ±1.5 ERB, so a harmonic series with a natural slope
  is left alone and only the peaks that stick out are reduced. Soft detection is independent of the
  input level; Hard detection adds an absolute threshold, like a dynamic EQ.
- **Character protection.** Peaks that move (formants, vibrato) are treated as character; transients
  and the vowel-formant region can be protected separately.
- **Dynamic air.** Mid Air (around 5 kHz) and High Air (above about 10 kHz) lift weak detail more
  than strong peaks, less on sources that are already bright, and not at all on sibilants or on the
  noise floor.
- **Harmonics only.** The harmonic generator works above 3 kHz at twice the sample rate with
  antiderivative anti-aliasing, and its output is decorrelated from its input, so it adds
  harmonics without lowering or raising the frequencies that are already there.
- **Coordination and budget** (above), with switches for research comparisons.
- **Seven modes**, **five quality modes** with measured latency, stereo L/R or M/S with link,
  **sidechain Key and Unmask**, Delta and Reduction/Enhancement-only monitoring, automatic gain match.
- **255 factory presets** in 36 categories, each with a description, intended source, objective,
  intensity, limitations and usage notes.
- **Deterministic and real-time safe:** no allocation, lock or I/O on the audio thread
  (allocation-free processing is a test).

## How it works

The engine is called **Z-SPECTRA**. All spectral processing happens in one STFT (weighted
overlap-add, sqrt-Hann analysis and synthesis, perfect reconstruction); the harmonic generator runs
in parallel in the time domain with its latency compensated.

| Subsystem | Role |
|---|---|
| **ZAPE** — analysis | smoothed spectrum, peaks with a soft quality, leave-one-out excess over neighbouring peaks (weighted by tonality class and level similarity), tonality, presence against the noise floor, persistence, onsets, sibilance, HF level, brightness |
| **ZRCE / ZRCS** — resonance control | evidence (instantaneous and persistent), sensitivity threshold with a soft or hard knee, tilt, depth, protections, Max Cut |
| **ZTCE** — time and frequency control | 0.25 ERB frequency smoothing, attack and release that are faster in the highs and slower in the lows, slew limits |
| **ZHRE** — harmonic reconstruction | dynamic spectral lift (Mid Air, High Air) and the band-limited harmonic generator |
| **ZAPEI** — adaptive enhancement intelligence | less lift on bright sources and loud HF, none on sibilants or noise |
| **ZSCI** — coordination | no lift where the engine cuts (from 0.2 dB of cut, fully blocked at 1.5 dB), no harmonics over suppressed regions, mode strategies |
| **ZSB** — spectral budget | one cost J = dᵀWd over resonance, brightness, harmonics, transients and stereo; enhancement scaled first, then reduction |

The full description, with every formula and constant, is in
[docs/mathematics/dsp_formulation.md](docs/mathematics/dsp_formulation.md) (Italian).

## Measured results (v0.1.0)

From [Research/Reports/VALIDATION_v0.1.md](Research/Reports/VALIDATION_v0.1.md): 48 kHz, Balanced
quality, outputs aligned by the reported latency, every number produced by the production DSP
through the offline renderer. Synthetic material is labelled and seeded; it shows what the engine
does to known signals and does not replace listening tests.

### Resonance control (Spectral Control mode)

*At resonance*: level change at the resonance. *Elsewhere*: largest change of the harmonics or ERB
bands more than 1.5 ERB away. *Clean*: largest change on the same signal without the resonance.

| Signal | Settings | At resonance (dB) | Elsewhere (dB) | Clean (dB) |
|---|---|---|---|---|
| 200 Hz harmonic tone, +12 dB Q15 at 3 kHz | default (Depth 50 %) | −2.07 | 0.00 | 0.00 |
| 200 Hz harmonic tone, +12 dB Q15 at 3 kHz | Depth 100 %, Sensitivity 60 % | −5.13 | 0.00 | 0.00 |
| pink noise, +12 dB Q15 at 3 kHz | default | −0.78 | −0.02 | −0.02 |
| pink noise, +12 dB Q15 at 3 kHz | Depth 100 %, Sensitivity 60 % | −1.97 | −0.04 | −0.04 |
| synthetic voice (vowels), +10 dB Q12 at 3.5 kHz | default | −1.61 | −0.51 | −0.51 |
| synthetic voice (vowels), +10 dB Q12 at 3.5 kHz | Depth 100 %, Sensitivity 60 % | −3.30 | −1.29 | −1.44 |

- A resonance moving from 2 to 4 kHz in 4 s is reduced by 0.63 dB on average with the default
  Selectivity and Character Preservation (50 %): moving peaks are treated as character by design.
  With both at 0 the reduction follows it at 3.90 dB (static case: 4.21 dB).
- A **wide** resonance (Q3, about 2.5 ERB) is not detected: it raises the neighbouring peaks it is
  compared with. See [Known limitations](#known-limitations).

### Character preservation (no added resonance, default settings)

| Material | Mode | Median ERB band change | Worst band | Crest factor in → out |
|---|---|---|---|---|
| synthetic voice, vowels | Vocal Integrity | −0.02 dB | −0.57 dB | 18.1 → 18.2 dB |
| synthetic voice, vowels | Hybrid Intelligence | −0.02 dB | −0.63 dB | 18.1 → 18.2 dB |
| synthetic drum loop | Instrument | 0.00 dB | −0.12 dB | 21.8 → 21.8 dB |
| harmonic tone with vibrato | Instrument | 0.00 dB | −0.13 dB | 7.1 → 7.2 dB |
| 6 spoken excerpts, VocalSet (3 female, 3 male) | Vocal Integrity | −0.06 … −0.15 dB | −0.44 … −1.38 dB | within 0.2 dB |

VocalSet: Wilkins, Seetharaman, Wahl, Pardo, *VocalSet: A Singing Voice Dataset*, ISMIR 2018
(Zenodo 1442513), CC BY 4.0. Used from a local copy for measurement only; not distributed.

### Enhancement

Harmonic generator alone (Spectral Enhance, Harmonic Density 100 %, Excitation 70 %, air off, sine
at amplitude 0.3):

| Sine | Generated harmonics | Non-harmonic, 20 Hz–20 kHz | Non-harmonic, 20–24 kHz | Change at the fundamental |
|---|---|---|---|---|
| 1 kHz | −47.6 dB | −104.5 dB | −148.2 dB | 0.00 dB |
| 3.5 kHz | −21.2 dB | −110.6 dB | −66.8 dB | 0.00 dB |
| 6 kHz | −21.1 dB | −140.4 dB | −146.9 dB | 0.00 dB |
| 12 kHz | −39.1 dB | −142.0 dB | −150.2 dB | −0.01 dB |

- SMPTE IMD (60 Hz + 7 kHz): 0.0209 %. Twin tone 7 + 8 kHz: difference tone at 1 kHz 55.4 dB below
  the tones.
- The 20–24 kHz components come from the transition band of the halfband decimator and stay above
  the audible band.
- Air and sibilants (synthetic voice, Mid Air 60 %, High Air 60 %, Density 30 %): vowels +1.66 to
  +1.68 dB at 6–12 kHz; fricatives at 4–11 kHz +1.17 dB with Sibilance Protection 0 %, +0.87 dB at
  60 %, +0.72 dB at 100 %.
- A pink-noise floor at −70 dBFS with both air controls at maximum rises by only 0.38 dB at
  4–16 kHz: steady hiss is treated as floor and not lifted.

### Coordination (A/B/C/D)

Synthetic voice with a resonance in the air region (+10 dB Q8 at 6 kHz). Common settings: Depth
80 %, Sensitivity 60 %, Mid Air 50 %, High Air 60 %, Harmonic Density 50 %.

| Configuration | Vowels at the 6 kHz resonance | Vowels, air 9–14 kHz | Fricatives 4–11 kHz | Overall level |
|---|---|---|---|---|
| A — suppression only | −0.76 dB | −0.04 dB | −0.46 dB | −0.39 dB |
| B — enhancement only | +1.14 dB | +1.68 dB | +0.87 dB | +0.05 dB |
| C — both, **uncoordinated** (ZSCI and budget off) | +0.48 dB | +1.65 dB | +0.44 dB | −0.36 dB |
| D — **Z-SPECTRA** | +0.03 dB | +1.57 dB | +0.16 dB | −0.35 dB |

Uncoordinated, the air gives back most of what the suppression removes at the resonance and lifts
the fricatives; coordinated, the resonance stays where the suppression put it relative to the lift
around it (+0.03 dB, against +1.14 dB with enhancement alone) while the air band keeps its lift.
Where the engine cuts more than 1 dB, the lift left on those bins is 0.05 dB (1.32 dB uncoordinated).

### Factory presets

Every factory preset was rendered on synthetic material of its family **with a resonance typical of
that family** (voice + 3.5 kHz; drums + a 900 Hz ring and 4.5 kHz harshness; bass + a 220 Hz boom;
a mix + 2.5 kHz; a harmonic tone + 2.8 kHz for instruments and sound design). All 255 produce finite
output with overall level changes between −0.6 and +0.2 dB (no flags).

- Presets aimed at their family's resonance cut it: Vocal – De-Essing Support 7 of 7, Vocal –
  Broadcast 6 of 7, Vocal – Harshness Control 5 of 7, Extreme Spectral 6 of 7 (deepest −5.2 dB).
- Air presets lift: Vocal – Air & Presence 6 of 7, Vocal – Bright Pop 7 of 7, Creative Air 7 of 7
  (up to +8 dB in Extreme Spectral).
- Three families do little on this material: **bass** presets in Balanced quality (a 23 Hz
  resolution cannot separate the harmonics of a 55 Hz bass: the same preset cuts the boom by 0.05 dB
  in Balanced and 1.0 dB in Ultra, and the bass presets' notes say so); **drum** presets on a ring
  that follows each hit (about −0.1 dB); the deliberately gentle **bus and mastering** presets on a
  dense mix.

Per-preset numbers are in Appendix A of the validation report. The presets have not been
auditioned by listeners yet.

### Latency and CPU

Latency is exact and reported to the host (verified by the tests for every mode at 44.1, 48 and
96 kHz). CPU: one core of the development machine, stereo, 512-sample blocks, 48 kHz
([PERF_v0.1.md](Research/Reports/PERF_v0.1.md)):

| Quality | Latency at 48 kHz | Typical load (linked, control + air + harmonics) | Worst case (50 % link, unmask sidechain, every module) |
|---|---|---|---|
| Eco | 1054 samples (22 ms) | 5.3 % | 7.6 % |
| Low Latency | 286 samples (6 ms) | 6.0 % | 9.1 % |
| Balanced | 2078 samples (43 ms) | 7.9 % | 13.1 % |
| High Quality | 2078 samples (43 ms) | 11.1 % | 20.5 % |
| Ultra | 4126 samples (86 ms) | 13.6 % | 32.7 % |

At 88.2/96 kHz the FFT doubles (same milliseconds), at 176.4/192 kHz it quadruples. None of the modes
is called "zero latency": all of them buffer.

## Installation (Windows)

1. Download `ZYGOTE-SPECTRAIR-v0.1.0-windows-x64-VST3.zip` from the
   [Releases](https://github.com/ZygoteCode/ZYGOTE-SPECTRAIR/releases) page and check it against
   `SHA256SUMS.txt`.
2. Copy the whole **`ZYGOTE SPECTRAIR.vst3`** folder to `C:\Program Files\Common Files\VST3\`
   (administrator rights are needed for that folder).
3. Rescan plug-ins in your host. The plug-in appears as **ZYGOTE SPECTRAIR** by **ZygoteCode**, category
   Fx | EQ. An optional stereo sidechain input is available.

A standalone application is in `ZYGOTE-SPECTRAIR-v0.1.0-windows-x64-Standalone.zip`. The binaries are
not code-signed.

## Quick start

1. Pick a preset for your source (for example *Clear Lead Vocal* in Vocal – Natural Clarity, or
   *Mix Bus Transparent* in Mix Bus).
2. Turn on **Gain Match** (OUTPUT & MONITOR page) so that comparisons are not biased by loudness, and
   set **Depth** by ear.
3. Listen to **Delta** or **Reduction Only** to hear exactly what is removed.
4. Add **Mid Air** / **High Air** or **Harmonic Density** if the source needs it. If it gets too bright,
   lower the **Spectral Budget**.

## Operating modes

| Mode | Behaviour |
|---|---|
| Spectral Control | resonance control only |
| Spectral Enhance | air and harmonics only |
| Hybrid Intelligence | both, coordinated (default) |
| Vocal Integrity | for voice: character protection kept at 60 % or more |
| Instrument | for instruments |
| Mix Bus | limited moves (Max Cut ≤ 6 dB, Ceiling ≤ 3 dB, half the budget) |
| Creative Spectral | extreme settings allowed, budget ignored: not transparent by design |

Clicking a mode also loads its recommended settings; Ctrl+click changes only the strategy.

## Controls

**Main row:** Depth, Sensitivity, Detail (width of the correction around each resonance), Selectivity
(persistent resonances only ↔ short peaks too), Mid Air, High Air, Harmonic Density, Spectral Budget,
Mix, Output.

**RESONANCE:** Attack and Release (at 1 kHz; faster above, slower below), Max Cut (never exceeded),
Tilt (sensitivity tilted around 1 kHz), Low / High Limit, De-Ess, Detection Soft / Hard.

**AIR:** Excitation (drive of the harmonic generator), Ceiling (maximum lift), Dynamic (how much the
lift favours weak detail over strong peaks).

**INTELLIGENCE:** Character Preservation, Transient Protection, Sibilance Protection, Processing
Amount.

**SIDECHAIN & STEREO:** Sidechain Off / Key / Unmask, SC Amount, SC High-Pass / Low-Pass, Stereo Mode
L/R or M/S, Stereo Link.

**OUTPUT & MONITOR:** Monitor (Output, Delta, Reduction Only, Enhancement Only), Gain Match, Detector
Drive, Copy / Paste.

**Header:** presets (categories, favourites, save), A/B, Undo / Redo, Quality, Bypass (click-free, keeps
the latency).

The user manual is in [docs/USER_MANUAL.md](docs/USER_MANUAL.md) (Italian).

## Presets

255 factory presets in 36 categories: the 35 categories of the specification (vocal styles from
Natural Clarity to De-Essing Support, drums, overheads, cymbals, percussion, bass, guitars, piano,
strings, brass, synth, buses, mastering, sound design, creative air, extreme spectral, sidechain,
restoration support) plus 10 reference presets. They are generated by
[Presets/Authoring/factory_presets.py](Presets/Authoring/factory_presets.py) from a category base and
the changes each preset needs for its goal; the generator checks every value against the parameter
ranges. Every preset carries a description, intended source, objective, mode, intensity, limitations
and notes, shown in the preset browser. User presets are saved to `Documents\ZYGOTE SPECTRAIR`.

## Technical specifications

| | |
|---|---|
| Formats | VST3, standalone (Windows x64) |
| Channels | mono or stereo in/out (same count), optional stereo sidechain |
| Sample rates | 44.1–192 kHz (FFT size scales with the rate) |
| Latency | 286 to 4126 samples at 48 kHz depending on quality; reported to the host |
| Parameters | 37, automatable; session state with defaults for parameters missing from older sessions |
| DSP | own real FFT, STFT with weighted overlap-add, 2× oversampled ADAA harmonic generator |
| Real-time safety | no allocation, lock or I/O on the audio thread; denormals flushed |

## Building from source

Requirements: Windows 10/11 x64, Visual Studio with the C++ desktop workload (MSVC, CMake and Ninja
come with it; developed with Visual Studio 2026), PowerShell, Git. Python 3.11+ (numpy, scipy) only
for the research harness.

```powershell
git clone https://github.com/ZygoteCode/ZYGOTE-SPECTRAIR.git
cd ZYGOTE-SPECTRAIR
.\scripts\fetch_dependencies.ps1     # JUCE 9.0.7 and Catch2 3.16.1 into External/
.\scripts\build.ps1                  # Release build + all tests
.\scripts\package_release.ps1        # zips + SHA256SUMS into dist/
```

Artefacts: `build\release\Source\Plugin\ZygoteSpectrair_artefacts\Release\VST3\ZYGOTE SPECTRAIR.vst3`
and `...\Standalone\ZYGOTE SPECTRAIR.exe`.

## Testing and measurement

- `.\scripts\build.ps1` runs all 31 test cases (`ctest`): FFT against a direct DFT, STFT
  reconstruction and latency, fast-math accuracy, exact latency per mode and sample rate, resonance
  selectivity, level independence, Max Cut, block-size invariance and zero allocations, harmonic
  generator (aliasing and orthogonality to its input), budget, M/S mono compatibility, keyed
  sidechain, delta monitoring, plug-in parameters, state, bypass, bus layouts, all factory presets,
  and loading the built VST3 through JUCE's VST3 host code.
- Offline renderer `build\release\Tools\spectrair_render.exe` (`--in`, `--out`, `--sc`,
  `--set key=value`, `--telemetry`, `--curves`) and the Python harness in `Research/Python`
  (signals, metrics, ERB-band evaluation) reproduce every number in the reports:
  `Research/Experiments/v01_validation.py` writes the validation report,
  `build\release\Tools\spectrair_perf.exe` the CPU report.
- To include the VocalSet measurements, set `SPECTRAIR_VOCALSET` to a local copy of the dataset.

## Project structure

```
Source/DSP/          FFT, STFT, windows, smoothing, filters, scales, fast math
Source/Engine/       Z-SPECTRA: ZAPE, ZRCS, ZTCE, ZHRE, ZSB and the engine
Source/Parameters/   parameter layout and conversion to engine settings
Source/Plugin/       JUCE processor and editor
Source/UI/           look and feel, controls, spectral display, preset bar
Source/Presets/      preset manager
Presets/             factory presets (JSON) and their generator
Tools/               offline renderer, UI snapshot, performance tool
Tests/               unit and integration tests (Catch2)
Research/            Python harness, experiments, reports
docs/                research, architecture, mathematics, validation, decisions, manual (Italian)
```

## Documentation

The engineering documentation is in Italian:

- research: [competitive analysis](docs/research/competitive_analysis.md),
  [scientific literature](docs/research/scientific_literature.md),
  [user pain points](docs/research/user_pain_points.md);
- [architecture](docs/architecture/z_spectra_architecture.md),
  [technical roadmap](docs/architecture/technical_roadmap.md),
  [DSP formulation](docs/mathematics/dsp_formulation.md),
  [benchmark strategy](docs/validation/benchmark_strategy.md);
- [development log](docs/DEVELOPMENT_LOG.md), with every error found and how it was found;
- decisions: [licensing](docs/decisions/licensing.md), [patents](docs/decisions/patents.md).

## Known limitations

- Tuned and validated on synthetic material and a few real spoken excerpts; **no listening tests yet**,
  no competitor benchmarks, presets designed and checked objectively but not auditioned.
- **Wide resonances** (wider than about 1.5 ERB, e.g. Q 3 at 2 kHz) are not detected; use an EQ or Tilt.
  A multi-scale detector is on the roadmap.
- Stable formants look like resonances: Character Preservation and Selectivity protect them, a high
  Depth reduces them (worst ERB band −1.4 dB on one of the spoken excerpts with default settings).
- Moving resonances are protected as character with the default settings (see above).
- Low Latency mode has a frequency resolution of about 187 Hz at 48 kHz and works mainly above 1 kHz.
  Balanced and High Quality (23 Hz) cannot separate the harmonics of low bass notes: use **Ultra** for
  bass and low-mid resonances.
- Short rings that follow each drum hit are reduced only lightly (the detector favours sustained
  resonances); lowering Selectivity helps a little.
- With a loud, pure tone in the high band (for example −10 dBFS at 4 kHz) and Harmonic Density at
  100 %, weak components next to it can still lose about 0.2 dB (cross-compression of the shaper).
- Windows x64 only; VST3 and standalone; binaries not signed. Not yet checked with pluginval.

## Independence and patents

ZYGOTE SPECTRAIR is an independent design. It contains no code, presets, graphics or other material
from other products; product names appear only in the research documents, for comparison, and
belong to their owners. Patents in this field were read during the research phase and the design
was chosen to avoid the methods they claim; the reasoning is in
[docs/decisions/patents.md](docs/decisions/patents.md). This is an engineering note, not legal advice.

## License

ZYGOTE SPECTRAIR is free software under the **GNU Affero General Public License v3.0** (see
[LICENSE](LICENSE)). It is built with JUCE, used under the AGPLv3, and tested with Catch2 (BSL-1.0);
see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). VST is a trademark of Steinberg Media
Technologies GmbH.

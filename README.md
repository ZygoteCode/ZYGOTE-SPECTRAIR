# ZYGOTE SPECTRAIR

**An original intelligent spectral processor — VST3, C++20, JUCE.**
Resonance control, spectral air and harmonic enhancement in **one coordinated engine**: it finds the
peaks that stick out of their neighbourhood and reduces them dynamically, lifts presence and air
where the source lacks them, adds band-limited harmonics, and keeps the three from fighting each
other under a single spectral budget.

![ZYGOTE SPECTRAIR user interface](docs/images/spectrair_ui_v0.4.png)

> **Status: v0.4.0.** The engine is verified by 105 automated test cases and by objective
> measurements on labelled synthetic material, spoken and sung excerpts of VocalSet and read speech of
> PTDB-TUG (validation reports of [v0.4](Research/Reports/VALIDATION_v0.4.md), [v0.3](Research/Reports/VALIDATION_v0.3.md)
> and [v0.2](Research/Reports/VALIDATION_v0.2.md), each against the version before on the same signals). Since v0.4 it is
> also **measured against seven other products** on the same files, at equal loudness and equal reduction
> ([COMPETITORS_v0.4.md](Research/Reports/COMPETITORS_v0.4.md), versions and limits included). It has **not** been
> validated with listening tests or tested in a wide range of DAWs. Feedback is welcome.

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
  neighbouring peaks (excluding itself), so a harmonic series with a natural slope is left alone and
  only the peaks that stick out are reduced. Soft detection is independent of the input level; Hard
  detection adds an absolute threshold, like a dynamic EQ.
- **Four time and frequency scales.** A long analysis for the low band separates the partials of bass
  notes; bumps of the long-term spectrum reveal fixed resonances; Detail below 50 % finds wide ones;
  Selectivity above 50 % finds the rings that return with every drum hit, and compares the notes of a
  melody with each other to find the resonance of a body, a cabinet or a room.
- **Only what is audible.** A masking model leaves alone the resonances that the rest of the signal
  covers.
- **Character protection.** Formants are tracked on voices and protected; peaks that move are treated
  as character; the tone of a drum is not taken for a ring unless you ask for rings; transients can be
  protected separately.
- **Six bands in the display.** Drag a node to set where and how strongly the detector listens, give each
  band its own depth, focus, attack and release, and listen to exactly what it removes.
- **Dynamic air.** Mid Air and High Air lift weak detail more than strong peaks, less on sources that
  are already bright, and not at all on sibilants or on the noise floor.
- **Harmonics only.** The generator works above 3 kHz at four times the sample rate with
  antiderivative anti-aliasing; **Timbre** goes from odd to even harmonics; its output is decorrelated
  from its input, so it adds harmonics without changing the frequencies that are already there.
- **Restore.** Finds where the band of a lossy file or an old recording ends and generates new content
  above it, following the slope of the recording.
- **It learns the whole song.** LEARN SONG while the song plays once, or from its file: fixed resonances are
  then cut from the first note, wherever playback starts, and two bounces are bit-identical. On voices a
  whole song tells a resonance from the formant of a held note. Saved with the session.
- **It moves towards a reference you like.** Load a recording: its average tonal balance is compared with the
  song's, once, and a fixed curve (amount and range up to you) brings the output closer. It never follows
  the notes.
- **LEARN tries dozens of settings on your audio.** Eight seconds are captured, every candidate runs through
  the real engine in the background, and up to three are proposed: light, natural, firm. You choose.
- **Six quality modes**, from Ultra to **Zero Latency** (0 samples: filters driven by the analysis,
  for playing live and for the stage). Resonances it has already heard wait in the filters for the next note.
  **Low Latency** (6 ms) uses the same filters with the analysis 6 ms ahead: fine cuts, as in Balanced.
- **Surround up to 9.1.6.** Any discrete layout up to 16 channels: mirrored pairs share one analysis (or all channels, or
  each on its own), the LFE is left alone, loudness uses the BS.1770 channel weights.
- **Instances that talk.** Put instances in a Link Group and give each a role (Lead, Support, Background): each one makes
  room where the more important ones play, and only there. Bounces repeat, whatever order the host renders tracks in.
- **Tonal Focus** cuts only the part of each frequency that sustains: attacks, consonants and noise keep their level
  (drum rings removed with the attacks moved by 0.03 dB).
- **A detector trained on voices** weighs the cuts of the rules on singers and speakers: less where the voice is
  natural, more where a resonance was added. It never sets a cut of its own.
- **Surgical Bass** (optional): below 250 Hz, cuts a few hertz wide from the long low-band analysis.
- **Honest comparison tools:** gain match at equal loudness (BS.1770), LUFS and true-peak-limited
  output, A/B with **morphing**, Delta, Reduction Only, Enhancement Only.
- **271 factory presets** with search, tags, audition and compare; tuned by measurement, not by ear.
- **Coordination and budget** (above), Mid/Side with separate balance for cuts and air, adaptive
  stereo link, sidechain Key and Unmask, keyboard control of the display, colour-blind safe palette.
- **Deterministic and real-time safe:** no allocation, lock or I/O on the audio thread, the same result
  for every block size (both are tests).

## How it works

The engine is called **Z-SPECTRA**. All spectral processing happens in one STFT (weighted
overlap-add, sqrt-Hann analysis and synthesis, perfect reconstruction); a longer analysis of the low
band and a formant tracker listen in parallel, and the harmonic generator runs in the time domain with
its latency compensated.

| Subsystem | Role |
|---|---|
| **ZAPE** — analysis | smoothed spectrum, peaks with a soft quality, leave-one-out excess over neighbouring peaks, persistence that advances with the programme, long-term bumps and note profile, 8192-point low-band analysis, formant tracking (LPC), tonality, presence against the noise floor, onsets, sibilance |
| **ZRCE / ZRCS** — resonance control | evidence, threshold with a soft or hard knee, confirmation of fixed resonances (with rules of its own for voices), bands, tilt, depth, protections, audibility weight, tilted Max Cut |
| **ZRM** — reference match | long-term spectra of song and reference (gated), one correction curve computed once, fixed bells a third of an octave apart on the output |
| **ZLS** — LEARN search | runs the engine over captured audio with 64 to 88 candidate settings and probe resonances; proposes three |
| **ZTCE** — time and frequency control | 0.25 ERB frequency smoothing, attack and release that are faster in the highs and slower in the lows, slew limits; in Zero and Low Latency, twelve state-variable bells that follow the curve (Surgical Bass: more bells from the low-band analysis); Tonal Focus: median masks (7 frames × 17 bins) that weigh each cut by the tonal share of its bin |
| **ZLD** — learned detector | per half-ERB band, a 15 → 24 → 12 → 1 network on 15 features of the analysis gives the probability of an added resonance; on voices it scales the cut of the rules by 0.85 (0.5 + p) |
| **ZLINK** — instances that talk | a lock-free board in the host process: each instance publishes its spectrum on 20 ms frames of the timeline and reads those of its group 80 ms back; the Unmask rule makes room where higher roles play |
| **ZHRE** — harmonic reconstruction | dynamic spectral lift (Mid Air, High Air), band-limited harmonic generator, band restoration |
| **ZAPEI** — adaptive enhancement intelligence | less lift on bright sources and loud HF, none on sibilants or noise |
| **ZSCI** — coordination | no lift where the engine cuts (from 0.2 dB of cut, fully blocked at 1.5 dB) nor on a confirmed resonance while its cut rests, no harmonics over suppressed regions, mode strategies |
| **ZSB** — spectral budget | one cost J = dᵀWd over resonance, brightness, harmonics, transients and stereo; enhancement scaled first, then reduction |

With more than two channels the channels form groups (mirrored pairs by default) that share one analysis and one cut;
the LFE only gets the latency and the output stage.

The full description, with every formula and constant, is in
[docs/mathematics/dsp_formulation.md](docs/mathematics/dsp_formulation.md) (Italian).

## Measured results

Every number comes from the production DSP through the offline renderer, on signals of the reports
([v0.4](Research/Reports/VALIDATION_v0.4.md), [v0.3](Research/Reports/VALIDATION_v0.3.md),
[v0.2](Research/Reports/VALIDATION_v0.2.md)): 48 kHz, outputs aligned by the reported latency. Synthetic material is
labelled and seeded: it shows what the engine does to known signals and does not replace listening tests.

### Against other products (v0.4.0)

Measured by the developer on one machine, through one offline VST3 host, at equal loudness (BS.1770) and with every
product swept over its own amount; values interpolated where each product reaches the same reduction as ZYGOTE SPECTRAIR.
Products and versions: oeksound soothe2 1.1.2 and spiff 1.3.0, iZotope Ozone 12.0.2 (Stabilizer, Clarity, Exciter) and
Neutron 5.1.0 (Sculptor, Exciter), FabFilter Pro-Q 4.1.1 and Pro-DS 1.3.1, Slate Digital Fresh Air 1.1.7. Method, every
table and the limits: [COMPETITORS_v0.4.md](Research/Reports/COMPETITORS_v0.4.md). Product names are trademarks of their
owners, used only to identify what was measured.

| 22 held-out voices with an added +10 dB resonance, same catch (−0.71 dB) | Worst band of the clean voice | 200–3000 Hz | Flutter |
|---|---|---|---|
| **ZYGOTE SPECTRAIR 0.4.0**, Balanced, defaults | **−1.15 dB** | **−0.76 dB** | 0.24 |
| Ozone 12 Stabilizer (mode 1 / mode 0) | −1.24 / −1.31 dB | −0.94 / −1.26 dB | 0.44 / 0.94 |
| FabFilter Pro-Q 4, spectral dynamics (with / without tilt) | −1.54 / −1.75 dB | −1.54 / −1.75 dB | 0.19 / 0.23 |
| oeksound soothe2, soft | −1.74 dB | −1.09 dB | 0.33 |
| Neutron 5 Sculptor, Vocals/Dialogue | −3.05 dB | −3.05 dB | 1.73 |

- **Speech** is where the difference is largest (worst band of the clean voice: spoken −0.72 dB against −1.85 to −3.19,
  read −0.50 against −1.79 to −2.71). **Singing is not**: on held notes ZYGOTE SPECTRAIR changes the clean voice more than
  the others (−2.11 dB against −0.75 for Stabilizer and −0.89 for soothe2) and catches less; with vibrato it is in the
  middle.
- **Strongest reduction** of the added resonance at Depth 100 %: −1.14 dB, against −2.09 (Stabilizer), −2.67 (Pro-Q 4)
  and −1.43 (soothe2).
- **De-essing**, same reduction of the sibilants (−2.64 dB): Pro-DS moves the vowels less (−0.17 against −0.33 dB),
  ZYGOTE SPECTRAIR the region below 4 kHz (−0.06 against −0.19 dB).
- **Drum rings**: the only product measured that removes 2 dB of an added ring; with Tonal Focus at 100 % the attacks
  move by −0.03 dB. At −1 dB, which soothe2 also reaches, the attacks move by −0.01 against −0.49 dB.
- **Air**: much less lift (up to +1.5 dB on these bright voices, against +8 for Clarity and +18 for Fresh Air). Per dB of
  lift it raises the noise floor less (+0.80, against +1.03 to +1.55) and the 2–5 kHz band more (+0.57, against +0.09
  to +0.25); at the same lift Ozone 12 Exciter raises noise, sibilants and that band less.
- sonible smart:EQ 4 could not be measured (its learning does not start in an offline host). This is not a listening
  test; a blind listening page is in `Research/Experiments/v04_listening.py`.

### New in v0.4.0

![Link & Surround page: this instance makes room for a lead in its group](docs/images/spectrair_link_v0.4.png)

| | Before (v0.3) | v0.4 |
|---|---|---|
| **Low Latency**, held-out voices, net catch of an added resonance (spoken / read / sung straight / vibrato) | −0.52 / −0.64 / −0.22 / −0.26 dB | −1.09 / −1.27 / −0.55 / −0.49 dB |
| **Learned voice**, held-out singers and readers, worst band of the clean voice (vibrato / straight / spoken / read) | −1.69 / −2.72 / −1.02 / −0.70 dB | −1.45 / −2.65 / −0.97 / −0.70 dB |
| **De-Ess** 50 %, sibilants / vowels (5–11 kHz) | −2.66 / −0.48 dB | −2.64 / −0.33 dB |
| **Tonal Focus** 100 %, drum loop with a ring: attacks / ring | −0.27 / −1.92 dB (0 %) | −0.01 / −1.76 dB |
| **Surgical Bass**, body resonance at 165 Hz of a guitar line / of a bass line | −1.91 / −0.80 dB (off) | −2.98 / −1.43 dB |
| **Harmonics**, 44.1 kHz, Excitation 100 %: alias of a 14.1 kHz tone (ANMR) | −3 dB | −66 dB |
| **Zero Latency**, CPU of one core, typical case, same machine and load | 7.7 % | 7.0–7.3 % |

- The learned detector was trained on eight singers and twelve readers that are used neither for tuning nor for these
  checks. On people it never saw it tells an added resonance from a clean band with an ROC area of 0.71, against
  0.51–0.55 for the rules' own measures. Its catch grows in all four groups; between 200 and 3000 Hz the clean voices
  move up to 0.08 dB more.
- Surgical Bass also cuts deeper where a melody keeps returning to a note (worst false cut on clean lines −1.41 →
  −2.01 dB): it is an option.
- Sessions of v0.3 load with the new options off and sound the same in Eco, Balanced, High Quality and Ultra unless they
  use De-Ess or Harmonics (30 cases, bit for bit).

### New in v0.3.0

![Song & Reference page](docs/images/spectrair_song_v0.4.png)

| | Before (v0.2) | v0.3 |
|---|---|---|
| **Song profile**: cut in the first 100 ms after playback starts, share of the settled cut (gliding tone / pink noise / synthetic voice) | 1 / 11 / 5 % | 124 / 166 / 82 % |
| the same passage, playback started at two points: mean difference of the cut in the first 100 ms | 2.0–3.6 dB | 0.9–2.2 dB |
| sung straight tones, profile from other songs of the same singer: net cut of a resonance / change of the untouched voice, worst band | −0.56 / −2.06 dB | −0.77 / −1.67 dB |
| **Zero Latency**: a note after a pause, known resonance at 3 kHz, first 10 ms (settled −3.55 dB) | −0.17 dB | −1.78 dB |
| Zero Latency, share of Balanced's cut missed on voices never used for tuning | 7.5–12.3 % | 5.1–8.1 % |
| **Reference match** at 100 %, voice against the same song with a known EQ: distance from its balance | 1.78–1.80 dB | 0.49–0.87 dB |
| **LEARN**, light proposal, read speech, learned on one recording and judged on another: net cut / change of the untouched voice (worst band) | −0.64 / −0.28 dB | −1.48 / −0.86 dB |

- The profile helps resonances that are always there. Where one shows only on some notes (a plucked line at 900 Hz, a
  bass line at 220 Hz) the cut still builds up over up to a second.
- Zero Latency catches 4–40 % more on voices for up to 0.21 dB more change in their worst band.
- Matching another song of the same singer: 1.61–2.58 → 1.16–1.52 dB of distance. It is a fixed equaliser: hiss in the
  same band rises as much as the voice does.
- On singing the light LEARN proposal removes 15–20 % more with less change between 200 Hz and 3 kHz; what
  changes more are the bumps near 7 and 11 kHz that almost all VocalSet recordings carry.
- In Balanced nothing changes: the 86 regression cases move by less than 0.05 dB from v0.2.0.

### v0.2.0: resonance control

Change of level at the resonance, default settings (Depth 50 %) unless noted. *Clean*: the worst band
of the same signal without the resonance.

| Signal | v0.1 (dB) | v0.2 (dB) | v0.2 Zero Latency (dB) |
|---|---|---|---|
| 200 Hz harmonic tone, +12 dB Q15 at 3 kHz | −2.07 | −4.22 | −4.36 |
| the same, Depth 100 %, Sensitivity 60 % (clean: 0.00) | −5.13 | −8.78 | −9.09 |
| pink noise, +12 dB Q15 at 3 kHz | −0.78 | −2.33 | −2.38 |
| synthetic voice, +10 dB Q12 at 3.5 kHz | −1.73 | −2.94 | −2.98 |
| the same voice, clean, Vocal Integrity | −0.63 | −0.39 | −0.25 |
| **wide** resonance, +8 dB Q3 at 5 kHz, Detail 0 | 0.00 | −5.93 | −5.95 |
| 55 Hz **bass**, boom +9 dB Q8 at 220 Hz | −0.05 | −3.59 | −4.44 |
| plucked line, body resonance +10 dB at 165 Hz, Selectivity 75 % | −0.04 | −2.21 | — |
| **drum ring** at 900 Hz, ring settings | −0.02 | −2.23 | −2.17 |
| clean drum loop, worst band | −0.02 | −0.08 | −0.03 |
| weak resonance masked by a loud band | −0.31 | 0.00 | 0.00 |
| the same weak resonance on its own | −1.36 | −3.68 | −4.02 |

### v0.2.0: real voices (Vocal Integrity, default)

44 recordings of 20 people, half of whom were never used to tune the detector. *Untouched*: worst ERB band of the
original recording, 150 Hz–16 kHz. *Vowels*: the same, 200 Hz–3 kHz only. *Net cut*: change at an added +10 dB Q12
resonance (mean of five frequencies) minus the change of the original in the same band. *v0.1 at the same cost*: its net
cut with Depth set so that it changes the untouched recordings as much as v0.2 does. v0.1 → **v0.2**, dB.

| Material | Files | Untouched | Vowels | Net cut | v0.1 at the same cost |
|---|---|---|---|---|---|
| speech (VocalSet) | 12 | −0.86 → **−0.69** | −0.44 → **−0.35** | −0.59 → **−0.72** | −0.47 |
| reading (PTDB-TUG) | 8 | −0.40 → **−0.30** | −0.18 → **−0.19** | −0.43 → **−0.56** | −0.31 |
| singing, straight tones (VocalSet) | 12 | −1.92 → **−2.05** | −1.49 → **−1.38** | −0.53 → **−0.56** | −0.56 |
| singing, vibrato (VocalSet) | 12 | −1.32 → **−1.20** | −0.99 → **−0.66** | −0.48 → **−0.44** | −0.43 |

**Speech** improves on both sides: more of the resonance goes, less of the voice. On **singing** the two versions are
on a par, with less change where the vowels live: the upper formants of a singer stay in place and are as narrow as a
resonance, and no rule tried here tells them apart. Resonances below 700 Hz are caught only partly, because the first
formants live there. The people never used for tuning give the same picture, except on straight tones, where v0.2 is
slightly worse than v0.1 (untouched −2.12 → **−2.32**, net cut −0.48 → **−0.42** dB).

*In Hybrid and on instruments the same settings cut about twice as much as in v0.1: lower Depth to get the old amount
in old sessions. In Vocal Integrity the amount is about the same.*

VocalSet: Wilkins, Seetharaman, Wahl, Pardo, ISMIR 2018 (Zenodo 1442513), CC BY 4.0. PTDB-TUG: Pirker,
Wohlmayr, Petrik, Pernkopf, Interspeech 2011, ODbL 1.0. Local copies, for measurement only; not
distributed.

### v0.2.0: harmonics, restoration, artefacts

- **Aliasing** (sine at amplitude 0.5, Density and Excitation 100 %, 20 Hz–20 kHz): −78 to −88 dB from
  3.5 to 15 kHz. **Correction:** the v0.1 page gave less than −104 dB at 1, 3.5, 6 and 12 kHz. At 1, 6 and
  12 kHz the aliases fall exactly on harmonics and do not show: at 12.007 kHz v0.1 measures −67 dB with the
  same settings, and −50 to −61 dB from 7 to 15 kHz at full drive. The A-weighted noise-to-mask ratio of v0.2 stays below −10 dB, the published
  limit of audibility, except at 14 kHz with maximum Excitation at 44.1 kHz (−3 dB).
- **Timbre**: even against odd harmonics from only odd (0 %) through −8 dB (25 %, the v0.1 sound) to
  +7 dB (100 %).
- **Restore**: bands cut at 9, 12 and 15 kHz are rebuilt within 3 dB of the original level; a naturally
  dark recording is not touched.
- **Musical noise** (Uemura's kurtosis ratio, noise through the gains the programme asks for; 0.45 is one point on that
  paper's 0–4 scale): at most +0.07 with default settings in any quality mode. With Depth 100 % and Sensitivity 80 % on
  singing it reaches +0.42 in Balanced and +0.81 in Ultra: cuts that follow the notes. A screening value, not
  validated on resonance suppressors.
- **Loudness** within 0.03 LU of the EBU Tech 3341 signals; the true-peak limiter holds a −1 dBTP
  ceiling within 0.1 dB.
- **Coordination**: a voice with a resonance at 6 kHz, resonance control and air together. As two processors in
  series the air gives back 1.4 of the 2.0 dB taken from the resonance; coordinated it gives back 0.0, and the
  air around it is the same (+1.7 against +1.8 dB at 9–14 kHz).

### Latency and CPU

Exact and reported to the host (tested in every mode at 44.1, 48 and 96 kHz). CPU: one core of the development machine
(AMD Zen 2), stereo, 48 kHz. The v0.3.0 figures come from a quiet machine ([PERF_v0.3.md](Research/Reports/PERF_v0.3.md));
v0.4 had to be measured while other programs were running, side by side with v0.3.0, so it is given as a ratio
([PERF_v0.4.md](Research/Reports/PERF_v0.4.md)).

| Quality | Latency at 48 kHz | Typical load, v0.3.0 | v0.4 / v0.3.0 | Worst case, v0.3.0 | v0.4 / v0.3.0 |
|---|---|---|---|---|---|
| Eco | 1060 samples (22 ms) | 2.2 % | 1.07 | 5.8 % | 1.08 |
| Low Latency | 292 samples (6 ms) | 4.7 % | 0.99 | 9.9 % | 1.38 |
| Balanced | 2116 samples (44 ms) | 3.9 % | 1.05 | 10.0 % | 1.00 |
| High Quality | 2116 samples (44 ms) | 5.7 % | 1.07 | 15.4 % | 1.02 |
| Ultra | 4164 samples (87 ms) | 6.1 % | 1.03 | 16.6 % | 1.04 |
| Zero Latency | 0 samples (0 ms) | 5.1 % | 0.97 | 13.6 % | 0.98 |

Up to about ±5–8 % is what the busy machine showed between runs of identical code. Low Latency's worst case now costs as
much as Zero Latency's: it runs the same filters. Surround, Balanced, on the busy machine: 5.1 about 2.7 times, 7.1.4 5.2
times and 9.1.6 7.4 times the stereo load (one analysis per group of channels).

At 88.2/96 kHz the FFT doubles (same milliseconds), at 176.4/192 kHz it quadruples. The true-peak limiter
adds 1.8 ms. *Zero Latency* buffers nothing: what it has already heard waits in the filters, a strong new
resonance is cut within about 20 ms (50 in v0.2), weaker ones a little later; transients pass.

## Installation (Windows)

1. Download `ZYGOTE-SPECTRAIR-v0.4.0-windows-x64-VST3.zip` from the
   [Releases](https://github.com/ZygoteCode/ZYGOTE-SPECTRAIR/releases) page and check it against
   `SHA256SUMS.txt`.
2. Copy the whole **`ZYGOTE SPECTRAIR.vst3`** folder to `C:\Program Files\Common Files\VST3\`
   (administrator rights are needed for that folder).
3. Rescan plug-ins in your host. The plug-in appears as **ZYGOTE SPECTRAIR** by **ZygoteCode**, category
   Fx | EQ. It works on mono, stereo and discrete surround tracks up to 9.1.6; an optional stereo
   sidechain input is available.

A standalone application is in `ZYGOTE-SPECTRAIR-v0.4.0-windows-x64-Standalone.zip`. The binaries are
not code-signed.

## Quick start

1. Click the preset name, type what you are working on ("vocal harsh", "snare ring"), and walk through
   the results with the arrow keys. **COMPARE AS B** puts a preset next to what you had.
2. Or press **LEARN** (INTELLIGENCE page) during a typical part: after eight seconds and a short search it offers
   **LIGHT**, **NATURAL** and, when it removes clearly more, **FIRM**; click one (one undo step).
3. Turn on **Gain Match** (OUTPUT & MONITOR page) so that comparisons are not biased by loudness, and set
   **Depth** by ear.
4. Listen to **Delta** or **Reduction Only** to hear exactly what is removed.
5. The display marks the resonances being cut with frequency and note. Double-click on a problem
   frequency to add a band there.
6. Add **Mid Air** / **High Air** or **Harmonic Density** if the source needs it. If it gets too bright,
   lower the **Spectral Budget**.
7. For a finished song, open **SONG & REFERENCE**: **LEARN SONG** and play it once (or **FROM FILE**); from then on the
   first notes are cut too. If you like the balance of another recording, **LOAD REFERENCE**.
8. Several tracks fighting for the same space: on **LINK & SURROUND** put their instances in one **Link Group**, make the
   most important one **Lead** and the others **Support** or **Background**, and set **Make Room**.

## Operating modes

| Mode | Behaviour |
|---|---|
| Spectral Control | resonance control only |
| Spectral Enhance | air, harmonics and restoration only |
| Hybrid Intelligence | everything, coordinated (default); the more it recognises a voice, the more it works like Vocal Integrity |
| Vocal Integrity | for voice: tracked formants, character protection at 60 % or more, a higher threshold with a steeper cut |
| Instrument | for instruments |
| Mix Bus | limited moves (Max Cut ≤ 6 dB, Ceiling ≤ 3 dB, half the budget) |
| Creative Spectral | extreme settings allowed, budget ignored: not transparent by design |

Clicking a mode also loads its recommended settings; Ctrl+click changes only the strategy.

## Controls

**Main row:** Depth, Sensitivity, Detail (narrow ↔ broad corrections; below 50 % wide resonances too),
Selectivity (persistent resonances only ↔ short peaks too), Mid Air, High Air, Harmonic Density,
Spectral Budget, Mix, Output.

**RESONANCE:** Attack and Release (at 1 kHz; faster above, slower below), Max Cut (never exceeded) and
Max Cut Tilt, Tilt (sensitivity tilted around 1 kHz), Low / High Limit, De-Ess, Detection Soft / Hard, Surgical Bass.

**BANDS:** six bands with Frequency, Sensitivity, Depth, Focus (width), Attack, Release and LISTEN (only what
that band removes).

**AIR & RESTORE:** Excitation, Timbre (odd ↔ even harmonics), Ceiling, Dynamic, Restore, Restore From /
Auto.

**INTELLIGENCE:** Character, Transients, Sibilance, Audible Only, Amount, Tonal Focus, Learned voice; LEARN with its three
proposals (tooltips show the values).

**SONG & REFERENCE:** LEARN SONG, FROM FILE (WAV, AIFF, FLAC, OGG, MP3; or drop it on the left half of the window),
Use, CLEAR; LOAD REFERENCE (or drop it on the right half), Match Amount, Match Range, CLEAR. The dashed line in the
display is the match. Both live in the session, not in presets or A/B.

**SIDECHAIN & STEREO:** Sidechain Off / Key / Unmask with amount and filters, L/R or M/S, Stereo Link,
Adaptive link, M/S Depth and M/S Air (Mid ↔ Side balance of cuts and air).

**OUTPUT & MONITOR:** Listen (Output, Delta, Reduction Only, Enhancement Only), Limiter (Off, Soft Clip, True
Peak) and ceiling, Gain Match, Detector Drive, A ↔ B morph, Copy / Paste, colour-blind safe palette, reset
of the integrated loudness.

**LINK & SURROUND:** Link Group (Off, A–H), Role (Lead, Support, Background), Make Room; Surround Link (Pairs, All,
Each) on tracks with more than two channels. These belong to the session, not to presets or A/B; the dashed shape in
the display is what an instance makes room for. Instances must run in the same process of the host.

**Display:** drag band nodes and the limit lines; wheel over a node: focus; double-click: add or switch off
a band; right-click: menu; Ctrl + wheel: zoom, Shift + wheel: move, double-click on the frequency axis:
reset; **HISTORY**: reduction and lift of the last eight seconds. Keyboard, with the display focused: 1–6
choose a band, Space switches it, arrows move it, + and − change its focus, L listens, H shows the history,
0 resets the zoom.

**Header:** preset browser, favourites, save, A/B, Undo / Redo, Quality, Bypass (click-free, keeps the
latency).

The user manual is in [docs/USER_MANUAL.md](docs/USER_MANUAL.md) (Italian).

## Presets

![Preset browser](docs/images/spectrair_browser_v0.4.png)

271 factory presets in 36 categories: vocal styles from Natural Clarity to De-Essing Support, drums,
overheads, cymbals, percussion, bass, guitars, piano, strings, brass, synth, buses, mastering, sound
design, creative air, extreme spectral, sidechain, restoration support, and 10 reference presets. They
are generated by [Presets/Authoring/factory_presets.py](Presets/Authoring/factory_presets.py) from a
category base and the changes each preset needs for its goal.

Each one was rendered on material of its family (voices spoken and sung), clean and with a +10 dB resonance in its
working range, and 113 of them were corrected to the target of their intensity ([per-preset
numbers](Research/Reports/PRESETS_v0.2.md)). Median cut of the resonance against the worst band of clean
material: Gentle 0.7 / 0.2 dB, Moderate 1.9 / 0.5, Strong 3.3 / 1.3, Extreme 5.1 / 2.4. Presets for
resonances below 350 Hz of a single line or voice do little on this material. **Nobody has listened to
them yet.** User presets are saved to `Documents\ZYGOTE SPECTRAIR`.

## Technical specifications

| | |
|---|---|
| Formats | VST3, standalone (Windows x64) |
| Channels | mono, stereo and discrete layouts up to 16 channels (5.1, 7.1, 7.1.4, 9.1.6…; not Ambisonics), in = out, optional stereo sidechain |
| Sample rates | 44.1–192 kHz (FFT size scales with the rate) |
| Latency | 0 to 4164 samples at 48 kHz depending on quality, + 88 with the true-peak limiter; reported to the host |
| Parameters | 101, automatable; session state with defaults for parameters missing from older sessions (Learned voice off for sessions of v0.3), plus the song profile and the reference |
| DSP | own real FFT (radix-4, AVX2 + FMA when the CPU has them, portable otherwise), STFT with weighted overlap-add, 4× oversampled ADAA harmonic generator, state-variable filter bank |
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

- `.\scripts\build.ps1` runs all 105 test cases (`ctest`): FFT against a double-precision reference on
  both instruction sets, every vectorised kernel against its portable version, STFT reconstruction, exact
  latency per mode and sample rate, resonance selectivity, level independence, Max Cut, low band, wide
  resonances, note profile, masking, formant tracking, restoration, block-size invariance and zero
  allocations, harmonic generator (aliasing, timbre, orthogonality to its input), budget, bands, loudness
  and limiter, monitor modes that add up to the output, filter-bank fit and sidebands, A/B and morphing,
  preset browser, LEARN, the song profile (first notes, repeatable bounces, session), the reference match, Zero
  Latency onsets, surround layouts and the LFE, instances that talk (groups, roles, timeline frames), Tonal Focus,
  Surgical Bass, the learned detector in old and new sessions, plug-in state, bypass, bus layouts, all factory presets,
  and loading the built VST3 through JUCE's VST3 host code.
- Offline renderer `build\release\Tools\spectrair_render.exe` (`--in`, `--out`, `--sc`,
  `--set key=value`, `--telemetry`, `--curves`, `--song`, `--reference`, `--learn`) and the Python harness in `Research/Python`
  (signals, metrics, ERB-band evaluation) reproduce every number in the reports:
  `Research/Experiments/v02_validation.py` writes the validation, preset and CPU reports,
  `v02_regression.py` compares two versions of the engine in ten seconds, `v02_voices.py` measures harm and
  catch on real speech and singing (tuning and held-out people apart), `v03_validation.py` writes the v0.3
  report from `v03_song_profile.py`, `v03_zero_latency.py`, `v03_reference.py` and `v03_learn.py`,
  `v02_presets.py --tune` tunes the presets, `spectrair_perf --profile` times the parts of the engine
  (`--case surround` for 5.1, 7.1.4 and 9.1.6). For v0.4: `v04_identity.py` (bit identity with the previous build in 30
  cases), `v04_competitors.py` with `spectrair_bench_host` (the comparison with other products; run only on a machine
  where they are licensed), `v04_learned.py` (dataset and training of the voice detector), `v04_notes.py`,
  `v04_exciter.py` and `v04_listening.py` (a blind listening page, built locally).
- Datasets are optional local copies: `SPECTRAIR_VOCALSET`, `SPECTRAIR_PTDB`.

## Project structure

```
Source/DSP/          FFT, STFT, SIMD kernels, filters, metering, limiter, scales, fast math
Source/Engine/       Z-SPECTRA: ZAPE, ZRCS, ZTCE, ZHRE, ZSB, ZRM, ZLS and the engine
Source/Parameters/   parameter layout and conversion to engine settings
Source/Plugin/       JUCE processor and editor
Source/UI/           look and feel, controls, spectral display, preset bar
Source/Presets/      preset manager, A/B slots and morphing
Presets/             factory presets (JSON) and their generator
Tools/               offline renderer, UI snapshot, performance tool, offline VST3 bench host
Tests/               unit and integration tests (Catch2)
Research/            Python harness, experiments, reports
docs/                research, architecture, mathematics, validation, decisions, manual (Italian)
```

## Documentation

The engineering documentation is in Italian:

- research: [competitive analysis](docs/research/competitive_analysis.md),
  [scientific literature](docs/research/scientific_literature.md),
  [techniques for v0.2](<docs/research/reports/Tecniche DSP per SPECTRAIR seconda versione.md>), notes for v0.3
  ([reference matching](<docs/research/research_notes/Riferimento e rilevazione rapida terza versione/reference_matching.md>),
  [fast detection and settings search](<docs/research/research_notes/Riferimento e rilevazione rapida terza versione/fast_detection_and_search.md>)),
  notes for v0.4 ([competitor usage and licences](<docs/research/research_notes/Gara concorrenti e quarta versione/competitor_usage.md>),
  [instances and surround](<docs/research/research_notes/Gara concorrenti e quarta versione/instances_and_surround.md>),
  [vocal resonance detection](<docs/research/research_notes/Gara concorrenti e quarta versione/vocal_detection.md>),
  [DSP quality](<docs/research/research_notes/Gara concorrenti e quarta versione/dsp_quality.md>),
  [tonal/transient split and learned detection](<docs/research/research_notes/Gara concorrenti e quarta versione/tsn_and_ml.md>)),
  [user pain points](docs/research/user_pain_points.md);
- [architecture](docs/architecture/z_spectra_architecture.md),
  [technical roadmap](docs/architecture/technical_roadmap.md),
  [DSP formulation](docs/mathematics/dsp_formulation.md),
  [benchmark strategy](docs/validation/benchmark_strategy.md);
- reports: [comparison with other products](Research/Reports/COMPETITORS_v0.4.md), validation
  ([v0.4](Research/Reports/VALIDATION_v0.4.md), [v0.3](Research/Reports/VALIDATION_v0.3.md)), CPU
  ([v0.4](Research/Reports/PERF_v0.4.md));
- [development log](docs/DEVELOPMENT_LOG.md), with every error found and how it was found;
- decisions: [licensing](docs/decisions/licensing.md), [patents](docs/decisions/patents.md).

## Known limitations

- Tuned and validated by measurement only: **no listening tests**, presets not auditioned. The comparison with other
  products is technical, made by the developer, with the versions listed there.
- **Singing with held notes** is the weak spot: a stable natural peak looks like a resonance, and the upper formants of a
  singer are the hardest case. The worst band of an untouched recording moves by about 2.5 dB at the defaults, more than
  with Ozone 12 Stabilizer or soothe2 at the same catch. Character, the limits and the bands are there to exclude such a
  region; the song profile helps.
- The strongest reduction it applies to a resonance on a voice is smaller than that of Stabilizer or Pro-Q 4 (about
  1.1 dB of an added +10 dB resonance at Depth 100 %, defaults otherwise).
- Air lifts little on sources that are already bright (by design) and raises the 2–5 kHz band more than other air
  processors do per dB of lift.
- Resonances of voices below 700 Hz are caught only partly (the first formants are protected).
- Selectivity above 50 % looks for rings and compares the notes of a melody. There it can take the tone of a snare
  for a ring (use Low Limit, as the ring presets do) and a note that a tune keeps coming back to for a resonance
  (−1.41 dB in the worst of nine such lines at Depth 60 %, −2.01 with Surgical Bass; the worst of all 33 clean lines,
  −1.97 dB, is a dense string line). A resonance heard only on some notes is cut from the second time one of them plays.
- Zero Latency has no lookahead: new cuts follow the signal, and transients pass untouched.
- Instances talk only within one process of the host (hosts that sandbox each plug-in keep them apart). Surround CPU
  grows with the number of channel groups.
- The song profile describes the song it was learned from: learn it again after a big change of the arrangement or the
  microphone.
- The reference match was measured with voices and noise, not with full mixes. Choose a reference of the same kind;
  bands that would need more than 12 dB are left alone.
- LEARN's proposals were judged with the measures it was built on, on other recordings than the ones it learned from.
- Restore invents plausible content from the octave below the cutoff (from 4 kHz upwards); it cannot
  bring back what was lost.
- The thresholds of the perceptual indicators come from noise reduction, loudspeaker and codec research.
- Without AVX2 the engine needs about 1.5 to 2.5 times the CPU.
- Windows x64 only; VST3 and standalone; binaries not signed. Not yet checked with pluginval.

## Independence and patents

ZYGOTE SPECTRAIR is an independent design. It contains no code, presets, graphics or other material
from other products; product names appear only in the research documents and in the measured comparison, and
belong to their owners. Other products were measured only through their audio output, on the machine where they are
licensed; their output was never used to train the voice detector. Patents in this field were read during the research phase and the design
was chosen to avoid the methods they claim; the reasoning is in
[docs/decisions/patents.md](docs/decisions/patents.md). This is an engineering note, not legal advice.

## License

ZYGOTE SPECTRAIR is free software under the **GNU Affero General Public License v3.0** (see
[LICENSE](LICENSE)). It is built with JUCE, used under the AGPLv3, and tested with Catch2 (BSL-1.0);
see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). VST is a trademark of Steinberg Media
Technologies GmbH.

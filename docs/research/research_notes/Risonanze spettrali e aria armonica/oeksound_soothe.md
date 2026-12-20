# oeksound soothe2 and soothe3: public-source dossier on dynamic resonance suppression (for ZYGOTE SPECTRAIR)

Research date: 2026-12-20. Status: complete (about 34 searches and fetches, plus local text extraction of the
official soothe2 PDF manual).
Current versions at research date: **soothe3 1.1.2** (16 Dec 2026) is oeksound's current product.
**soothe2 1.3.3** (15 May 2025) is the last soothe2 build. It is now a LEGACY product: its product page redirects
to soothe3. **soothe live** is a separate low-latency variant for live consoles.
Source tags: [OFFICIAL] oeksound product, support or changelog pages (including oeksound copy reproduced on KVR);
[MANUAL] oeksound user manuals; [REVIEW] press reviews and news; [PATENT] patent records; [INTERVIEW] quotes from
oeksound staff; [FORUM] user forums; [INFERENCE] our own reasoning, which is not a documented fact.
Scope rule: these notes cover documented behaviour only. No proprietary implementation is reproduced, and none is
presented as fact.

## Q1. How oeksound describes the processing, and what patents, papers and interviews reveal

### Takeaway
oeksound calls soothe a "dynamic resonance suppressor": it finds resonances on the fly and applies matching,
time-varying reduction only where and when it is needed. The curve on screen weights the detector's sensitivity
and is not an EQ.

Product pages never name the transform. Two oeksound patents and a 2021 founder interview do describe the
general approach:
- frame-based FFT magnitude spectra;
- the spectrum's overall shape is removed (high-pass filtering or detrending), so peaks stand out against their
  surroundings;
- the inverted result is turned into a minimum-phase filter via a Hilbert transform;
- that filter is applied by convolution.

No source confirms which shipping version implements which patent.

### Cited Findings
- [MANUAL] soothe2 "automatically detects resonances across the whole frequency range and applies reduction only
  to harsh and resonant parts of the signal, where and when needed". Stated uses: close-mic harshness, low-mid
  mud, "transparent de-esser", bass build-ups, on channels, busses and in mastering.
  — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [OFFICIAL] soothe3 "identifies problematic resonances on the fly and applies matching reduction automatically".
  "The reduction only kicks in when and where needed." It targets "shifting resonances automatically". Its
  algorithm was "redesigned to improve sound quality, performance, and flexibility", with "minimal artifacts".
  — [soothe3 product page](https://oeksound.com/plugins/soothe3)
- [MANUAL] soothe3 "detects resonant peaks and reduces them with a real-time dynamic filter". Filter curves are
  minimum phase by default, and linear phase is optional. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] soothe live "detects resonances by comparing them to neighboring frequency areas". The curve is a
  frequency weighting curve, not an EQ. This is the most explicit official statement of the detection principle.
  — [soothe live manual](https://oeksound.com/manuals/soothe-live)
- [MANUAL] The curve is an "inverse EQ or a sidechain EQ": "The process won't strictly follow the curve, but
  rather, it is more sensitive to the frequency areas that are 'boosted', and less sensitive to the frequency
  areas that are 'cut'." — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [MANUAL] soothe2: "Oversample calculates the reduction filter in higher frequency resolution". "Resolution
  adjusts the refresh rate of the resonance detection and filter updates". On high or ultra resolution it "will
  more often refresh the reduction filter it internally uses".
  — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [OFFICIAL] Oversampling FAQ:
  - "Soothe, Soothe2, and Soothe3 do not introduce non-linearities, so oversampling is not required to combat
    aliasing".
  - In soothe and soothe2, oversampling served for "'opening up' the lower frequencies for the processing to be
    more accurate in the low end".
  - In soothe3, "due to the complete redesign of the algorithm, oversampling is not needed at all".
  - "Resolution, or quality in Soothe3, dictates the refresh rate of the filters".
  — [oeksound FAQ: oversampling](https://oeksound.com/support/oversampling-in-soothe)
- [OFFICIAL] oeksound's soothe2 description (reproduced on KVR):
  - covers the full hearing range "down to 20 Hz";
  - keeps the original timbre with minimal artifacts;
  - the algorithm avoids the pre-ringing, crossover and summing artifacts common in dynamic EQs and multiband
    compressors.
  — [KVR soothe2 page](https://www.kvraudio.com/product/soothe2-by-oeksound)
- [MANUAL] Official soothe2 processing-pipeline diagram (manual appendix; image inspected):
  1. Main inputs, then optional M/S encode.
  2. Detection path: choose sidechain or main input, then input trim, then channel link, then "analysis". The
     analysis takes depth, sharpness, selectivity and the EQ curves; per-band balances control the EQ curves. A
     global stereo balance follows the analysis.
  3. "Apply processing" acts on the M/S-encoded main signal.
  4. Trim (wet signal only), then mix with dry, then optional M/S decode, then the bypass switch, then output.
  5. The analysis also drives the GUI visualisation.
  — [soothe2 manual PDF, appendix](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [INTERVIEW] Olli Keskinen (founder), Computer Music / MusicRadar, 8 May 2017:
  - soothe is "a spectral processor that reacts to resonant signal components";
  - "an automatic notching EQ that fixes whistling and harsh frequencies based on their intensity";
  - only the offending frequency is suppressed, not its neighbours;
  - he attributes harshness to instrument radiation patterns combined with close-mic pickup;
  - philosophy: "Solving well-defined and laborious problems, while hiding the ugly stuff under the hood".
  — [MusicRadar: Meet the programmers](https://www.musicradar.com/news/meet-the-programmers-oeksound)
- [INTERVIEW] Olli Keskinen, KVR, 12 Oct 2021:
  - background in time-stretching and pitch-shifting, and "a couple of years researching this" at the Sibelius
    Academy;
  - "The processing is done initially via phase vocoder and equalization";
  - "The core technology is not too far from what a pitchshifter would do";
  - "A lot of FFTs";
  - "based somewhat on artificial intelligence, not necessarily machine learning, but an engine that tries to
    determine the spectral balance".
  — [KVR interview](https://www.kvraudio.com/news-print.php?id=52369)
- [INTERVIEW] Tommi Gröhn, "Principal DSP Architect", at the soothe3 launch: "Soothe3 is more aware of the
  overall tonal balance of the source", which he links to a "wider sweet spot".
  — [Sound On Sound news, 19 May 2026](https://www.soundonsound.com/news/oeksound-introduce-soothe3)
- [INTERVIEW] Aleksi Taipale (product lead), quoted in Tape Op: the soothe3 algorithm is "significantly more
  transparent in everyday use". — [Tape Op #174](https://tapeop.com/reviews/gear/174/oeksound-soothe3-plug-in)
- [INTERVIEW] Atte Karm (marketing director), MusicRadar feature, 23 June 2026:
  - the aim is to stay "effective" while taming only the "bad resonances", without "sucking the life completely
    out of the source signal";
  - the article does not mention FFT, patents or research.
  — [MusicRadar feature](https://www.musicradar.com/music-tech/its-success-was-something-no-one-could-have-expected-how-oeksounds-soothe-became-one-of-modern-productions-most-ubiquitous-plugins)

#### Patents (both assigned to Oeksound Oy)
- [PATENT] **US10587238B2 "Sound processing method"**
  - Pre-grant publication: US20190131951A1, 2 May 2019.
  - Inventor: Olli Erik Keskinen.
  - Filed (and priority date): 26 Oct 2017. Granted: 10 Mar 2020.
  - Family: US only. No EP, FI or WO members are listed.
  - Google Patents lists it as "Active", with anticipated expiry 26 Oct 2037. That is Google's assumption, not a
    legal conclusion.
  - Classes: H03G9/025, G10L21/00. Later patents citing it: CA3195980C, FI131506B1.
  — [Google Patents US10587238B2](https://patents.google.com/patent/US10587238B2/en)
  - Independent claims 1 and 6, as summarised from the page:
    1. cut the signal into overlapping segments;
    2. compute a magnitude spectrum per segment;
    3. form an "outline" by "applying high pass filtering in order to remove an overall shape of the spectrum and
       retain the peaks of the spectrum";
    4. process the outline to adjust the peaks and the frequency areas around them;
    5. take the Hilbert transform of the processed outline, giving the complex spectrum of a minimum-phase
       impulse response;
    6. convolve that impulse response with the segment.
  - Dependent claims:
    - claim 2: low-pass smoothing of the retained peaks;
    - claim 3: a "sweeping" low-pass filter whose cutoff varies per bin;
    - claim 4: bin-dependent weighting (the description's example is 1/sqrt(k));
    - claim 5: scaling and inversion of the outline (for example an exponent below 1, an added constant, or
      clipping to a range).
  - The description uses Hann-type windows. Per the page summary, it describes no explicit threshold rule and no
    attack, release or temporal gain smoothing beyond the segment overlap.
- [PATENT] **FI131506B1 "Signal processing method"**
  - Priority application: FI20237145A, 24 Aug 2023. Finnish grant: 28 May 2025.
  - Inventors: Tommi Gröhn and Olli Keskinen. Applicant: Oeksound Oy.
  - Family: EP4513895A2/A3 (2025), JP2025031659A (2025), and US20260057866A1 (US 18/813,091; filed 23 Aug 2024;
    published 26 Feb 2026). The US application was "docketed new case - ready for examination" on 4 Oct 2024,
    so it is pending.
  - Stated purpose: "adaptive tonality control" of music signals, to automate tonal and dynamic-range adjustment.
    The description does not mention resonance suppression or name any product.
  — [Google Patents FI131506B1](https://patents.google.com/patent/FI131506B1/en);
  [Google Patents US20260057866A1](https://patents.google.com/patent/US20260057866A1/en)
  - Claim 1 has two responses, which are combined and then convolved with the input:
    - a "shape dependent filter magnitude response": "calculating a magnitude spectrum", "filtering ... using a
      first smoothing filter", "applying a first predetermined weighting curve", "detrending the weighted
      spectrum by fitting a curve", then "inverting";
    - a level-dependent filter magnitude response: a second smoothing filter, a weighting curve, and a
      level-limiting function that gives a scaling coefficient per frequency.
  - Dependent claims and description:
    - Detrending options include curve fitting and subtraction, "overpass" filtering, and linear, polynomial or
      neural-network fitting.
    - The smoothed spectrum may be resampled across frequency (interpolated at low frequencies, decimated at
      high ones) and resampled back after inversion.
    - Claim 4 adds a phase transform: a Hilbert transform for minimum phase, or cheaper near-minimum-phase
      variants, to reduce pre-ringing.
    - Claim 6 combines the two responses as |H| = p * A^(B^q) * B, where p is gain compensation, q is a "dynamic
      transition steepness" in (0, 1), A is the shape response and B the level response. A linear-blend
      alternative, p * (B*A + (1 - B)) * B, is also given.
    - Claim 7: both smoothing filters are low-pass, and the level path's cutoff is lower. Per the description,
      this favours time-domain selectivity on loud segments and frequency-domain selectivity on quiet ones.
    - Scaling coefficients "may be further smoothed over time with any recursive smoothing function".
    - Blocks: analysis on N samples, convolution on M (example N = 1024, M = 256). Analysing the same block adds
      latency. Using the previous block's analysis adds an adaptation delay of N/M samples.

### Inferences
- [INFERENCE] Several documented facts fit a frame-based spectral analysis that computes a time-varying reduction
  curve and realises it as a minimum- or linear-phase filter:
  - "spectral oversampling" improves low-frequency resolution;
  - the reduction filter has a "refresh rate";
  - latency is fixed at several thousand samples (see Q4);
  - minimum- and linear-phase options exist;
  - the 2017 patent and the 2021 "phase vocoder ... a lot of FFTs" quote point the same way.

  This is our reading, not a documented algorithm of any shipping version.
- [INFERENCE] The pipeline diagram puts input trim inside the detection path only. The main audio goes straight
  to "apply processing", so input trim behaves like a detector drive. This fits the manual's use case, voice-over
  material that "can't be driven hot enough".
- [INFERENCE] Possible link between the 2023 patent and soothe3 (unconfirmed):
  - The patent's two paths, a shape-dependent one (relative, detrended spectrum) and a level-dependent one
    (absolute level), mirror soothe3's soft mode (adaptive threshold, relative to tonal content) and hard mode
    (absolute level).
  - Gröhn's "aware of the overall tonal balance" quote points the same way.
  - Reading claim 6: when B = 1 (no level limiting), |H| = p*A, a pure shape correction. As B falls on loud
    passages, A^(B^q) tends to 1, so the shape correction fades and the level limiting dominates.
  - The patent names no product and could describe another oeksound tone-shaping tool.
- [INFERENCE, NOT LEGAL ADVICE] Freedom-to-operate risk for ZYGOTE SPECTRAIR:
  - The chain "overlapping segments -> magnitude spectrum -> high-pass filtering across frequency to remove the
    overall shape -> process the peak outline -> Hilbert minimum-phase IR -> convolution" reads directly on the
    US claims. They apply in the US until about 2037 if maintained.
  - The 2023 family (EP, JP and US, pending or granted) claims "smooth -> weight -> detrend by curve fit ->
    invert", combined with a level-dependent limiting response.
  - Our detection and realisation chain must be demonstrably different, documented with a claim chart, and
    reviewed by a patent professional before release.

### Gaps
- No official transform type, window or FFT size, hop size, detection statistic, or numeric definition of
  "resonance" for any shipping version. The patents describe generic methods.
- We read only Google Patents summaries and claim excerpts, not the full claim sets. The EP4513895 grant status
  was not checked.
- No academic paper or conference talk by oeksound staff was found within this budget.

## Q2. soothe2 controls and their documented meaning (legacy; 1.0.0 on 23 Jan 2020, last version 1.3.3 on 15 May 2025)

### Takeaway
soothe2 offers:
- core controls: mode (soft by default, or hard), depth (-18 to +18 "referential dB"), sharpness (0-10) and
  selectivity (0-10);
- frequency-dependent attack and release shown as unitless constants;
- a 6-node sensitivity curve;
- stereo in L/R or M/S, with link and balance;
- external sidechain;
- spectral oversampling plus temporal resolution (eco/high/ultra), with separate offline settings;
- mix, wet-only trim, delta, soft bypass and a hidden input trim.

### Cited Findings
- [MANUAL] Soft mode (the default) is "more autonomous", "more transparent on most sources, preserves transients
  better" and causes fewer artefacts, at the cost of "tending to avoid very drastic moves". It is "less level
  dependent" and suits very dynamic performances. — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [MANUAL] Hard mode is "more active", "more powerful and tweakable", easier to overuse and slower to set up. The
  manual's examples: close-mic guitar cabs, an edgy 2.5 kHz vocal peak in a busy mix, a violin with "18dBs of
  excess mid-range", cymbal whistle. "a depth of 3.0 in soft mode will not behave like depth of 3.0 in hard mode"
  — all other controls depend on the mode. Mode, depth, sharpness and selectivity are "especially
  interdependent". — same source
- [MANUAL] Depth:
  - "sensitivity or drive of the process", to be adjusted to the input level even when using a preset;
  - displayed "in dB (-18 to 18) for convenience" but "referential", i.e. not the absolute reduction;
  - at maximum it can produce "up to 60dB notches";
  - the manual suggests driving it hot and blending back with mix.
  — same source
- [MANUAL] Sharpness:
  - sets the width or Q of cuts: more sharpness gives "deeper and narrower cuts", and at 10 the cuts are "very
    deep, narrow";
  - overly high sharpness can sound distorted: "The produced distortion is actually noise and non-resonant
    residue in the sound material";
  - high values suit drum overheads; low sharpness and low selectivity suit orchestral build-ups.
  — same source
- [MANUAL] Selectivity:
  - 10 processes only "the most prominent resonances"; 0 is "everything must go" (general balancing);
  - for de-essing, use low selectivity for "noisy, more broadband esses" and higher for "whistling or lisping"
    esses;
  - "Decreasing selectivity can further improve this approach, especially when dealing with sibilants" — the
    approach being hard mode with eased sharpness.
  — same source
- [MANUAL] Attack and release:
  - both are a "referential constant" and frequency-dependent, so "specific time values such as milliseconds
    don't make sense here";
  - "The attack speed is always relatively faster on high frequencies";
  - slowing release reduces artefacts, because "fast-moving adapting filters can create audible phase distortion
    if doing drastic cuts";
  - slow attack lets the snare attack through on overheads;
  - for gentle evening-out, slow both attack and release and lower sharpness and selectivity.
  — same source
- [MANUAL] Quality settings:
  - spectral oversample gives better frequency resolution; it is "imperative" at low frequencies, smoother at
    high sharpness, and costs CPU;
  - resolution (eco/high/ultra) is the refresh rate of detection and filter updates; high or ultra are audible
    gains on drums, busses, harpsichord and grand piano;
  - eco "roughly halves the CPU power needed" but adds artefacts when the spectrum varies a lot;
  - separate offline-render quality, with "same as real-time" (default) and "copy to all plug-in instances";
  - quality lock keeps settings across presets.
  — same source
- [MANUAL] Curve:
  - a low cut and a high cut with selectable slopes, plus four general bands (peaking, low/high/band shelf, band
    reject, tilt);
  - per-band controls: freq ("6k3" = 6300 Hz), sens (the "estimated dB" shown is not an accurate reduction
    value), Q, balance, and band listen (the band's delta, or dry as an option).
  — [soothe2 web manual](https://www.oeksound.com/manuals/soothe2)
- [REVIEW] Cut-filter slopes are 6, 12, 24 and 48 dB. Compared with soothe v1, soothe2 adds one band and new band
  modes. — [MusicRadar / Computer Music soothe2 review, 13 Jul 2020](https://www.musicradar.com/reviews/oeksound-soothe2)
- [MANUAL] Stereo (stereo instances only; greyed out in mono):
  - L/R or M/S mode;
  - link at 100% sums the channels for analysis and applies identical correction; 0% is dual mono;
  - lowering link in M/S "typically" widens the image;
  - balance biases the reaction toward one channel;
  - per-band balance draws per-channel curves.
  — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)
- [MANUAL] Sidechain: an external key drives detection and the graph. Main and key must arrive time-aligned, and
  delay compensation is left to the DAW. Examples: a hi-hat keying a snare mic; lead vocals keying the rest of
  the mix to carve space, combined with M/S and balance. — same source
- [MANUAL] Output and miscellaneous:
  - mix 0-100%, and the graph shows the post-mix reduction (a tooltip shows the maximum);
  - trim "only adjusts the wet audio";
  - delta = the difference between wet and dry, lockable across presets;
  - soft bypass keeps computing;
  - hidden input trim, reachable only through DAW automation and saved with presets;
  - three display ranges for the reduction graph;
  - interactive tutorials and tagged factory presets.
  — same source
- [OFFICIAL] Formats: VST, VST3, AU, AAX on macOS and Windows; iLok, 2 machines per license.
  — [KVR soothe2 page](https://www.kvraudio.com/product/soothe2-by-oeksound)
- [OFFICIAL] Notable changelog items (paraphrased by the fetch tool unless quoted):
  - 1.1.3 (2 Mar 2021) fixed low-level distortion at very low frequencies under heavy reduction, also when trim is
    non-zero, and a click when toggling the VST3 sidechain cue;
  - 1.2.0 (27 May 2021) "greatly optimized processing performance on modern CPUs";
  - 1.2.2 (8 Nov 2021) locks for quality and delta;
  - 1.3.0 (2 May 2022) native Apple Silicon, 32-bit Windows dropped.
  — [soothe2 changelog](https://oeksound.com/changelog/soothe2)
- [REVIEW] soothe2 was a complete rewrite of v1. It added a full-range engine (v1 had three sensitivity bands and
  was more detailed at HF), an extra band, soft and hard modes, attack and release, M/S, and an external
  sidechain. — [MusicRadar feature](https://www.musicradar.com/music-tech/its-success-was-something-no-one-could-have-expected-how-oeksounds-soothe-became-one-of-modern-productions-most-ubiquitous-plugins);
  [SOS soothe2 review](https://www.soundonsound.com/reviews/oeksound-soothe-2)

### Inferences
- [INFERENCE] soothe2 documents no linear-phase option. Together with oeksound's "no pre-ringing" claim, this
  suggests soothe2 used minimum-phase filtering only.
- [INFERENCE] Showing referential, unitless values for depth, attack and release is a deliberate UX choice. These
  quantities depend on frequency and level internally, so oeksound shows the actual result on the reduction
  graph instead of promising dB or ms.

### Gaps
- The manual gives no numeric defaults for depth, sharpness, selectivity, attack, release, Q or sens, and lists
  no oversample factors.
- Undo depth is not stated.

## Q3. soothe3 (current, 1.1.2): release, what is new, substantive versus cosmetic

### Takeaway
soothe3 launched on 19 May 2026 (version 1.0.3).

Substantive changes:
- a redesigned algorithm that needs no spectral oversampling;
- a soft mode with an adaptive, nearly level-independent threshold, while hard mode keeps a soothe2-style fixed
  threshold;
- Detail, which replaces sharpness and selectivity;
- a 0-sample low-latency mode that has no lookahead;
- a linear-phase option;
- Max Cut in real dB;
- frequency tilt of detail, attack and release;
- multichannel up to 9.1.6.

Mostly workflow changes: up to 8 deletable bands with a band-pass shape, the preset browser, a resizable UI, and
accessibility, which arrived in 1.1.0 (8 Dec 2026).

SOS reports that soothe3 is not backward-compatible with soothe2 projects.

### Cited Findings
- [OFFICIAL] Release history:
  - 1.0.3 initial release, 19 May 2026;
  - 1.0.4 (21 May 2026) improved CPU performance at small buffer sizes and fixed graph stutter at very large
    buffers;
  - 1.0.5 (29 Jun 2026) and 1.0.6 (10 Nov 2026) GUI and crash fixes;
  - 1.1.0 (8 Dec 2026) screen reader, high-contrast mode and key navigation;
  - 1.1.1 (10 Dec 2026) and 1.1.2 (16 Dec 2026) crash fixes.

  No DSP, latency or artefact changes are logged. — [soothe3 changelog](https://oeksound.com/changelog/soothe3)
- [REVIEW] Price: $259 / £199 / €229. Upgrade from soothe2: $55 / £45 / €50. soothe3 is "rebuilt from the ground
  up", with "more transparent processing and a wider sweet spot". Soft mode is "almost fully level-independent";
  hard mode uses a fixed threshold in the style of soothe2 and behaves more like a compressor.
  — [Sound On Sound news, 19 May 2026](https://www.soundonsound.com/news/oeksound-introduce-soothe3)
- [OFFICIAL] Upgrade terms: perpetual soothe2 and soothe owners can upgrade. Anyone who bought soothe2 after
  18 Feb 2026 gets a free soothe3 upgrade. — [oeksound FAQ: upgrade](https://oeksound.com/support/soothe3-upgrade)
- [MANUAL] Modes:
  - soft mode "uses an adaptive threshold", responding to relative changes in tonal content rather than absolute
    level; it suits "good transient preservation and low distortion" and wide-dynamic sources such as vocals;
  - hard mode reacts to absolute harmonic levels and is "carried over from Soothe2 with tweaks"; it is useful for
    sound design when driven hard.
  — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] Depth and Detail:
  - depth is not in absolute dB, and maximum depth gives "up to 40 dB notches" (the soothe2 manual says 60 dB);
  - Detail sets cut width, higher meaning deeper and narrower;
  - in soft mode, high Detail uses "slightly slower detection time constants";
  - excessive Detail in hard mode can add artefacts.
  — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] Tilt, Max Cut, trim and focus:
  - tilt acts below about 500 Hz (low) and above about 2 kHz (high), with a gentle slope;
  - example: maximum low attack tilt fully slows attack below about 300-400 Hz, partly at 500-600 Hz, slightly
    near 1 kHz;
  - Max Cut caps the reduction, shown as a grey area on the graph;
  - Wet trim acts before Mix and Out gain after it;
  - "stereo focus" replaces balance, both per instance and per band.
  — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] Quality, phase and low latency:
  - the quality selector (normal/high/ultra) "mainly affects time resolution"; a global "always render on ultra"
    option applies to bounces (low-latency instances excepted);
  - linear phase adds latency and is recommended for parallel mixing or unlinked M/S, "to avoid panning shifts";
    minimum phase is the recommended default;
  - low-latency mode forces normal quality and minimum phase, and "loses lookahead", so it reacts slightly later
    (example given: vibrato).
  — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] Curve: up to 8 bands. Shapes: low cut, low shelf, high shelf, high cut, bell, bandpass, band reject,
  tilt. Per band: frequency, depth, Q or slope, focus, bypass, band listen (delta by default) and delete. In
  unlinked stereo the curve and graph split per channel. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] Multichannel up to 9.1.6:
  - channel sets: LR, C, LFE, surround (wide, side, rear), ceiling;
  - bands can be assigned to sets;
  - per-set depth scaling, where lower depth also reduces that set's weight in linked analysis;
  - "link all" and "group link" are mutually exclusive, and LR+C counts as one set;
  - per-pair maximum-reduction meters.
  — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [REVIEW] Detail replaced sharpness and selectivity; the fixed 6 bands became a maximum of 8, with band-pass; the
  Tilt band type became Tilt for Detail, Attack and Release. — [MusicRadar feature](https://www.musicradar.com/music-tech/its-success-was-something-no-one-could-have-expected-how-oeksounds-soothe-became-one-of-modern-productions-most-ubiquitous-plugins)
- [REVIEW] SOS calls Detail "both quicker and more intuitive to use" and Max Cut "scaled in real-world units
  (decibels)". soothe3 is "Not backwards compatible with Soothe 2".
  — [SOS soothe3 review, Jul 2026](https://www.soundonsound.com/reviews/oeksound-soothe-3)
- [OFFICIAL] Formats and licensing:
  - Windows: 64-bit VST3 and AAX; macOS: VST3, AU and AAX;
  - Windows 10-11 (no ARM); macOS 10.14 and later, with Apple Silicon;
  - iLok, 3 machines per license, 20-day trial.
  — [soothe3 product page](https://oeksound.com/plugins/soothe3)

| Change soothe2 -> soothe3 | Class | Basis |
|---|---|---|
| Redesigned algorithm; spectral oversampling no longer needed for LF accuracy | Substantive | [OFFICIAL] oversampling FAQ |
| Soft mode: adaptive threshold relative to tonal balance, "almost fully level-independent" | Substantive | [MANUAL], [REVIEW] SOS news |
| Detail replaces sharpness and selectivity (fewer independent controls; slower detection at high detail in soft mode) | Substantive, but a loss of independent control | [MANUAL], [REVIEW] |
| Max depth notch: "up to 60 dB" -> "up to 40 dB" | Substantive (safety range) | [MANUAL] both manuals |
| Low-latency mode: 0 samples at 44.1/48 kHz, no lookahead | Substantive | [MANUAL] |
| Linear-phase option (+1152 samples at 48 kHz) | Substantive | [MANUAL] |
| Max Cut, a hard ceiling in dB | Substantive | [MANUAL], [REVIEW] SOS |
| Tilt for detail, attack and release (frequency-dependent dynamics) | Substantive | [MANUAL] |
| Multichannel to 9.1.6 with linking and weighting of channel sets | Substantive for immersive work | [MANUAL] |
| Wet trim + post-mix out gain; stereo "focus" naming | Minor | [MANUAL] |
| Up to 8 deletable bands, band-pass shape | Workflow | [MANUAL] |
| Preset browser with preview graph, S-XL window, accessibility (1.1.0) | Cosmetic / UX | [MANUAL], [OFFICIAL] changelog |
| VST2 dropped (soothe2 listed VST; soothe3 lists VST3/AU/AAX) | Distribution | [KVR listing] + [OFFICIAL] product page |

### Inferences
- [INFERENCE] Merging sharpness and selectivity, and slowing detection at high Detail in soft mode, suggests that
  oeksound links the frequency selectivity of cuts with their temporal smoothing. Narrow cuts are smoothed more
  in time, which reduces the "phase distortion" and "noise residue" artefacts documented for soothe2.

### Gaps
- No public A/B measurements of soothe2 versus soothe3 (spectra, artefacts, null residue).
- No official explanation of what "adaptive threshold" computes.
- No ranges or defaults for Detail, Max Cut, Wet trim or Out gain.

## Q4. Latency, CPU, and documented behaviour on transients, sibilants, consonants and dense material

### Takeaway
soothe3 publishes exact latencies, all roughly constant in milliseconds:
- regular mode: 2304 samples at 44.1/48 kHz (about 48-52 ms);
- low-latency mode: 0 samples (about 1 ms at higher rates);
- linear phase: 3456 samples.

soothe2 was about 45 ms (SOS), and users report a constant 2048 samples at 48 kHz.

No reviewer published CPU numbers. The official notes only say that higher quality settings cost a lot of CPU
and that soothe2's eco mode roughly halves it.

### Cited Findings
- [MANUAL] soothe3 latency, in samples:

  | Mode | 44.1/48 kHz | 88.2/96 kHz | 176.4/192 kHz |
  |---|---|---|---|
  | Regular | 2304 | 4704 | 9408 |
  | Low latency | 0 | 96 | 192 |
  | Linear phase | 3456 | 7008 | 14016 |

  The manual labels the last column "174.4/192 kHz", probably a typo. Low latency "adds about 1 ms" at higher
  rates. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [REVIEW] The low-latency mode is 0 ms at 44.1/48 kHz and 1 ms at higher rates; audio-interface latency still
  applies. — [MusicRadar feature](https://www.musicradar.com/music-tech/its-success-was-something-no-one-could-have-expected-how-oeksounds-soothe-became-one-of-modern-productions-most-ubiquitous-plugins)
- [REVIEW] soothe2 latency is "roughly halved" compared with v1, to "about 45ms". CPU is lower than v1. Graphics
  are partly on the GPU. — [SOS soothe2 review, Feb 2020](https://www.soundonsound.com/reviews/oeksound-soothe-2).
  [REVIEW] Latency was cut by 50%; "the CPU hit is still reassuringly low", but there is no great difference from
  v1. — [MusicRadar soothe2 review](https://www.musicradar.com/reviews/oeksound-soothe2)
- [FORUM, search snippet only; Gearspace blocked fetching] A user reports "Latency appears to be a constant 2,048
  samples at 48 k sample rate for any SOOTHE2 setting, even when bypassed". Not verified.
  — [Gearspace thread](https://gearspace.com/threads/make-soothe2-attack-faster.1433670/)
- [REVIEW] MusicManta says soothe2's latency "made it unsuitable for recording sessions". This is the author's
  own claim, without attribution. — [MusicManta, 20 May 2026](https://www.musicmanta.com/news/oeksound-soothe3)
- [MANUAL] soothe live runs on Avid VENUE S6L and Fourier transform.engine (Pro Tools HDX support was
  discontinued).
  - Latency figures conflict: the text says "The algorithmic latency is 64 samples on both platforms", while the
    appendix lists 32 samples at 44.1/48 kHz and 64 at 88.2/96 kHz.
  - It is "more level-dependent than Soothe2".
  - Controls: one Speed knob (0-10) for both attack and release; Detail 0-3 is "broad", like a multiband
    compressor, and 7-10 is "fine" and more level-independent, with 3-7 suggested for vocals.
  - Stereo: only the mid channel is analysed.
  - DSP load: 3 mono or 2 stereo instances per HDX DSP core; up to 78 instances on transform.engine at 96 kHz
    with a period of 32.
  — [soothe live manual](https://oeksound.com/manuals/soothe-live)
- [MANUAL] CPU:
  - soothe2: higher oversample and resolution are "extremely demanding on the CPU!"; eco "roughly halves" CPU;
    bypass saves no CPU.
  - soothe3: soft bypass also saves no CPU.
  — [soothe2 web manual](https://www.oeksound.com/manuals/soothe2); [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [OFFICIAL] CPU changelog entries:
  - soothe2 1.2.0: "greatly optimized processing performance on modern CPUs";
  - soothe3 1.0.4: improved CPU performance at small buffer sizes (paraphrase).
  — [soothe2 changelog](https://oeksound.com/changelog/soothe2); [soothe3 changelog](https://oeksound.com/changelog/soothe3)
- [MANUAL] Transients:
  - soothe2 soft mode "preserves transients better";
  - slow attack lets the snare attack through on overheads;
  - high or ultra resolution helps on drums, busses and complex waveforms (harpsichord, grand piano);
  - soothe3 soft mode suits "good transient preservation"; higher attack lets more transients through; attack
    tilt can relax the bass attack to keep punch.
  — [soothe2 manual PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf);
  [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [MANUAL] Sibilants: soothe2 is pitched as a "transparent de-esser". Selectivity depends on the ess type
  (broadband or whistling). Lower selectivity with hard mode helps "especially when dealing with sibilants".
  Fast release in soothe3 can sound "breathy". — same sources
- [MANUAL] Dense or harmonic material:
  - orchestral or close-mic acoustic build-ups: slow attack and release, low sharpness and low selectivity;
  - excessive sharpness strips resonances and leaves "noise and non-resonant residue";
  - soothe3 hard mode reacts to "absolute harmonic levels";
  - low-latency mode reacts later to moving partials (vibrato).
  — same sources
- [OFFICIAL] Known artefact class, fixed in soothe2 1.1.3: low-level distortion at very low frequencies under
  heavy reduction. — [soothe2 changelog](https://oeksound.com/changelog/soothe2)

### Inferences
- [INFERENCE] Converting the latencies:
  - 2304 samples = 52.2 ms at 44.1 kHz and 48.0 ms at 48 kHz;
  - linear phase adds 1152 samples at 48 kHz, 2304 at 96 kHz and 4608 at 192 kHz, i.e. 24 ms (26.1 ms at
    44.1 kHz);
  - at higher rates every mode equals the base latency times the rate factor plus about 1 ms (4704 = 2 x 2304
    + 96; 7008 = 2 x 3456 + 96; 9408 = 4 x 2304 + 192; 14016 = 4 x 3456 + 192). This suggests an extra
    high-rate stage of about 1 ms, but its mechanism is unknown.
- [INFERENCE] The documented split between a lookahead mode (about 48 ms) and a 0-sample mode that "reacts
  slightly later" shows that oeksound uses lookahead to align the reduction with the onset of resonances.
- [INFERENCE] soothe2's 2048 samples at 48 kHz (42.7 ms; 46.4 ms at 44.1 kHz) agrees with SOS's "about 45ms".

### Gaps
- No official soothe2 latency table was found.
- No published CPU percentages or instance counts for desktop plug-ins.
- No documentation specific to consonants (plosives, fricatives other than "esses").
- No documented behaviour on polyphonic dense mixes beyond the bus and orchestral tips.

## Q5. What reviewers measured or observed, including weaknesses

### Takeaway
Reviewers praise soft mode as almost effortless ("magic wand"), soothe3's Detail and Max Cut, and soothe3's
greater transparency.

Reported weaknesses:
- the sidechain depends on DAW delay compensation;
- soothe2 had no per-band attack and release;
- soothe3 is not backward-compatible with soothe2 and is expensive for new buyers;
- overuse flattens or dulls sources;
- forum users report "washy" transients, and low-confidence review snippets call it CPU-hungry.

No reviewer published objective measurements beyond latency: no CPU percentages, null tests or spectra.

### Cited Findings
- [REVIEW] SOS soothe2 (Sam Inglis, Feb 2020):
  - "a triumph"; soft mode is very forgiving, often needing only Depth;
  - a wide band-reject protected a guitar's core while removing ride spill;
  - it removes woolliness from bass;
  - caution: removing grit and edge can hurt an instrument's role in the mix;
  - weakness: the sidechain needs DAW delay compensation;
  - not backward-compatible with v1, so both install side by side.
  — [SOS soothe2 review](https://www.soundonsound.com/reviews/oeksound-soothe-2)
- [REVIEW] Computer Music soothe2 (13 Jul 2020):
  - pros: "Soft mode is a 'magic wand'", "Now covers the full frequency range", "M/S processing and envelope
    controls", "Sidechain input";
  - con: "per-band Attack and Release would be nice";
  - verdict: "a dynamic EQ that no producer should be without".
  — [MusicRadar soothe2 review](https://www.musicradar.com/reviews/oeksound-soothe2)
- [REVIEW] SOS soothe3 (Sam Inglis, Jul 2026):
  - Max Cut is his favourite feature, used for quiet passages, keyed ducking and hi-hat shaping;
  - the processing is "contextually 'aware' of the overall tonality of the source", allowing bigger timbral
    changes with fewer side effects;
  - con: not backward-compatible with soothe2;
  - wish: a tiltable Max Cut;
  - verdict: "An imaginative and very well thought-out upgrade";
  - no latency or CPU measurements.
  — [SOS soothe3 review](https://www.soundonsound.com/reviews/oeksound-soothe-3)
- [REVIEW] Tape Op #174 (Larry Crane):
  - a "noticeable sound quality upgrade" over soothe2 on the same tracks;
  - soothe2 "sometimes changed lead vocals too much", which he no longer hears with soothe3;
  - bass "Remove mud" results came close to his FabFilter Pro-Q4 settings;
  - no weaknesses listed.
  — [Tape Op](https://tapeop.com/reviews/gear/174/oeksound-soothe3-plug-in)
- [REVIEW] We Rave You (Joe Palmer, 17 Jul 2026), with no measurements or documented hands-on tests:
  - the soft/hard difference is obvious only when Depth, Detail and Max Cut are pushed;
  - low-latency mode is seen as "less useful";
  - soothe3 can still be overused to flatten sounds and is expensive for first-time buyers;
  - the cheaper alternatives it names include Gullfoss and Smooth Operator;
  - it calls the update not a dramatic overhaul.
  — [We Rave You review](https://weraveyou.com/2026/07/oeksound-soothe-3-review/)
- [REVIEW, low confidence, search snippet only] Dubspot lists "still CPU-hungry, especially with linear phase or
  high-quality settings" as a con. Music Production Wiki reports "fewer artefacts when pushed". Neither page was
  opened. — [Dubspot](https://blog.dubspot.com/oeksound-soothe3-2026); [Music Production Wiki](https://musicproductionwiki.com/articles/soothe-3-review)
- [FORUM, search snippet only, not opened] Gearspace users say that soothe2's artifacts affect dynamics and make
  transients "almost washy", and that some use it only when a rough mix makes the trade-off necessary.
  — [Gearspace: soothe2 for mastering](https://gearspace.com/threads/soothe2-for-mastering.1346964/latest)
- [INTERVIEW/REVIEW] Atte Karm says you "can overcook things with Soothe", and that soothe "isn't a magic wand"
  for bad recordings. — [MusicRadar feature](https://www.musicradar.com/music-tech/its-success-was-something-no-one-could-have-expected-how-oeksounds-soothe-became-one-of-modern-productions-most-ubiquitous-plugins)

### Inferences
- [INFERENCE] The most common criticism (overuse, lifelessness, washy transients) concerns how much is removed
  over time and across frequency, not detection accuracy. soothe3's answers are a hard ceiling (Max Cut),
  frequency-dependent time constants (Tilt) and a level-independent soft mode.

### Gaps
- No independent measurements: no null-residue spectra, no harmonic-preservation metrics, no CPU benchmarks.
- No blind listening tests comparing soothe with competitors.

## Implications for ZYGOTE SPECTRAIR

### Takeaway
The documented soothe behaviour sets a clear baseline:
- a detector-weighting curve, not an EQ;
- level-independent default detection;
- frequency-dependent time constants;
- a hard ceiling in dB;
- lookahead versus zero-latency modes;
- a phase choice for parallel or unlinked use;
- delta monitoring.

We should match these features, measure them, and improve where reviewers found gaps: a tiltable ceiling, per-band
dynamics, character preservation and published CPU figures. Our DSP chain must avoid the patented one.

### Cited Findings (design lessons, each with a measurable test)
1. **The weighting curve sets sensitivity, never static EQ.** Basis: [MANUAL] soothe2 and soothe3, "inverse EQ or
   a sidechain EQ"; [MANUAL] soothe live, "comparing them to neighboring frequency areas"
   ([soothe2 PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf),
   [soothe live](https://oeksound.com/manuals/soothe-live)).
   *Tests:*
   - Feed stationary pink noise with no resonances, at any curve setting and depth. The output spectrum must
     differ from the input by 0.5 dB or less in every third-octave band.
   - Inject one +12 dB narrow resonance and sweep it from 50 Hz to 16 kHz. Gain reduction at the resonance must
     rise monotonically with the band's sensitivity, and stay at 0.5 dB or less one octave away.
2. **Offer a level-independent default detection mode alongside a level-dependent one.** Basis: [MANUAL]
   soothe3's adaptive-threshold soft mode versus absolute-level hard mode; [REVIEW] "almost fully
   level-independent" ([soothe3 manual](https://oeksound.com/manuals/soothe3),
   [SOS news](https://www.soundonsound.com/news/oeksound-introduce-soothe3)).
   *Test:* play the same vocal at -30, -18 and -6 dBFS peak.
   - Relative mode: the time-averaged reduction curve, in dB per ERB band, must vary by 1 dB or less across the
     24 dB input range.
   - Absolute mode: the reduction must scale monotonically with level, at a documented rate.
3. **Make time constants frequency-dependent, with a user tilt.** Consider per-band attack and release, which
   reviewers asked for. Basis: [MANUAL] attack "always relatively faster on high frequencies"; tilt below about
   500 Hz and above about 2 kHz; [REVIEW] wish for per-band attack and release
   ([soothe2 PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf),
   [MusicRadar review](https://www.musicradar.com/reviews/oeksound-soothe2)).
   *Tests:*
   - Tone bursts at 100 Hz, 1 kHz and 8 kHz: measure 10-90% attack and release of the gain reduction and check
     them against the designed curve within ±10%.
   - Drum loop with slow-attack settings: the change in the first 5 ms of onset energy must be 1 dB or less.
4. **Expose a hard reduction ceiling in real dB, and make it tiltable across frequency.** SOS asked oeksound for
   the tiltable version. Basis: [MANUAL] Max Cut; [REVIEW] SOS's favourite feature and its wish for a tiltable
   Max Cut ([SOS soothe3 review](https://www.soundonsound.com/reviews/oeksound-soothe-3)).
   *Test:* at maximum depth on strongly resonant material, the measured per-bin attenuation (from a sine sweep
   plus the program's transfer function) must never exceed the ceiling curve by more than 0.5 dB at any frequency
   or time frame.
5. **Ship explicit latency modes, report exact constant latency, and quantify the cost of zero latency.** Basis:
   [MANUAL] 2304 / 0 / 3456 samples at 48 kHz, and low-latency mode "loses lookahead" and reacts later to
   vibrato ([soothe3 manual](https://oeksound.com/manuals/soothe3)).
   *Tests:*
   - Impulse null test at 44.1, 48, 96 and 192 kHz in every mode: reported latency must equal actual latency to
     the sample, and must not change with bypass or any parameter.
   - Vibrato test: a 3 kHz partial with 5.5 Hz ±50 cent vibrato. Measure how far the notch's centre frequency
     lags behind the partial's instantaneous frequency in each mode, and publish the figures.
6. **Choose the phase per use case: minimum phase by default, linear phase (or a phase-coherent dry path) for
   parallel mix and unlinked M/S.** Basis: [MANUAL] linear phase "to avoid panning shifts"; minimum phase
   recommended as default ([soothe3 manual](https://oeksound.com/manuals/soothe3)).
   *Tests:*
   - Mix at 50% under a static reduction: magnitude ripple from comb filtering against dry must be 0.3 dB or less
     in linear-phase mode, and must be measured and published for minimum phase.
   - Unlinked M/S on a centre-panned source: the interaural phase shift and the image shift (correlation
     meter, ILD) must stay below set thresholds.
7. **Control how fast the gain curve moves, to avoid the documented artefacts:** "phase distortion" from
   fast-moving filters, eco-resolution artefacts, and low-frequency distortion under heavy reduction. Basis:
   [MANUAL] release note; [OFFICIAL] soothe2 1.1.3 fix
   ([soothe2 changelog](https://oeksound.com/changelog/soothe2)).
   *Test:* a steady 60 Hz sine plus a broadband burst that forces 20 dB of reduction. THD+N and modulation
   sidebands within ±50 Hz of the sine must stay below -60 dB relative to the sine at every quality setting.
   Repeat at the fastest attack and release.
8. **Limit cut sharpness relative to the analysis resolution, so harmonic structure is not stripped to "noise and
   non-resonant residue".** Basis: [MANUAL] sharpness warning
   ([soothe2 PDF](https://storage.googleapis.com/oeksound-downloads/soothe2/soothe2_ManualFAQ.pdf)).
   *Test:* sustained sawtooth and piano chords at default and maximum Detail. Every partial not flagged as
   resonant must change by 1 dB or less. The harmonic-envelope slope must stay within ±1 dB/oct. The
   harmonic-to-noise ratio must not drop by more than 2 dB.
9. **Add a "do no harm" character-preservation test, answering the main criticism (lifeless, flattened, washy
   transients).** Basis: [REVIEW] and [FORUM] overuse criticisms; [INTERVIEW] "sucking the life completely out"
   ([We Rave You](https://weraveyou.com/2026/07/oeksound-soothe-3-review/),
   [MusicRadar feature](https://www.musicradar.com/music-tech/its-success-was-something-no-one-could-have-expected-how-oeksounds-soothe-became-one-of-modern-productions-most-ubiquitous-plugins)).
   *Tests:*
   - Corpus of well-recorded sources with no resonances, at default settings: mean reduction must be 1 dB or
     less, the integrated-loudness change 0.5 LU or less, and the spectral-flatness change small (target to be
     set).
   - Resonant corpus: report the reduction of the peak-to-local-median ratio against the collateral broadband
     loss.
10. **Delta, band listen and exact nulls are essential, along with link and channel-set weighting.** Basis:
    [MANUAL] delta = dry minus wet; link 0-100%; per-set depth scaling changes the weight in linked analysis
    ([soothe3 manual](https://oeksound.com/manuals/soothe3)).
    *Tests:*
    - With latency compensation, wet plus delta must null against dry to -100 dBFS or better.
    - Link at 100%: the L and R gain curves must match within 0.01 dB.
    - Link at 0%: a resonance in L alone must produce 0.1 dB or less of reduction in R.

### Inferences
- [INFERENCE, not legal advice] Make freedom to operate a release gate, not an afterthought. Do not use the claimed
  chain of US10587238B2:
  - overlapping segments;
  - magnitude spectrum;
  - high-pass filtering across frequency to strip the overall shape and keep the peaks;
  - processing of the outline;
  - Hilbert minimum-phase IR;
  - convolution.

  Also avoid the claimed combination of the 2023 family (EP4513895, US20260057866A1): a smoothed, weighted,
  curve-fit-detrended and inverted "shape" response, combined with a level-limited response.

  Measurable gate: a written claim chart, checked element by element against our design and signed off by a
  patent professional before v1.0.
- [INFERENCE] A visible, honest reduction display (actual dB, not "referential" units) plus published CPU and
  latency figures would set us apart, because no reviewer could quote CPU numbers for soothe.

### Gaps
- We have no soothe audio of our own for measured comparisons. Any claim that we are better than soothe needs
  licensed A/B tests run with the tests above, following the project's benchmark strategy.

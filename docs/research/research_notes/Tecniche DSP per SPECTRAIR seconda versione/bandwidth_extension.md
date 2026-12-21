# Audio bandwidth extension (BWE) for band-limited recordings: design basis and patent landscape

Research date: 2026-12-21. Scope: a deterministic, real-time "restore missing top octave" feature in a spectral processor that already has a band-limited harmonic generator (2x oversampling, antiderivative anti-aliasing) and an STFT analysis. Labels used below: "per search snippet" means the claim was read in a search-result summary and the page was not fetched; "(inference)" marks my own reasoning. Patent status comes mostly from Google Patents status fields, which Google itself calls assumptions and not legal conclusions. **The patent part is engineering triage, not legal advice.**

## 1. Detecting a spectral cutoff reliably (encoder lowpass values, long-term spectrum methods, steepness, false positives)

### Takeaway
Lossy encoders apply a bitrate-dependent lowpass whose values are published in open-source code (LAME, FFmpeg AAC, libopus), so a detector can use them as priors. A deployed BSD-licensed detector (libopus `analysis.c`) shows the structure that works: per-band energy, a noise floor, a gate relative to the peak, a masking follower and hysteresis. The literature warns that a cutoff alone is "neither necessary nor sufficient" to prove lossy coding: encoder settings vary, FDK-AAC leaks transients above its cutoff, and naturally band-limited material exists. So detection must need persistence, steepness and a flat floor above the edge, and the user must be able to override it.

### Cited Findings
**MP3 (LAME) lowpass values**
- The LAME `optimum_bandwidth()` table maps CBR/ABR bitrate (kbps) to lowpass (Hz): 8→2000, 16→3700, 24→3900, 32→5500, 40→7000, 48→7500, 56→10000, 64→11000, 80→13500, 96→15100, 112→15600, 128→17000, 160→17500, 192→18600, 224→19400, 256→19700, 320→20500. Other bitrates use the nearest table entry (`nearestBitrateFullIndex`). The copy read is CVS `lame.c,v 1.323.2.8 2010/02/20`, from the LAME 3.98 era; later 3.100 values were not checked. — [LAME lame.c (Android mirror)](https://android.googlesource.com/platform/external/lame/+/refs/heads/master/libmp3lame/lame.c)
- LAME VBR lowpass by quality level (index = `VBR_q` 0…9 plus 10, with linear interpolation on `VBR_q_frac`):
  - Default VBR modes: {19500, 19000, 18500, 18000, 17500, 16500, 15500, 14500, 12500, 9500, 3950} Hz, so -V0 ≈ 19.5 kHz, -V2 ≈ 18.5 kHz, -V5 ≈ 16.5 kHz.
  - `vbr_rh` (old VBR): {19500, 19000, 18600, 18000, 17500, 16000, 15600, 14900, 12500, 10000, 3950} Hz.
  - Mono CBR/ABR lowpass is multiplied by 1.5. — [LAME lame.c (Android mirror)](https://android.googlesource.com/platform/external/lame/+/refs/heads/master/libmp3lame/lame.c)
- The default transition in code is a brick wall: "0% below on default" (`lowpass1 = 2*lowpassfreq`). The polyphase-filter transition is then recomputed from band edges (`(minband - .75)/31.0`). — [LAME lame.c](https://android.googlesource.com/platform/external/lame/+/refs/heads/master/libmp3lame/lame.c). This conflicts with an older LAME switch reference, which says the default lowpass width is 15% of the lowpass frequency (per search snippet) — [LAME switch reference](https://pirlwww.lpl.arizona.edu/resources/guide/software/lame/switchs.html).
- LAME's USAGE file says LAME and commercial encoders (FhG, Xing) apply a lowpass automatically at low bitrates, and recommends a 16 kHz sample rate there (per search snippet) — [LAME USAGE](https://android.googlesource.com/platform/external/lame/+/refs/heads/master/USAGE). The LAME man page warns that raising the bandwidth at low bitrates can cause ringing artefacts (per search snippet) — [lame(1)](https://ccrma.stanford.edu/planetccrma/man/man1/lame.1.html).

**AAC**
- FFmpeg's native AAC encoder sets its default cutoff with this macro: `cutoff = min(min(max(b/5, b*15/32 − 5500), 3000 + b/4, 12000 + b/16), 22000, fs/2)`, where b = bitrate per channel. In VBR (`AV_CODEC_FLAG_QSCALE`) mode the cutoff is fs/2, with the comment "LP filtering actually hinders VBR performance". — [FFmpeg psymodel.h](https://raw.githubusercontent.com/FFmpeg/FFmpeg/master/libavcodec/psymodel.h)
  - Values computed from that macro at 44.1 kHz stereo: 48 kbps → 5750 Hz, 64 → 9500, 96 → 15000, 128 → 16000, 160 → 17000, 192 → 18000, 256 → 20000, 320 → 22000. Mono: 64 kbps → 16000, 128 → 20000. (I computed these from the cited formula.)
- An ISMIR 2024 paper states that AAC (Fraunhofer FDK) "has a default cutoff frequency of around 17kHz" for CBR of 96 kbps per channel and above. It also says 16 kHz was libvorbis's default cutoff in the authors' setup. — [Koops, Micchi, Quinton, "Robust lossy audio compression identification", ISMIR 2024](https://zenodo.org/record/14877453/files/000088.pdf)

**Opus and telephony**
- The Opus audio bandwidths are NB 4 kHz, MB 6 kHz, WB 8 kHz, SWB 12 kHz and FB 20 kHz. RFC 6716 says "Opus never codes audio above 20 kHz, as that is the generally accepted upper limit of human hearing". In Hybrid mode SILK codes up to 8 kHz and CELT codes above. — [RFC 6716 §2](https://datatracker.ietf.org/doc/html/rfc6716)
- libopus automatic bandwidth thresholds on "equivalent bitrate" (b/s, with hysteresis):
  - Voice: NB↔MB 9000 (700), MB↔WB 9000 (700), WB↔SWB 13500 (1000), SWB↔FB 14000 (2000).
  - Music: WB↔SWB 11000, SWB↔FB 12000.
  - Mediumband is mapped to wideband, and a "detected bandwidth" from signal analysis can lower the bandwidth further.
  - [libopus opus_encoder.c](https://raw.githubusercontent.com/xiph/opus/main/src/opus_encoder.c)
- Telephony band limits:
  - ITU-T G.722 is a "wideband (WB, 50 to 7000 Hz)" coding system — [ITU-T G.722 summary](https://www.itu.int/dms_pubrec/itu-t/rec/g/T-REC-G.722-201209-I%21%21SUM-HTM-E.htm).
  - Narrowband coders such as G.711 are optimised for 300–3400 Hz — [Wikipedia: G.722](https://en.wikipedia.org/wiki/G.722) (secondary source).
- Old recordings:
  - The acoustical recording process captured "about 100 to 2,500 Hz" — [Library of Congress, Acoustical recording (archived)](https://webarchive.library.unt.edu/web/20151217000334/http://loc.gov/jukebox/about/acoustical-recording).
  - Mix Online gives about 250 Hz–2.5 kHz for the same era (per search snippet) — [Mix Online](https://www.mixonline.com/?p=83732).

**Detection methods in deployed code and in the literature**
- **libopus bandwidth detector** (BSD 2-clause, © 2011 Xiph.Org, J.-M. Valin), inside `tonality_analysis()`:
  - It sums FFT energy per band, with band edges up to bin 240.
  - The noise floor depends on LSB depth: `noise_floor = 5.7e-4f/(1<<max(0,lsb_depth-8))`, squared and scaled by band width.
  - A band counts as active only if it is within about 90 dB of the running peak (`E*1e9f > maxE`) and above the noise floor. The noise test also uses a slowly decaying mean-energy tracker (about −2.2 dB/s).
  - A masking follower `bandwidth_mask = max(0.05*bandwidth_mask, E)` marks bands as masked when they fall below 0.01 or 0.05 of the follower. Which ratio applies depends on the previous decision, so this is the hysteresis.
  - Above 12 kHz (48 kHz input) it uses a high-pass energy accumulator.
  - The first frames are forced to full band, and the widest bandwidth over neighbouring frames is kept.
  - [libopus analysis.c](https://raw.githubusercontent.com/xiph/opus/main/src/analysis.c)
- D'Alessandro & Shi (2009) detect the original bitrate of a file by analysing its high-frequency spectrum. They report 99% success on 320 kbps MP3s transcoded from 128 and 192 kbps sources (abstract level only). — [NJIT record](https://digitalcommons.njit.edu/fac_pubs/11841)
- Koops et al. (2024) found that a codec detector trained on default settings fails when the encoder cutoff is changed (14/16/18/20 kHz). They write that the cutoff "by itself… is neither necessary nor sufficient to determine whether an audio signal has been encoded with a lossy codec". — [ISMIR 2024](https://zenodo.org/record/14877453/files/000088.pdf)
- In the same paper, FDK-AAC files misclassified as lossless had a roll-off that was stable over time and "preservation of transients above the cutoff frequency, which can often span upwards to the Nyquist frequency". They also had fewer spectral holes. — [ISMIR 2024](https://zenodo.org/record/14877453/files/000088.pdf)
- Harman's patent EP3092640B1 describes a detector that identifies "a consistent brick wall frequency spanning multiple sequential samples". In that patent, no detected brick wall means no treatment. — [EP3092640B1](https://patents.google.com/patent/EP3092640B1/en) (active patent; see section 4)
- Sony's US8295507B2 lists a known problem: prior filter-bank BWE "does not know the extension start band when working on already-decoded signals". Its claim 1 starts by determining an extension start band. — [US8295507B2](https://patents.google.com/patent/US8295507B2/en)
- An informal analyser guide notes that a VBR spectrum "is not constant across the board" (per search snippet; low-quality source) — [appuals](https://appuals.com/how-to-determine-the-true-bitrate-of-any-audio-file).

### Inferences
**Proposed detector** (inference; every threshold below must be tuned on a test corpus):
1. **Two statistics from the existing STFT.**
   - (a) A long-term average power spectrum L(f), averaged in the linear domain and shown in dB. Use a ≥ 10–30 s window, or a whole-selection "Learn" pass.
   - (b) A per-frame "highest active band" in the libopus style: the band is within X dB of the frame or running peak, above a noise floor tied to bit depth, and not masked. Aggregate it with a high percentile (for example the 90th–95th) over frames. Do not use the maximum, because FDK-AAC transients leak above the cutoff.
2. **Edge test.** Look for a candidate fc where L(f) drops by ≥ 25–30 dB within a narrow span (about ≤ 1/8 octave, a few hundred Hz at 16 kHz). The region above fc must then form a flat shelf near the noise or dither floor up to Nyquist or 20 kHz. This is a brick wall, unlike the gradual roll-off of dark mixes, tape or microphones. I found no published numeric steepness criterion, so these numbers are proposals.
3. **Persistence test.** In loud, broadband frames, which are the frames that would carry HF if it existed, less than about 1–2% of frames may show energy more than 20 dB above the floor in [fc + 0.5 kHz, fc + 2 kHz]. Quiet passages say nothing about the cutoff, so weight the test by frame loudness.
4. **Priors as confidence boosters, not requirements.**
   - LAME CBR values: 11.0, 13.5, 15.1, 15.6, 17.0, 17.5, 18.6, 19.4, 19.7, 20.5 kHz.
   - LAME VBR values: 19.5, 19.0, 18.5, 18.0, 17.5, 16.5, 15.5, 14.5, 12.5 kHz.
   - FFmpeg-AAC outputs: 15/16/17/18/20 kHz. FDK about 17 kHz.
   - Opus band edges: 4/6/8/12/20 kHz.
   - Telephony: 3.4 and 7 kHz.
   - Half the old sample rate for resampled material: 11.025, 16, 22.05 and 24 kHz.
5. **False-positive guards.**
   - No snap to a prior if the drop is gradual.
   - No decision before enough loud frames have been seen.
   - Hysteresis on fc, plus slow updates (time constant of seconds), plus a crossfade when fc changes.
   - A "no cutoff detected" state that bypasses the feature.
   - Material with genuinely little HF content (a bass solo, a lowpassed synth, dark classical recordings) must fail the persistence test and not trigger the feature.
6. **UX.** Show the detected fc and a confidence value. Offer a manual cutoff (like the iZotope "Learn" plus Cutoff pattern in section 3) and an auto-freeze. Do not tie the processing amount automatically to the detected fc (patent reason, see section 4).
7. **Cap the generated band at about 20 kHz.** RFC 6716 calls this the accepted upper limit of hearing, and the cap also keeps the generated band away from the 20–24 kHz region where the plugin's current aliasing residue sits (inference).

### Gaps
- The FDK-AAC bandwidth table (`libAACenc/src/bandwidth.cpp`) could not be retrieved (404 at the guessed path). Apple/Core Audio AAC lowpass values were not found from any official source.
- No published numeric steepness criterion (dB per octave) separating codec lowpass from natural roll-off was found. The thresholds above are proposals.
- The LAME 3.100 tables were not checked against the 2010 code read here. The 15% versus 0% default transition-width conflict between the docs and the code is unresolved.
- The electrical-era (1925+) 78 rpm bandwidth figure (about 6 kHz) appeared only in a search summary without a confirmed source.

## 2. BWE methods, level/envelope control, artefacts and evaluation

### Takeaway
There are three deterministic families:
- **Spectral copy-up / translation plus envelope adjustment plus noise floor.** This is SBR. A "blind" variant that estimates the envelope from the lowband alone is described in the 1997 SBR patent itself.
- **Non-linear-device (NLD) harmonic generation.** Rectification-based high-frequency regeneration in speech coding predates 1979, and Larsen/Aarts/Danessis (2002) used an NLD to add one octave to lossy-coded music.
- **Spectral folding.**

All of them break harmonic relationships to some degree. All need noise-floor and tonality control and a time-resolved envelope, so that transients carry over without overflow. The current objective metrics are LSD (with an energy-scaling caveat) and ViSQOL, plus listening tests.

### Cited Findings
**SBR / copy-up**
- The SBR patent (US6680972B1, Coding Technologies, priority 1997-06-10) describes encoding with discarded bands, "transposing the decoded lowband into the discarded bands" at the decoder, adjusting the spectral envelope, and combining the result with the decoded signal. It describes two modes:
  - SBR-1: envelope estimated from the decoded lowband alone, which is blind.
  - SBR-2: envelope information transmitted.
  - [US6680972B1](https://patents.google.com/patent/US6680972B1/en)
- Dietz, Liljeryd, Kjörling, Kunz, "Spectral Band Replication, a novel approach in audio coding" (AES 112th Convention, 2002, preprint 5553): SBR "reconstructs the high frequency components of an audio signal on the receiver side" (abstract) — [AES E-Library 11328](https://aes2.org/publications/elibrary-page/?id=11328). SBR became the basis of MPEG-4 HE-AAC, standardised in 2003 (secondary source) — [Wikipedia: SBR](https://en.wikipedia.org/wiki/Spectral_band_replication).
- **SBR noise-floor family** (US6708145, priority SE9900256 from 1999; later US8036881, US8543385, RE43189; EP1914728/EP1914729):
  - It addresses "insufficient noise contents in a regenerated highband, and spectral holes" by adaptively adding a noise floor.
  - It "also prevents unwanted noise substitution for harmonics".
  - The encoder estimates the noise floor of the original "using dip- and peak-followers applied to a spectral representation".
  - Sources: [US6708145](https://patents.google.com/patent/US6708145), [EP1914729 A1](https://data.epo.org/publication-server/rest/v1.2/patents/EP1914729NWA1/document.pdf)

**Rectification and spectral folding (speech coding, 1979)**
- Makhoul & Berouti, "High-frequency regeneration in speech coding systems", ICASSP 1979:
  - The "traditional" HFR method was to rectify the baseband and then flatten the spectrum. The authors report that the degree of rectification does not affect the output speech.
  - They introduce spectral duplication by folding or translation.
  - They propose pitch-adaptive duplication to fix the breaking of harmonic structure caused by duplication.
  - Source (abstract level): [DOI 10.1109/ICASSP.1979.1170672](https://unpaywall.org/10.1109%2FICASSP.1979.1170672)

**NLD-based HF BWE for audio**
- Larsen, Aarts, Danessis, "Efficient high-frequency bandwidth extension of music and speech" (AES 112th Convention, 2002, paper 5627; Philips Research and the University of Salford). The algorithm "adds an octave of high-frequency content" using "a non-linearity", to recover high end removed by lossy compression, for music and speech (abstract level). — [AES E-Library 11432](https://www.aes.org/e-lib/browse.cfm?elib=11432)
- Larsen & Aarts, *Audio Bandwidth Extension* (Wiley, 2004, ISBN 978-0-470-85864-6) has a chapter 5 "High-frequency Bandwidth Extension for Audio" and a chapter 8 "Bandwidth Extension Patent Overview". — [Publisher flyer (TU/e)](https://www.sps.tue.nl/rmaarts/BWE_Book/AartsLarsenBWE.pdf)
- Liu, Lee, Hsu, "High frequency reconstruction for band-limited audio signals", DAFx-03 (pp. 243–248), targets MP3 material whose bandwidth is limited to about 16 kHz (per search snippet) — [DAFx archive](https://dafx.de/paper-archive/details/JJyZ-SOkU2zZcaFZ2nS_3w). The same authors have an AES paper titled "High Frequency Reconstruction by Linear Extrapolation"; whether it is the same work is unconfirmed — [AES E-Library 12426](https://www.aes.org/e-lib/browse.cfm?elib=12426).

**Blind BWE on decoded signals (Sony)**
- Sony US8295507B2 (priority 2006-11-09) is a blind band extender for decoded signals:
  - It determines an extension start band.
  - It generates the high subbands by multiplying the subbands just below the start band by gain coefficients.
  - It runs transient detection on those lower subbands to group them in time.
  - Envelope estimation appears in dependent claims.
  - [US8295507B2](https://patents.google.com/patent/US8295507B2/en)
- The prior-art problems listed in US8295507B2 work as a design checklist:
  - Local-oscillator mixing with fixed passbands gives inflexible gain (JP2004-184472).
  - FFT-domain envelope estimation from the lowband causes time-domain aliasing tied to the transform length (JP2002-175092).
  - A frame-based filter-bank envelope "cannot follow temporal changes within a frame", "can overflow on very large inputs", and does not know the start band (JP3538122).
  - [US8295507B2](https://patents.google.com/patent/US8295507B2/en)
- Later Sony band-extension patents estimate high-band subband power from low-band features. They note that harmonic generation by squaring or cubing can leave gaps in the spectral envelope, and that quality suffers when the real high-band power exceeds the estimate (per search snippet) — [US10134418](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10134418), [US10381019](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10381019).

**Harmonic transposition and quality-dependent treatments**
- Dolby's harmonic transposition (USAC-era) describes a transposer built from an analysis window, a transform, "phase multiplication by T", a synthesis window and different analysis/synthesis strides, plus a decoder embodiment. — [US9236061B2](https://patents.google.com/patent/US9236061B2/en)
- Harman's EP3092640B1 lists these treatments for compressed audio, applied according to a quality indication derived from the brick-wall frequency: "bandwidth extension above the cutoff, inband harmonic fill, transient enhancement, soundstage enhancement, reverb fill, masked signal fill, and harmonic phase alignment". — [EP3092640B1](https://patents.google.com/patent/EP3092640B1/en)

**Exciter principle (1976)**
- Aphex/Knoppel US4150253A (priority 1976): one signal path is high-pass filtered, phase-shifted and passed through a "harmonic creator" that adds low-order harmonics to the stronger peaks. The result is attenuated and recombined with the untouched path. — [US4150253A](https://patents.google.com/patent/US4150253A/en)

**Neural BWE (for contrast) and evaluation**
- AudioSR (diffusion-based, 2023) upsamples inputs of 2–16 kHz bandwidth to 24 kHz bandwidth at 48 kHz. It names "bandwidth mismatch" between test and training data as a cause of model failure. — [arXiv 2309.07314](https://arxiv.org/abs/2309.07314v1)
- The AudioSR repository includes an "LSD calculation pitfall" demo showing that energy scaling matters for a fair log-spectral-distance evaluation (per search snippet) — [AudioSR GitHub](https://github.com/haoheliu/versatile_audio_super_resolution).
- Recent BWE work reports results as LSD and ViSQOL (for example a 2025 latent bridge model paper) (per search snippet) — [arXiv 2509.17609](https://arxiv.org/pdf/2509.17609v3).

### Inferences
**Recommended architecture: two deterministic generators blended by tonality** (inference):
- **A. Time-domain NLD path, reusing the existing 2x-OS ADAA harmonic generator.** This matches Larsen/Aarts/Danessis in structure and is close to 1970s prior art.
  - Signal chain: bandpass the source octave [fc/2, fc] → NLD → high-pass at fc → low-pass at min(2·fc, about 20 kHz) → envelope-matched gain → sum.
  - A full-wave rectifier |x| (or a Chebyshev T2 term) maps a sinusoid at f to 2f, which is octave-up.
  - On polyphonic input the same NLD also produces intermodulation products inside the new band, which gives a noisy or rough texture. That suits cymbals and sibilants and does less well on sustained tonal material.
  - Homogeneous NLDs (|x|, half-wave rectification) scale linearly with input level, so the generated band follows the source level. A square law (x²) makes the generated level depend on input level and would need compensation. This homogeneity point is background DSP knowledge that I did not verify in a source here.
  - Latency is that of the filters and the oversampler only.
- **B. STFT copy-up (translation) path.** This is the classic SBR idea, whose basic US patents have expired.
  - For each frame, copy source-band bins [fc − B, fc] up to [fc, fc + B]. Repeat patches until about 20 kHz.
  - A shift of Δk bins at hop H needs a per-frame phase rotation of 2π·Δk·H/N to stay coherent (standard STFT property).
  - Translation preserves the time envelope and transients well, but it breaks harmonic ratios (Makhoul & Berouti).
  - Mitigations: favour noise and flattening on tonal patches (the "inverse filtering" idea), add a shaped noise floor, and limit noise substitution on clearly harmonic peaks (the noise-floor patent family).
- **Blend.** Weight A versus B (and noise) by the spectral flatness or tonality of the source band. The plugin already has a tonality estimator for its resonance work.

**Level and envelope control (inference):**
1. Fit a line to L(f) in dB against log2(f) over the top 1–1.5 octaves below fc, excluding the last about 1/12 octave (the transition band). The slope s is in dB per octave.
2. The target envelope for the new band is the extrapolated line plus a conservative extra tilt (for example −3 to −6 dB per octave), capped at the source-band level.
3. Per frame, scale the generated band by the short-term energy of the source band, with a fast attack (about 1 ms) and a release of about 30–80 ms. This carries transients, avoids the "cannot follow temporal changes within a frame" problem, and needs a soft limiter or ceiling against the overflow case.
4. Crossfade across frequency around fc ("smoothing", as in iZotope Spectral Recovery).
5. An optional "patching" step fills codec holes below fc. Keep it subtle.

**Material-specific guidance (inference):**
- MP3/AAC cutoffs at 15–20 kHz need at most one octave, capped at 20 kHz. This is the safest case.
- Telephone band (3.4 kHz) and acoustic-era recordings (about 2.5 kHz) are much harder: generating 3.4–8 kHz content is speech-specific (fricatives) and artefact-prone. Offer a separate speech mode or a lower maximum amount.
- Restoring the low end (below 300 Hz in telephony) is a different problem and out of scope.

**Evaluation plan (inference):**
- Build a test set from lossless masters: encode with LAME CBR 128/192 and -V2/-V5, FFmpeg-AAC 128, FDK-AAC if available, Opus at low rates (SWB/WB) and a G.711-style 300–3400 Hz band limit. Decode, apply BWE and compare with the original.
- Metrics:
  - LSD restricted to the regenerated band, with energy normalisation (the AudioSR pitfall).
  - Slope-continuity error in dB per octave.
  - Overshoot energy above the original.
  - HF time-envelope correlation, for transient smear.
  - Spectral-flatness mismatch, for "metallic" tonal artefacts.
  - Alias and image checks with sweeps.
- Negative controls: naturally dark lossless recordings must give "no cutoff" and therefore no processing.
- Listening: a MUSHRA-style test (ITU-R BS.1534, hidden reference plus lowpass anchors). This is background knowledge; the standard was not fetched in this pass.

### Gaps
- The full texts of Larsen/Aarts/Danessis (2002), chapter 5 of the Larsen & Aarts book and the DAFx-03 paper were not accessed. Their exact NLD choice, filter edges, gain rule and listening-test results are unknown.
- I found no open primary description of the HE-AAC decoder's envelope adjuster, inverse filtering and sinusoid-addition details. The ISO/IEC 14496-3 or 3GPP TS 26.404 text was not fetched.
- I found no published objective study comparing NLD versus copy-up blind BWE on lossy music.
- The ITU-R BS.1534 (MUSHRA) text was not fetched.

## 3. Commercial "restoration" / exciter-based BWE features and how they describe their behaviour (official sources)

### Takeaway
Vendors describe a cutoff detector or "Learn" step, synthesis above the cutoff with a smoothing crossfade, optional hole filling below the cutoff, and an amount control. Consumer DSPs (Sony DSEE, Harman Clari-Fi) describe "restoring" high frequencies lost to compression, increasingly with AI or a "predictive model". None of them publishes its algorithm, and independent verification is rare.

### Cited Findings
- **iZotope RX Spectral Recovery** (introduced in RX 8; RX 8 help):
  - It "automatically adds missing upper frequencies to bandwidth-limited speech content" and "patches holes in the frequency spectrum due to compression artifacts". It is aimed at VoIP recordings (Skype, Zoom) where "there is a hard cutoff above which no audio exists".
  - Controls:
    - **Learn** suggests Cutoff and Smoothing.
    - **Cutoff** is "the frequency where the original audio signal stops or fades".
    - **Amount** is the energy added above the cutoff.
    - **Vowel/Sibilant Balance** sets the level of the synthesized vowel and sibilant sounds.
    - **Smoothing** is "similar to a crossfade, but happens across frequencies near the Cutoff".
    - **Spectral Patching** fills holes below the cutoff; iZotope says it is "very subtle audibly, but produces a visually natural spectrogram image".
  - [iZotope RX 8 Help: Spectral Recovery](https://s3.amazonaws.com/izotopedownloads/docs/rx8/en/spectral-recovery/index.html)
- **Sony DSEE:**
  - It "enhances the sound quality of compressed audio files by restoring high-range sound removed by the compression process" — [Sony support S500014315](https://www.sony.co.in/electronics/support/articles/S500014315).
  - DSEE HX upscales toward High-Resolution quality while restoring the high range — [Sony Walkman help guide](https://helpguide.sony.net/dmp/nwzf880_zx1/v1/en/content/cd-hires.html).
  - DSEE Extreme/Ultimate use AI, and Sony states that very low bit-rate songs won't benefit much (per search snippet) — [Sony support 00230269](https://www.sony.ca/en/electronics/support/wireless-headphones-bluetooth-headphones/wh-ch710n/articles/00230269).
  - Wikipedia (secondary) says DSEE has been in Walkman products since 2006 — [Wikipedia: DSEE](https://en.wikipedia.org/wiki/DSEE).
- **Harman Clari-Fi:**
  - Described as an "exclusive HARMAN patented technology" that analyses digital audio files in real time and corrects waveform deficiencies based on the existing audio. It works with MP3, AAC, satellite radio and streaming — [Harman Car Audio: Clari-Fi](https://car.harman.com/solutions/car-audio/clari-fi).
  - It uses "a proprietary predictive model" that recreates lost information. It shipped in the HTC One (M8) Harman Kardon edition and the 2015 Lexus NX, and was ported to Cadence Tensilica HiFi DSPs (per search snippets) — [Harman newsroom](https://news.harman.com/releases/clari-fi), [Business Wire (Harman release)](https://www.businesswire.com/news/home/20140421005288/en/3189404/Audio-Enriching-HARMAN-Clari-Fi-Technology-Premiere-All-New-Lexus).
  - An AP reviewer was sceptical about the audible benefit (press, per search snippet) — [phys.org (AP)](https://phys.org/news/2014-06-equalizer-apps-clari-fi.pdf).
  - The likely related patent is EP3092640B1, whose inventors are Harman staff (see section 4). That this patent covers Clari-Fi is an inference.
- **Waves MaxxAudio:** the official store listing mentions only benefits such as "clearer highs". I found no official description of MaxxTreble's algorithm. — [Microsoft Store: MaxxAudio](https://apps.microsoft.com/detail/9nhs545j4sc9?hl=en-US)
- **Supraluminal UNCHIRP** (reseller page, not official): a treble control that "synthesizes new harmonics to fill the gap left by low-bitrate encoding" (per search snippet) — [Toolfarm listing](https://www.toolfarm.com/?p=12594).

### Inferences
- The iZotope control set maps directly onto this design (inference): auto-detect or "Learn" for fc, Amount, Smoothing around fc, optional hole patching, and a tonal-versus-noisy balance (Vowel/Sibilant becomes a "Harmonic vs Air/Noise" balance).
- Sony's note that very low-bitrate material benefits little is consistent with keeping a conservative maximum amount when fc is low (inference).
- Marketing language such as "restores the original" should be avoided, because blind BWE synthesises plausible content and does not recover the original. Describe the feature as "regenerates/extends" (inference).

### Gaps
- I found no official technical description for Waves MaxxTreble, Yamaha Compressed Music Enhancer, Pioneer/Onkyo Advanced Sound Retriever or Creative Crystalizer.
- RX 10's reported improvements (better upper-frequency resynthesis, new low-frequency resynthesis) appeared only in a search summary; the source page was not confirmed.

## 4. Patent landscape (SBR/HE-AAC, harmonic transposition, NLD/exciter, blind BWE) and what is safe to implement

### Takeaway
This is engineering triage, not legal advice.
- **Expired in the US:** the foundational SBR copy-up plus envelope-adjustment patents (priority 1997; US6680972 expired 2018-06-09, divisional US7328162 expired 2020-03-27). The SBR-1 blind mode is disclosed in the same patent. The 1976 Aphex exciter patent has also expired, and 1979 rectification/folding HFR is published prior art.
- **Still active in 2026:** Dolby's harmonic-transposition family (phase-vocoder or subband transposition with phase multiplication; priority 2009; US9236061 active to an adjusted 2033-10-12; continuations granted up to 2025) and Harman's EP3092640B1 (brick-wall-detection-conditioned enhancement of compressed audio; active to about 2035-01-06).
- **Safest design:** time-domain NLD plus linear spectral translation plus a shaped noise floor, with a user-set amount. Avoid phase-vocoder harmonic transposition, and do not automatically scale the treatment by the detected brick-wall frequency.

### Cited Findings
| Patent / document | Assignee | Priority (earliest) | Status per source | Technique |
|---|---|---|---|---|
| US6680972B1 "Source coding enhancement using spectral-band replication" | Coding Technologies Sweden AB → Dolby International AB | 1997-06-10 (SE9702213); also 1997-12-12 (SE9704634); PCT/IB98/00893 filed 1998-06-09 | "Expired - Lifetime", 2018-06-09 — [Google Patents](https://patents.google.com/patent/US6680972B1/en) | Transposition of the lowband into discarded bands plus envelope adjustment; SBR-1 (blind) and SBR-2 modes |
| US7328162B2 (divisional of the above) | same | 1997-06-10 | "Expired - Lifetime", adjusted expiration 2020-03-27 — [Google Patents](https://patents.google.com/patent/US7328162B2/en) | same family |
| US6925116B2, US7283955B2 (same family) | same | 1997 | Not individually checked; listed as family members — [Google Patents US6680972B1](https://patents.google.com/patent/US6680972B1/en) | same family |
| EP0940015 (European counterpart, same title) | same | 1997 | Status not checked; title per search — [Google Patents](https://patents.google.com/patent/EP0940015) | same family |
| US6708145 / RE43189 / US8036881 / US8543385, EP1914728/9 "…adaptive noise-floor addition and noise substitution limiting" | Coding Technologies → Dolby International | SE9900256 (1999) | US8036881 listed "Expired - Fee Related"; others not individually checked — [US8036881](https://patents.google.com/patent/US8036881), [US6708145](https://patents.google.com/patent/US6708145) | Adaptive noise floor in the regenerated highband; no noise substitution on harmonics |
| US9236061B2 "Harmonic transposition in an audio coding method and system" (Ekstrand, Villemoes) | Dolby International AB | 2009-01-28 (Google); US prov. 61/243,624 (2009-09-18); PCT/EP2010/053222 (2010-03-12) | "Active", adjusted expiration 2033-10-12 — [Google Patents](https://patents.google.com/patent/US9236061B2/en) | Transposer with analysis/synthesis windows, phase × T, different strides; decoder embodiment |
| US11562755B2, US12136429B2 (continuations; US12136429 filed 2023-11-29, terminal disclaimer) | Dolby International AB | same chain | Granted; the terminal disclaimer ties US12136429 to the parent term (per search snippet) — [US11562755](https://patents.google.com/patent/US11562755), [USPTO Gazette US12136429](https://patentsgazette.uspto.gov/week45/OG/html/1528-1/US12136429-20241105.html) | same |
| EP2392005B1 "Improved harmonic transposition" | Dolby International AB | SE 0900087 (2009-01-28); US 243624 P (2009-09-18) | Granted; current EP status not verified (per search snippet) — [Google Patents](https://patents.google.com/patent/EP2392005B1) | same |
| CA3162807 "Cross product enhanced harmonic transposition" (Villemoes, Hedelin); US12266374B2 "Cross product enhanced subband block based harmonic transposition" | Dolby | US 61/145,223 (2009-01-16) | CA issued 2024-04-23; US granted 2025-04-01 (per search snippets) — [CIPO](https://brevets-patents.ic.gc.ca/opic-cipo/cpd/eng/patent/3162807/summary.html), [USPTO Gazette](https://patentsgazette.uspto.gov/week13/OG/html/1533-1/US12266374-20250401.html) | Cross-product terms in harmonic transposition |
| EP2526550B1 "Improved subband block based harmonic transposition" | Dolby | — | EPO grant 2019-05-22 (NO validation, per search snippet) — [Patentstyret](https://search.patentstyret.no/Patentskrifter/Publisering/EP2526550.pdf) | Subband-block transposition |
| EP4148732 (cross-product transposition application) | Dolby | — | "Brevet déchu" (lapsed) in the Monaco register (per search snippet) — [MCIPO](https://mcipo.gouv.mc/en/register/data/patent/pn/EP4148732) | — |
| EP3092640B1 "Signal quality-based enhancement and compensation of compressed audio signals" (Heber, Soulodre) | Harman International Industries | 2014-01-07 (US prov. 61/924,641) | "Active", anticipated expiration 2035-01-06 — [Google Patents](https://patents.google.com/patent/EP3092640B1/en) | Detect a consistent brick-wall frequency; treatment indication proportional to it; per-component treatment of losses |
| US8295507B2 "Frequency band extending apparatus…" (Mitsufuji, Chinen, Honma, Makino) | Sony Corp | 2006-11-09 (JP2006-304501) | "Expired - Fee Related" (adjusted expiration would have been 2031-05-17) — [Google Patents](https://patents.google.com/patent/US8295507B2/en) | Extension start band; gain-scaled copy of subbands just below it; transient-based time grouping |
| US10134418, US10381019 "Frequency band extension apparatus…" | Sony | — | Status not checked (per search snippet) — [US10134418](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10134418), [US10381019](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10381019) | High-band subband power estimated from low-band features |
| US4150253A "Signal distortion circuit and method of use" (Curt A. Knoppel; Aphex) | Inter Tech Exchange → Aphex Systems | 1976-03-15 | "Expired - Lifetime" (anticipated 1996-04-17) — [Google Patents](https://patents.google.com/patent/US4150253A/en) | HPF + phase shift + harmonic creator, attenuated and mixed back (exciter principle) |
| US7899192 "Method for dynamically adjusting the spectral content of an audio signal" | Not verified | — | Not checked (per search snippet) — [uspto.report](https://uspto.report/patent/grant/7,899,192) | Detects harmonically deficient sections and synthesises higher-order harmonics |
| EP1357733A1 "Audio bandwidth extending system and method" | Not verified | 2003 publication | Not checked (per search snippet) — [EPO](https://data.epo.org/gpi/EP1357733A1) | Generates harmonics and adds them back (perceived bandwidth in mobile phones) |

- **Prior-art publications (non-patent).** These establish public disclosure dates for generic techniques:
  - Makhoul & Berouti, ICASSP 1979: rectification HFR, spectral folding and translation — [DOI record](https://unpaywall.org/10.1109%2FICASSP.1979.1170672).
  - Dietz et al., AES 2002: SBR — [AES 11328](https://aes2.org/publications/elibrary-page/?id=11328).
  - Larsen, Aarts, Danessis, AES 2002: NLD adding one octave to lossy-coded audio — [AES 11432](https://www.aes.org/e-lib/browse.cfm?elib=11432).
  - Liu, Lee, Hsu, DAFx 2003: HFR for MP3 — [DAFx](https://dafx.de/paper-archive/details/JJyZ-SOkU2zZcaFZ2nS_3w).
  - libopus bandwidth detection (BSD-2, © 2011) — [analysis.c](https://raw.githubusercontent.com/xiph/opus/main/src/analysis.c).
- **Pool licensing.** Via LA's AAC program covers AAC-LC, HE-AAC, HE-AAC v2, xHE-AAC and MPEG-D DRC — [Via LA AAC](https://www.via-la.com/licensing-2/aac/). I found no official per-patent expiry list. A community thread estimates AAC patent expiries from Google Patents and calls its estimates unverified — [Hydrogenaudio thread](https://hydrogenaud.io/index.php/topic,121109.0.html).
- **Philips.** Aarts and Larsen are inventors on the "Infra bass" low-frequency BWE application US 2001/0036285 — [uspto.report](https://uspto.report/patent/app/20010036285). No Philips HF-NLD BWE patent was identified.

### Inferences
**Safe-to-implement triage (inference, not legal advice; confirm with counsel before release):**
1. **Low risk (expired or old prior art):**
   - Time-domain exciter-style HF generation: HPF or BPF, a memoryless NLD (rectifier or polynomial), filtering and mixing back. Precedent: Aphex 1976 (expired), rectification HFR in 1979, Larsen et al. 2002 publication.
   - Linear spectral translation or folding with envelope adjustment and blind envelope estimation from the lowband. Precedent: Makhoul 1979; SBR US6680972 (expired 2018) and US7328162 (expired 2020).
   - Sony's gain-scaled subband copy with transient grouping (US8295507, lapsed for non-payment).
   - Old prior art does not protect against newer patents that claim specific combinations, so the specific combinations still matter.
2. **Avoid or design around:**
   - Phase-vocoder or filter-bank harmonic transposition (multiplying subband phases by an integer T, stride changes, "subband block based", cross products). The Dolby family is active to about 2030–2033 in the US. The claims were not read, so treat any frequency-domain transposition by ×2/×3/×4 as high risk until counsel reviews it. The plugin's 2x-OS time-domain NLD is the safer way to get octave-up harmonics.
   - Do not make the processing amount an automatic function of the detected brick-wall frequency, as in "lower cutoff → more treatment" (Harman EP3092640B1, active to about 2035 in validated EP states; US counterparts not identified).
   - Keep the amount user-set. Use detection only to place the start frequency, show it to the user, and allow a manual override. This still needs counsel's review, because claim 1 was only seen in summary form.
3. **Do not implement learned-regression high-band power estimation** in the style of the later Sony patents (US10134418/US10381019, status unknown). Use transparent slope extrapolation from the measured long-term spectrum instead.
4. **Code licensing.** Copying or porting ideas from libopus `analysis.c` is permissively licensed (BSD-2), which is compatible with an AGPL project. Patent questions are separate from copyright.

### Gaps
- Claim texts were not read for US9236061, US11562755, US12136429, EP2392005B1, CA3162807, US12266374 or EP3092640B1. The legal status of the EP patents in individual countries (validation, annuities) was not checked, and Google's status field is only an assumption.
- I found no patent and no official technical description for Waves MaxxTreble. The Waves MaxxBass patent number was not verified in this pass.
- Philips or Aarts/Larsen patents on HF NLD-based BWE were not identified. Chapter 8 of their book (patent overview) was not accessed.
- Fraunhofer's phase-vocoder "harmonic bandwidth extension" (USAC era) patent family was not searched.
- Whether the Sony DSEE or Harman Clari-Fi products practise the specific patents listed above is not established.
- The status of US6925116B2, US7283955B2, EP0940015, US6708145, RE43189 and US8543385 was not individually verified. Expiry is inferred from 1997–1999 priority dates plus 20-year terms, with patent term adjustment possible, as US7328162 shows.

# Slate Digital Fresh Air and the family of harmonic exciters / high-frequency enhancers

Scope: public sources only (vendor pages and manuals, patents, papers, magazine reviews, forums). Research date: 2026-12-20. Budget used: about 36 searches/fetches.
Purpose: feed the design of an original "air / harmonic reconstruction" engine in ZYGOTE SPECTRAIR. Nothing here describes proprietary code; vendor statements are reported as vendor statements.
Tag legend: [OFFICIAL] vendor product page or vendor blog, [MANUAL] user manual or plug-in guide, [PATENT] patent text, [PAPER] journal/conference paper, [BOOK] book or publisher material, [REVIEW] magazine, press, tutorial or encyclopedia (secondary), [FORUM] user posts or unverified uploads, [INFERENCE] my own reasoning from the cited facts.
Quoting policy: content is paraphrased; only control names, mode names and a few short official descriptors are kept verbatim. "(search excerpt)" means the claim came from a search-result excerpt and the page itself was not fetched.

## Q1. Fresh Air: what is it documented to do, and which processing categories can plausibly explain it?

### Takeaway
Officially, Fresh Air is a two-knob "dynamic high frequency processor" (Mid Air for high-mid presence, High Air for highs/"air", plus Link, Trim and Bypass) made of several parallel processes, inspired by Dolby-A-modded vintage exciters and developed by Kilohearts for Slate. Slate publishes no band frequencies, curves, time constants, latency, oversampling or measurements. Independent sources add only that it is very light on CPU and easy to overdo. The best-fitting hypothesis, which is not verified, is a parallel, level-dependent HF lift in two high-passed bands, possibly with mild harmonic generation.

### Cited Findings
- [OFFICIAL] Slate calls Fresh Air a dynamic high-frequency processor, based on vintage exciter circuits and advanced dynamics processing. It is built on exciters modified from Dolby-A noise-reduction units and runs several parallel processes, all controlled by two knobs (Mid Air, High Air). — [Slate Digital, Fresh Air product page](https://slatedigital.com/fresh-air/)
- [OFFICIAL] Marketing promises the smoothest high end with no harshness or brittleness, adding brilliance and shimmer. Recommended uses: lead vocals, drums, individual tracks and the mix bus (FAQ: vocals, beats, samples, full mixes). The page gives no measurement behind the no-harshness claim. — [Slate Digital, Fresh Air product page](https://slatedigital.com/fresh-air/)
- [OFFICIAL] Distribution: part of the Slate Digital Free Collection. It is also sold standalone and included in the Complete Access subscription. — [Slate Digital, Fresh Air product page](https://slatedigital.com/fresh-air/)
- [MANUAL] Controls:
  - Mid Air boosts high-mid frequencies. It targets presence and is recommended for vocals.
  - High Air boosts the highs (brightness, "air").
  - Link moves both knobs together, and the manual recommends it for fine-tuning.
  - Trim offsets the output-level rise caused by boosting the Air knobs, for level-matching and to avoid clipping on the mix bus or before other processors.
  - Bypass is a true bypass.
  - The output meter reads dBFS (peak and RMS) and has a clip light above 0 dBFS. — [Slate Digital docs, Fresh Air manual](https://docs.slatedigital.com/FreshAir/Fresh%20Air.html)
- [MANUAL] The processing is described only as a dynamic process, inspired by a classic Dolby-A-modded exciter and using several parallel processes. Credits: created by Slate Digital, developed by the Kilohearts team. The manual gives no knob ranges, band frequencies, ratios, time constants, latency, oversampling or CPU figures, and says nothing about transients or sibilance. — [Slate Digital docs, Fresh Air manual](https://docs.slatedigital.com/FreshAir/Fresh%20Air.html)
- [REVIEW] A Production Expert article titled as a "software product of 2020" pick calls it very light on CPU even when pushed hard, and says it adds character that EQ alone does not (search excerpt). — [Production Expert](https://www.pro-tools-expert.com/production-expert-1/slate-digital-fresh-air-software-product-of-2020)
- [REVIEW] ProducerHive lists low CPU use as a pro and the effect being easy to overdo as a con (search excerpt). — [ProducerHive](https://producerhive.com/buyer-guides/vst/slate-digital-fresh-air/)
- [REVIEW] At launch (Nov 2020) it was offered free and positioned as a tool to smooth and brighten the high end. Formats: VST, VST3, AU, AAX. — [MusicRadar](https://www.musicradar.com/news/slate-digital-is-releasing-a-free-plugin-fresh-air-to-smooth-out-your-high-end); [Bedroom Producers Blog](https://bedroomproducersblog.com/2020/11/27/slate-fresh-air/)
- [REVIEW] A Fresh Air vs soothe3 comparison table gives a latency figure for soothe3 but none for Fresh Air (search excerpt). — [Dubspot comparison](https://blog.dubspot.com/plugins/compare/fresh-air-vs-soothe3)
- [FORUM] A targeted search on Gearspace and KVR found no public Plugin Doctor curves or other measurements of Fresh Air. — [KVR product page and user reviews](https://www.kvraudio.com/product/fresh-air-by-slate-digital)

### Inferences
- [INFERENCE] Candidate processing categories, ranked by how well they fit the documentation:
  1. **Parallel upward compression of one or two high-passed bands (Dolby-A-encode style).** This fits "dynamic", "parallel processes", "Dolby-A modded" and the need for a Trim. Two knobs would map naturally onto Dolby A's two upper bands, a 3 kHz high-pass and a 9 kHz high-pass (see Q4). Slate never states its band frequencies.
  2. **HF harmonic generation in a side-chain (Aphex-style).** This fits "vintage exciter circuits". Whether Fresh Air creates new harmonics at all is undocumented.
  3. **Level-dependent shelving (dynamic EQ).** Mathematically, this is just another way to describe (1).
  4. **Static shelving.** This contradicts the "dynamic process" statement, and it can be tested.
  5. **Transient-dependent processing.** There is no evidence either way.
- [INFERENCE] A Dolby-A-style upward compressor lifts low-level HF more than high-level HF. That is a physically plausible route to the no-harshness claim, because loud sibilance gets less boost. The same mechanism also raises hiss and the noise floor. Neither effect is verified for Fresh Air.
- [INFERENCE] Black-box benchmark protocol for our own comparison. It measures output only and never inspects code.
  - (a) Impulse and null tests for latency.
  - (b) Sine sweeps at stepped levels (for example −60 to 0 dBFS in 10 dB steps) at several knob positions, to plot HF gain against input level (static or dynamic).
  - (c) Single tones (1, 3 and 6 kHz) to look for new harmonics, which would reveal a generator.
  - (d) Twin-tone IMD tests (60 Hz + 7 kHz; 11 kHz + 12 kHz).
  - (e) Tone bursts to measure attack and release.
  - (f) A vocal corpus at matched loudness, measuring the short-term sibilance-band (5–10 kHz) peaks against the long-term level.
  - (g) L-only and R-only signals to test stereo linking.

### Gaps
- Not published: band frequencies, slopes, ratios, thresholds, time constants, latency, oversampling.
- No independent measurement was found, and there is no documented behaviour on transients or sibilance.

## Q2. How does the Aphex Aural Exciter work (patents and manuals)?

### Takeaway
The founding patent (US 4,150,253, Knoppel; priority 1976, granted 1979, now expired) describes this chain: split the signal; high-pass one branch (examples near 1 kHz and 4 kHz, 12 dB/octave); optionally pass only components above an amplitude threshold, which can be set to pass only transients; soft-clip one side with a diode to create low-order odd and even harmonics; attenuate; sum with the dry signal at 20–70 % of its amplitude.

The Type III (Digidesign plug-in guide, 2002) adds:
- a tunable 2nd-order HPF (700 Hz–7 kHz) with Peaking and Null Fill;
- level-dependent harmonics with Timbre (even to odd) and Density (expands low levels, compresses peaks);
- Mix and Drive;
- a deliberate side-chain delay that creates a null near the Tune frequency (called "phase pulling");
- SPR, which phase-advances the bass below about 150 Hz in the main path.

### Cited Findings
- [PATENT] Bibliographic data:
  - US 4,150,253 "Signal distortion circuit and method of use"; inventor Curt A. Knoppel.
  - Priority 15 Mar 1976; filed 26 Jan 1977 (continuation-in-part); granted 17 Apr 1979.
  - First assigned to Inter Tech Exchange Ltd, later to Aphex Systems Ltd. Status: expired.
  - Abstract: two paths, one through an exciter (high-pass filter plus harmonic creator) and an attenuator, then recombined. The harmonic creator makes low-order odd and even harmonics of components above a preset threshold. — [Google Patents US4150253A](https://patents.google.com/patent/US4150253A)
- [PATENT] High-pass details in the claims:
  - Cutoffs of about 1 kHz (claim 12) and 4 kHz (claim 13).
  - 12 dB/octave, with phase shift running from about 0° to 180° (claim 14).
  - The solid-state embodiment uses a 2-pole Butterworth filter at 4 kHz.
  - The valve embodiment gives roughly 360° of phase shift between about 100 Hz and 22 kHz. — [Google Patents US4150253A](https://patents.google.com/patent/US4150253A)
- [PATENT] A variable-gain stage between the filter and the harmonic creator passes only components above a preset amplitude, and claim 16 allows setting it to pass only transients. In the solid-state version a diode softly clips the peaks above a threshold. Clipping only one polarity yields both odd and even harmonics. — [Google Patents US4150253A](https://patents.google.com/patent/US4150253A)
- [PATENT] The excited signal is added at 20 % to 70 % of the amplitude of the unaltered signal (claim 3), electrically or acoustically through separate transducers. The stated benefits are clarity, intelligibility, presence and depth. The inventor admits it is not certain which element does what. — [Google Patents US4150253A](https://patents.google.com/patent/US4150253A)
- [PATENT] Later Aphex patents that cite it:
  - US 5,359,665 (bass enhancement).
  - US 5,424,488 (transient-discriminate harmonics generator; title only, not read).
  - US 8,290,169 B1 (time-shifted harmonics generator: the high-passed path splits into a delayed part and a part sent through a harmonics generator). — [Google Patents US4150253A, cited-by list](https://patents.google.com/patent/US4150253A); [Justia, patents assigned to Aphex LLC](https://patents.justia.com/assignee/aphex-llc)
- [MANUAL] Aphex first introduced the Aural Exciter in 1975, and the plug-in is modelled on the Type III. — [Digidesign, Aphex Aural Exciter Type III Plug-In Guide v2.0 (2002), mirror](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- [MANUAL] Architecture:
  - One path goes out unmodified. The side-chain is a tunable high-pass filter plus a harmonics generator, applying frequency-dependent phase shift and amplitude-dependent harmonics. Its output is mixed back at a lower level.
  - At nominal settings it adds little average level, yet the perceived mid/high increase is large.
  - The block diagram also shows a state-variable filter, a dynamic compressor and a waveform generator (Harmonics, Timbre, Density) in the side-chain, plus an internal +6 dB gain after the HPF. — [Aphex Type III Plug-In Guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- [MANUAL] Filter controls:
  - **Tune** sets the corner of the 2nd-order side-chain HPF, from 700 Hz to 7 kHz.
  - **Peaking** accentuates the Tune frequency and digs a growing dip just below it.
  - **Null Fill** reshapes the HPF to fill the null created when the side-chain is summed with the input. The guide attributes this null ("phase pulling") to the side-chain time delay, which it calls an important part of the operating theory: the delay stretches transients so they seem louder, and the null de-emphasises the Tune region, which emphasises the highs even more.
  - With Null Fill at minimum, the response dips before the shelf boost. At maximum the dip fills, the top of the shelf becomes accentuated, and the Tune point shifts. — [Aphex Type III Plug-In Guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- [MANUAL] Harmonic controls:
  - **Harmonics** sets the amount. Harmonics follow rules that weigh transient versus steady-state content and the relative amplitude of the input, and harmonic gain rises automatically with input level.
  - The vendor says these are not harmonic-distortion products. That is marketing language, since any harmonic created by a nonlinearity is harmonic distortion by definition [INFERENCE].
  - **Timbre** runs from all even harmonics (minimum) to all odd (maximum). The guide asserts that odd harmonics sound softer and even harmonics harsher. — [Aphex Type III Plug-In Guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf); this contradicts common lore, e.g. iZotope names its even-only mode "Warm" — [iZotope Ozone 9 Exciter help](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/exciter/index.html)
- [MANUAL] Level controls:
  - **Mix** ranges up to about a 6 dB boost with Drive on Normal, or about 18 dB with Drive on High.
  - **Drive** sets generator sensitivity to +6 or +18 dB, and the Drive meter's peak hold should sit in the yellow zone.
  - **Density** High expands low-level signals and compresses the highest peaks, giving denser harmonics with better peak control.
  - The guide says the harmonics generator masks clipping of the drive signal. — [Aphex Type III Plug-In Guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- [MANUAL] **SPR** (Spectral Phase Refractor) acts on the main path, making the bass up to about 150 Hz lead in phase relative to the rest of the spectrum. It is claimed to undo bass delay accumulated through recording and reproduction. The vendor says it helps only about half the time. — [Aphex Type III Plug-In Guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- [MANUAL] Usage advice:
  - A little goes a long way; avoid re-processing the same range at mixdown.
  - On a final mix whose tracks were already excited, start with Tune near its maximum (about 7 kHz) for an open, airy result.
  - Unlike EQ, the enhancement is said to leave average level virtually unchanged (vendor claim).
  - The guide claims competing devices only use EQ, expansion, phase scrambling or filtering, raising peak levels and causing fatigue (vendor claim). — [Aphex Type III Plug-In Guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- [REVIEW] Paul White (Sound On Sound, Feb 1995):
  - A side-chain HPF feeds the harmonics generator, which also adds phase shift. A small amount mixed back emphasises transients without much level increase.
  - Tune sets the frequency above which harmonics are generated.
  - Suggested setup: Mix at full, raise Drive, tune by ear, then lower Mix.
  - Because only the top end is emphasised, bass EQ may be needed; excess processing sounds harsh and fatiguing. — [Sound On Sound, How Enhancers Work](https://www.soundonsound.com/techniques/how-enhancers-work)
- [REVIEW] The Tune control on the Aphex Model 204 spans 800 Hz–6 kHz. — [Sound On Sound, Aphex Model 204 review](https://www.soundonsound.com/reviews/aphex-model-204)
- [REVIEW] In the Waves/Aphex Vintage Aural Exciter, the Harmonics control effectively acts as an extra drive control (search excerpt). — [MusicRadar review](https://musicradar.com/reviews/tech/waves-aphex-vintage-aural-exciter-457388)

### Inferences
- [INFERENCE] Converting 20 %–70 % amplitude gives −14.0 dB to −3.1 dB relative to the dry path (20·log10 0.2 and 20·log10 0.7).
- [INFERENCE] The Aphex topology is a band-limited parallel waveshaper with level-dependent drive. The HPF ahead of the nonlinearity prevents bass-treble IMD. It does not prevent HF-HF IMD: two sibilant or cymbal partials at f1 and f2 produce a difference tone f2−f1 that can land in the 0.5–3 kHz presence region, a plausible source of roughness or harshness.
- [INFERENCE] The documented null ("phase pulling") shows that part of the "exciter sound" comes from linear phase interaction between the dry path and a delayed wet path, not only from harmonics. Our engine should design and measure the dry/wet phase relation explicitly instead of leaving it to accident.
- [INFERENCE] Type III harmonic gain rises with input level, while the Dolby-A trick gives the most lift to quiet content (Q4). These are opposite level laws. Both should become measurable options, or be combined in one law.

### Gaps
- The texts of US 5,424,488 and US 8,290,169 were not read, beyond their titles and one-line descriptions.
- The Type III harmonic "laws" are undisclosed, and the Peaking and Null Fill curves appear only as figures without numbers.
- The Type C and Model 204 hardware manuals were not read.

## Q3. How do the other enhancers work (SPL Vitalizer, BBE, Sonnox Inflator, Kush Clariphonic, Maag EQ4 Air Band, iZotope Exciter)?

### Takeaway
The market falls into three families:
- **(A) Harmonic generators:** Aphex, Inflator-style level-dependent waveshaping, iZotope Exciter modes.
- **(B) Redistributors that add no deliberate harmonics:** phase/delay plus dynamic EQ (BBE); steep-filter side-chain EQ with phase manipulation (SPL Vitalizer, as SPL describes it); a compressed side-chain added back (Dolby-A trick, Dolby Spectral Enhancer).
- **(C) Static or parallel EQ boosts:** Kush Clariphonic parallel boosts, Maag Air Band shelf.

Family (B) devices are smoother but cannot create content that is missing. Family (A) can create it, at the cost of distortion, aliasing and IMD risk.

| Product | Family | Documented mechanism | Documented side effects / notes |
|---|---|---|---|
| Aphex Aural Exciter | A | HPF side-chain, level-dependent harmonics, phase/delay, mixed back (Q2) | Harsh and fatiguing if overdone |
| BBE Sonic Maximizer | B | Band delays (lows about 2.5 ms, low-mids about 0.5 ms) plus dynamic level control above 1.2 kHz | Smooth; weaker on dull material |
| SPL Vitalizer | B (per SPL); disputed | Steep side-chain filters and phase changes accentuate existing harmonics | Can raise noise, aggravate sibilance, expose existing distortion |
| Dolby Spectral Enhancer | B | Filter bank in side-chain, heavy compression, added back | — |
| Sonnox Oxford Inflator | A | Level-dependent curve (Curve) with dry/wet (Effect), optional band split | Band split suggested to reduce IMD |
| Kush Clariphonic | C | Parallel boost-only shelves/bells summed with unprocessed signal | Interaction between parallel paths |
| Maag EQ4 Air Band | C | Boost-only high shelf at 2.5/5/10/20/40 kHz | Skirt affects lower frequencies |
| iZotope Ozone Exciter | A | Up to 4 bands, saturation modes, Amount, Mix, oversampling, post-filter shelf | Aliasing addressed by oversampling |

### Cited Findings
- [REVIEW] BBE Sonic Maximizer:
  - Adds no harmonics; it combines phase changes with dynamic EQ.
  - Below 150 Hz: delayed by about 2.5 ms. From 150 Hz to 1.2 kHz: delayed by about 0.5 ms. Above 1.2 kHz: not delayed but under dynamic level control (compression or expansion).
  - Lo-Contour gives −12 to +10 dB below 200 Hz.
  - Little or no boost on low-level signals helps preserve SNR.
  - It enhances good material without harshness but restores dull material less well than the Aphex. — [Sound On Sound, How Enhancers Work (Paul White, 1995)](https://www.soundonsound.com/techniques/how-enhancers-work)
- [REVIEW] BBE's own rationale is a model of a typical loudspeaker plus corrections meant to restore phase relationships (SOS review, search excerpt). — [Sound On Sound BBE review](https://www.soundonsound.com/node/4925640). [FORUM] Sceptics argue the speaker-phase rationale is not effective as claimed. — [rec.audio.pro thread](https://groups.google.com/g/rec.audio.pro/c/YZ0pXKCiY3c)
- [MANUAL] SPL Vitalizer, as SPL/Brainworx describe it (search excerpt of the manual):
  - It is a program equalizer that applies psychoacoustic and audiometric principles.
  - It accentuates harmonics already present, even and odd equally, using steep filters and controlled phase changes, and explicitly not a harmonic generator.
  - It also boosts less audible ranges for loudness.
  - The Mk3-T adds a passive LC mid-high stage. — [Plugin Alliance, SPL Vitalizer Mk3-T manual](https://files.plugin-alliance.com/products/spl_vitalizer_mk3-t/spl_vitalizer_mk3-t_manual.pdf)
- [REVIEW] SPL Vitalizer, independent accounts:
  - A 1994 Music Technology review reportedly says the unit synthesises harmonics, which conflicts with SPL's account (search excerpt). — [muzines archive, SPL Stereo Vitalizer](https://www.muzines.co.uk/articles/spl-stereo-vitalizer/7756)
  - SOS 1995: the Vitalizer builds a side-chain, shapes it additively and subtractively, and adds it back. Phase cancellation in the low mids gives a tight bass lift, and the Harmonics control may involve accidental harmonic synthesis from 4th-order filters.
  - Side effects reported by SOS: it can raise programme noise, and over-processing the top aggravates sibilance and highlights distortion already present. — [Sound On Sound, How Enhancers Work](https://www.soundonsound.com/techniques/how-enhancers-work)
- [REVIEW] Dolby Spectral Enhancer (1990s): a bank of side-chain filters, heavy compression of the filtered signal, added back to the main path. Dynamic equalisers in general add no deliberate distortion and stay less harsh at high settings, but cannot synthesise missing harmonics. — [Sound On Sound, How Enhancers Work](https://www.soundonsound.com/techniques/how-enhancers-work)
- [MANUAL] Sonnox Oxford Inflator:
  - Controls: Input, Effect (dry/wet), Curve, Clip 0dB, Band Split, Output.
  - Clip 0dB on limits the input to digital full scale. Off lets peaks above 0 dBFS through, keeping more harmonic content, and is also suggested for reducing intermodulation when band-splitting.
  - Output overloads are fully avoided only with Effect at 100 % (search excerpts of manual pages 4 and 11). — [Inflator manual p. 4 (mirror)](https://www.manualsdir.com/manuals/741873/sonnox-oxford-inflator.html?page=4); [Inflator manual p. 11 (mirror)](https://www.manualsdir.com/manuals/741873/sonnox-oxford-inflator.html?page=11)
- [MANUAL] Inflator, Curve and band split: Curve changes perceived loudness and tonal character. At its mid position it most resembles valve dynamics and gives the lowest higher-order harmonic levels. Band split is discouraged for natural valve-like warmth. Harmonic levels, crossover frequencies and the transfer function are not published. — [Inflator manual p. 9 (mirror)](https://www.manualsdir.com/manuals/741873/sonnox-oxford-inflator.html?page=9)
- [FORUM] A KVR user claims the Inflator always hard-clips at 0 dB unless Effect is at 100 % (unverified). — [KVR thread](https://www.kvraudio.com/forum/viewtopic.php?p=8593941)
- [REVIEW] Kush Clariphonic architecture (search excerpts of reviews):
  - The input is split and summed at the output from three parts: an unprocessed signal, a signal through the Focus engine only, and a signal through the Clarity engine only.
  - Focus offers Lift and Open frequencies in a Tight (very wide bell) or Diffuse (high shelf) shape.
  - Clarity offers four boost-only treble bands: Presence, Sheen, Shimmer and Silk.
  - A reviewer measured that combining Focus and Clarity pulled the very top back by a few dB instead of adding gain.
  - The later Clariphonic MS hardware replaces the shelves with two boost/cut Focus bells. — [Sound On Sound, Kush Clariphonic review](https://www.soundonsound.com/reviews/kush-audio-clariphonic); [Tape Op review](https://tapeop.com/reviews/gear/88/clariphonic-parallel-eq); [Tape Op, Clariphonic MS](https://tapeop.com/reviews/gear/122/clariphonic-ms-parallel-eq)
- [OFFICIAL] Maag EQ4 Air Band:
  - Plug-in: a boost-only shelf at 2.5, 5, 10, 20 or 40 kHz with Air Gain up to +15 dB. The vendor notes that frequencies below the shelf point are also affected because of its transition slope (search excerpts).
  - Hardware EQ4M listing: shelves at 2.5, 5, 10, 15, 20 and 40 kHz, up to +15 dB. The 500-series module is listed with up to +20 dB by some retailers (versions differ). — [KVR product page (Plugin Alliance EQ4)](https://www.kvraudio.com/product/maeag-audio-eq4-by-plugin-alliance); [Sweetwater EQ4M](https://www.sweetwater.com/store/detail/EQ4M); [Thomann EQ4 500](https://www.thomann.co.uk/maeag_eq4_500.htm)
- [MANUAL] iZotope Ozone 9 Exciter:
  - Up to 4 bands (single-band by default) with draggable crossovers and a Learn function that moves them to spectral minima. The crossover type is not stated.
  - Per-band Amount; Link Bands; Mix (dry/wet); Stereo or Mid/Side processing.
  - Global Oversampling raises the distortion's sample rate to reduce aliasing, at extra CPU cost.
  - A Post Filter high shelf on the wet signal tames HF added by the processing.
  - Modes: Analog (transistor-like odd harmonics), Retro (slowly decaying odd series), Tape (brighter, odd), Tube (tonal, emphasises transient attacks), Warm (only even, quickly decaying), Triode (subtle), Dual Triode (stronger, warmer). Latency is not stated. — [iZotope Ozone 9 Exciter help](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/exciter/index.html); [Ozone 8 Exciter help](https://downloads.izotope.com/docs/ozone8/exciter/index.html)

### Inferences
- [INFERENCE] The Inflator behaves like a level-dependent, essentially memoryless waveshaper with a dry/wet blend. Its band-split option exists because a full-band waveshaper creates IMD between bass and treble. This is the same reason the Aphex high-passes before its generator.
- [INFERENCE] The audible effect of the Maag 20 kHz and 40 kHz settings has to come from the shelf's skirt below 20 kHz. That makes "air" in this sense a very broad, gentle tilt, not a narrow band.
- [INFERENCE] Kush's top-end pull-back when parallel paths are combined is the same phenomenon as the Aphex null: filtered parallel paths summed with the dry signal interfere in phase. Any parallel design needs phase-matched (or linear-phase, latency-matched) branches, or a deliberately designed interaction.
- [INFERENCE] iZotope's Post Filter and oversampling options, and SOS's sibilance and noise warnings, show that vendors themselves treat added HF content as a harshness and aliasing risk that needs a separate control.

### Gaps
- The BBE patent was not located; the inventor and patent number are unverified.
- The Kush band frequencies were not verified.
- The iZotope Neutron Exciter page was not read.
- The full text of the SPL Mk3-T manual was not read.
- The Inflator transfer curve is unpublished.

## Q4. Dolby A: what is the band-split companding principle, and why is its high band associated with "air"?

### Takeaway
Dolby A splits the signal into four bands: 80 Hz low-pass, 80 Hz–3 kHz band-pass, 3 kHz high-pass and 9 kHz high-pass. On encode it adds a compressed copy of each band to the main path, lifting low-level content by about 10 dB, and up to about 15 dB at the very top where the two high bands stack.

Engineers used encode-only processing, often with the two lower bands disabled, as a vocal "air" trick. It is effectively a parallel upward compressor on the highs: quiet HF detail rises a lot, while loud HF content barely changes.

### Cited Findings
- [PAPER] Ray Dolby, "An Audio Noise Reduction System", JAES vol. 15 no. 4, pp. 383–388, October 1967. The abstract describes adding a special signal during recording and removing it on playback to attenuate channel noise, with about 10 dB of unweighted noise reduction (full text paywalled). — [AES E-Library](https://aes2.org/publications/elibrary-page/?id=1083)
- [REVIEW] Dolby A layout:
  - Four bands from 12 dB/octave filters: low-pass 80 Hz, band-pass 80 Hz–3 kHz, high-pass 3 kHz, high-pass 9 kHz.
  - Stacking the two high-pass bands gives more reduction at the top: about 10 dB, rising to about 15 dB at 15 kHz (citing Dolby 1967 and a 1968 *Audio* article).
  - The compander is reported to have a threshold of about −40 dB and a 2:1 ratio, for 10 dB of compression/expansion (search excerpt). — [Wikipedia, Dolby noise-reduction system](https://en.wikipedia.org/wiki/Dolby_noise-reduction_system)
- [OFFICIAL] AudioThing, a vendor selling a "Type A" emulation, describes the "Dolby A trick" (also called Air Hack or John Lennon mod) on its blog:
  - It dates from the late 1960s and early 1970s, after the A301 (1966) and the 361 with the Cat. 22 card (1970).
  - The common mod disables the two lower bands so only the HF bands are encoded.
  - On encode, the bands are compressed and mixed with the dry signal, with more boost for quieter content. Quiet HF gets brighter while loud sounds change little.
  - The vendor claims this adds brightness without new harmonics or distortion. — [AudioThing blog, The Dolby A Trick](https://www.audiothing.net/blog/the-dolby-a-trick/)
- [FORUM] Anecdotes report encode-only Dolby A used on vocals at mixdown and in mastering. — [Audiophile Style forum](https://audiophilestyle.com/forums/topic/57012-dolbya-decoding-feedback-feral-examples-yesno/page/5/)
- [OFFICIAL] Modern emulations add options the original did not document, such as a side-chain filter switch (high-pass or tilt) in Universal Audio's A-Type (search excerpt). — [UA help article](https://help.uaudio.com/hc/en-us/articles/34757792026004)

### Inferences
- [INFERENCE] Encode-only Dolby A is a parallel upward compressor on a high-passed band. Below threshold it acts as a fixed HF shelf boost of up to about 10 dB (more at the very top). Above threshold the boost shrinks toward 0 dB. The result is an inverse-dynamic shelf.
- [INFERENCE] That level law explains the association with "air". Breaths, reverb tails, room tone and cymbal decays sit at low HF levels and are lifted strongly, while loud sibilants are lifted little. The same law also lifts hiss, so a practical design needs a lower gate or expander region (see the BBE approach of not boosting low-level signals, Q3).
- [INFERENCE] The documentation is consistent with Fresh Air's two knobs corresponding to two Dolby-A-like upper bands, but this is unconfirmed (Q1).

### Gaps
- Dolby A attack and release times and the exact per-band thresholds were not obtained from a primary source (Dolby's paper is paywalled).
- No primary Dolby documentation of the "trick" exists in what was found; its history is community and vendor lore.

## Q5. What does the literature say about bandwidth extension, aliasing and its mitigation, IMD, and the perceptual effects of added high harmonics?

### Takeaway
- Bandwidth extension (BWE) is a mature field (Larsen & Aarts 2004) that includes nonlinear-device and SBR-type HF reconstruction.
- Aliasing from nonlinearities is best controlled by combining modest oversampling with antiderivative antialiasing (ADAA; Parker et al. 2016, Bilbao et al. 2017). Kahles et al. (2019) give concrete filter guidance and an audibility criterion (ANMR about −10 dB).
- Perceptual studies show that classic THD/IMD figures predict perceived distortion poorly (Tan, Moore & Zacharov 2003; Geddes & Lee 2003).
- Voice energy in the 5.7–22 kHz range is perceptually significant (Monson et al. 2014).
- No dedicated public study of exciter IMD or of exciter-induced sibilance emphasis was found.

### Cited Findings
- [BOOK] E. Larsen and R. M. Aarts, *Audio Bandwidth Extension: Application of Psychoacoustics, Signal Processing and Loudspeaker Design*, Wiley, September 2004, 312 pp., ISBN 0-470-85864-8.
  - BWE covers methods that raise the perceived or real bandwidth of audio.
  - Chapters include psychoacoustic low-frequency BWE, "High-frequency Bandwidth Extension for Audio", "Bandwidth Extension for Speech" and a BWE patent overview. — [Publisher flyer (TU/e host)](https://www.sps.tue.nl/rmaarts/BWE_Book/AartsLarsenBWE.pdf); [Book homepage](https://www.sps.tue.nl/rmaarts/BWE_Book/bwebook.html)
- [BOOK] According to listings, the HF chapter outline covers nonlinear devices, filtering and spectral band replication, along with pitch, timbre, loudness and hearing-loss topics (search excerpt; chapter text not read). — [Wiley table of contents](https://gov.wiley.com/WileyCDA/WileyTitle/productCd-0470858648,descCd-tableOfContents.html)
- [PAPER] J. D. Parker, V. Zavalishin, E. Le Bivic, "Reducing the Aliasing of Nonlinear Waveshaping Using Continuous-Time Convolution", DAFx-16, Brno, pp. 137–144.
  - The method builds a continuous-time approximation of the signal, applies the nonlinearity, and filters analytically in continuous time.
  - It markedly reduces aliasing, especially combined with low-order oversampling, and extends to feedback systems. — [DAFx paper archive](https://dafx.de/paper-archive/details/vem_XXF5qBbfiWOH2RVVAA); page range confirmed in the reference list of [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- [PAPER] S. Bilbao, F. Esqueda, J. D. Parker, V. Välimäki, "Antiderivative Antialiasing for Memoryless Nonlinearities", IEEE Signal Processing Letters 24(7):1049–1053, 2017.
  - Suited to reduced oversampling rates; uses higher-order antiderivatives.
  - The first-order form equals Parker et al.'s method, and higher orders improve SNR considerably. — [dblp record](https://dblp.org/rec/journals/spl/BilbaoEPV17); [Aalto repository](https://aaltodoc.aalto.fi/items/470aab15-1702-4ccf-a148-24e6173079fb)
- [PAPER] Zheleznov & Bilbao (DAFx-24): cubic interpolation kernels improve ADAA for memoryless nonlinearities, while linear kernels remain preferable for stateful systems (stability). — [DAFx24 paper 33](https://dafx.de/paper-archive/2024/papers/DAFx24_paper_33.pdf)
- [REVIEW] An ADAA tutorial (CCRMA notebook) covers practical points:
  - When consecutive samples are nearly equal, the quotient is ill-conditioned below a tolerance. In that case it evaluates the nonlinearity at the midpoint of the two samples.
  - It recommends first-order ADAA combined with modest (2x) oversampling, noting that oversampling multiplies cost. — [CCRMA ADAA notebook](https://ccrma.stanford.edu/~jatin/Notebooks/adaa.html)
- [PAPER] J. Kahles, F. Esqueda, V. Välimäki, "Oversampling for Nonlinear Waveshaping: Choosing the Right Filters", JAES 67(6):440–449, 2019 (CC BY).
  - Test setup: hard clipping of tones from 27.5 Hz to 4.186 kHz at 44.1 kHz with 8x oversampling; filters with ±1 dB passband and at least 40 dB stopband; scored by the A-weighted noise-to-mask ratio (ANMR).
  - Upsampling: linear interpolation equalised with a high shelf is good enough, and zero-order hold is unsatisfactory.
  - Decimation: interpolated FIR, elliptic and CIC filters all beat the trivial case. CIC was the only one that reached perceptually sufficient suppression across the whole range.
  - For milder nonlinearities, 2x or 4x may be perceptually acceptable.
  - Listening tests place the audible/inaudible aliasing boundary at about −10 dB NMR.
  - ADAA and bandlimited correction functions are more efficient than oversampling, while oversampling is general-purpose. — [Kahles et al. 2019, open-access PDF](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf)
- [PAPER] C.-T. Tan, B. C. J. Moore, N. Zacharov, "The Effect of Nonlinear Distortion on the Perceived Quality of Music and Speech Signals", JAES 51(11):1012–1031, 2003.
  - Hard clipping and full-range distortions strongly lowered quality ratings, while soft clipping and centre clipping changed them little.
  - A multitone-based measure correlated negatively with ratings, well for artificial distortions and less well for real transducers (abstract via search excerpt; full text paywalled). Follow-ups in 2004 proposed a gammatone-based measure (Rnonlin). — [AES E-Library](https://www.aes.org/e-lib/browse.cfm?elib=12197)
- [PAPER] E. Geddes and L. Lee, "Auditory Perception of Nonlinear Distortion" (AES 115th Convention, 2003).
  - The metric is Volterra-based and masking-aware. It ignores gain and offset and weights nonlinearities more heavily at low signal levels.
  - In the authors' own test (34 listeners, 21 stimuli), THD and IMD showed no significant relationship to ratings, while their Gm metric correlated at r = 0.95 (search excerpt). — [AES E-Library](https://www.aes.org/e-lib/browse.cfm?elib=12465)
- [REVIEW] Stereophile reports Geddes saying the metric correlates better without the overall square root. — [Stereophile follow-up, July 2006](https://stereophile.com/content/euphonic-distortion-naughty-nice-follow-july-2006). [FORUM] Slides attributed to the authors suggest Gm < 1 is inaudible and Gm < 3 is "barely perceptible" (unverified upload). — [Scribd, Distortion Perception slides](https://www.scribd.com/doc/38159643/Distortion-Perception)
- [PAPER] B. B. Monson, E. J. Hunter, A. J. Lotto, B. H. Story, "The perceptual significance of high-frequency energy in the human voice", Frontiers in Psychology 5:587, 2014.
  - High-frequency energy (HFE) is defined as the 8 and 16 kHz octave bands (about 5.7–22 kHz). It has traditionally been neglected in speech research.
  - Emerging evidence gives it a larger role than believed in voice quality, localisation and intelligibility, especially for children and hearing-impaired listeners.
  - Experiments without full-bandwidth stimuli may therefore be confounded. — [PMC full text](https://pmc.ncbi.nlm.nih.gov/articles/PMC4059169)
- [PAPER] Follow-up studies by Monson and colleagues (search excerpt; which finding belongs to which paper not verified):
  - Detection of HFE was better in the 8 kHz octave than in the 16 kHz octave and depended on level.
  - Listeners were sensitive to HFE level differences in vowels sung by male singers. — [PMC3985959](https://pmc.ncbi.nlm.nih.gov/articles/PMC3985959); [PMC5570078](https://pmc.ncbi.nlm.nih.gov/articles/PMC5570078)

### Inferences
- [INFERENCE] **First-order ADAA in a parallel path needs delay and EQ compensation.** If the nonlinearity is locally linear (f(x) = a·x, so F(x) = a·x²/2), first-order ADAA gives y[n] = (F(x[n]) − F(x[n−1]))/(x[n] − x[n−1]) = a·(x[n] + x[n−1])/2. That is a 2-tap average: a half-sample delay with magnitude |cos(π f/fs)|. The midpoint fallback in the CCRMA tutorial is consistent with this.
  - The droop at a 48 kHz processing rate is about −2.0 dB at 10 kHz and −11.7 dB at 20 kHz. At 2x (96 kHz) it is about −2.0 dB at 20 kHz, and at 4x (192 kHz) about −0.5 dB at 20 kHz.
  - In a parallel exciter, the dry path must therefore be delayed by the same fractional amount (0.5 sample per ADAA order at the processing rate) and the droop equalised. Otherwise the dry+wet sum shows HF comb/notch deviations, a digital analogue of Aphex "phase pulling".
- [INFERENCE] **Combine metrics.** THD and IMD numbers alone do not predict perceived quality (Tan et al.; Geddes & Lee). Validation should pair them with perceptual measures: ANMR for aliasing, a Gm- or Rnonlin-type metric, and blind listening tests (MUSHRA/ABX).
- [INFERENCE] **HF-HF IMD is the likely harshness mechanism.** In an HF-only exciter, difference tones of dense HF content (sibilance, cymbals) fall into the presence region. A high-pass before the nonlinearity does not prevent this, so it needs its own test (twin-tone 7 + 8 kHz, 11 + 12 kHz).
- [INFERENCE] **Air matters perceptually, near threshold.** The 5.7–22 kHz region carries voice quality, so "air" processing is perceptually meaningful. Because sensitivity drops from the 8 kHz octave to the 16 kHz octave, gains above 16 kHz have a small audible payoff for their risk (noise, aliasing, hiss lift).

### Gaps
- No public measurement study of exciter IMD, aliasing or sibilance emphasis was found, for any product.
- The HF chapter of Larsen & Aarts was not read; only metadata and the outline were.
- The full text of Bilbao et al. 2017 could not be fetched (HTTP 403), so the half-sample delay and droop are derived mathematically above, not quoted.

## Implications for ZYGOTE SPECTRAIR

### Takeaway
The evidence points to a controlled "air" engine that:
- lifts existing quiet HF detail through a level-dependent, phase-coherent parallel path (Dolby-A-like, with a noise-floor guard);
- generates harmonics only from band-limited input, with low-order shapes and ADAA plus 2–4x oversampling, and only when the source lacks HF content;
- coordinates with the resonance/sibilance detector so loud sibilants are never boosted;
- is always judged at matched loudness, with perceptual metrics alongside THD/IMD.

All numeric targets below are proposed initial engineering targets [INFERENCE], to be calibrated by listening tests. They are not facts from the sources.

### Cited Findings
- HPF before the nonlinearity (Aphex patent and Type III). — [US4150253A](https://patents.google.com/patent/US4150253A); [Aphex Type III guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- Band splitting to reduce IMD (Inflator). — [Inflator manual mirror](https://www.manualsdir.com/manuals/741873/sonnox-oxford-inflator.html?page=4)
- Level-dependent HF lift (Dolby A trick) and no boost on low-level signals to protect SNR (BBE). — [AudioThing](https://www.audiothing.net/blog/the-dolby-a-trick/); [SOS 1995](https://www.soundonsound.com/techniques/how-enhancers-work)
- Sibilance aggravation, noise rise and harsh, fatiguing results when overdone. — [SOS 1995](https://www.soundonsound.com/techniques/how-enhancers-work)
- Side-chain delay creates a null ("phase pulling"); summed parallel paths interact. — [Aphex Type III guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf); [SOS Kush review](https://www.soundonsound.com/reviews/kush-audio-clariphonic)
- Oversampling, ADAA, the ANMR −10 dB boundary, and 2x/4x being enough for mild curves. — [Kahles et al. 2019](https://acris.aalto.fi/ws/portalfiles/portal/34665796/ELEC_Kahles2019_Oversampling_JAES.pdf); [Bilbao et al. 2017](https://dblp.org/rec/journals/spl/BilbaoEPV17)
- Soft clipping is perceptually benign while hard clipping is not; THD/IMD correlate poorly with perception. — [Tan et al. 2003](https://www.aes.org/e-lib/browse.cfm?elib=12197); [Geddes & Lee 2003](https://www.aes.org/e-lib/browse.cfm?elib=12465)
- Output rises when boosting, so Trim is needed (Fresh Air); Aphex claims average level stays unchanged. — [Fresh Air manual](https://docs.slatedigital.com/FreshAir/Fresh%20Air.html); [Aphex Type III guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)
- HFE (5.7–22 kHz) is perceptually significant, with sensitivity greater in the 8 kHz octave than in the 16 kHz octave. — [Monson et al. 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4059169)
- Stereo or M/S processing option (Ozone); linked L/R controls (Aphex plug-in). — [Ozone 9 Exciter help](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/exciter/index.html); [Aphex Type III guide](https://www.barryrudolph.com/recall/manuals/aphexauralexciterguide.pdf)

### Inferences (design lessons, each with a measurable test)
1. **Band-limit before any nonlinearity, and keep generation low-order and smooth.** High-pass (and, where useful, split) ahead of the harmonic generator. Use soft, monotonic curves, not hard clipping.
   - *Test:* SMPTE-style IMD (60 Hz + 7 kHz, 4:1): the 7 kHz ± n·60 Hz sidebands must stay ≤ −70 dB re the 7 kHz tone at nominal settings.
   - *Test:* HF-HF twin tones (7 + 8 kHz and 11 + 12 kHz, each at −12 dBFS): the difference products (1 kHz) must stay ≤ −70 dB re either tone.
   - *Test:* Harmonic profile for 2, 4 and 6 kHz tones at −18 dBFS: harmonics decay monotonically beyond H3 (each next order ≥ 6 dB lower).
2. **Use a three-region level law for the air lift.** Region one: no lift below a noise-floor threshold (expander, BBE-like). Region two: maximum lift for low/mid-level detail (Dolby-A-like upward compression). Region three: lift shrinking toward 0 dB for loud HF peaks.
   - *Test:* Gain-vs-level curves from 8 kHz and 12 kHz tone bursts or 1/3-octave noise between −80 and 0 dBFS, at three settings, must match the specified law within ±1 dB.
   - *Test:* On −60 dBFS pink "room tone", the broadband noise floor rises ≤ 1 dB at nominal settings.
3. **Coordinate with the resonance/sibilance detector, so air lift never adds to sibilant peaks.** Duck the air lift and the generator drive whenever the suppression engine flags sibilance or resonance in the same band.
   - *Test:* On a vocal corpus at matched loudness, measure ΔA, the long-term 10–16 kHz average change, and ΔS, the change of the 95th percentile of 5 ms RMS in 5–10 kHz relative to that band's long-term level. Target: ΔS ≤ +1 dB while ΔA ≥ +3 dB. A static shelf with the same ΔA serves as baseline; the expectation is ΔS ≈ ΔA.
4. **Antialias the generator with ADAA (1st or 2nd order) plus 2x–4x oversampling.** Fall back to higher oversampling only for aggressive curves.
   - *Test:* A log sine sweep from 20 Hz to 20 kHz at 44.1 and 48 kHz at maximum drive: ANMR must stay below −10 dB at all sweep frequencies, and aliased (non-harmonic) components below −90 dBFS. Report a CPU/quality table for 1x, 2x and 4x.
5. **Make dry/wet summation phase-coherent by design.** Delay-match the dry path, including fractional ADAA delays and oversampling-filter latency, equalise the ADAA droop, and report the exact plug-in latency. Any Aphex-like "phase pulling" colour must be an explicit, adjustable parameter, not an accident.
   - *Test:* With the generator set to zero (linear wet path), the dry+wet magnitude response must match the target curve within ±0.5 dB, with no notch deeper than 1 dB.
   - *Test:* Measured impulse latency must equal the reported latency to the sample.
6. **Treat harmonic "colour" (even vs odd) as a hypothesis to test, not lore.** Aphex calls even harmonics harsher, while iZotope calls even-only "Warm". Expose a Timbre-like control, but fix the defaults through listening tests.
   - *Test:* MUSHRA/ABX at matched loudness with even-heavy, odd-heavy and mixed profiles on vocals, cymbals and a mix. Report harshness and preference ratings, plus a Gm- or Rnonlin-type objective metric per preset.
7. **Use auto-trim and loudness-matched evaluation by default.** Fresh Air needs a manual Trim, and every enhancer comparison is biased by loudness.
   - *Test:* With auto-trim on, integrated loudness change (ITU-R BS.1770) stays within ±0.5 LU across the full knob range on pink noise, a vocal and a full mix. All internal A/B comparisons run at ±0.1 LU.
8. **Preserve transients and peaks.** Air should not raise true-peak or crush crest factor unless the user asks for transient emphasis (an option inspired by Tube-style modes and the Aphex transient-only threshold).
   - *Test:* On drum loops and vocals at nominal settings, full-band true-peak rises ≤ +0.5 dBTP, and the change in 2–20 kHz crest factor (peak/RMS) stays within ±1 dB.
9. **Make stereo behaviour reliable.** Offer linked L/R detection by default and Mid/Side operation as an option, so panned sources do not shift and the mono sum stays clean.
   - *Test:* With hard-panned and centred test signals in linked mode, the inter-channel level difference changes ≤ 0.2 dB and the inter-channel phase changes ≤ 2° below 10 kHz.
   - *Test:* The long-term spectrum of the processed mono fold-down matches mono-then-process within ±0.5 dB.
10. **Separate "enhance existing air" from "reconstruct missing air" (BWE).** Dynamic EQ and upward compression cannot create missing content (SOS), and generators risk adding junk to material that is already full-band. Run harmonic reconstruction only where the analysis detects a band-limit or HF deficit, and shape it to the extrapolated spectral envelope (cf. Larsen & Aarts HF BWE; Monson HFE relevance).
    - *Test:* On inputs low-passed at 8, 11 and 16 kHz, the reconstructed energy above the cutoff follows the extrapolated spectral slope within ±3 dB/octave, with no tonal artefacts (spectral flatness of the added band within the source's range).
    - *Test:* On full-band input the reconstruction adds ≤ 0.5 dB above 10 kHz, i.e. it limits itself.

### Gaps
- The numeric targets above are proposals. They need calibration with blind listening tests and with measurements of Fresh Air, soothe2/3 and Aphex-type plug-ins under the Q1 black-box protocol.
- No public measurement data exist for Fresh Air to benchmark against directly. We must generate our own, measuring outputs only.
- The ADAA half-sample-delay and droop figures are derived in this document and should be confirmed against the Bilbao et al. text or by measurement in our own implementation.

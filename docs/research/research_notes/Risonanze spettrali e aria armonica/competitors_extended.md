# Extended competitive landscape: dynamic EQs, resonance tamers and adaptive tone processors (status 2026-12-20)

> Scope and method: public sources only, collected 2026-12-20 with 35 web searches/fetches (plus local text extraction of the Gullfoss PDF manual). Tags: **[OFFICIAL]** vendor product page or vendor-supplied listing (including KVR product-database entries), **[MANUAL]** vendor manual/online help, **[REVIEW]** press review or press news, **[FORUM]** user or staff forum posts, **[INFERENCE]** my own reasoning from the cited facts. **"(search-summarized)"** means the claim comes from a search-engine summary of the linked page(s) rather than a direct fetch: slightly lower confidence, and attribution to a single post is not always verified. "Not documented" means "not found in the sources reviewed", not "absent from the product". soothe2/soothe3, Fresh Air and exciters are out of scope here (covered by sibling notes) and appear only as reference points.

## Q1. Product profiles: problem solved, documented mechanism, key controls, where each works or fails

### Takeaway
The products fall into three families. (1) **Per-frequency dynamic suppressors** compare the spectrum against a user-shaped threshold curve: Curves Equator, Smooth Operator Pro, DSEQ3 and Pro-Q 4 Spectral Dynamics; spiff applies the same idea to transients. (2) **Adaptive tone balancers** cut and boost toward a goal: an auditory model (Gullfoss), user tone targets (bloom), or learned/genre profiles (smart:EQ 4, Ozone Stabilizer). (3) **Classic band-based dynamics**: Pro-Q 4 dynamic bands, TDR Nova, Pro-DS and Pro-MB. No product profiled here documents harmonic generation coupled to suppression. "Enhancement" in this set means EQ boost (Gullfoss Recover, bloom, Pro-Q, smart:EQ, Stabilizer Shape) or analog-style character (Pro-Q 4 Character modes).

### Cited Findings

#### 1. Soundtheory Gullfoss — current 1.12.1 (KVR); manual consulted = rev. 1.3, 2021-11-16, for v1.11 (OLDER DOCUMENT)
*Problem:* automatic unmasking/"clarity" with perceived loudness preserved.
- Current version 1.12.1, $199. Three editions: Gullfoss (20 ms, lower CPU, standard auditory model); Gullfoss Live (<2 ms, "minimal transient treatment", different character); Gullfoss Master (extended auditory model tuned for mastering, finest parameter precision, 20 ms, higher CPU) [OFFICIAL, KVR vendor listing] — [KVR Gullfoss](https://www.kvraudio.com/product/gullfoss-by-soundtheory); [KVR details](https://www.kvraudio.com/product/gullfoss-by-soundtheory/details)
- Mechanism: an equalizer continuously adjusted to improve clarity, driven by "a highly advanced model of human auditory perception" [MANUAL] — [Gullfoss Operation Manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Update rates: about 1000 auditory-model updates/s and about 300 EQ updates/s [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Recover (0–200 %) treats "dominated" components and Tame (0–200 %) treats "dominant" ones. Both cut and boost different ranges; per the manual this preserves the input's dynamics and perceived loudness, so A/B is not biased by level [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Bias (±100 %) shifts how the spectrum is classified into recover vs tame regions. Brighten (±100 %) makes unmasking prefer lower or higher frequencies. Boost (dB) simulates the perceived balance change that comes with a change in playback volume, while keeping perceived loudness [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Two draggable range limiters restrict the processing to a band, or exclude a band when reversed. The manual says strong low/high lifting "is usually indicative" of little information there and advises excluding such ranges [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- The display is a real-time EQ curve. The manual suggests moving consistent corrections (example: +6 dB above 4 kHz) into the mix itself [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Latency: "requires knowledge of a 20 milliseconds time-frame" per EQ decision, giving about 21 ms. Live gets to about 2 ms but "has to try to predict the future", which affects quick changes and the separate processing of percussive elements [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- CPU: Normal/Better/Best quality settings; Best can be up to 4× the load of Normal. Master has fixed best quality, higher CPU and a changed auditory model "more precise, especially for small equalization changes". Settings from other editions are not comparable in Master [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Sidechain (since 1.9.0) feeds only the analyzer. Example use: stem mastering, with each stem driven by the stem sum. The plug-in is "very sensitive to timing differences" between main and sidechain inputs [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- I/O: mono-to-mono or stereo-to-stereo; stereo processing is "compatible with M/S channels"; 16–384 kHz; latency- and loudness-matched Bypass; Recover, Tame and Bias meters [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Implementation hint: the manual acknowledges the Eigen linear-algebra library and the KFR C++ DSP framework [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf). That suggests block/FFT-style numerical processing, which is consistent with the 20 ms analysis frame [INFERENCE]
- SOS: Recover seeks out and emphasises elements at risk of being compromised by neighbouring frequencies, and Tame does the reverse. Bias matters even when only one of the two is used [REVIEW] — [Sound On Sound, Gullfoss v1.10](https://www.soundonsound.com/reviews/soundtheory-gullfoss-v110) (search-summarized)
- A Soundtheory developer on KVR: the phase response is controlled to improve temporal coherence "on average", and Live "does not process transients at all" [FORUM, staff] — [KVR thread](https://www.kvraudio.com/forum/viewtopic.php?p=7854595); [KVR thread](https://www.kvraudio.com/forum/viewtopic.php?p=7347822) (search-summarized; exact post not verified)
- *Where it fails / what it leaves to the engineer:* users report it boosting 15–22 kHz noise and aggressively pulling up HF reverb tails, which can spoil spatial imaging. Users set the lower range limiter around 50–250 Hz to keep it out of sub/bass detail [FORUM] — [KVR: Gullfoss + Bassroom](https://www.kvraudio.com/forum/viewtopic.php?p=7519596); [KVR: Is Gullfoss any good?](https://www.kvraudio.com/forum/viewtopic.php?p=8274887) (search-summarized). A 2019 user review (v1.4.1) needed Pro-Q 3 to restore areas Gullfoss had reduced, but also found it "not terribly CPU heavy" [FORUM] — [KVR](https://www.kvraudio.com/product/gullfoss-by-soundtheory)
- *Overlap / differentiation:* unique in this set for an explicit auditory/masking model and loudness-preserving cut+boost. It has no user threshold curve, no per-band control, and no documented internal M/S mode or delta listen [INFERENCE from manual]

#### 2. Waves Curves Equator (+ Equator Live) — reviewed Dec 2024; Waves deep-dive article dated 2025-01-14
*Problem:* dynamic resonance suppression plus frequency unmasking.
- Tagline "Smarter resonance suppression & frequency unmasking". It "learns" content and offers "a personalized suppression curve" [OFFICIAL] — [Waves product page](https://www.waves.com/plugins/curves-equator)
- Works across "many individual bands, way more than a multiband device would" (no band count published). Main Threshold dial; flat default threshold curve; a separate "ballistics" curve shows where suppression acts [OFFICIAL] — [Waves deep dive](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression)
- Threshold-curve design: Shape (flat to Pink/Warm), Tilt plus Tilt Freq, bell/shelf nodes (positive gain means less processing there), Curve Smooth. Learn generates a custom threshold curve in seconds [OFFICIAL] — [Waves deep dive](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression)
- Detector/dynamics: Precision (deeper, narrower cuts vs overall tonal balance), Sensitivity (knee-like), Attack/Release, Mix, Auto Makeup (on by default). Crossover regions act as 0–200 % strength multipliers [OFFICIAL] — [Waves deep dive](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression)
- Monitoring/stereo/sidechain: Delta preview; Linked / L-R Split (with L/R bias) / M-S Split (with Range); Learn from a sidechain source for unmasking; "Sidechain Rider" restores balance when the sidechain is silent [OFFICIAL] — [Waves deep dive](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression)
- SOS: three crossovers give four bands at 0–200 %; up to eight nodes; also Limiter, Smoothing and Balance (L-R or M/S); the default Adaptive mode uses a default/factory curve [REVIEW] — [Sound On Sound, Dec 2024](https://www.soundonsound.com/reviews/waves-curves-equator)
- Waves quick start: pick a problem-free section, then click Learn [OFFICIAL] — [Waves: Curves AQ vs Equator](https://www.waves.com/difference-between-curves-aq-and-equator-plugins) (search-summarized)
- Equator Live: a "real-time, zero-latency variant" with Freeze Curve, which locks suppression against ambient noise/feedback. No latency figure is published for the standard version on that page [OFFICIAL] — [Waves deep dive](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression)
- Price: MSRP $79 [OFFICIAL] — [Waves deep dive page](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression); $39 at SOS press time [REVIEW] — [SOS](https://www.soundonsound.com/reviews/waves-curves-equator)
- *Effective on:* boomy/boxy acoustic guitar, vocal resonances and harshness, drums, and sidechain unmasking on buses. SOS calls it "surprisingly transparent" [REVIEW] — [SOS](https://www.soundonsound.com/reviews/waves-curves-equator)
- *Fails / left to engineer:* it "can sometimes get overenthusiastic on snare hits". Over-processing makes a track pop out of the mix less. Learn "generally worked well" but sometimes "required fine-tuning" [REVIEW] — [SOS](https://www.soundonsound.com/reviews/waves-curves-equator)
- *Overlap / differentiation:* the closest feature analogue to soothe-type suppressors, adding a learned threshold curve and sidechain-learned unmasking. The documentation describes suppression only, with no boost [INFERENCE]

#### 3. oeksound bloom — builds 1.2.2 (macOS) / 1.2.1 (Windows); unveiled NAMM 2024
*Problem:* adaptive tone shaping toward a desired perceived balance.
- Described as "an adaptive tone shaper" that corrects "the perceived tonal balance". It boosts and cuts "only when needed". Four tone controls set the balance bloom works toward. Amount engages a squash mode of frequency-dependent upward and downward compression. A low-latency mode is offered for tracking [OFFICIAL] — [oeksound bloom](https://oeksound.com/plugins/bloom/)
- Unveiled at NAMM 2024 [REVIEW, news] — [SOS news](https://www.soundonsound.com/news/namm-2024-oeksound-unveil-bloom)
- Squash engages with Amount beyond about 70 % [REVIEW] — [MusicRadar](https://www.musicradar.com/reviews/oeksound-bloom-review). "Squash Cal" moves the compression threshold ±25 dB [REVIEW] — [Mix](https://www.mixonline.com/technology/reviews/plug-ins/oeksound-bloom-a-mix-real-world-review) (both search-summarized)
- SOS: on a drum loop, Attack/Release change tone colour more than the transient/sustain balance [REVIEW] — [SOS bloom review](https://www.soundonsound.com/reviews/oeksound-bloom) (search-summarized)
- MusicTech: 9/10; the only feature it misses is "a delta listen button"; price (£169) listed as a con [REVIEW] — [MusicTech](https://musictech.net/reviews/plug-ins/oeksound-bloom-review-spectral-processing-plugin) (search-summarized; whether delta was added in later builds is unverified)
- Not documented on the product page: M/S, sidechain, delta, oversampling, CPU figures [OFFICIAL] — [oeksound bloom](https://oeksound.com/plugins/bloom/)
- *Overlap / differentiation:* user-set target balance plus adaptive cut/boost plus upward/downward spectral compression. It sits between Gullfoss (model-driven) and soothe (suppression-only) [INFERENCE]

#### 4. oeksound spiff — v1.4.4
*Problem:* frequency-specific transient cutting or boosting.
- "an adaptive transient processor". It detects when and where transients occur using spectral analysis and applies cuts/boosts with dynamic filters. It "does not use any crossovers" (vendor claim: no crossover artifacts). A boost mode turns it into a transient enhancer. Listed uses: mouth clicks, softening transients like tape, adding detail to over-compressed mixes, softening pick attack [OFFICIAL] — [oeksound spiff](https://oeksound.com/plugins/spiff/)
- Not documented on the page: latency, CPU, stereo/M-S, sidechain, delta [OFFICIAL] — [oeksound spiff](https://oeksound.com/plugins/spiff/)
- *Overlap / differentiation:* the transient-domain counterpart of spectral suppression. It shows that separating transient from stationary energy is a recognised product need [INFERENCE]

#### 5. Baby Audio Smooth Operator Pro — SOS review July 2025
*Problem:* resonance suppression with deep per-node control.
- Nodes have frequency, bandwidth and an offset from a global threshold. Lowering only the global threshold gives "surprisingly artefact-free" rebalancing [REVIEW] — [Sound On Sound](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro)
- Other controls: Lo/Hi Preserve limits; Correction Even/Skew (Skew = perceptual weighting, "details are scant"); Detail sets bandwidth and number of detected resonances (global only); Isolation sets how much out-of-band energy feeds each band's detector [REVIEW] — [Sound On Sound](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro)
- Detector, dynamics and stereo: per-band Peak/RMS detector; Comp with knee, attack, release, ratio; L/R or M/S with Balance; Stereo Link down to dual-mono; per-node overrides of Comp, Imaging, Isolation and detector [REVIEW] — [Sound On Sound](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro)
- Q up to 10 per node; four peaking nodes by default [REVIEW] — [Barry Rudolph](https://www.barryrudolph.com/mix/baby_audio_smooth_operator_pro.html) (search-summarized)
- The original v1 was documented as an "Intelligent Signal Balancer" [MANUAL, retailer-hosted] — [v1 manual PDF](https://r2.gear4music.com/media/72/726538/download_726538.pdf) (search-summarized)
- $129; upgrade from v1 $29 [REVIEW] — [SOS](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro)
- *Strengths:* Lo Preserve "particularly valuable"; useful presets; good value [REVIEW] — [SOS](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro)
- *Weaknesses:* the manual is "rather terse"; Isolation and Correction remain "rather enigmatic"; "perhaps less easy to master" than soothe2; Isolation "can be very subtle" [REVIEW] — [SOS](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro)
- Not covered in sources: latency, CPU, delta, external sidechain.
- *Overlap / differentiation:* the most granular per-node detector design in this set (Isolation, Peak/RMS, per-node stereo). The lesson from it is the explainability cost of that granularity [INFERENCE]

#### 6. sonible smart:EQ 4 — v1.2.0 (2026-10-28); first release 1.0.0 (2023-12-20); no smart:EQ 5 found
*Problem:* automatic tonal balancing to a profile, plus cross-track unmasking.
- smart:filter: balances to a chosen target Profile after at least 6 s of active audio (maximum learning time configurable; early "Get result"). Options: Smoothing; Adaptive "for highly dynamic signals"; a weighting curve to limit the working range. Profiles: instrument/vocal/genre, or a reference track [OFFICIAL] — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- Modes: Track / Group / Track+Group. Group reduces masking without altering the channel's own balance. Groups hold up to 10 tracks with foreground/middle/background priority, and any instance can be remote-controlled from another [OFFICIAL] — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- Other: standard bands have dynamic behaviour; M/S; Auto Gain; "Minimal latency mode" (no figure); no sandboxing; plug-in formats cannot be mixed in a group; 44.1–192 kHz [OFFICIAL] — [sonible smart:EQ 4](https://www.sonible.com/smarteq4/)
- Dynamic bands offer Threshold, Ratio, Attack, Release, Range; genre profiles were trained on full mixes [OFFICIAL/RETAIL] — [Plugin Boutique](https://pluginboutique.com/products/11784-smart-EQ-4) (search-summarized)
- *Overlap / differentiation:* learned profiles plus a group-level unmasking hierarchy. It is not documented as a resonance suppressor, and the page does not say whether the smart:filter is time-variant [INFERENCE]

#### 7. FabFilter Pro-Q 4 — current product (release date and version not verified in fetched sources)
*Problem:* general-purpose EQ with dynamic and spectral-dynamic bands.
- Features: optional Dynamic EQ on all Bell/Shelf bands with attack/release, sidechain filtering and external triggering; Spectral Dynamics; Zero Latency, Natural Phase and Linear Phase modes (linear phase "with adjustable latency"); per-band M/S or L/R; EQ Sketch; EQ Match against another instance or an external signal; Gentle/Warm Character modes for "analog warmth". The vendor says it "uses very little CPU" [OFFICIAL] — [FabFilter Pro-Q 4](https://www.fabfilter.com/products/pro-q-4-equalizer-plug-in)
- Spectral Dynamics: triggers on specific frequencies inside a band when they exceed the threshold. Auto mode sets threshold, attack and release from the audio. Spectral Density sets selectivity (low values = wide triggered ranges). Spectral Tilt (on by default) applies 3 dB/oct to the trigger spectrum. External sidechain triggering is allowed [MANUAL] — [Pro-Q 4 help: Spectral Dynamics](https://www.fabfilter.com/help/pro-q/using/spectral-dynamics)
- Spectral bands "will cause that band to use linear phase processing". Very High/Maximum resolutions are unavailable for spectral and dynamic bands. Low/Medium are usually enough above 1000 Hz. FabFilter recommends spectral dynamics for harshness in guitar/vocal recordings [MANUAL] — [Pro-Q 4 help: Spectral Dynamics](https://www.fabfilter.com/help/pro-q/using/spectral-dynamics)
- Linear-phase latency at 44.1 kHz: Low 3072 samples (~70 ms), Medium 5120 (~116 ms), High 9216 (~209 ms), Very High 17408 (~395 ms), Maximum 66560 (~1509 ms). Sample counts can change with sample rate. Higher resolutions can pre-ring and blunt kick transients. CPU is "very low" and barely changes across linear-phase modes [MANUAL] — [Pro-Q 4 help: Processing mode](https://www.fabfilter.com/help/pro-q/using/processingmode)
- Users measured about 100–128 ms per instance with spectral bands, and host delay compensation then delays the whole session. Staff: spectral processing "would not be possible in natural phase or zero latency". Multiple spectral bands do not add latency unless L/R and M/S bands are combined [FORUM] — [FF forum: long latency](https://prod.fabfilter.com/forum/topic/7873/anyone-getting-super-long-latency-pro-q-4); [FF forum: spectral mode delay](https://prod.fabfilter.com/forum/topic/7945/q4-spectral-mode-delay); [FF forum: project-wide latency](https://prod.fabfilter.com/forum/topic/7940/project-wide-latency-caused-by-pro-q-4) (search-summarized)
- FabFilter developer: soothe's spectral processing "is based on the same principle" but approaches it differently; Pro-Q's works like dynamic EQ narrowed to the band. A user notes Pro-Q 4 can cut and boost within one band, while soothe2 cannot boost [FORUM] — [FF forum: Pro-Q4 vs Soothe](https://prod.fabfilter.com/forum/topic/7849/pro-q4-vs-soothe) (search-summarized)
- r/audioengineering: soothe2 gives more control over sharpness and channel delinking, while Pro-Q 4 spectral is either linked or fully separate. Linear phase can pre-ring on LF material at high density settings [FORUM] — [Reddit thread (mirror)](https://www.reddit.com/r/audioengineering/comments/1ianxzx/soothe_vs_pro_q_4_spectral) (search-summarized)
- *Overlap / differentiation:* spectral dynamics inside a familiar EQ, with boosts allowed. The cost is forced linear-phase latency, the delay it imposes on the whole session, and pre-ring risk at low frequencies [INFERENCE]

#### 8. FabFilter Pro-DS (de-esser reference)
- "Single Vocal" intelligent detection vs "Allround" detection (Allround also handles HF limiting of drums/full mixes). Program-dependent compression/limiting; Wide Band or linear-phase Split Band; look-ahead up to 15 ms; up to 4× linear-phase oversampling [OFFICIAL] — [FabFilter Pro-DS](https://www.fabfilter.com/products/pro-ds-de-esser-plug-in)
- Threshold, Range, detection HP/LP; side-chain input meter; adjustable stereo linking; mid-only/side-only processing [OFFICIAL] — [FabFilter Pro-DS](https://www.fabfilter.com/products/pro-ds-de-esser-plug-in)
- *Overlap:* sibilance is a subset of SPECTRAIR's harshness problem, and Pro-DS's vocal-specific detector is the natural de-essing benchmark [INFERENCE]

#### 9. FabFilter Pro-MB (professional multiband reference)
- Dynamic Phase mode: response "virtually the same" as traditional multiband, with no latency and no pre-ringing; phase changes only when gain changes. Linear Phase mode (for fast crossover changes) and Minimum Phase mode also offered [OFFICIAL] — [FabFilter Pro-MB](https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in)
- Free-floating bands ("Think bands, not crossovers"); compression, limiting, expansion, upward compression and gating; per-band look-ahead up to 20 ms [OFFICIAL] — [FabFilter Pro-MB](https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in)
- Per-band external sidechain with a separate trigger range; per-band mid/side and variable stereo link; solo/mute/bypass; up to 4× linear-phase oversampling [OFFICIAL] — [FabFilter Pro-MB](https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in)

#### 10. Tokyo Dawn Labs TDR Nova / Nova GE — v2.2.3
- "a parallel dynamic equalizer". Free Nova has four dynamic bands plus HP/LP, and each band has "a full featured dynamics section"; band solo; delta [OFFICIAL] — [TDR Nova](https://www.tokyodawn.net/tdr-nova/)
- Sum/Diff and Left/Right modes; internal 3 dB/oct sidechain filtering (switchable to flat) and external sidechain; ECO mode and "Always render at highest quality" [OFFICIAL] — [TDR Nova](https://www.tokyodawn.net/tdr-nova/)
- GE adds more bands, more flexible dynamics and "equal loudness functions". 2.2.3 added a Linux build [OFFICIAL] — [TDR Nova](https://www.tokyodawn.net/tdr-nova/)

#### 11. TBProAudio DSEQ3 — v3.9.17 on the KVR details page (a search summary cited 3.9.14 on the main KVR page; discrepancy noted, 3.9.17 fetched directly)
- Engine: "a dynamic processor working in the frequency domain" with "self-adjusting frequency bands", 10 Hz–22 kHz; "smooth linear/natural phase dynamic filter"; 12 pre-filter bands [OFFICIAL, KVR listing] — [KVR DSEQ3 details](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details)
- Threshold logic: adaptive or custom threshold curve; gain-reduction limit; adaptive slope from "continuous calculation of the spectrum slope"; global detector slope (e.g., pink); "smart AI" automatic slope/threshold calculation [OFFICIAL, KVR listing] — [KVR DSEQ3 details](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details)
- I/O and monitoring: sidechain; L/R and M/S; pre-filter/delta/sidechain monitoring; spectrograph; perceptual loudness-matched A/B; 7 quality modes; up to 4× oversampling; 79 € [OFFICIAL, KVR listing] — [KVR DSEQ3 details](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details)
- v2.0 (2020) added AI setup functions; v3.0 added a gain-reduction spectrograph and Apple M1 support [OFFICIAL, KVR news] — [KVR forum, v2.0](https://www.kvraudio.com/forum/viewtopic.php?p=7873105); [KVR news, v3.0](https://www.kvraudio.com/news/tbproaudio-updates-dseq-to-v3-0-51234) (search-summarized)
- KVR shows only one user review (2022, v3.6); a reviewer mentions band-limitable delta listening [OFFICIAL listing / FORUM] — [KVR DSEQ3 details](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details)

#### 12. iZotope — Ozone 12 Stabilizer/Clarity; Neutron 5 Sculptor/Unmask
- Stabilizer: an adaptive EQ that reacts to input to balance tone or tame resonances. Shape mode = adaptive tonal balancing; Cut mode = automatic resonance suppression. Ozone 12 added 25 genre targets [OFFICIAL] — [iZotope Stabilizer](https://www.izotope.com/en/products/ozone/features/stabilizer) (search-summarized; direct fetch blocked by HTTP 429). SOS lists "additional genre targets in Stabilizer" as new in v12 and notes a significant learning curve for the suite [REVIEW] — [SOS Ozone 12 Advanced, Dec 2025](https://www.soundonsound.com/reviews/izotope-ozone-12-advanced)
- Clarity: introduced in Ozone 11 and extends Stabilizer and Spectral Shaper. Presets include Mud Removal / Tame Harshness; marketed as psychoacoustic clarity processing [OFFICIAL/REVIEW] — [iZotope Clarity](https://www.izotope.com/en/products/ozone/features/clarity); [SOS Ozone 11](https://www.soundonsound.com/reviews/izotope-ozone-11-advanced) (search-summarized; per-claim attribution not verified)
- Neutron 5: Sculptor is a "'smart' dynamic EQ" for instrument tonal balance. Unmask reduces frequency competition between specific instruments via Inter Plug-in Communication. Neutron adds some latency; module plug-ins offer a zero-latency option with adjusted processing [REVIEW] — [SOS Neutron 5, Feb 2025](https://www.soundonsound.com/reviews/izotope-neutron-5)
- Sculptor is marketed for "removing resonance and adding excitement" [OFFICIAL] — [iZotope Neutron features](https://www.izotope.com/en/products/neutron/features) (search-summarized). In the Neutron 4 docs, Unmask combines masking detection with spectral shaping [MANUAL, older version] — [Neutron 4 Unmask help](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/unmask/index.html) (search-summarized)

### Inferences
- The per-frequency suppressor category has converged on one control vocabulary: threshold curve, its shape/tilt, selectivity (Precision / Detail / Density / "sharpness"), time constants, stereo link and delta. Matching that vocabulary is table stakes, not a differentiator.
- Only Gullfoss bases its decisions on an explicit auditory model. The others use spectrum-vs-threshold rules, sometimes with pink/tilt weighting (Curves Shape Pink/Warm, Pro-Q Spectral Tilt 3 dB/oct, DSEQ global slope, Smooth Operator Skew).
- In this set, enhancement = EQ boost or "analog character". Suppression coupled with harmonic generation looks like a real gap here, but it must be cross-checked against Fresh Air and exciters in the sibling notes.

### Gaps
- None of these vendors publishes algorithm internals beyond marketing-level descriptions.
- Pro-Q 4 release date and version number were not verified in fetched sources.
- bloom: exact tone-control frequencies, delta availability in current builds, and M/S or sidechain support are not documented on the product page.
- iZotope Stabilizer/Clarity pages returned HTTP 429, so those claims are search-summarized. The MusicTech Curves Equator review returned HTTP 403, and the Smooth Operator Pro official page returned 404.

## Q2. Mechanism class per product

### Takeaway
Three axes separate the products: what drives the gain (threshold curve, auditory model, learned/target profile), the gain-application domain (FFT/linear-phase spectral gain, dynamic filters, band-based dynamic EQ, multiband), and whether boosts are allowed. Per-frequency dynamic gain is now available even in a mainstream EQ (Pro-Q 4), but there it requires linear phase and long latency.

### Cited Findings
| Product | Static EQ | Band dynamic EQ / multiband | Per-frequency (spectral) dynamic gain | Auditory / perceptual model | Target curve / learned profile | Transient-specific | Key source |
|---|---|---|---|---|---|---|---|
| Gullfoss | – | – | Yes: continuously adapted EQ, ~300 updates/s, not threshold-based | Yes (standard; extended in Master) | – (Boost = loudness-contour shift) | Partial: std edition processes percussive elements; Live minimal/none | [MANUAL](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf) |
| Curves Equator | – | Partial: 4 crossover regions as 0–200 % multipliers | Yes: many bands vs threshold curve | – (Pink/Warm curve shapes only) | Yes: Learn, also via sidechain | – (attack/release only) | [OFFICIAL](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression) |
| bloom | – | – | Yes (adaptive cut/boost; up/down spectral compression) | Partial ("perceived tonal balance") | Yes: user tone targets | Partial (attack/release) | [OFFICIAL](https://oeksound.com/plugins/bloom/) |
| spiff | – | No ("no crossovers") | Yes: spectral analysis + dynamic filters | – | – | Yes | [OFFICIAL](https://oeksound.com/plugins/spiff/) |
| Smooth Operator Pro | – | Partial: nodes with threshold offsets | Yes: detected resonances (Detail/Isolation) | Partial (Skew weighting) | – | Partial (Peak/RMS, attack/release) | [REVIEW](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro) |
| smart:EQ 4 | Yes (smart:filter after learning) | Yes (dynamic bands) | Unclear ("Adaptive" option) | – | Yes: AI profiles, reference track | – | [OFFICIAL](https://www.sonible.com/smarteq4/) |
| Pro-Q 4 | Yes | Yes | Yes: inside a band, linear phase only | – | Partial (EQ Match, static) | – | [MANUAL](https://www.fabfilter.com/help/pro-q/using/spectral-dynamics) |
| Pro-DS | – | Yes (wide band / linear-phase split band) | – | Partial (vocal-specific detector) | – | – | [OFFICIAL](https://www.fabfilter.com/products/pro-ds-de-esser-plug-in) |
| Pro-MB | – | Yes (free-floating multiband; Dynamic Phase) | – | – | – | Partial (look-ahead, gating) | [OFFICIAL](https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in) |
| TDR Nova / GE | Partial (parametric layout) | Yes ("parallel dynamic equalizer") | – | Partial (GE "equal loudness functions") | – | – | [OFFICIAL](https://www.tokyodawn.net/tdr-nova/) |
| DSEQ3 | Partial (12 pre-filter bands) | – | Yes: frequency domain, "self-adjusting frequency bands" | – | Yes: "smart AI" threshold/slope, adaptive threshold | – | [OFFICIAL](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details) |
| iZotope (Stabilizer / Clarity / Sculptor / Unmask) | – | Partial (Sculptor "smart dynamic EQ") | Partial (Stabilizer Cut mode; internals undisclosed) | Partial (Clarity "psychoacoustic", marketing) | Yes (genre targets) | Not documented | [REVIEW](https://www.soundonsound.com/reviews/izotope-neutron-5); [OFFICIAL](https://www.izotope.com/en/products/ozone/features/stabilizer) |

- Parallel vs series: Nova calls itself "a parallel dynamic equalizer" [OFFICIAL] — [TDR](https://www.tokyodawn.net/tdr-nova/). DSEQ3 uses a "linear/natural phase dynamic filter" [OFFICIAL] — [KVR](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details). Pro-MB's Dynamic Phase changes phase only when gain changes [OFFICIAL] — [FabFilter](https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in). spiff detects spectrally but processes with dynamic filters [OFFICIAL] — [oeksound](https://oeksound.com/plugins/spiff/). Pro-Q 4 spectral bands are always linear phase [MANUAL] — [FabFilter](https://www.fabfilter.com/help/pro-q/using/processingmode)
- Learned-profile timing: Curves Learn takes "a few mere seconds" [OFFICIAL] — [Waves](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression); smart:EQ 4 needs at least 6 s of active audio [OFFICIAL] — [sonible](https://www.sonible.com/smarteq4/)

### Inferences
- The analysis domain and the gain-application domain are separable design choices. spiff (spectral detection, filter-based processing) and Pro-Q 4 (linear-phase spectral processing with a 70–209 ms cost) mark the two ends. A hybrid for SPECTRAIR is plausible: STFT analysis driving low-latency minimum-phase dynamic filters in a "live" mode, and full STFT gain in a high-quality mode. This is a hypothesis to test, not a proven advantage.
- Boost capability splits the field. Gullfoss, bloom, Pro-Q 4 (forum report), Pro-MB (upward compression) and spiff (boost mode) can add energy; Curves Equator and Smooth Operator Pro are documented as suppression tools. A processor that boosts needs safeguards against lifting noise and tails (see Q4).

### Gaps
- No vendor in this set publishes FFT size, hop, window, band count, or how gain is smoothed across frequency/time. Mechanism classes above are inferred from vendor wording.

## Q3. Latency modes, CPU, sidechain, stereo/M-S, delta/monitoring

### Takeaway
Only FabFilter (Pro-Q 4 linear-phase table) and Soundtheory (Gullfoss ~21 ms / Live ~2 ms) publish concrete latency figures for these processors. Everyone else gives qualitative modes ("low latency", "minimal latency", zero-latency "Live" variants, quality tiers). Sidechain is near-universal but means different things: a trigger, an analyzer-only feed, a source to learn a curve from, or inter-plug-in communication. No vendor publishes absolute CPU figures.

### Cited Findings
| Product | Latency modes / figures | CPU notes | Sidechain | Stereo / M-S | Delta / monitoring |
|---|---|---|---|---|---|
| Gullfoss | ~21 ms (std, Master); ~2 ms Live with prediction and minimal transient treatment [MANUAL](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf); [OFFICIAL](https://www.kvraudio.com/product/gullfoss-by-soundtheory) | Normal/Better/Best (Best up to 4× Normal); Master higher CPU [MANUAL](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf) | Analyzer-only, since 1.9.0; timing-sensitive [MANUAL](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf) | Mono/stereo; "compatible with M/S channels" [MANUAL](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf) | Latency/loudness-matched bypass; Recover/Tame/Bias meters; no delta documented [MANUAL](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf) |
| Curves Equator | Standard: not published; Equator Live "zero-latency" [OFFICIAL](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression) | Not published | Learn from SC; SC suppression; Sidechain Rider [OFFICIAL](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression) | Linked / L-R Split / M-S Split + Range [OFFICIAL](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression) | Delta [OFFICIAL](https://www.waves.com/curves-equator-a-deep-dive-into-every-feature-for-perfect-resonance-suppression) |
| bloom | "low latency mode" (no figure) [OFFICIAL](https://oeksound.com/plugins/bloom/) | Not published | Not documented | Not documented | No delta at review time [REVIEW](https://musictech.net/reviews/plug-ins/oeksound-bloom-review-spectral-processing-plugin) |
| spiff | Not documented | Not documented | Not documented | Not documented | Not documented [OFFICIAL](https://oeksound.com/plugins/spiff/) |
| Smooth Operator Pro | Not documented | Not documented | Not covered by SOS | L/R or M/S, Balance, Stereo Link to dual-mono, per-node overrides [REVIEW](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro) | Not covered |
| smart:EQ 4 | "Minimal latency mode" (no figure) [OFFICIAL](https://www.sonible.com/smarteq4/) | Not published | Not mentioned; group communication instead [OFFICIAL](https://www.sonible.com/smarteq4/) | M/S [OFFICIAL](https://www.sonible.com/smarteq4/) | Not documented |
| Pro-Q 4 | Zero Latency, Natural Phase, Linear Phase 3072–66560 samples at 44.1 kHz; dynamic bands LP only up to High; spectral bands always LP (Low/Med/High ≈ 70/116/209 ms) [MANUAL](https://www.fabfilter.com/help/pro-q/using/processingmode) | "very low", barely changes across LP modes [MANUAL](https://www.fabfilter.com/help/pro-q/using/processingmode) | External SC trigger, SC filtering [OFFICIAL](https://www.fabfilter.com/products/pro-q-4-equalizer-plug-in) | Per-band M/S or L/R [OFFICIAL](https://www.fabfilter.com/products/pro-q-4-equalizer-plug-in); spectral linked or fully separate [FORUM](https://www.reddit.com/r/audioengineering/comments/1ianxzx/soothe_vs_pro_q_4_spectral) | Not covered in sources |
| Pro-DS | Look-ahead up to 15 ms; 4× LP oversampling; no latency figures [OFFICIAL](https://www.fabfilter.com/products/pro-ds-de-esser-plug-in) | Not published | SC input meter [OFFICIAL](https://www.fabfilter.com/products/pro-ds-de-esser-plug-in) | Stereo link; mid-only/side-only [OFFICIAL](https://www.fabfilter.com/products/pro-ds-de-esser-plug-in) | Not stated on page |
| Pro-MB | Dynamic Phase: no latency, no pre-ring; LP mode; look-ahead up to 20 ms/band; 4× LP OS [OFFICIAL](https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in) | SSE optimisation, GPU graphics (no figures) | Per-band external SC with separate trigger range [OFFICIAL](https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in) | Per-band M/S, variable link [OFFICIAL](https://www.fabfilter.com/products/pro-mb-multiband-compressor-plug-in) | Solo/mute/bypass |
| TDR Nova / GE | ECO / "Always render at highest quality" (no figures) [OFFICIAL](https://www.tokyodawn.net/tdr-nova/) | Not published | Internal (3 dB/oct or flat) and external [OFFICIAL](https://www.tokyodawn.net/tdr-nova/) | Sum/Diff, L/R [OFFICIAL](https://www.tokyodawn.net/tdr-nova/) | Band solo, delta [OFFICIAL](https://www.tokyodawn.net/tdr-nova/) |
| DSEQ3 | 7 quality modes, up to 4× OS, linear/natural-phase filter (no figures) [OFFICIAL](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details) | "very efficient" (no figures) | Yes, with SC monitoring | L/R and M/S | Pre-filter / delta / SC monitoring; GR spectrograph [OFFICIAL](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details) |
| Neutron 5 modules | Neutron adds some latency; module plug-ins have a zero-latency option with adjusted processing [REVIEW](https://www.soundonsound.com/reviews/izotope-neutron-5) | Not published | Unmask via inter-plug-in communication [REVIEW](https://www.soundonsound.com/reviews/izotope-neutron-5) | Not documented | Not documented |
| Ozone Stabilizer | Not found | Not found | Not found | Not found | Not found |

- One Pro-Q 4 spectral band pushes the whole session's delay compensation to about 100–128 ms (user measurements) [FORUM] — [FF forum](https://prod.fabfilter.com/forum/topic/7940/project-wide-latency-caused-by-pro-q-4) (search-summarized)
- Gullfoss's sidechain is analyzer-only, and the manual warns that hosts which mis-compensate sidechain delay will skew results [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)

### Inferences
- Latency is a direct competitive opening. The only per-frequency suppressor with published numbers costs 70–209 ms (Pro-Q 4 spectral); Gullfoss costs ~21 ms; the rest are opaque. A SPECTRAIR mode at roughly 10 ms or less, with documented numbers, would stand out, but only if suppression quality is shown to hold (see test D1).
- Zero-latency "Live" variants trade analysis look-ahead for prediction. Only Soundtheory documents the resulting transient penalty (Gullfoss Live); Waves gives no detail for Equator Live.

### Gaps
- No latency figures for Curves Equator (standard), bloom, spiff, Smooth Operator Pro, smart:EQ 4, Nova/GE, DSEQ3 or Stabilizer. Measurement in a host (impulse test plus reported PDC) is required.
- No vendor publishes absolute CPU figures. Gullfoss gives relative ratios only; FabFilter gives qualitative claims only.

## Q4. Documented weaknesses; when each tool is the right or wrong choice

### Takeaway
Six failure modes recur:
1. Over-processing of hits and transients (Curves Equator on snare; Gullfoss Live on percussion).
2. Lifting unwanted content when boosting (Gullfoss: HF noise, reverb tails, sub detail).
3. Latency, session-wide delay and pre-ringing from linear-phase spectral processing (Pro-Q 4).
4. Opaque detector controls (Smooth Operator Pro).
5. Learned curves that need manual fine-tuning (Curves Learn).
6. Missing delta audition (bloom at review time).

### Cited Findings
- Curves Equator: "overenthusiastic on snare hits"; over-processing reduces how much a track pops; Learn sometimes "required fine-tuning" [REVIEW] — [SOS](https://www.soundonsound.com/reviews/waves-curves-equator)
- Gullfoss: Live predicts the future, which hurts percussive processing [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf). Users report it lifts 15–22 kHz noise and HF reverb tails, and limit it away from the sub band [FORUM] — [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=8274887); [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=7519596) (search-summarized). The sidechain is timing-sensitive [MANUAL] — [manual](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Pro-Q 4 spectral: forced linear phase at 3072–9216 samples (44.1 kHz) [MANUAL] — [FabFilter](https://www.fabfilter.com/help/pro-q/using/processingmode). Session-wide delay and LF pre-ring at high density [FORUM] — [FF forum](https://prod.fabfilter.com/forum/topic/7873/anyone-getting-super-long-latency-pro-q-4); [Reddit](https://www.reddit.com/r/audioengineering/comments/1ianxzx/soothe_vs_pro_q_4_spectral) (search-summarized)
- Smooth Operator Pro: terse manual; "rather enigmatic" Isolation/Correction; harder to master than soothe2 [REVIEW] — [SOS](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro)
- bloom: no delta listen at review; price [REVIEW] — [MusicTech](https://musictech.net/reviews/plug-ins/oeksound-bloom-review-spectral-processing-plugin). Attack/Release act more on tone colour than on transient/sustain balance [REVIEW] — [SOS](https://www.soundonsound.com/reviews/oeksound-bloom) (search-summarized)
- smart:EQ 4: no sandboxing; plug-in formats cannot be mixed within a group [OFFICIAL] — [sonible](https://www.sonible.com/smarteq4/)
- Neutron 5: Mix Assistant suggestions for drum buses "a little too aggressive" (not specific to Sculptor/Unmask) [REVIEW] — [SOS](https://www.soundonsound.com/reviews/izotope-neutron-5). Ozone 12: steep learning curve [REVIEW] — [SOS](https://www.soundonsound.com/reviews/izotope-ozone-12-advanced)
- DSEQ3: very little independent validation (one KVR user review) [OFFICIAL listing] — [KVR](https://www.kvraudio.com/product/dseq3-by-tbproaudio/details)

| Product | Right choice when… | Wrong choice when… |
|---|---|---|
| Gullfoss | Fast bus/mix unmasking with loudness-matched A/B [MANUAL] | Low-latency percussive work (Live predicts) [MANUAL]; sources with HF noise, long tails or sub content you don't want lifted [FORUM]; surgical single-resonance work (no per-band control) [INFERENCE] |
| Curves Equator | Guitar body resonances, vocal harshness, sidechain unmasking on buses [REVIEW] | Snare-heavy material without node tweaks; sources that must keep their "pop" [REVIEW] |
| Smooth Operator Pro | Deep per-node control; protecting the low end (Lo Preserve) [REVIEW] | Users who need quick, explainable results [REVIEW] |
| Pro-Q 4 spectral | Harshness inside a known band, plus cut and boost in the same EQ [MANUAL/FORUM] | Tracking/live or sessions sensitive to delay compensation (70–209 ms); LF material at high density [MANUAL/FORUM] |
| bloom | Broad adaptive tone shaping; up/down spectral compression [OFFICIAL/REVIEW] | When delta audition is needed (at review time); transient/sustain shaping on drums [REVIEW] |
| spiff | Transient-specific cut/boost without crossovers [OFFICIAL] | Sustained resonances (it targets transients) [INFERENCE] |
| Pro-DS | Vocal sibilance (Single Vocal); HF limiting of drums/mixes (Allround) [OFFICIAL] | Resonances outside the sibilance region [INFERENCE] |
| Pro-MB | Transparent band dynamics with no latency (Dynamic Phase); upward compression [OFFICIAL] | Narrow moving resonances (band-based, not per-frequency) [INFERENCE] |
| TDR Nova | Free parallel dynamic EQ for known problem bands [OFFICIAL] | Many simultaneous moving resonances (four bands in free version) [INFERENCE] |
| DSEQ3 | Low-cost frequency-domain suppression with adaptive slope and delta [OFFICIAL] | When broad third-party validation matters [OFFICIAL listing] |
| smart:EQ 4 | Fast starting balance from profiles; group unmasking up to 10 tracks [OFFICIAL] | Sandboxed hosts; mixed formats in one group [OFFICIAL]; resonance taming (not documented) [INFERENCE] |
| iZotope modules | Integrated suites with genre targets and cross-instance unmasking [OFFICIAL/REVIEW] | When documented internals or latency are needed [INFERENCE] |

### Inferences
- The two most consequential documented weaknesses are transient over-processing and indiscriminate boosting of noise and tails. Both are detection problems: telling transient from stationary energy, and telling signal from noise floor or decay. They are not gain-application problems.
- Explainability is a recurring complaint (Smooth Operator Pro) or omission (bloom delta). Granular controls without clear semantics are themselves a weakness.

### Gaps
- No controlled, blind listening comparisons between these products were found. Reviews are single-reviewer impressions.
- Forum claims about Gullfoss artifacts came from search summaries of KVR threads; exact posts were not individually verified.

## Implications for ZYGOTE SPECTRAIR

### Takeaway
Most of the suppression feature set (threshold curve, selectivity, time constants, stereo modes, delta, sidechain/learn) is already commoditised across Curves Equator, Smooth Operator Pro, DSEQ3 and Pro-Q 4. Defensible openings, each to be proven by test rather than asserted:
1. Low latency with published numbers.
2. Transient-aware suppression.
3. Suppression coupled with harmonic "air" reconstruction that does not re-inject harshness.
4. Noise- and tail-aware enhancement.
5. Frequency-dependent stereo linking.
6. Explainable, per-stage delta monitoring.

### Cited Findings
Capability matrix. Legend: **Y** = documented; **P** = partial/limited; **N** = documented absent, or for "published figures" not found; **–** = not claimed/not documented in reviewed sources. Cells derive from the citations in Q1–Q3.
Columns: GF Gullfoss · CE Curves Equator · BL bloom · SP spiff · SO Smooth Operator Pro · SM smart:EQ 4 · PQ Pro-Q 4 · DS Pro-DS · NV Nova/GE · DQ DSEQ3 · IZ iZotope (Stabilizer/Clarity/Sculptor/Unmask) · MB Pro-MB.

| Capability | GF | CE | BL | SP | SO | SM | PQ | DS | NV | DQ | IZ | MB |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Per-frequency dynamic cut (resonance suppression) | Y | Y | P | P | Y | – | Y | – | – | Y | P | – |
| Band-based dynamic EQ / multiband | – | P | – | N | P | Y | Y | P | Y | – | P | Y |
| Adaptive/dynamic boost (upward) | Y | – | Y | Y | – | – | Y | N | – | – | P | Y |
| Explicit auditory/perceptual model | Y | – | P | – | P | – | – | – | P | – | P | – |
| Learned profile / target curve | – | Y | Y | – | – | Y | P | – | – | Y | Y | – |
| User-shaped threshold/weighting curve | P | Y | P | – | Y | P | P | P | P | Y | – | P |
| Transient-aware processing | P | – | P | Y | P | – | – | – | – | – | – | P |
| Cross-track unmasking (SC learn / IPC / SC analyzer) | P | Y | – | – | – | Y | P | – | P | P | Y | P |
| L/R + M/S split processing | P | Y | – | – | Y | Y | Y | P | Y | Y | – | Y |
| Continuous stereo-link amount | – | P | – | – | Y | – | N | Y | – | – | – | Y |
| Delta (removed-signal) monitoring | – | Y | N | – | – | – | – | – | Y | Y | – | – |
| Low/zero-latency mode | Y | Y | Y | – | – | Y | P | – | – | – | P | Y |
| Linear-phase option | – | – | – | – | – | – | Y | Y | – | Y | – | Y |
| Loudness-compensated output | Y | Y | – | – | – | Y | – | – | P | P | – | – |
| Harmonic generation / excitation | – | – | – | – | – | – | P (Character modes) | – | – | – | – | – |
| Published latency figures | Y | N | N | N | N | N | Y | P | N | N | N | P |
| Published CPU figures | P (relative) | N | N | N | N | N | P (qualitative) | N | N | N | N | N |

Supporting facts for the most decision-relevant cells:
- Pro-Q 4 spectral latency is 3072/5120/9216 samples at 44.1 kHz [MANUAL] — [FabFilter](https://www.fabfilter.com/help/pro-q/using/processingmode). Gullfoss is ~21 ms, Live ~2 ms [MANUAL] — [Soundtheory](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Curves Equator over-processes snare hits [REVIEW] — [SOS](https://www.soundonsound.com/reviews/waves-curves-equator). Gullfoss Live's prediction affects percussive separation [MANUAL] — [Soundtheory](https://www.soundtheory.com/static/Gullfoss%20Operation%20Manual.pdf)
- Gullfoss users report HF noise and reverb tails being lifted [FORUM] — [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=8274887) (search-summarized)
- Pro-Q 4 spectral stereo is either linked or fully separate [FORUM] — [Reddit](https://www.reddit.com/r/audioengineering/comments/1ianxzx/soothe_vs_pro_q_4_spectral). Smooth Operator Pro offers continuous Stereo Link [REVIEW] — [SOS](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro)
- Smooth Operator Pro's Isolation/Correction are called "rather enigmatic" [REVIEW] — [SOS](https://www.soundonsound.com/reviews/baby-audio-smooth-operator-pro). bloom lacked delta at review time [REVIEW] — [MusicTech](https://musictech.net/reviews/plug-ins/oeksound-bloom-review-spectral-processing-plugin)

### Inferences
Differentiation opportunities, each with a measurable test. All are hypotheses to be validated; none is a claim of superiority.

1. **D1: Low-latency per-frequency suppression with published numbers.** Rationale: Pro-Q 4 spectral needs 70–209 ms and delays the whole session; Gullfoss needs ~21 ms; most vendors publish nothing. *Tests:*
   - Report latency per mode at 44.1/48/96 kHz; reported value must equal impulse-measured value (0-sample error).
   - On a resonance test set (+12 dB, Q 8–20 peaks at 300 Hz, 1.2 kHz, 3.5 kHz and 7 kHz, swept ±1/3 octave), the low-latency mode's residual peak may exceed the HQ mode's by at most 1 dB.
   - Pre-echo energy 1–50 ms before an impulse: ≤ −60 dB relative to peak.
2. **D2: Transient-preserving suppression.** Rationale: Curves over-processes snare; Gullfoss Live is weak on percussion; spiff shows demand for transient/stationary separation. *Test:* add a stationary resonance to drum stems, then require all of:
   - resonance reduction ≥ 6 dB outside onset windows;
   - crest-factor change ≤ 0.5 dB and onset spectral-flux change ≤ 10 % in 0–20 ms post-onset windows;
   - an ablation run with transient-awareness disabled, to show the effect.
3. **D3: Suppression coupled with harmonic air reconstruction, without re-injecting harshness.** Rationale: no profiled product couples harmonic generation with suppression; Gullfoss couples cut and boost, but EQ-only. *Tests:*
   - Energy in the detected harsh ERB bands, full chain vs suppression-only: ≤ +1 dB.
   - The 10–20 kHz "air" band rises by the target amount ±1 dB.
   - A/B comparisons loudness-matched within ±0.5 LU (ITU-R BS.1770).
4. **D4: Enhancement aware of noise floor, reverb tails and empty spectral regions.** Rationale: Gullfoss user reports, and the manual's own advice about regions with no information. *Tests:*
   - With a −60 dBFS pink floor, noise-floor rise in silent passages ≤ 1 dB.
   - With a reverb of RT60 2 s, change in EDT/T20 ≤ 5 %.
   - For input band-limited at 16 kHz, EQ-gain alone must add essentially nothing above 16 kHz (≤ −80 dBFS). Any content added there must come from the harmonic stage and be metered separately.
5. **D5: Frequency-dependent stereo linking and image stability.** Rationale: Pro-Q 4 spectral is linked or fully separate; Smooth Operator Pro and Curves offer coarser link controls. *Test:* stereo signal with a resonance only in L, or only in S. Then:
   - ILD change in non-resonant ERB bands ≤ 0.2 dB;
   - interchannel correlation change ≤ 0.02;
   - mono fold-down spectral difference ≤ 0.5 dB.
6. **D6: Explainable controls and per-stage delta.** Rationale: Smooth Operator Pro's "enigmatic" controls; bloom's missing delta; DSEQ3's delta plus GR spectrograph as precedent. *Tests:*
   - Null test: input − output = total delta within −120 dBFS.
   - Suppression delta + enhancement delta = total delta within −100 dBFS.
   - Task-time study (e.g., "reduce the 3.5 kHz resonance by 6 dB without touching 8 kHz") with at least 5 engineers after ≤ 10 min onboarding, reported against a soothe-type reference.
7. **D7: LF resonance control without pre-ringing.** Rationale: the Pro-Q 4 manual says Low/Medium resolution suffices above 1 kHz and that high resolutions pre-ring; users report LF pre-ring at high density. *Test:* 120 Hz resonance (+10 dB, Q 8) on kick or bass.
   - Reduction ≥ 6 dB.
   - Pre-echo energy 5–100 ms before the kick onset ≤ −50 dB relative to peak.
   - Latency reported alongside.
8. **D8: Character preservation as a measured target.** Rationale: over-processing reduces "pop" (Curves); a Gullfoss user needed a separate EQ to restore reduced areas. *Tests:*
   - On resonance-free passages at default settings: 1/3-octave LTAS deviation ≤ 0.5 dB RMS (100 Hz–10 kHz).
   - On passages with resonances: ≥ 80 % of the spectral-change energy falls within ±1/3 octave of the detected resonances.
9. **D9: Repeatable, deterministic learning.** Rationale: Curves Learn sometimes needs fine-tuning; smart:EQ needs at least 6 s of audio. *Tests:*
   - Learn on 5 different 10 s sections of one song: across-section standard deviation of the learned curve ≤ 1 dB (200 Hz–10 kHz).
   - Identical input must give a bit-identical learned curve.
10. **D10: Sidechain-timing robustness plus a published benchmark.** Rationale: Gullfoss warns of sidechain timing sensitivity; no vendor publishes CPU figures. *Tests:*
    - Offset the sidechain by 0/16/64/256 samples: gain-curve RMS deviation ≤ 0.5 dB for offsets ≤ 64 samples.
    - Publish real-time factor per instance and mode at 48 kHz, buffers 32–1024, on a stated CPU.

### Gaps
- soothe2/soothe3, Fresh Air and dedicated exciters are not in this matrix (sibling notes). The harmonic-generation conclusion (D3) must be cross-checked there.
- Many matrix cells are "–" only because they were not documented in the reviewed sources. Manuals or hands-on trials (bloom, spiff, Smooth Operator Pro, Stabilizer, Nova GE) are needed before any public comparison.
- The thresholds proposed in D1–D10 are engineering targets I propose (INFERENCE), not values from the literature. They should be calibrated against the benchmark strategy document and listening tests.

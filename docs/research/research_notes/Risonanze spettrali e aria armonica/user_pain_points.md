# User pain points: resonance suppressors, dynamic EQs and HF enhancers (soothe / soothe2 / soothe3, Fresh Air, exciters, similar tools)

Research date: 2026-12-20. Status: final notes (first version saved earlier in the session, then extended). Feeds `docs/research/user_pain_points.md` of ZYGOTE SPECTRAIR.

**Method and coverage limits (read first)**
- Reddit could not be searched or read: the search API refuses reddit.com for this user agent. Gearspace, VI-Control, the Cakewalk forum, homerecording.com and Logic Pro Help returned HTTP 403 on fetch. Those communities hold most of the discussion on this topic, so every count below is a **lower bound** and is biased toward KVR Audio users.
- "Verified" = read on the page itself. **[SNIPPET-ONLY]** = seen only in a search-engine summary; wording and attribution were not checked on the page. Do not count these as evidence without re-checking.
- No forum post read contained objective measurements (null tests, spectra, latency or CPU figures). One user only suggested checking a competitor in Plugin Doctor. All forum evidence is anecdotal listening.
- Tags: [FORUM] user post; [REVIEW] published review, expert article, or user review on a product page; [VENDOR-RESPONSE] vendor manual or vendor statement.
- Classification codes: ISOLATED (one user/source); REPEATED (2 or more distinct users); TECH-LIMIT (demonstrable/measurable technical limit, usually documented by the vendor or inherent in the method); SUBJECTIVE (preference); MISUSE (user error/overuse); RECORDING-DEP (depends on the source recording). Several codes can apply; the first is the main one.
- Quotes: at most one short phrase per source; everything else is paraphrase.
- Threads read in full (pages): KVR t=592171 p1–2 of 3; t=585152 p2; t=563217 p6; t=586693 p3; t=492974 p2; t=610648 (1 page); t=620887 p1 of 2; t=585390 (1 page); t=573676 p1 of 4. Plus KVR user-review pages for soothe2 and Fresh Air, two soothe3 reviews, one SOS exciter Q&A, and the soothe2 and soothe3 manuals.

## Q1. What problems do users report with oeksound soothe / soothe2 / soothe3?

### Takeaway
In the pages read, the most repeated soothe complaint is over-processing: dull, lifeless, sterile, flattened, "over-processed", or wanted content removed. It comes from 7 users in 4 KVR threads (2017–2024) and a 2026 soothe3 review. Workflow and price objections come next. Fewer distinct users raise artifacts, transient smearing, latency and CPU cost in the verified sample, but oeksound's own manuals confirm each mechanism, so these are demonstrable technical limits rather than isolated complaints. soothe3 (2026) adds features that map onto these complaints (Max Cut, Detail + Tilt, Wet Trim, a 0-sample low-latency mode). Reviewers still list overuse as a risk.

### Cited Findings

**RS-1 Over-processing: dull / lifeless / sterile / flattened / not transparent / wanted content removed**
- Verified count: 7 distinct users in 4 KVR threads (2017–2024) + 1 published review (2026). Counter-voices: 3 users.
- Versions: soothe v1 (2017), soothe2 (2022–2024), soothe3 (2026).
- Classification: REPEATED. Mostly MISUSE (depth too high) and SUBJECTIVE (resonances seen as character), with a TECH component: a cut-only processor removes energy, and the vendor confirms that extreme depth damages the source.
- [FORUM] soothe2: dynamic frequency taming leaves everything sounding "dull and lifeless" (billinder33, 20 Feb 2023). — [KVR: alternative to Soothe 2?, p3](https://www.kvraudio.com/forum/viewtopic.php?t=586693&start=30)
- [FORUM] soothe2: three users in one thread. Nipogadzauba (20 Jan 2023) found it not transparent enough for most mastering work. Tendou (17 Jan 2023) prefers Pro-Q 3 dynamic mode partly because it does not cut frequencies that matter. jamcat (18 and 30 Jan 2023) argues that removing resonances strips the natural tone that gives a recording its character. — [KVR: "Am I the only one who doesn't like Soothe2?!"](https://www.kvraudio.com/forum/viewtopic.php?t=592171), [page 2](https://www.kvraudio.com/forum/viewtopic.php?t=592171&start=15)
- [FORUM] soothe v1: andymcbain (1 Dec 2017) expects overuse to produce sterile, resonance-free mixes. plexuss (same day) says it is easy to overuse and, like a noise reducer, should only be used when the problem sounds worse than the fix. — [KVR: What exactly is Oeksound Soothe? p2](https://www.kvraudio.com/forum/viewtopic.php?t=492974&start=15)
- [FORUM] soothe2 (and Bloom): both can sound "over-processed" (Ploki, 28 May 2024). — [KVR: Oeksound Soothe or Bloom](https://www.kvraudio.com/forum/viewtopic.php?t=610648)
- [REVIEW] soothe3: the cons list says it "Can still be overused and flatten sounds" (Joe Palmer, 17 Jul 2026). The reviewer adds that the user largely decides whether it helps or harms a mix. — [We Rave You: Soothe 3 review](https://weraveyou.com/2026/07/oeksound-soothe-3-review/)
- [VENDOR-RESPONSE] soothe2 and soothe3 manuals:
  - Set depth for each input, even when using presets: raise it until it clearly over-attenuates, then back off.
  - Extreme depth can mangle or badly distort the source.
  - Blending dry signal back in with Mix gives more transparent results.
  - soothe3 adds Max Cut, which caps the maximum attenuation, and Wet Trim, which compensates level.
  - Sources: [soothe2 manual](https://oeksound.com/manuals/soothe2/), [soothe3 manual](https://oeksound.com/manuals/soothe3). Max Cut and Wet Trim are also described in [Sound On Sound: Soothe 3](https://www.soundonsound.com/reviews/oeksound-soothe-3).
- Counterpoints [FORUM]: elxsound and Scotty (Jan 2023) call it a quick, transparent fix for real harsh resonances that keeps more of the wanted signal than EQ. Scotty (Dec 2017) notes that overuse is a risk with any processor. — [KVR t=592171](https://www.kvraudio.com/forum/viewtopic.php?t=592171), [KVR t=492974 p2](https://www.kvraudio.com/forum/viewtopic.php?t=492974&start=15)

**RS-2 Audible processing artifacts (brittleness, added brightness, phase distortion, distortion, noise-like residue)**
- Verified count: 1 forum user (2017, soothe v1) + 2 vendor manuals that document the mechanisms. More reports appear [SNIPPET-ONLY].
- Classification: TECH-LIMIT (documented by the vendor, depends on parameters) + MISUSE at extreme settings. Probably under-sampled because the larger forums were blocked.
- [FORUM] soothe v1: "soothe imparts audible artifacts that just don't sound good." plexuss (1 Dec 2017) hears brittleness, harshness and added brightness even at moderate settings, and judges the artifacts too severe for the resonance control gained. In the same thread, mementus ran a randomized blind test, found the GUI and on/off switching had biased his opinion, and did not buy. — [KVR t=492974 p2](https://www.kvraudio.com/forum/viewtopic.php?t=492974&start=15)
- [VENDOR-RESPONSE] soothe2 manual:
  - Fast-moving adaptive filters that make deep cuts can create audible phase distortion; a longer release helps.
  - Very high sharpness can distort the sound or leave non-resonant residue.
  - Soft mode produces fewer artifacts than hard mode.
  - Eco resolution can cause artifacts on material whose spectrum changes a lot over time.
  - Source: [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- [VENDOR-RESPONSE] soothe3 manual:
  - In hard mode, very high Detail can cause artifacts and strip the signal toward noise.
  - In soft mode, high Detail switches to slower detection to reduce artifacts.
  - A release that is too fast causes phase distortion on sharp cuts.
  - Use the slowest attack that still reacts firmly, so the character is not damaged.
  - Source: [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [SNIPPET-ONLY] A tutorial says fast attack and release settings damage transients and add artifacts, especially on vocals, and that more notches mean more potential artifacts. — [EDMProd: Soothe2](https://www.edmprod.com/soothe-2/)
- The descriptors "sandy", "grainy", "swirly" and "watery" did not appear in any verified page (see Gaps).

**RS-3 Softened / smeared transients (FFT processing)**
- Verified count: 1 distinct user across 3 KVR threads (2021–2024; soothe2, other FFT suppressors, Gullfoss) + vendor documentation of the time-resolution trade-off.
- Classification: TECH-LIMIT (the time–frequency trade-off of the STFT), repeated by one experienced user. The count of distinct users is low.
- [FORUM] soothe2 and other FFT suppressors (DSEQ3, MSpectralDynamics, Reso):
  - Fine band counts hurt transient response, and the finer the resolution, the worse it gets.
  - FFT and dynamic-phase tools "can be mushy on transients".
  - He uses soothe2 as a Trackspacer substitute, except when transients must stay intact.
  - (Ploki, 7 Aug 2022) — [KVR: Resonance Removal Shootout p2](https://www.kvraudio.com/forum/viewtopic.php?t=585152&start=15)
- [FORUM] soothe2: the same user avoids it on drums because of how its FFT treats transients (Ploki, May 2024). — [KVR t=610648](https://www.kvraudio.com/forum/viewtopic.php?t=610648)
- [VENDOR-RESPONSE] soothe2 and soothe3:
  - Soft mode preserves transients better.
  - Quality modes mainly change time resolution; higher quality helps drum-like material.
  - A slower attack lets more of the transient through.
  - soothe3's attack tilt relaxes the attack in the bass to keep punch.
  - Sources: [soothe2 manual](https://oeksound.com/manuals/soothe2/), [soothe3 manual](https://oeksound.com/manuals/soothe3)
- Apparent conflict, resolved: Ploki says finer resolution is worse for transients, while oeksound says higher quality helps drums. The soothe3 manual says its quality modes change time resolution, so Ploki means frequency resolution and oeksound means time resolution. Both statements fit the usual STFT trade-off.

**RS-4 Sibilance handling: not a full de-esser; risk of lisp or noise-like sibilants**
- Verified count: 1 review (soothe3) + 1 vendor statement on the mechanism. No verified forum post says soothe turns sibilants into noise.
- Classification: TECH-LIMIT / RECORDING-DEP; MISUSE when the reduction is too deep.
- [REVIEW] soothe3 will not always remove the need for a de-esser or multiband compression on vocals. — [We Rave You](https://weraveyou.com/2026/07/oeksound-soothe-3-review/)
- [VENDOR-RESPONSE] In hard mode, very high Detail can strip the signal toward noise. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [SNIPPET-ONLY] A review of a different de-esser says deep dynamic notching combined with heavy automatic reduction can make vocals extremely lispy. — [Sound On Sound: Eiosis E2 De-esser](https://www.soundonsound.com/reviews/eiosis-e2-de-esser-1216). A KVR thread calls lispy esses a usual sign of over-de-essing. — [KVR: Lispy de-esser](https://www.kvraudio.com/forum/viewtopic.php?t=569385)

**RS-5 Latency (tracking, live, parallel paths)**
- Verified: vendor figures + 2 reviews. Three further user or press reports are [SNIPPET-ONLY].
- Classification: TECH-LIMIT (documented by the vendor). The vendor has responded with a low-latency mode and Soothe Live.
- [VENDOR-RESPONSE] soothe3 latency. The millisecond values are my arithmetic from the published sample counts.

  | Mode | 44.1 / 48 kHz | 88.2 / 96 kHz | 176.4 / 192 kHz |
  |---|---|---|---|
  | Regular | 2304 samples (≈52 / 48 ms) | 4704 samples | 9408 samples |
  | Linear phase | 3456 samples (≈78 / 72 ms) | 7008 samples | 14016 samples |
  | Low latency | 0 samples | 96 samples (≈1 ms) | 192 samples (≈1 ms) |

  Low-latency mode forces normal quality and minimum phase and removes lookahead, so the processor reacts slightly late to changes such as vibrato. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [REVIEW] A codebase rewrite during the soothe2 lifetime halved latency (Sam Inglis, Jul 2026). — [Sound On Sound: Soothe 3](https://www.soundonsound.com/reviews/oeksound-soothe-3)
- [REVIEW] Counterpoint from a mixing-oriented reviewer: the low-latency tracking mode is the least useful addition. — [We Rave You](https://weraveyou.com/2026/07/oeksound-soothe-3-review/)
- [SNIPPET-ONLY]
  - A Gearspace user measured one soothe2 instance at 2048 samples at 48 kHz (≈43 ms). — [Gearspace: make soothe2 attack faster](https://gearspace.com/threads/make-soothe2-attack-faster.1433670/)
  - A poster reports timing problems when tracking through soothe on drums and vocals, and advises against CPU-heavy plug-ins while tracking. — [homerecording.com](https://homerecording.com/bbs/goto/post?id=4971221)
  - Soothe Live for live consoles was reported at about 1 ms (NAMM 2022). — [Production Expert](https://www.pro-tools-expert.com/production-expert-1/oeksound-soothe-live-sighted-at-namm-2022)
  - A live-sound forum thread asks whether soothe3's low-latency mode works live. — [Fourier Audio forum](https://discourse.fourieraudio.com/t/soothe-3-anyone-tried-it-yet-live/564)

**RS-6 CPU load**
- Verified: vendor documentation only for soothe. Verified user CPU complaints exist only for other tools.
- Classification: TECH-LIMIT (documented by the vendor). How often users complain is unknown.
- [VENDOR-RESPONSE] soothe2 manual:
  - Higher oversample and resolution settings are very CPU-demanding.
  - Eco resolution roughly halves CPU use.
  - Bypass keeps computing, so it saves no CPU.
  - Offline render quality can be set higher than real-time quality.
  - Source: [soothe2 manual](https://oeksound.com/manuals/soothe2/)
- [VENDOR-RESPONSE] soothe3 manual: bypass is a soft bypass that saves no CPU. The manual publishes no CPU figures. — [soothe3 manual](https://oeksound.com/manuals/soothe3)
- [FORUM] Related tools:
  - MSpectralDynamics is CPU-heavy (Ploki, Aug 2022). — [KVR t=585152 p2](https://www.kvraudio.com/forum/viewtopic.php?t=585152&start=15)
  - TEOTE at maximum settings uses more CPU than Gullfoss (4damind, Nov 2021). — [KVR: Is Gullfoss any good?](https://www.kvraudio.com/forum/viewtopic.php?t=573676)

**RS-7 Depth is hard to set; level dependence; presets do not transfer; hard to hear what is removed; listening bias**
- Verified count: 3 distinct users in 3 threads + 1 review + vendor statements.
- Classification: REPEATED (usability) + TECH-LIMIT (level-dependent threshold in hard mode) + MISUSE.
- [FORUM] soothe2: Fornicras (26 Jan 2023) cannot hear what it removes unless the effect is exaggerated. Defender JWdeJong points to the delta button. — [KVR t=592171 p2](https://www.kvraudio.com/forum/viewtopic.php?t=592171&start=15)
- [FORUM] soothe v1: a randomized blind comparison changed mementus's opinion; the GUI and the switching had biased him (Dec 2017). — [KVR t=492974 p2](https://www.kvraudio.com/forum/viewtopic.php?t=492974&start=15)
- [FORUM] Sir Hannes (7 Jun 2024, about one week of testing) found that soothe2 fell short of his expectations, and that Smooth Operator's fixed threshold was inflexible. — [KVR t=610648](https://www.kvraudio.com/forum/viewtopic.php?t=610648)
- [REVIEW] soothe3 results depend on tuning Detail, Attack and Release. The difference between Soft and Hard only becomes obvious at high Depth, Detail and Max Cut. — [We Rave You](https://weraveyou.com/2026/07/oeksound-soothe-3-review/)
- [VENDOR-RESPONSE] Hard mode is more level-dependent and easier to overuse. Depth must be set for each input, even when using presets. soothe3's soft mode uses an adaptive threshold. — [soothe2 manual](https://oeksound.com/manuals/soothe2/), [soothe3 manual](https://oeksound.com/manuals/soothe3)

**RS-8 Workflow: dynamic EQ feels faster or more precise**
- Verified count: 5 distinct users in 2 threads; 1 counter-argument.
- Classification: SUBJECTIVE (workflow preference), REPEATED.
- [FORUM] Tendou, Aceituna, ramseysounds and perpetual3 (Jan 2023) prefer dynamic EQ (Pro-Q 3, TDR Nova GE, Slick EQ GE) as faster, more precise or better-sounding. Trancit replies that spectral processors follow the input's harmonics automatically, while a dynamic EQ needs workarounds when the pitch moves. — [KVR t=592171](https://www.kvraudio.com/forum/viewtopic.php?t=592171), [p2](https://www.kvraudio.com/forum/viewtopic.php?t=592171&start=15)
- [FORUM] motomotomoto (20 Feb 2023) finds that manual notching gives better results but is painstaking, while soothe gets most of the way there in seconds. — [KVR t=586693 p3](https://www.kvraudio.com/forum/viewtopic.php?t=586693&start=30)

**RS-9 Cut-only processing**
- Verified count: 2 users (soothe2, DSEQ). Classification: design limit, REPEATED.
- [FORUM] soothe2 only cuts, whereas Bloom cuts and boosts (Ploki, May 2024). — [KVR t=610648](https://www.kvraudio.com/forum/viewtopic.php?t=610648)
- [FORUM] DSEQ has no boost (sokoleski, Aug 2022). — [KVR t=585152 p2](https://www.kvraudio.com/forum/viewtopic.php?t=585152&start=15)

**RS-10 Stereo image changes with unlinked processing**
- Verified: vendor documentation only. Classification: TECH-LIMIT; no verified user complaint.
- [VENDOR-RESPONSE] soothe3: link at 0% means dual-mono processing. Lowering link in M/S mode widens the image. Linear phase can help unlinked M/S processing avoid panning changes. — [soothe3 manual](https://oeksound.com/manuals/soothe3)

**RS-11 Session compatibility**
- Classification: ISOLATED, product limit.
- [REVIEW] soothe3 is not backward compatible with soothe2: old projects keep soothe2 unless the user replaces it by hand. This is the only con the review lists. The reviewer also wishes Max Cut could be tilted across the spectrum. — [Sound On Sound: Soothe 3](https://www.soundonsound.com/reviews/oeksound-soothe-3)

**RS-12 Price and value; "crutch" debate (not DSP)**
- Verified count (price): 6 forum users in 3 threads + 1 KVR user review (soothe v1) + 1 published review (soothe3). Classification: REPEATED, commercial.
- [FORUM] Price objections:
  - Tendou, pekbro, MadDogE134 and vitocorleone123 (who chose the cheaper DSEQ) find it overpriced or not worth it. — [KVR t=592171](https://www.kvraudio.com/forum/viewtopic.php?t=592171), [p2](https://www.kvraudio.com/forum/viewtopic.php?t=592171&start=15)
  - Fendrix calls it too expensive. — [KVR t=586693 p3](https://www.kvraudio.com/forum/viewtopic.php?t=586693&start=30)
  - MogwaiBoy accepts the price because of the time it saves. — [KVR t=563217 p6](https://www.kvraudio.com/forum/viewtopic.php?t=563217&start=75)
- [REVIEW] Price in reviews:
  - A KVR user review of soothe v1 wishes it were cheaper (sextonr3, Dec 2016). — [KVR soothe2 reviews page](https://www.kvraudio.com/product/soothe2-by-oeksound/reviews)
  - At $259, soothe3 is expensive for first-time buyers; the review names cheaper alternatives (ANINA, Gullfoss, Smooth Operator). — [We Rave You](https://weraveyou.com/2026/07/oeksound-soothe-3-review/)
- [FORUM] "Crutch" debate. Classification: SUBJECTIVE / RECORDING-DEP.
  - Boiyo (Mar 2023) calls it a fix for poor recording technique and rooms.
  - DCrown (Nov 2023) says that needing it often signals a workflow problem.
  - Winstontaneous replies that classic records were made in rooms designed to minimise resonances.
  - Sources: [KVR t=592171 p2](https://www.kvraudio.com/forum/viewtopic.php?t=592171&start=15), [KVR t=586693 p3](https://www.kvraudio.com/forum/viewtopic.php?t=586693&start=30)

### Inferences
- **Over-processing dominates, but users frame it as overuse.** Most posters blame overuse, not an inherent sound. The design goal is therefore a processor that is hard to overuse: bounded reduction, level-compensated comparison, and protection of tonal and harmonic content. Being merely "cleaner" is not enough.
- **Part of the problem is level.** Several complaints are partly about perceived level: dullness, "can't hear what it removes", and the GUI bias exposed by a blind test. A cut-only processor lowers level and HF energy, and A/B comparisons without level matching favour the louder or brighter version. soothe3's Wet Trim suggests oeksound sees the same issue (my inference; the vendor does not say so).
- **Added brightness is a hypothesis to test.** plexuss reported *added* brightness and harshness from a cut-only tool. That fits time-varying filter artifacts, such as the phase distortion of fast-moving deep cuts that oeksound documents. But it is one 2017 report on v1, so treat it as a test hypothesis, not a known soothe2/3 behaviour.
- **Transient smearing is a real limit, even if rarely raised.** Few distinct users mention it, but it follows from the STFT time–frequency trade-off and from the vendor's own quality settings. It is worth benchmarking.
- **Latency is a measurable gap.** soothe3 adds about 48–52 ms in regular mode and about 72–78 ms in linear-phase mode at 44.1/48 kHz. Its 0-sample mode gives up lookahead and quality. Low latency that keeps lookahead-grade quality would close a real gap, although mixing-oriented reviewers do not rank it as a priority.
- **The vendor appears to acknowledge these limits.** The product line has moved toward features that map onto the complaints (Max Cut, Detail, Tilt, Wet Trim, low-latency mode). Even so, a 2026 review still lists overuse as a con.

### Gaps
- Reddit (the search API refuses the domain) and Gearspace, VI-Control, Cakewalk, homerecording and Logic Pro Help (HTTP 403) could not be read. They hold most of the discussion, so the counts are lower bounds and lean toward KVR.
- No verified post described soothe as "sandy", "grainy", "swirly" or "watery", so it is not confirmed that these descriptors are common.
- No verified forum post says soothe "turns sibilants into noise". Only the soothe3 manual describes a related mechanism (hard mode at very high Detail).
- No verified user report of soothe CPU problems; there are only vendor statements about CPU-heavy settings.
- Almost no soothe3 user feedback (released in 2026) appeared in the pages read. The evidence comes from two reviews and the manual.
- None of the threads read contained a user measurement (null test, spectrum, latency, CPU).

## Q2. What problems do users report with Slate Digital Fresh Air and HF exciters / enhancers?

### Takeaway
Verified complaints about Fresh Air itself are few and mild:
- it is easy to overdo the high band (one user "ruined mixes" this way);
- it needs iLok or an internet connection (3 users);
- one informal test ranked it below Kush Clariphonic 2 and Air Shelf, while another user preferred it for its dynamic, non-harsh top end.

The stronger evidence is about exciters in general:
- they can make sibilants obtrusive in a way a later de-esser often cannot undo;
- they cause listening fatigue and ear adaptation, so users keep turning them up;
- harmonic generation can alias into the 2–4 kHz region, although whether that aliasing is audible is disputed.

### Cited Findings

**EX-1 Easy to overdo the high band; thinning; ear adaptation**
- Verified count: 1 Fresh Air user review + 1 expert article on exciters in general. Two more Gearspace users are [SNIPPET-ONLY].
- Version: Fresh Air v1.0 (2022 review).
- Classification: MISUSE + perceptual adaptation. It would count as REPEATED if the snippet reports were confirmed.
- [REVIEW] Fresh Air: RobertSchulz (12 Aug 2022, Windows v1.0) warns users to be careful not to exaggerate it, especially the high-band exciter, and says he ruined mixes with settings that were too high. — [KVR Fresh Air user reviews](https://www.kvraudio.com/product/fresh-air-by-slate-digital/reviews)
- [REVIEW] Exciters in general (expert Q&A on the Aphex Aural Exciter, hardware context; Mike Senior, May 2009): the effect is fatiguing, and the ear grows less sensitive to it during long sessions, so the Mix control creeps up unnoticed. Bypass regularly and keep Mix as low as possible. — [Sound On Sound: Would an Aural Exciter improve my sound?](https://www.soundonsound.com/sound-advice/q-would-aural-exciter-improve-my-sound)
- [SNIPPET-ONLY] In the Gearspace Fresh Air thread, one user says overuse thins vocals, another calls it very aggressive, and a third says it worked well on a vocal bus without harshness. — [Gearspace: Slate Digital Fresh Air (FREE plugin)](https://gearspace.com/threads/slate-digital-fresh-air-free-plugin.1333732/)

**EX-2 Exciters make sibilance obtrusive, and de-essing afterwards often fails**
- Verified count: 1 expert article. One technique article and one forum thread title are [SNIPPET-ONLY].
- Classification: TECH-LIMIT (nonlinear processing creates new HF components) + RECORDING-DEP.
- [REVIEW] With a low Tune setting the exciter catches S and F sounds and makes them stand out, and a de-esser often cannot fix this afterwards. Set Tune as high as possible, and compress before the exciter so it sees a more even input (Mike Senior, May 2009). — [Sound On Sound Q&A](https://www.soundonsound.com/sound-advice/q-would-aural-exciter-improve-my-sound)
- [SNIPPET-ONLY] Enhancers add new HF distortion components, so it is better to avoid the problem than to fix it later. — [Sound On Sound: Techniques for vocal de-essing](https://www.soundonsound.com/techniques/techniques-vocal-de-essing). A thread titled "Exciter plugin introducing sibilance on vocals" exists, but its content returned 403. — [Logic Pro Help](https://www.logicprohelp.com/forums/topic/61819-exciter-plugin-introducing-sibilance-on-vocals/)

**EX-3 Harshness, "digital" abrasiveness and aliasing from harmonic generation (disputed)**
- Verified count: 4 users in 1 KVR thread (2 say it is harmful, 2 say it is overblown) + 1 expert article.
- Classification: TECH-LIMIT (aliasing is measurable), with disputed audibility, so partly SUBJECTIVE.
- [FORUM] One KVR thread (Aug 2022), split two against two:
  - El°HYM (12 Aug 2022): harmonics above Nyquist fold back into the audible range and cause harshness and ear fatigue around 2–4 kHz. Aliasing cannot be removed afterwards; the remedy is oversampling or higher sample rates.
  - crickey13 (16 Aug 2022) blames stacked linear-phase oversampling filters for congestion at 2–4 kHz.
  - Against: ampetrosillo ("Aliasing is such an overblown concern.") and plexuss, who hears aliasing only on raw single tracks.
  - Source: [KVR: What is Aliasing & Why we should talk about it?](https://www.kvraudio.com/forum/viewtopic.php?t=585390)
- [REVIEW] Built-in digital HF processing tends to sound abrasive before it makes a vocal clear (Mike Senior, 2009). — [Sound On Sound Q&A](https://www.soundonsound.com/sound-advice/q-would-aural-exciter-improve-my-sound)

**EX-4 Noise / hiss lifted**
- Verified: indirect only (hardware gain-staging advice). Classification: plausible TECH-LIMIT; no verified user complaint about Fresh Air.
- [REVIEW] Drive the exciter as hot as possible without clipping to minimise added noise (hardware context). — [Sound On Sound Q&A](https://www.soundonsound.com/sound-advice/q-would-aural-exciter-improve-my-sound)
- [SNIPPET-ONLY] Some exciter plug-ins model analog noise with a dedicated control. — [KVR: Aphex Vintage Aural Exciter by Waves](https://www.kvraudio.com/product/aphex-vintage-aural-exciter-by-waves). Masking aliasing with noise can turn it into a hiss-like sound. — [KVR: BuzzCut thread](https://www.kvraudio.com/forum/viewtopic.php?t=628134&start=15)

**EX-5 Comparisons: static vs dynamic air; Fresh Air vs competitors**
- Verified count: 2 users in 1 thread, with conflicting views. Classification: SUBJECTIVE.
- [FORUM] fisherKing (19 May 2025) ran an informal test: Clariphonic 2 came first, Air Shelf close behind, and Fresh Air last ("fresh air sounded pretty good at first"); all three were equal on a drum loop. zeep prefers Fresh Air for its dynamic action and smooth, non-harsh top end, and calls Maag (and, he believes, Clariphonic) static shelves. — [KVR: 'air band' battle](https://www.kvraudio.com/forum/viewtopic.php?t=620887)
- [VENDOR-RESPONSE][SNIPPET-ONLY] Slate presents Fresh Air as a dynamic HF processor based on modified Dolby-A-type exciters, and markets it as free of harshness. — [Slate Digital: Fresh Air](https://slatedigital.com/fresh-air/)

**EX-6 Licensing and value (not DSP)**
- Verified count: 3 users (2 product reviews + 1 forum post). Classification: REPEATED, commercial.
- [REVIEW] RobertSchulz (2022) notes that Fresh Air needs an iLok or a permanent internet connection. Trader One (Nov 2021) says it offers nothing beyond free plug-ins and advises avoiding iLok products. — [KVR Fresh Air user reviews](https://www.kvraudio.com/product/fresh-air-by-slate-digital/reviews)
- [FORUM] fisherKing (2025) avoids Fresh Air and Clariphonic because they need iLok. — [KVR t=620887](https://www.kvraudio.com/forum/viewtopic.php?t=620887)

**EX-7 Phase side-effects of HF boosts and parallel paths**
- Classification: TECH-LIMIT (general EQ and routing behaviour).
- [FORUM] EQ phase shift comes from the resonant peak of a band; a wider Q makes it less noticeable (Uncle E, May 2025). — [KVR t=620887](https://www.kvraudio.com/forum/viewtopic.php?t=620887)
- [REVIEW] Routing a hardware exciter in parallel via an aux send can cause phasing from converter delay; insert-style routing is recommended (Mike Senior, 2009). — [Sound On Sound Q&A](https://www.soundonsound.com/sound-advice/q-would-aural-exciter-improve-my-sound)

### Inferences
- **Overdoing is the main exciter risk.** The verified criticism of Fresh Air is mainly "easy to overdo". That matches the general exciter advice on ear adaptation: users lose sensitivity and keep pushing the effect. A self-limiting enhancer would address this most-cited risk: its amount would follow the actual HF deficit, and monitoring would be loudness-matched.
- **Sibilance exaggeration is structural.** Any harmonic exciter fed with fricatives risks it. The fix has to sit before or inside the exciter (frequency choice, sibilance-gated harmonic generation), because de-essing afterwards works poorly on newly generated components.
- **Aliasing should simply be made negligible.** It is measurable even where its audibility is disputed. The cheap, defensible position is to suppress it (oversampling or anti-derivative anti-aliasing) and publish measurements, while avoiding chains of long linear-phase oversampling filters, which one user blames for harshness.
- **Users value dynamic air.** At least one user prefers dynamic air over static shelves (zeep), which supports a signal-dependent enhancement design.

### Gaps
- No verified complaint says that Fresh Air lifts hiss or noise, causes aliasing, exaggerates sibilance, or is hard to use on the mix bus. The Gearspace thread that probably holds such reports returned 403.
- No user measurements of Fresh Air were found (harmonic spectra, aliasing, latency).
- The evidence on exciter sibilance and fatigue comes from a 2009 expert article about hardware. No verified plug-in-specific forum post confirms it.

## Q3. What problems do users report with dynamic EQs and other resonance / spectral tools?

### Takeaway
Across Gullfoss, DSEQ, Smooth Operator, MSpectralDynamics, TEOTE and RX, the verified complaints fall into four groups:
- phase and transient side-effects of time-varying or linear-phase filters (DSEQ pre-ringing, Gullfoss's dynamic phase response);
- a coloured "sheen" from automatic rebalancers;
- usability: too many or too few controls, fixed thresholds;
- cut-only designs.

Classic dynamic-EQ problems (pumping, phase interaction between overlapping bands, crossover phase shift, phase issues when mixing processed and dry paths) appear in DSP-developer discussions, but only at snippet level in this research.

### Cited Findings
- [FORUM] DSEQ: "ds-eq uses filters that introduce pre-ringing artefacts". On vibraphone the notes seem to fade in, and the poster credits soothe2 with avoiding this (Eine Alte Oma, 14 Aug 2021). Classification: TECH-LIMIT (linear phase), ISOLATED. — [KVR: Soothe 2 vs Gullfoss vs DS-EQ p6](https://www.kvraudio.com/forum/viewtopic.php?t=563217&start=75)
- [FORUM] Gullfoss, four users:
  - Ploki (Nov 2021; Aug 2022): its phase response changes while it processes, which harms phase and transients; he prefers TEOTE's constant behaviour. Classification: technical claim, repeated by one user in 2 threads.
  - andymcbain (Nov 2021): "couldn't unhear" a glossy sheen colouring everything. Classification: SUBJECTIVE.
  - 4damind: of little use on an already balanced mix, and its reference curve is unclear.
  - DJErmac: rarely needed compared with EQ.
  - Sources: [KVR: Is Gullfoss any good?](https://www.kvraudio.com/forum/viewtopic.php?t=573676), [KVR t=585152 p2](https://www.kvraudio.com/forum/viewtopic.php?t=585152&start=15)
- [SNIPPET-ONLY] Gullfoss: a user heard something like phasing on some material, and it showed up only in level-matched blind tests. — [Logic Pro Help: gullfoss automatic EQ](https://www.logicprohelp.com/forums/topic/121870-gullfoss-automatic-eq/)
- [VENDOR-RESPONSE][SNIPPET-ONLY] A search summary attributes these claims to Soundtheory: Gullfoss is not linear phase, has no pre-ringing, and is designed to avoid audible artefacts even under fast modulation. The exact source page was not verified; candidates are [Sound On Sound: Gullfoss review](https://www.soundonsound.com/reviews/soundtheory-gullfoss) and [KVR Gullfoss thread p2](https://www.kvraudio.com/forum/viewtopic.php?t=499371&start=15).
- [FORUM] MSpectralDynamics is powerful but very annoying to use and CPU-heavy (Ploki, Aug 2022), and has a deep learning curve beneath its presets (MJACau, Nov 2023). Classification: REPEATED usability. — [KVR t=585152 p2](https://www.kvraudio.com/forum/viewtopic.php?t=585152&start=15), [KVR t=586693 p3](https://www.kvraudio.com/forum/viewtopic.php?t=586693&start=30)
- [FORUM] Smooth Operator has few controls and an inflexible fixed threshold (Sir Hannes, Jun 2024). bmanic calls bx_refinement bogus and suggests checking it in Plugin Doctor. — [KVR t=610648](https://www.kvraudio.com/forum/viewtopic.php?t=610648)
- [FORUM] Other tools in the shootout thread (Aug 2022 – Nov 2023):
  - TEOTE is so subtle it seems to change nothing overall (LeVzi).
  - RX spectral repair feathers across frequency but not across time (neverbefore).
  - DSEQ only cuts (sokoleski).
  - Source: [KVR t=585152 p2](https://www.kvraudio.com/forum/viewtopic.php?t=585152&start=15)
- [FORUM] A fixed-frequency dynamic EQ needs workarounds when the pitch moves, while spectral tools follow the harmonics automatically (Trancit, Jan 2023). — [KVR t=592171](https://www.kvraudio.com/forum/viewtopic.php?t=592171)
- [SNIPPET-ONLY] Dynamic-EQ DSP discussions:
  - Overlapping bands run in parallel give unpredictable gain between the bands; serial bands are predictable. Another poster saw a chaotically warping phase response in a parallel design. — [KVR: How does a dynamic eq work?](https://www.kvraudio.com/forum/viewtopic.php?t=443112)
  - Crossover-based multiband enhancers shift phase even on the dry signal. — [KVR: Wavesfactory Spectre thread p11](https://www.kvraudio.com/forum/viewtopic.php?t=500419&start=150)
  - Parallel processing with phase-shifting EQs gives unpredictable results; linear phase avoids this at the cost of latency. — [Logic Pro Help: EQ phase meter recommendation](https://www.logicprohelp.com/forums/topic/117818-eq-phase-meter-recommendation/)
  - A symmetric, smoothed detector envelope removed pumping. The source thread was not pinned down.

### Inferences
- **Side-effects matter more than reduction depth.** Users who compare these tools judge them on side-effects (phase, transients, colouration) more than on how much they remove. A credible benchmark must report side-effects at matched reduction, not just reduction depth.
- **Both filter-design failure modes appear.** Linear-phase pre-ringing (DSEQ) and dynamic phase changes (the Gullfoss claim) are both reported. Defaulting to minimum phase with controlled gain-change rates, and offering linear phase only as an option, avoids both known complaints.
- **Automatic targets must default to neutral.** Automatic rebalancers that impose a target curve are criticised for colouring everything. Any automatic air or tilt target in SPECTRAIR must leave already-balanced material essentially unchanged by default.

### Gaps
- Pumping and phase interaction between overlapping bands are well known in DSP circles, but no user complaint about them could be verified on a readable page.
- No verified recent (2025–2026) user reports were found for Gullfoss or Smooth Operator; most threads date from 2021–2024.

## Implications for ZYGOTE SPECTRAIR

### Takeaway
Ranking by weight of evidence:
1. Over-processing and loss of character.
2. Technical side-effects: artifacts, transient smearing, phase.
3. Latency and CPU.
4. Difficulty setting depth, and level dependence.
5. Exciter overuse, sibilance exaggeration and fatigue.
6. Aliasing (measurable; audibility disputed).
7. Dynamic-EQ phase and pumping (snippet-level evidence only).
8. Price and licensing (not DSP, but repeated).

Each item below pairs one architectural countermeasure with one primary objective test. Numeric thresholds are proposals to calibrate in `docs/validation/benchmark_strategy.md`, not established standards.

### Cited Findings
Summary table. IDs refer to the sections above, where every source is linked. Counts are verified distinct users or sources in the pages read.

| ID | Pain point | Verified evidence | Classification |
|---|---|---|---|
| RS-1 | Over-processing: dull, lifeless, sterile, flattened, wanted content removed | 7 users / 4 KVR threads + 1 review (soothe v1, 2, 3) | REPEATED; MISUSE + SUBJECTIVE + TECH |
| RS-2 | Artifacts: brittleness, added brightness, phase distortion, noise-like residue | 1 user + 2 vendor manuals | TECH-LIMIT (vendor-documented) |
| RS-3 | Transient smearing | 1 user / 3 threads + vendor | TECH-LIMIT |
| RS-4 | Sibilance: not a de-esser; lisp or noise risk | 1 review + vendor | TECH / RECORDING-DEP |
| RS-5 | Latency (≈48–52 ms regular, ≈72–78 ms linear phase at 44.1/48 kHz for soothe3) | vendor figures + 2 reviews | TECH-LIMIT |
| RS-6 | CPU | vendor | TECH-LIMIT |
| RS-7 | Depth hard to set, level dependence, removal hard to hear, listening bias | 3 users + 1 review + vendor | REPEATED; usability |
| RS-8 | Dynamic EQ preferred for speed and precision | 5 users | SUBJECTIVE, REPEATED |
| RS-9 | Cut-only | 2 users | design limit |
| RS-10 | Stereo image shift (unlinked processing) | vendor | TECH-LIMIT |
| RS-11 | Version compatibility | 1 review | ISOLATED |
| RS-12 | Price; "crutch" debate | 6 forum users + 2 reviews | commercial / SUBJECTIVE |
| EX-1 | Air easy to overdo; ear adaptation; thinning | 1 user review + 1 expert article | MISUSE + perceptual |
| EX-2 | Exciter exaggerates sibilance | 1 expert article | TECH + RECORDING-DEP |
| EX-3 | Aliasing / digital harshness | 4 users (split 2–2) + 1 article | TECH (audibility disputed) |
| EX-4 | Noise / hiss lifted | indirect only | unverified |
| EX-6 | iLok / licensing | 3 users | commercial |
| Q3 | Linear-phase pre-ringing, dynamic phase, colouring sheen, fixed thresholds | 1–2 users each | TECH / SUBJECTIVE |

### Inferences
Countermeasures and tests, one pair per repeated or technical pain point:

1. **RS-1 over-processing / loss of character**
   - Countermeasure: a bounded "reduction budget", made of four parts:
     - a maximum cut per band and overall;
     - depth expressed relative to a smoothed spectral envelope;
     - a harmonic-protection mask, so that partials of the detected f0 and stable tonal components are attenuated less than narrow inharmonic peaks;
     - built-in level compensation, so the wet signal is not quieter than the dry.
   - Test: use a corpus of vocals, acoustic guitar and mix-bus material with injected resonances of known frequency and gain. Match the reduction of the injected peaks to soothe3, then measure at loudness-matched levels (ITU-R BS.1770):
     - energy retained at the harmonic partials;
     - change in spectral centroid and in 4–16 kHz energy.
   - Pass: more partial energy retained and a smaller centroid drop than the reference at equal peak reduction. A blind, loudness-matched MUSHRA-style rating serves as the secondary check.

2. **RS-2 artifacts (phase distortion, added brightness, noise-like residue)**
   - Countermeasure: smooth the gain mask and filter it correctly:
     - smoothing in time (attack/release and a maximum gain slew per frame);
     - smoothing in frequency (a minimum bandwidth tied to the ERB scale);
     - a depth floor per bin, and no deep isolated single-bin notches;
     - STFT filtering whose window, hop and gain-mask length avoid circular time-aliasing.
   - Test: feed stationary signals (sines plus pink noise) and swept sines. After removing the intended linear gain, the residual must stay below a set level, and no band may gain energy above the input (this detects "added brightness").
   - Secondary checks: a "musical noise" index (temporal variance of the gain mask on stationary input), and at Depth 0 the output must null against the dry signal (bit-exact, or below −120 dBFS).

3. **RS-3 transient smearing**
   - Countermeasure: separate transients from steady-state content (spectral flux or harmonic–percussive separation) and relax the reduction during onsets. Use frequency-dependent time constants or multi-resolution analysis (short at HF, long at LF), with minimum phase as the default.
   - Test: on drums, castanets and glockenspiel/vibraphone, at matched steady-state reduction, measure pre-onset energy (pre-echo) in a short window before each onset, and the change in crest factor versus dry.
   - Pass: both stay below set levels and are no worse than the reference.

4. **RS-4 sibilance (lisp, noise-like sibilants, de-esser still needed)**
   - Countermeasure: a fricative detector (HF energy ratio, spectral flatness, zero-crossing rate) switches sibilant frames from deep narrow notches to broadband, floor-limited attenuation. A "lisp guard" keeps a minimum sibilant-to-vowel energy ratio.
   - Test: on a labelled vocal set, compare sibilant peak reduction with the residual sibilant-to-vowel ratio. The ratio must stay within a natural range measured on unprocessed reference vocals.
   - Secondary checks: spectral flatness of sibilant frames before and after (large shifts flag "noise-ification" or tonal residue), plus a blind lisp rating.

5. **RS-5 latency**
   - Countermeasure: two documented processing paths, each with constant latency reported exactly to the host:
     - a low-latency path: minimum phase, short or partitioned analysis, no lookahead;
     - a high-quality path with lookahead.
   - Test: run an impulse/null test against a parallel dry track at 44.1, 48, 96 and 192 kHz in each mode. Measured latency must equal reported latency to the sample. The low-latency mode must stay under a stated target (proposal: ≤1–3 ms), and its reduction quality is checked with test 1.

6. **RS-6 CPU**
   - Countermeasure: SIMD FFT; quality tiers with a separate render quality; a bypass that really stops processing, with a click-free crossfade; silence detection; denormal protection.
   - Test: in a headless benchmark at 48 kHz with 64–512-sample buffers, measure CPU per instance and worst-case block time against the real-time budget. Run an N-instance stress test without dropouts. CPU while bypassed should be close to zero.

7. **RS-7 depth hard to set, level dependence, removal hard to hear, listening bias**
   - Countermeasure: level-independent detection (relative to program loudness and the local spectral envelope), optional automatic depth calibration from a short learning pass, delta and per-band listening, and a built-in loudness-matched A/B compare.
   - Test (level invariance): process the same material at −30, −18 and −6 dBFS, renormalise, and compare the gain masks; the difference must stay below a set number of dB.
   - Secondary checks:
     - one preset applied to 10 sources should give similar reduction distributions;
     - in matched-compare mode, the loudness difference between bypass and active stays below a set value (proposal: 0.5 LU);
     - delta plus wet must null to dry.

8. **RS-9 cut-only, together with EX-1 overdone air**
   - Countermeasure: coordinate enhancement with suppression:
     - air is added only where HF content falls below an adaptive target tilt;
     - air is never added at bins currently flagged as resonant;
     - enhancement limits itself when the input is already bright.
   - Test: on already-bright material at loudness-matched levels, the increase in sharpness (DIN 45692, acum) and HF energy must stay below a set limit, while on dull material the HF deficit shrinks.
   - Secondary check: on resonance-injected material, the gain at flagged resonance bins never exceeds the suppression gain.

9. **EX-2 exciter-exaggerated sibilance**
   - Countermeasure: sibilance-gated harmonic generation. Fricative frames are excluded from the exciter or attenuated before it, harmonics come mainly from voiced/tonal content, and the internal order is de-ess, then enhance.
   - Test: on labelled vocals, the sibilant-to-vowel HF energy ratio after enhancement must not rise above dry by more than a set number of dB, while energy in the vowel "air" band rises as intended.

10. **EX-3 aliasing / digital harshness**
    - Countermeasure: an oversampled nonlinear stage with minimum-phase polyphase filters, or anti-derivative anti-aliasing / band-limited harmonic synthesis. Avoid stacking long linear-phase oversampling filters.
    - Test: a logarithmic sine sweep from 20 Hz to 20 kHz at several drive levels; inharmonic (aliased) components must stay below a set dBFS level.
    - Secondary check: CCIF twin-tone (19 + 20 kHz) intermodulation, measured with and without oversampling.

11. **EX-4 noise / hiss lift**
    - Countermeasure: a per-band noise-floor estimate (minimum statistics). There is no enhancement where the band's SNR is below a threshold, and harmonic generation is driven by the signal, not the noise.
    - Test: on vocal plus a known hiss floor (for example −60 dBFS), the noise floor in pauses must rise by less than a set number of dB after processing.

12. **RS-10 stereo image**
    - Countermeasure: linked detection by default, with M/S/L/R focus. When unlinked, cap the gain difference between channels.
    - Test: with panned test sources and stereo mixes, the changes in inter-channel level difference and inter-channel correlation must stay below set limits.
    - Secondary check: compare the mono sums of dry and processed signals.

13. **Q3 phase interactions, pre-ringing and pumping (the dynamic-EQ class)**
    - Countermeasure:
      - a single combined gain mask applied once, with no parallel band sums;
      - minimum phase by default, and linear phase as an option with a bounded kernel length;
      - a latency-aligned dry path for the Mix control;
      - a smoothed, symmetric detector with hysteresis.
    - Test: at Mix 50% with zero reduction, the magnitude response must be flat (no comb filtering).
    - Secondary checks: click/impulse pre-echo in each phase mode, and a pumping index (with a steady tone plus a periodic kick, modulation of the tone's band at the kick rate must stay below a set dB).

14. **RS-8 workflow preference (dynamic EQ felt faster or more precise)**
    - Countermeasure: a hybrid workflow. User-placed bands with dynamic-EQ semantics run spectral detection inside each band, with one-click "pin detected resonance" and optional pitch following.
    - Test: on a fixed set of problem files, compare the time and the number of parameter changes needed to reach a target reduction against a dynamic EQ and soothe3. Also measure the pitch-following error, in cents, on a gliding injected resonance.

15. **RS-11 session compatibility**
    - Countermeasure: stable parameter IDs and versioned state with migration.
    - Test: load states saved by every previous release automatically in CI, plus a round-trip state test.

16. **RS-12 / EX-6 price and licensing (not DSP)**
    - Positioning: no dependency on iLok or online activation, which users repeatedly criticise in Fresh Air and Clariphonic. There is no DSP test; this is product policy.

### Gaps
- The thresholds above are proposals. They need calibrating with pilot listening tests and reference measurements of soothe3 and Fresh Air, where licences allow.
- The counts would probably change once Reddit and Gearspace can be read, since the most active discussions are there. One option is reading them through the user's own browser, if the user chooses to.
- The sample contains no user-side objective data, so SPECTRAIR's benchmark will have to generate its own measurements of competitor behaviour.

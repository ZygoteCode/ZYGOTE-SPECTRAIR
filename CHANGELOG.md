# Changelog

All notable changes to ZYGOTE SPECTRAIR are documented here. Versions follow
[Semantic Versioning](https://semver.org/); while the major version is 0 the software is in initial
development and parameters or presets may still change.

## [0.6.1] — 2026-12-31

One fault of v0.6.0, found a few hours after its release by measuring what Restore does just *below* the end of a recording; the exam of v0.6.0 had
only looked above it. If you use Restore, update. Everything else is as in v0.6.0.

### Fixed
- **Restore could bury what was left of a voice** (Algorithm v0.6, recordings that end between 3.3 and 7 kHz). Above the singer's formant many voices
  fall as steeply as a filter does. v0.6.0 took that fall for the end of the recording, started up to 750 Hz too low and put new sound on top of the
  faint highs that were still there: 9 to 29 dB too loud between 3.3 and 3.9 kHz in 9 of 80 sung recordings cut at 4 kHz. Two changes:
  - below 7 kHz it starts where the recording really stops (one step lower at most, which is all that a telephone needs);
  - on average over seconds, the new sound may exceed what the recording has right below its end by 8 dB at most, as all but about one in a hundred
    full recordings do. The correction is slow and only lowers, so consonants keep their lead over vowels.

  Of 250 recordings cut at 4 kHz none is now more than 6 dB too loud just below the cut. On the 81 that were never used for tuning: none at 4 and none at 8 kHz, against 2
  and 7 with v0.5.
- A recording with strong bass that ends at 4 kHz is found again, as in v0.5.

### Measured
- A new measurement, the long-term balance above the cut ([VALIDATION_v0.6.md](Research/Reports/VALIDATION_v0.6.md), section 3), for the 81 recordings: mean size of the error 6.8 → 4.9 dB
  at 4 kHz and 5.9 → 4.2 dB at 8 kHz, v0.5 → v0.6.1. It also shows a weakness: songs come out about 3 dB darker than the full recording on average
  (v0.5: about right, but with larger errors both ways).
- The other results of Restore at 4 kHz, repeated: singing 12.1 → 9.7 dB on voiced sounds (v0.6.0: 10.0), telephones 11.5 → 9.1 (9.5). At 8 and 12 kHz the
  figures do not change.

### Compatibility
- Sessions on Algorithm v0.5 and v0.4 are untouched (33 cases each, identical samples). Algorithm v0.6 now means the engine of this version: Restore
  can sound different from v0.6.0, mostly on recordings that end below 7 kHz; with Restore off nothing changes.

## [0.6.0] — 2026-12-31

Restore and LEARN are new. Everything else sounds exactly as in v0.5.0: with Restore off, Algorithm v0.6 is the v0.5 engine, and
sessions of v0.5 and older open on the engine they were made with, sample for sample. No neural network in either: averages and
least squares, computed from recordings with free licences. The results below come from 81 recordings of people, guitars and songs that
were not used to compute a constant or to take a decision:
[VALIDATION_v0.6.md](Research/Reports/VALIDATION_v0.6.md).

### Added
- **Restore, rebuilt (Algorithm v0.6): the lost highs are made of breath and harmonics.** Up to v0.5 one harmonic generator filled the missing band
  at one level that followed the slope of the recording: too loud on vowels, too soft on consonants, and pulsing with the pitch more than a voice does. Now every
  third of an octave above the cutoff gets two sources, always together: *breath*, the octave below the cutoff times one stream of noise
  shared by all channels (it pulses with the voice and keeps the stereo image), and *harmonics*, fewer the higher they are and the
  noisier the moment. How strong each band should be is judged every 1.3 ms from seven levels below the cutoff; on steady programme the
  slope of the recording still counts. Recordings cut off at 8 kHz, restored and compared with the full ones, error of the level above
  the cut on voiced sounds: read speech 7.7 → 4.4 dB, singing 9.7 → 5.2, guitar 6.1 → 3.8, songs 5.8 → 4.3; on consonants, breaths and attacks 6.9 → 5.0,
  6.1 → 3.7, 4.5 → 2.8, 5.2 → 4.2. Cut off at 4 kHz: 12.4 → 8.8, 12.1 → 10.0, 8.8 → 7.2, 8.7 → 8.0 and 12.1 → 9.8, 13.0 → 8.8,
  8.6 → 6.7, 7.9 → 8.1 (the one that is not better).
- **Restore starts where the recording really ends.** Auto looks for the end of the band from 3.25 kHz (it was 4) and goes down to where the level has left
  the band below: files made at 16 kHz kept a hole of almost 1 kHz under the new highs. A deeper drop is asked for down there, so that a dark voice
  is not taken for a cut one. Error above the end, voiced sounds: MP3 at 32 kbit/s 6.1 → 4.4 dB, telephone 11.5 → 9.5, 16 kHz files 3.9 → 3.4.
- **LEARN, rebuilt: it tells what a microphone, a room or an EQ adds from what belongs to the source, and says how sure it is.** Frames of similar
  shape are one sound and every sound has one vote, however long it lasts; voiced sounds and breaths or consonants are witnesses
  heard apart; the doubt comes from what untouched recordings show on their own, and a steady bump of the singer's own is one of the three
  explanations it weighs. When there is nothing to correct, it says so.
- **LEARN sets bands.** On a bump it is sure enough of it puts one of the bands you do not use, more sensitive and up to twice as deep; where the
  engine would dig into the source it can put a shield (a band that takes the cut back). A band right on an added +10 dB resonance removes 4.2 dB of it,
  the default settings 0.7, and nothing else is cut deeper. Your own bands are never touched; one undo step takes everything back.
  Learned on one recording and judged on another of the same source through the same coloured chain (32 cases, v0.5 → v0.6): LIGHT takes away 8 → 8 % of the
  coloration and changes the clean recording by 0.21 → 0.08 dB, NATURAL 9 → 14 % and 0.28 → 0.17 dB, FIRM 11 → 21 % and 0.37 → 0.34 dB; the default settings
  9 % and 0.21 dB. Not better: FIRM on singing (13 → 9 %) and its worst band (−1.5 → −2.3 dB).
- **A page for LEARN**: the different sounds heard so far, what sticks out with frequency, height and certainty (also drawn in the display), what
  would make it surer (another note, a breath), and under each strength what it takes away, what it costs elsewhere and how many
  bands it uses.
- **Three presets**: Telephone Voice Rebuild, Voice Message Rebuild, Low Bitrate Music Top End (274 in all).

### Changed
- **LEARN listens for 8 to 20 seconds**, until it has heard ten different sounds, instead of a fixed eight seconds.
- **LEARN's other knobs**: De-Ess only where the *s* is louder than in three of four untreated studio voices, by as much as it exceeds
  that; Mid and High Air for dark programme, but not when its highs are mostly hiss, nor above a recording that ends early; Restore (80 %) where
  the recording ends below 17 kHz.
- **LEARN's search is shorter**: about 100 runs of the engine over the captured passage instead of 178.
- Restore in the presets: 100 % is now "as strong as a full recording", so Lossy File Top End uses 90 % and Old Transfer Top End 75 %.

### Compatibility
- Sessions of v0.5 open with Algorithm v0.5, older ones with v0.4: identical samples (33 cases each: mono and stereo, every quality mode,
  44.1/48/96 kHz, Restore included). Switch them to v0.6 when you like (OUTPUT & MONITOR). Presets do not store the
  Algorithm.
- No new parameters; same latency in every mode. The CPU of the new Restore was not measured; without Restore the engine is the same.

### Known limits
- Restore guesses: 3 to 5 dB of error on average above 8 kHz, 7 to 10 dB above 4 kHz, and less clear harmonics on sung notes between 6 and 12 kHz than the
  real ones. AAC and Opus files fill their own highs: there is nothing to find there.
- LEARN misses about a third of strong resonances (+10 dB) on voices and songs and most of the weak ones, and four out of five on
  guitars; LIGHT, which corrects only what is likely, acts on a quarter at most. No listening tests yet.

## [0.5.0] — 2026-12-22

The weak points the comparison of v0.4 measured, worked on one by one: singing, the strongest reduction, de-essing next to
vowels, the range of the air, and sonible smart:EQ 4, now measured too. Not all of them are solved: see Known limitations.
A new **Algorithm** setting keeps every session of v0.4 and older on exactly the engine it was made with (sample for
sample); new instances run v0.5. Numbers:
[VALIDATION_v0.5.md](Research/Reports/VALIDATION_v0.5.md), [COMPETITORS_v0.5.md](Research/Reports/COMPETITORS_v0.5.md),
[PERF_v0.5.md](Research/Reports/PERF_v0.5.md).

### Added
- **Algorithm** (OUTPUT & MONITOR): v0.5 or v0.4. Sessions saved with v0.4 or older open on v0.4 and sound exactly as they
  did (30 cases, mono and stereo, every quality mode, 44.1/48/96 kHz: identical samples); a preset never switches it.
- **Voices: noise-confirmed resonances.** A resonance of the microphone, the room or an equaliser filters every sound that
  passes through it, breaths and consonants included; a formant of the voice - the singer's formant above all - only
  shapes the voiced sound. The engine now keeps the average shape of the noise-like frames (bumps against 1-3 ERB around)
  and, on voices, lets the confirmation of a fixed resonance count only where the noise shows it too, and withdraws the
  cut where the noise is well known and shows nothing. Where too little noise was heard, it works as before.
  Twenty-two recordings of people no constant was tuned on, default settings, v0.4 → v0.5: the worst band of the clean
  voice moves less on held notes (−2.65 → −2.42 dB; between 200 and 3000 Hz −2.07 → −1.65), with vibrato (−1.45 → −1.38)
  and on spoken voices (−0.97 → −0.86), the same on read speech (−0.70); the catch of an added resonance grows on held
  notes (−0.57 → −0.66 dB) and stays within 0.02 dB elsewhere.
- **Deep Range** (RESONANCE, off by default): above 50 % Depth goes on - what passes the threshold loses its whole excess,
  not only the part above the threshold. Up to 50 %, and with it off, nothing changes. Same voices, Depth 100 %: the catch
  goes from −1.14 to −1.69 dB (read speech −2.47, spoken −2.21), with the clean voice moved by 2.69 dB in its worst band.
  On held sung notes it costs a lot (−1.14 dB of catch for 4.44 dB of change): leave it off there.
- **Mid Air Focus** (AIR & RESTORE, 3-10 kHz): where Mid Air lifts. 7 kHz, the default, is air that leaves 2-5 kHz alone;
  5 kHz is presence, what Mid Air did until v0.4.

### Changed (Algorithm v0.5)
- **De-Ess: more on the sibilants, less around them.** A frame counts as sibilant by the share of 4-11 kHz in its power (a
  vowel with some breath in it no longer gets part of the cut), the cut releases in 6 ms instead of 15, and above 50 % the
  control reaches 1.5 times as fast. Ten voices no constant was tuned on, voiced frames and sibilants told apart by
  laryngograph or periodicity: for the same 2.46 dB off the sibilants the 5-11 kHz energy of voiced frames drops by
  1.21 dB instead of 1.47 (voiced sibilants such as /z/ are among them; the average voiced frame does not move) and the
  worst band below 4 kHz by 0.01 dB instead of 0.08; at 100 % the sibilants drop by 3.96 dB instead of 3.30.
- **More air, none on the presence band.** Mid Air is a bell at 7 kHz (Mid Air Focus moves it), steep below (0.35 octave)
  and wide above (0.9), High Air rises from 7 to 11 kHz: the lift lands where the air of a voice is (8-16 kHz). The
  brightness guard of the lift keeps 40 % (v0.4: 20 %) and no longer multiplies with the level guard; on sibilant frames
  the air drops at once; on noise-like bins the guards of v0.4 stay. The 22 voices, Mid + High Air at 100 %: +3.28 dB at
  8-16 kHz (v0.4: +1.46) and −0.01 dB at 2-5 kHz (+0.83); with Ceiling at 12 dB up to +6.36 dB. Per dB of lift the noise
  floor rises by 0.57 dB (0.80). The harmonic generator keeps its v0.4 level.

### Fixed
- **Removing an instance could freeze the host on an overloaded machine** (since v0.3.0). Every instance kept a JUCE thread
  pool; when the instance went, a pool thread that had not ended within 500 ms was killed, and one killed at the wrong
  moment left the loader lock of Windows taken: every thread that started or ended in the host afterwards waited for ever.
  Rare - it takes a machine starved of CPU - and found by the test suite on one. The work for LEARN, songs and references
  now has a thread only while it runs, and that thread is always waited for, never killed. Twenty copies of a test that
  creates and removes instances, on one core: 18 of 283 runs froze before, none of 967 now.

### Compatibility
- Sessions of v0.4 and older open with Algorithm v0.4 and Deep Range off: identical samples. Switch them to v0.5 when you
  like (OUTPUT & MONITOR).
- Presets do not store the Algorithm. In a new instance the 23 factory presets that bring a source forward set Mid Air Focus
  to 5 kHz and keep the 4-6.3 kHz lift they had; the others with air lift more at 8-16 kHz (median of all 84 presets with
  air +0.1 dB, up to +2.4 dB; Max Enhancement, made to be extreme, +6.7 dB). Loudness moves by at most 0.2 LU (Max
  Enhancement 0.8). Presets you saved with v0.4 or older load with Mid Air Focus at 5 kHz.
- Three new parameters, Algorithm, Deep Range and Mid Air Focus (104 in all). Same latency in every mode; CPU
  1.00 to 1.07 times v0.4.0 in the typical case ([PERF_v0.5.md](Research/Reports/PERF_v0.5.md)).

### Measured against other products
Same host, files and products as for v0.4, plus sonible smart:EQ 4: the bench host now plays in real time on its own thread
while a product learns. Versions, method, tables and limits in
[COMPETITORS_v0.5.md](Research/Reports/COMPETITORS_v0.5.md).
- **Two corrections to the method.** The v0.4 comparison told vowels from sibilants by the share of 4-11 kHz in a frame. The
  v0.5 detector decides on the same quantity, so that rule would flatter it: de-essing and air are now judged with the
  laryngograph recordings of PTDB-TUG and with periodicity below 1.2 kHz. And FabFilter Pro-DS had been measured only in
  Wide Band, its default, which turns the whole signal down; Split Band is there too now.
- Resonances on 22 voices, same catch (−0.73 dB), equal loudness: the worst band of the clean voice moves by −1.08 dB,
  against −1.28 (Ozone 12 Stabilizer), −1.58 (Pro-Q 4 with spectral tilt), −1.82 (soothe2) and −3.18 (Neutron 5 Sculptor).
  At the catch of smart:EQ 4 (−1.27 dB) ZYGOTE SPECTRAIR with Deep Range moves it as much as smart:EQ 4 does (−2.04 and
  −2.10 dB; on held notes much more).
- **Held sung notes remain behind**: −2.00 dB, against −0.88 (Stabilizer) and −1.14 (soothe2) at the same catch. After LEARN
  SONG, with a profile from other songs of the same singer, −1.47 dB: closer, not there.
- De-essing, same reduction of the sibilants: **no difference from Pro-DS on voiced frames**; below 4 kHz −0.01 dB against
  −0.20 (Wide Band) and −0.16 (Split Band). Pro-DS reaches further (−6.48 against −3.96 dB).
- Air, per dB of lift: the 2-5 kHz band stays where it was, the noise floor rises by 0.58 dB against 1.12 to 1.66 for
  Clarity, Fresh Air and Neutron Exciter; Clarity holds the sibilants back more, and at +1.64 dB Ozone 12 Exciter raises the
  noise less (+0.76 against +0.95 dB).

### Known limitations
- Singing with held notes is still the weak spot, and the strongest reduction with Deep Range (−1.69 dB on the 22 voices) is
  still smaller than that of Stabilizer (−2.09) and Pro-Q 4 (−2.05, −2.67 with spectral tilt).
- Pro-DS reduces sibilants further; Clarity, Neutron Exciter and Fresh Air lift further.
- No listening tests: every number above is a measurement made by the developer.

## [0.4.0] — 2026-12-22

A round measured against other products. The same 22 held-out voices, drum loops and synthetic signals went through one
offline VST3 host, at equal loudness and with each product swept over its own amount, next to oeksound soothe2 and
spiff, iZotope Ozone 12 (Stabilizer, Clarity, Exciter) and Neutron 5 (Sculptor, Exciter), FabFilter Pro-Q 4 and Pro-DS
and Slate Digital Fresh Air; sonible smart:EQ 4 could not be measured, its learning does not start in an offline host
(versions, method and limits in [COMPETITORS_v0.4.md](Research/Reports/COMPETITORS_v0.4.md)).
What came out of it: surround up to 9.1.6, instances that make room for each other, Low Latency with filters, a learned
voice detector, Tonal Focus, Surgical Bass, a De-Ess that leaves vowels alone, a lighter Zero Latency and an exciter
without fold-back. Sessions of v0.3 open with the new options off (see Compatibility). Numbers:
[VALIDATION_v0.4.md](Research/Reports/VALIDATION_v0.4.md), [PERF_v0.4.md](Research/Reports/PERF_v0.4.md).

### Added
- **Surround and Atmos beds**: any discrete layout up to 16 channels (5.1, 7.1, 7.1.4, 9.1.6 and smaller; not Ambisonics).
  **Surround Link** (All / Pairs / Each, default Pairs): the channels of a group share one analysis and one cut, so a
  mirrored pair keeps its image. The LFE is never processed (it gets the latency and the output stage only). Loudness
  meters and Gain Match use the BS.1770 channel weights. The CPU grows with the groups: in Balanced 5.1 takes about 2.7
  times and 9.1.6 about 7.4 times the stereo load.
- **Instances that talk** (new page LINK & SURROUND): **Link Group** (Off, A–H), **Role** (Lead, Support, Background) and
  **Make Room**. Instances of one group share the spectrum of their input through a lock-free board inside the host
  process; each one makes room where the instances that rank above it play, and only where their spectrum matters (within
  20–40 dB of its peak), with the Unmask rule of v0.2. Frames follow the host timeline (20 ms, read 80 ms back), so offline
  bounces repeat whatever order the host processes the tracks in. The display draws the shape an instance makes room for.
  Instances must run in the same process: hosts that sandbox each plug-in keep them apart.
- **Tonal Focus** (INTELLIGENCE, 0 % by default): cuts reach only the sustained part of each bin; attacks, consonants and
  noise keep their level. Two medians of the power spectrum (seven frames along time, 17 bins along frequency, Fitzgerald
  2010) give the tonal share of each bin, which weighs its cut. Drum loop with a ring at 1.2 kHz, at 100 %: the attacks move
  by −0.01 dB instead of −0.27 while the ring still drops by 1.76 dB (1.92 at 0 %). Voice: consonants −0.14 instead of
  −0.48 dB, for 20 % less catch. A new note is cut after about 40 ms.
- **Learned voice** (INTELLIGENCE; on in new instances, off in sessions of v0.3): a small network (15 → 24 → 12 → 1 per
  half-ERB band) trained on eight singers and twelve readers, with resonances added on purpose, says how likely each band
  holds an added resonance; on voices it weighs the cuts of the rules (it never sets a target or a cut of its own). Telling
  an added resonance from a clean band on people it never saw: ROC area 0.71 against 0.51–0.55 for the rules' own
  measures. On the held-out singers and readers (Hybrid, defaults) the clean voices change less in three groups of four
  (vibrato −1.69 → −1.45 dB, straight −2.72 → −2.65, spoken −1.02 → −0.97, read equal) and the catch at added resonances
  grows in all four; non-voice material does not change. Trained only on voice datasets, never on the output of another
  product.
- **Surgical Bass** (RESONANCE, off by default): below 250 Hz the cuts come from narrow filters that follow the long
  low-band analysis (a bin of 5.9 Hz at 48 kHz instead of 23.4), the main path taking over up to 400 Hz. On melodic lines
  it catches more at body resonances (a guitar line at 165 Hz −1.91 → −2.98 dB, a bass line −0.80 → −1.43, strings at
  280 Hz −2.03 → −2.79) but it also cuts deeper where a recurring note is taken for a resonance (worst false cut on clean
  lines −1.41 → −2.01 dB): hence an option.
- **Comparison tools**: `spectrair_bench_host` (an offline VST3 host that plays any plug-in over the same files at equal
  settings, with saved states and sidechain), `Research/Experiments/v04_competitors.py` (resonance, air, de-ess and
  drum-ring tests) and `v04_listening.py`, a blind listening page (MUSHRA, ITU-R BS.1534-3, with hidden reference and
  anchors) built locally from the datasets.

### Changed
- **Low Latency cuts with filters.** The 256-point STFT saw the highs only in steps of 187 Hz. Low Latency now runs the
  path of Zero Latency (the 2048-point analysis drives a bank of state-variable bells, known cuts wait between notes)
  with the audio delayed by its old latency, so the analysis is 6 ms ahead of what it cuts. Same reported latency
  (292 samples at 48 kHz). Held-out voices, v0.3.0 → v0.4: net catch at added resonances spoken −0.52 → −1.09 dB, read
  −0.64 → −1.27, sung straight −0.22 → −0.55, vibrato −0.26 → −0.49; the clean voices change about as in Balanced.
  CPU: the same in the typical case; in the worst case it now costs as much as Zero Latency (+38 %).
- **Zero Latency is lighter**: the short analysis and its bridge run only for about 30 ms after a new sound (a rise of
  3 dB in one of six bands from 300 Hz to 16 kHz). Reaction within a few ms of v0.3, cuts within 0.01 dB; CPU 7.0–7.3 %
  against 7.7 % of one core for v0.3.0 on the same machine and load (typical case).
- **De-Ess has its own path**: at once on a sibilant frame and gone 15 ms later, only on frames that are clearly sibilant.
  Same setting, same reduction: at 50 % the sibilants drop by 2.64 dB (v0.3.0: 2.66) and the vowels by 0.33 dB (0.48);
  at 100 % 4.75 dB on sibilants (4.25) and 0.51 on vowels (0.74).
- **Harmonics without fold-back**: a 4th-order low-pass at 10 kHz on what drives the harmonic generator. At 44.1 kHz with
  Excitation at 100 % the alias of a 14.1 kHz tone drops from −3 to −66 dB (ANMR), at 11.2 kHz from −27 to −51 dB; the
  2nd and 3rd harmonics of 3.5–9 kHz tones are unchanged within 0.2 dB.

### Compatibility
- Sessions of v0.3 load with Learned voice off, Tonal Focus 0 % and Surgical Bass off. Eco, Balanced, High Quality and
  Ultra are then bit-identical to v0.3.0 unless De-Ess or Harmonics are in use (30 cases, mono and stereo, 44.1/48/96 kHz:
  `v04_identity.py`). Low Latency keeps its latency but cuts differently; Zero Latency differs by at most 0.0015 in
  sample value in those cases.
- Seven new parameters (101 in all). Surround Link, Link Group, Role and Make Room belong to the session and are not
  stored in presets.

### Measured against other products
Equal loudness, values interpolated where each product reaches the same reduction as ZYGOTE SPECTRAIR; full tables and
limits in [COMPETITORS_v0.4.md](Research/Reports/COMPETITORS_v0.4.md). Not a listening test.
- 22 held-out voices with an added +10 dB resonance, same catch (−0.71 dB): worst band of the clean voice −1.15 dB for
  ZYGOTE SPECTRAIR, −1.24 / −1.31 for Ozone 12 Stabilizer (mode 1 / 0), −1.54 / −1.75 for Pro-Q 4 (with / without
  spectral tilt), −1.74 for soothe2, −3.05 for Neutron 5 Sculptor; between 200 and 3000 Hz −0.76 against −0.94 to −3.05.
- On speech the margin is widest (spoken −0.72 against −1.85 to −3.19 dB). On held sung notes it is the other way round:
  −2.11 dB against −0.75 for Stabilizer and −0.89 for soothe2.
- De-essing at the same reduction of the sibilants: Pro-DS moves the vowels less (−0.17 against −0.33 dB), ZYGOTE
  SPECTRAIR the region below 4 kHz (−0.06 against −0.19 dB).
- Drum rings: the only product measured that removes 2 dB of an added ring; with Tonal Focus at 100 % the attacks move
  by −0.03 dB (soothe2, at the 1 dB it reaches: −0.49 dB).
- Air: far less lift than Clarity or Fresh Air; per dB of lift less noise and more 2–5 kHz than Clarity, Fresh Air and
  Neutron 5 Exciter; at the same lift Ozone 12 Exciter raises noise, sibilants and that band less.

### Known limitations
- Singing with held notes: the clean voice changes more than with Ozone 12 Stabilizer or soothe2 at the same catch, and
  the strongest reduction on voices (about 1.1 dB of an added +10 dB resonance at Depth 100 %) is smaller than theirs.
- Air lifts little on bright sources and raises 2–5 kHz more per dB of lift than other air processors.
- Instances talk only within one host process; Ambisonics layouts are not supported.
- No listening tests yet; sonible smart:EQ 4 could not be measured offline; soothe2 and spiff were measured in older
  versions (1.1.2 and 1.3.0).

## [0.3.0] — 2026-12-21

Four things that make the plug-in act sooner and more consistently: a profile of the whole song, a faster Zero Latency,
a LEARN that tries settings on your audio, and a match with a reference recording. Sessions of v0.2 open and sound the
same (Zero Latency cuts earlier). Numbers: [VALIDATION_v0.3.md](Research/Reports/VALIDATION_v0.3.md).

### Added
- **Song profile** (page SONG & REFERENCE): LEARN SONG while the song plays once, or learn it from its file (WAV, AIFF,
  FLAC, OGG, MP3; also dropped on the left half of the window). Its fixed resonances, background, HF level, share of
  voice and tonal balance are averaged over the whole song and saved in the session; **Use** switches it on.
  - The first notes are cut too: in the first 100 ms after playback starts 124 % (gliding tone), 166 % (pink noise) and
    82 % (synthetic voice) of the settled cut, against 1–11 % before. Resonances that show only on some notes
    (a plucked line at 900 Hz, a bass line at 220 Hz) still build up their cut over up to a second.
  - Wherever playback starts, the cuts differ by 0.9–2.2 dB in the first 100 ms (before: 2.0–3.6 dB), and every playback
    starts from the same state: two bounces are bit-identical.
  - On voices it tells what stays from the formant of a held note. Twelve singers, profile from other songs of
    theirs, resonance added: net cut on straight tones −0.56 → −0.77 dB with less change of the untouched voice
    (−2.06 → −1.67 dB), vibrato −0.44 → −0.67, speech −0.72 → −0.79.
- **Reference match**: LOAD REFERENCE (or drop a file on the right half of the window), **Match Amount** and **Match
  Range**. Song and reference are measured with the same gated long-term spectrum, one correction curve is computed once
  and held, and 29 fixed bells apply it to the output at unchanged loudness. It never follows the notes. Differences above
  12 dB are left alone and reported; nothing is boosted where the song barely stands above its pauses or on its
  fixed resonances. Drawn as a dashed line in the display. Voice against the same song with a known EQ: distance from
  its balance 1.8 → 0.5–0.9 dB at 100 %.
- **LEARN tries dozens of settings**: eight seconds are captured (pauses left out), then every candidate runs through the
  real engine in the background, with and without four added probe resonances. Up to three proposals: **LIGHT**,
  **NATURAL**, **FIRM** (only when it removes clearly more), each with what it removes and what it touches elsewhere;
  their values are in the tooltips; one click applies one as one undo step. De-Ess and air still come from the rules of
  v0.2. On read speech, learned on one recording and judged on another, the light proposal removes twice as much of an
  added resonance.
- **Zero Latency reacts sooner**: what past notes have shown about a place stays in the filters between notes, and a
  short second analysis (1024 samples) reports strong new resonances until the long one has caught up. A note after a
  pause: −1.78 instead of −0.17 dB at a 3 kHz resonance in its first 10 ms; a partial that rises by 20 dB is cut by more
  than 4 dB after 20 ms (before: nothing until 25 ms). With a song profile the filters are in place before the first
  sample. On voices never used for tuning it misses 5.1–8.1 % of Balanced's cut (before 7.5–12.3 %).
- Three parameters: Use Song Profile, Match Amount, Match Range (94 in all); like quality and limiter they are not part of
  presets and A/B.
- Offline renderer: `--song`, `--song-dump`, `--song-load`, `--reference`, `--match`, `--match-dump`, `--learn`.
- Research: notes on reference matching and on fast detection and settings search; experiments
  `v03_song_profile.py`, `v03_zero_latency.py`, `v03_reference.py`, `v03_learn.py` and the report `v03_validation.py`.

### Changed
- Zero Latency analyses in steps of 256 samples (the long analysis still every 512) and needs 5.1 % of a core instead of
  3.6 % in the typical case. On voices its net cut grows by 4–40 % and its change of an untouched recording by up to 0.21 dB
  in the worst band.
- LEARN offers proposals instead of one suggestion; Depth and Sensitivity now come from the search.

### Fixed
- The A/B settings were lost when the plug-in window was closed, although the v0.2 notes said they were kept: the
  window used a copy of them.
- After digital silence the noise floor estimate fell to −200 dB, and for minutes hiss passed for programme and was
  given air.

### Corrected claims
- v0.2 "A/B settings survive closing the window": they did not (fixed above).

## [0.2.0] — 2026-12-21

Bass, wide resonances, rings and body resonances; tracked formants; a masking model; bands in the display;
Zero Latency; restoration; 271 presets; about half the CPU.

> **Sound change:** in Hybrid Intelligence and on instruments the same settings now cut about twice as much:
> lower Depth in sessions saved with v0.1 to get the old amount. In Vocal Integrity the amount is about the same.

### Added
- **Low-band analysis** (8192 points at 48 kHz, no added latency): resonances between the partials of bass
  notes, in every quality mode. A +9 dB boom at 220 Hz on a 55 Hz bass: −3.6 dB (v0.1: −0.05 dB).
- **Long-term detection** of fixed resonances: wide ones (Detail below 50 %) and, with Selectivity above 50 %,
  drum rings that return with every hit and a **note profile** that compares the notes of a melody to find
  body, cabinet and room resonances.
- **Audible Only:** a masking model leaves alone the resonances that the rest of the signal covers.
- **Formant tracking** (LPC on its own 43 ms frame) and a detector regime of its own for voices in Vocal
  Integrity, and in Hybrid as far as a voice is recognised (shown in the display). On speech a resonance is cut
  more and the clean voice changes less than in v0.1; on singing the two versions are on a par.
- **Bands:** six bands with sensitivity, depth, focus, attack and release, edited in the display, with
  band listen. **Max Cut Tilt.**
- **Zero Latency** quality mode: 0 samples; twelve state-variable bells follow the reduction curve, a bell
  and a shelf the air.
- **Timbre** (odd to even harmonics) and **Restore** (new content above the cutoff of band-limited
  recordings, found automatically or set by hand).
- **M/S Depth, M/S Air** (for example air on the sides only) and an **adaptive stereo link** that follows
  the coherence of the channels.
- **Gain match at equal loudness** (BS.1770), **LUFS** meters (momentary, short-term, integrated), soft
  clip or **true-peak limiter** (+88 samples at 48 kHz).
- **Learn:** proposes Depth, Sensitivity, De-Ess and air from eight seconds of programme, by fixed rules.
- **Display:** resonance markers with frequency and note, history of the reduction, zoom, draggable limits
  and nodes, full keyboard control, colour-blind safe palette.
- **Preset browser** with search, categories, tags, audition and compare; A/B slots that survive closing
  the window; **morphing** between A and B.
- **16 new presets** (271 in all) and tags on every preset.
- **Research:** a report on the v0.2 techniques, musical-noise indicators, perceptual distortion metrics
  (ANMR, Rnonlin), a ten-second regression suite, a harm-and-catch measurement on real speech and singing with
  held-out people, and a preset tuner.

### Changed
- The harmonic generator runs at 4× the sample rate (2× in v0.1).
- All presets re-measured on material of their family, voices spoken and sung; 113 got a new Depth or
  Sensitivity so that their intensity means the same everywhere. Tuned by measurement, not by listening.
- CPU: AVX2 + FMA kernels with a portable fallback, a generator that works in blocks and rests when it is
  silent, Eco that analyses every other frame and every onset, silence that rests completely. Balanced at
  48 kHz: 3.9 % of one core (v0.1: 7.9 %).
- Latency at 48 kHz: Eco 1060, Low Latency 292, Balanced and High Quality 2116, Ultra 4164 samples
  (+6 or +38: longer, alias-free filters of the generator).
- 91 parameters; the 37 of v0.1 keep their identifiers and order.

### Fixed
- The evidence at a peak's own bin was lost when the peak lay just above its bin: a table was read with a
  negative index (v0.1 too).
- Reduction Only and Enhancement Only changed what the harmonic generator and the spectral budget heard, so the
  processing depended on the monitoring. Input − removed + added now equals the output.
- Coordination: the air came back on a resonance whenever its cut rested, between two notes or two partials. A
  confirmed resonance is no longer lifted at all while resonance control is on.
- The detector's neighbour line was extrapolated below the lowest partial: the fundamental of a bass could look
  9 dB too strong.
- Loud high tones aliased into the audible band at −50 to −61 dB (now −78 to −88 dB).

### Corrected claims
- The v0.1 pages stated non-harmonic components below −104 dB, measured at 1, 3.5, 6 and 12 kHz. At 1, 6 and
  12 kHz (48 kHz sample rate) the aliases coincide with harmonics and do not show: at 12.007 kHz v0.1 measures
  −67 dB with the same settings. See the validation report.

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

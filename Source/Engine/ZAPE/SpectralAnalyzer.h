#pragma once

#include "DSP/Simd/Kernels.h"
#include "Engine/SongProfile.h"
#include "Engine/ZAPE/LongTermEvidence.h"
#include "Engine/ZTCE/ErbKernel.h"

#include <array>
#include <vector>

namespace spectrair
{
/** ZAPE - ZYGOTE Adaptive Perceptual Engine (analysis part, docs/mathematics/dsp_formulation.md §3).

    Works on one power spectrum per frame (one channel, or the linked maximum of all channels) and
    estimates, per bin:
      - L(k):      time-smoothed level, dB (one-pole on power, tau 40 ms)
      - Xi(k):     instantaneous peak excess, dB - every spectral peak, with a soft quality
                   q = S(prominence; 1, 3 dB) S(L - local max; -24, -12 dB),
                   is compared with a straight line fitted (level vs ERB number) through its neighbouring
                   peaks within +-1.5 ERB (or the three nearest on each side when partials are sparser) of the
                   same kind (similar tonality, level within 18-30 dB), at least one of them below it,
                   EXCLUDING the peak itself; the positive residual is spread over the peak with a
                   Gaussian of 0.12-0.5 ERB (Detail). A harmonic that sits on the envelope of its
                   neighbours gets ~0; a harmonic lifted by a resonance gets its lift (E01/E02).
      - Xp(k):     persistent excess, dB - the raw excess averaged over tau_p (0.15-1.2 s, Selectivity): a
                   stationary resonance keeps it (also in noise), a moving formant, a transient or the
                   random peaks of noise do not. The average advances in proportion to presence(k) and
                   holds while the bin carries no programme, so a ring that comes back with every drum hit
                   at the same frequency builds up evidence across hits instead of decaying between them.
      - Xw(k):     WIDE excess, dB - the envelope of the reliable peaks on a 0.25 ERB grid is compared with a
                   straight line fitted through it 2-6 ERB away on both sides (the centre excluded), and the
                   SIGNED deviation is averaged over ~2.5 s (voices: 10 s) of the programme that allows the comparison
                   (peaks at the centre and on both sides at the same time). Finds resonances wider than the
                   +-1.5 ERB neighbourhood of Xi (they lift the neighbours Xi is compared with). Averaging
                   the signed deviation matters: the formants of different vowels cancel in it while a fixed
                   resonance stays (averaging the positive part cut recurring formant regions by up to 2.8 dB
                   on a synthetic voice).
      - tonal(k):  0..1 tonality of the ERB neighbourhood (1 - spectral flatness over +-0.5 ERB, at least
                   +-4 bins, rectangular window from prefix sums: O(1) per bin); Xi is weighted by
                   S(tonal; 0.16, 0.30) so that the random peaks of noise are not taken for resonances
    and per frame:
      - transient: 0..1 onset strength (positive spectral flux of the unsmoothed spectrum in ERB bands,
                   relative to its running mean)
      - sibilance: 0..1 fricative likelihood (share of 4-11 kHz energy and its flatness)
      - hfLevelDb / hfRefDb: level of the 2-16 kHz band now and its slow reference (enhancement law)
      - floorDb(k): slow noise-floor estimate per bin (minimum of L over ~2 s, rising 1 dB/s)
    Deterministic, allocation-free after prepare(). */
class SpectralAnalyzer
{
public:
    struct Config
    {
        double sampleRate = 48000.0;
        int fftSize = 2048;
        int hop = 512;
        double maxHz = 0.0;                          // analyse bins up to this frequency only (0: full band)
        double windowMean = 0.63661977236758134;     // mean of the analysis window (sqrt-Hann 2/pi, Hann 0.5)
        double windowPower = 0.5;                    // mean of its square (sqrt-Hann 0.5, Hann 0.375)
        double riseTauS = 0.040;                     // smoothing of rising levels (falling ones: 40 ms)
        bool momentary = false;                      // no memory of its own: see borrowMemory()
        double tonalLow = 0.16, tonalHigh = 0.30;    // tonality from which a momentary excess counts, and counts in full
        double clearDb = 0.0;                        // > 0: so does an excess from 5/8 of this many dB, and in full from there
    };

    void prepare (const Config& c);
    void reset() noexcept;

    /** power: numBins values |X(k)|^2 of the current frame (FFT scale). detail 0..1, persistenceTauS. melodic:
        0..1 weight of the long-term evidence that has to be asked for: the note profile (see updateNotes) and tones that
        only noise surrounds (rings); 0 for voices, whose average formants would pass for resonances. voice: 0..1,
        lengthens the memory of the long-term averages. */
    void analyse (const float* power, double detail, double persistenceTauS, bool eventGated = true, double melodic = 1.0,
                  double voice = 0.0) noexcept;

    /** Levels, tonality, background, presence and the frame descriptors only (no peaks, no evidence): keeps a momentary
        analyser up to date between the frames where its evidence is needed. analyse() includes it. */
    void track (const float* power) noexcept;

    /** For a momentary analyser, after analyse(): takes the persistent and the long-term evidence from an analyser with
        a longer view. */
    void borrowMemory (const SpectralAnalyzer& from) noexcept;

    /** Learning a song: from startSong() on, a second set of long-term averages without forgetting is kept next to the
        one that follows the programme. songEvidence() writes what it has found so far. */
    void startSong() noexcept;
    void stopSong() noexcept { learningSong = false; }
    void songEvidence (SongProfile::Evidence& out) const noexcept;
    /** The background of the song so far: 5th percentile of the level of each region while it plays, dBFS per Hz. */
    void songFloor (SongProfile::Curve& out) const noexcept;
    /** Known long-term evidence takes the place of the one gathered on the fly (nullptr: gather). Copied. With it, the
        first note already meets what the whole song knows: the persistent evidence, the background and the HF
        reference start from the song's values after every reset(). */
    void useSong (const SongProfile::Evidence* evidence, const SongProfile::Curve* floorDb = nullptr, double hfLevelDb = -200.0) noexcept;

    [[nodiscard]] int numBins() const noexcept { return bins; }
    [[nodiscard]] const float* levelDb() const noexcept { return level.data(); }
    [[nodiscard]] const float* instantExcessDb() const noexcept { return excessInst.data(); }
    [[nodiscard]] const float* persistentExcessDb() const noexcept { return excessPers.data(); }
    [[nodiscard]] const float* wideExcessDb() const noexcept { return excessWidePers.data(); }
    /** Bumps of the long-term peak envelope at the 1-3 ERB scale: fixed resonances, also on noisy or
        percussive material where frame-by-frame evidence is weak (rings that come back with every hit). */
    [[nodiscard]] const float* staticExcessDb() const noexcept { return excessStaticPers.data(); }
    /** For voices, once a song is known: height of the narrow peaks of its average (dB per bin); nullptr before. */
    [[nodiscard]] const float* songVoiceDb() const noexcept { return songKnown ? voicePeaks.data() : nullptr; }
    [[nodiscard]] const float* tonality() const noexcept { return tonal.data(); }
    [[nodiscard]] const float* floorDb() const noexcept { return floor.data(); }
    /** 0..1 per bin: how clearly the bin carries programme rather than background (see analyse()). */
    [[nodiscard]] const float* presence() const noexcept { return presenceValue.data(); }

    /** v0.5: what the noise-like frames (breaths, fricatives, plosive bursts) show at each frequency. A resonance of the
        microphone, the room or an equaliser filters them as it filters the voice; a formant of the voice - the singer's
        formant above all - does not shape them. Height of their average spectrum above its surroundings 1-3 ERB away (dB)
        and how much noise has been heard there (0..1, a second of noisy frames = 1); nullptr while switched off. */
    void setNoiseEvidence (bool on) noexcept { noiseOn = on; }
    [[nodiscard]] const float* noiseBumpDb() const noexcept { return noiseOn ? noiseBumpBins.data() : nullptr; }
    [[nodiscard]] const float* noiseTrust() const noexcept { return noiseOn ? noiseTrustBins.data() : nullptr; }
    /** Mean level of the 1-ERB neighbourhood of a bin, dBFS per Hz: comparable between analysers of any size. */
    [[nodiscard]] double regionDbFs (int k) const noexcept { return regionDb[(std::size_t) k] + densityDb; }
    /** Offset from levelDb() / floorDb() to dBFS per Hz. */
    [[nodiscard]] double densityOffsetDb() const noexcept { return densityDb; }
    /** Offset that converts levelDb() to dBFS of an equivalent full-scale sine (dB). */
    [[nodiscard]] double fullScaleDb() const noexcept { return fullScale; }
    [[nodiscard]] double transient() const noexcept { return transientValue; }
    [[nodiscard]] double sibilance() const noexcept { return sibilanceValue; }
    /** The two halves of sibilance(): share of 4-11 kHz in the frame's power, and the flatness of that band. */
    [[nodiscard]] double sibilantShare() const noexcept { return sibShareValue; }
    [[nodiscard]] double sibilantFlatness() const noexcept { return sibFlatValue; }
    [[nodiscard]] double hfLevelDb() const noexcept { return hfLevel; }
    [[nodiscard]] double hfReferenceDb() const noexcept { return hfRef; }
    /** The same below a full-scale sine, whatever the FFT size. */
    [[nodiscard]] double hfReferenceDbFs() const noexcept { return hfRef - totalScale; }
    [[nodiscard]] double brightnessDb() const noexcept { return brightness; }
    /** Level of the whole frame (40 Hz to 20 kHz) below a full-scale sine, dB. */
    [[nodiscard]] double programmeDb() const noexcept { return programme; }
    [[nodiscard]] int peakCount() const noexcept { return numPeaks; }
    [[nodiscard]] const float* erbNumber() const noexcept { return erbNum.data(); }
    /** log2(f / 1 kHz) of every bin (precomputed). */
    [[nodiscard]] const float* log2Frequency() const noexcept { return log2Freq.data(); }
    [[nodiscard]] double binHz() const noexcept { return df; }

private:
    void findPeaks() noexcept;
    void computeExcess (double detail) noexcept;
    void updateLongTerm() noexcept;
    void updateMemory (double persistenceTauS, bool eventGated) noexcept;
    void applySong() noexcept;
    /** Grid values (from gridZ0 on, 0.25 ERB apart) to the bins; 0 beyond the grid. */
    void toBins (const std::vector<float>& grid, std::vector<float>& out) const noexcept;

    Config cfg;
    int bins = 0, numPeaks = 0;
    double df = 0.0, frameRate = 0.0, aLevelRise = 0.0, aLevelFall = 0.0, aFloorRise = 0.0;
    std::vector<float> erbNum, power, level, excessInst, excessPers, tonal, floor, scratch, prevBandDb, bandDb, presenceValue;
    // v0.5 noise evidence (setNoiseEvidence): per grid point of the envelope grid, then per bin.
    void updateNoiseEvidence (const float* framePower) noexcept;
    bool noiseOn = false;
    int noiseK0 = 0, noiseK1 = 0, noiseParity = 0;
    double noiseDecay = 1.0;
    std::vector<int> noiseCellFirst, noiseCellLast, noiseCellOfBin;
    std::vector<double> noiseSum, noiseWeight;
    std::vector<float> noiseCellDb, noiseCellPresence, noiseCellBump, noiseCellTrust, noiseBumpBins, noiseTrustBins, noiseBinWeight;
    double fullScale = 0.0;
    std::vector<float> log2Freq, regionDb;
    std::vector<int> peaks, bandOf, bandStart, tonalHalf;
    std::vector<double> prefixLog, prefixLin;
    std::vector<float> peakLevel, peakErb, peakWeight, peakQuality;
    int numBands = 0;
    double fluxMean = 0.0, transientValue = 0.0, sibilanceValue = 0.0, sibShareValue = 0.0, sibFlatValue = 0.0;
    double hfLevel = -120.0, hfRef = -120.0, brightness = 0.0, programme = -200.0, framesSeen = 0.0;
    int kLow = 1, kHigh = 1, kHfLo = 1, kHfHi = 1, kSibLo = 1, kSibHi = 1, kRefLo = 1, kRefHi = 1;
    // Long-term evidence on a 0.25 ERB grid: following the programme, and learning the whole song.
    int gridSize = 0;
    double gridZ0 = 0.0;
    FrameEnvelope envelope;
    LongTermEvidence recent, songSame, songAny;
    std::vector<float> gridNarrow, gridWide, peakPresence;
    float melodicWeight = 1.0f;
    double memoryS = 2.5;               // seconds of programme that `recent` remembers
    double bumpRate = 45.0;             // updates per second
    int bumpEvery = 1, bumpCounter = 0; // the long-term averages take one frame of every bumpEvery
    const simd::Kernels* simdKernels = &simd::portableKernels();
    std::vector<float> excessWide, excessWidePers, excessStatic, excessStaticPers;
    // Song: learned here, or known from the start.
    bool learningSong = false, songKnown = false;
    static constexpr int kFloorSteps = 64;            // histogram of levels: 2 dB steps from -160 dBFS per Hz up
    std::vector<int> floorHistogram;                  // gridSize x kFloorSteps
    std::vector<int> gridBin;                         // bin at each grid point
    std::vector<float> knownNarrow, knownWide, knownNarrowAny, knownWideAny, knownNoteNarrow, knownNoteWide, knownVoice; // per grid point
    std::vector<float> knownFloor;                    // per bin, FFT power scale in dB
    double knownHfLevel = -200.0, densityDb = 0.0;    // densityDb: from a level of this analysis to dBFS per Hz
    double totalScale = 0.0;                          // sum of |X|^2 of a full-scale sine, dB
    float appliedMelodic = -1.0f;
    std::vector<float> voicePeaks;                    // knownVoice per bin
};
} // namespace spectrair

#pragma once

#include "DSP/Simd/Kernels.h"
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
    };

    void prepare (const Config& c);
    void reset() noexcept;

    /** power: numBins values |X(k)|^2 of the current frame (FFT scale). detail 0..1, persistenceTauS. melodic:
        0..1 weight of the long-term evidence that has to be asked for: the note profile (see updateNotes) and tones that
        only noise surrounds (rings); 0 for voices, whose average formants would pass for resonances. voice: 0..1,
        lengthens the memory of the long-term averages. */
    void analyse (const float* power, double detail, double persistenceTauS, bool eventGated = true, double melodic = 1.0,
                  double voice = 0.0) noexcept;

    [[nodiscard]] int numBins() const noexcept { return bins; }
    [[nodiscard]] const float* levelDb() const noexcept { return level.data(); }
    [[nodiscard]] const float* instantExcessDb() const noexcept { return excessInst.data(); }
    [[nodiscard]] const float* persistentExcessDb() const noexcept { return excessPers.data(); }
    [[nodiscard]] const float* wideExcessDb() const noexcept { return excessWidePers.data(); }
    /** Bumps of the long-term peak envelope at the 1-3 ERB scale: fixed resonances, also on noisy or
        percussive material where frame-by-frame evidence is weak (rings that come back with every hit). */
    [[nodiscard]] const float* staticExcessDb() const noexcept { return excessStaticPers.data(); }
    [[nodiscard]] const float* tonality() const noexcept { return tonal.data(); }
    [[nodiscard]] const float* floorDb() const noexcept { return floor.data(); }
    /** 0..1 per bin: how clearly the bin carries programme rather than background (see analyse()). */
    [[nodiscard]] const float* presence() const noexcept { return presenceValue.data(); }
    /** Offset that converts levelDb() to dBFS of an equivalent full-scale sine (dB). */
    [[nodiscard]] double fullScaleDb() const noexcept { return fullScale; }
    [[nodiscard]] double transient() const noexcept { return transientValue; }
    [[nodiscard]] double sibilance() const noexcept { return sibilanceValue; }
    [[nodiscard]] double hfLevelDb() const noexcept { return hfLevel; }
    [[nodiscard]] double hfReferenceDb() const noexcept { return hfRef; }
    [[nodiscard]] double brightnessDb() const noexcept { return brightness; }
    [[nodiscard]] int peakCount() const noexcept { return numPeaks; }
    [[nodiscard]] const float* erbNumber() const noexcept { return erbNum.data(); }
    /** log2(f / 1 kHz) of every bin (precomputed). */
    [[nodiscard]] const float* log2Frequency() const noexcept { return log2Freq.data(); }
    [[nodiscard]] double binHz() const noexcept { return df; }

private:
    void findPeaks() noexcept;
    void computeExcess (double detail) noexcept;
    void computeWideExcess() noexcept;
    /** One scale of the long-term bump detector: averages of the signed deviations of the peak envelope from
        its surroundings inner..outer grid steps away on both sides, and how much programme they rest on. */
    struct BumpScale
    {
        int inner = 4, outer = 12;
        std::vector<float> both, left, right, seen, coverage, bump;
    };
    void frameEnvelope (int numEnvelopePeaks) noexcept;
    void updateBumps (BumpScale& scale) noexcept;
    /** The note profile: average level of the partials at every frequency, over different notes at different
        times. A resonance of the body of an instrument (or of the room) that lifts one note after another has no
        neighbours to be compared with inside a frame - below a fundamental there is nothing - but stands out in the
        profile. Each frame's partials enter relative to the frame's own offset from the profile (the median over
        its partials), so that loud and quiet notes count alike and one lifted partial does not hide itself, and
        is averaged as power: the attack of a note counts, its long decay hardly does. */
    void updateNotes() noexcept;
    void noteBumps (int inner, int outer, std::vector<float>& bump) noexcept;

    Config cfg;
    int bins = 0, numPeaks = 0;
    double df = 0.0, frameRate = 0.0, aLevel = 0.0, aFloorRise = 0.0;
    std::vector<float> erbNum, power, level, excessInst, excessPers, tonal, floor, scratch, prevBandDb, bandDb, presenceValue;
    double fullScale = 0.0;
    std::vector<float> log2Freq, regionDb;
    std::vector<int> peaks, bandOf, bandStart, tonalHalf;
    std::vector<double> prefixLog, prefixLin;
    std::vector<float> peakLevel, peakErb, peakWeight, peakQuality;
    int numBands = 0;
    double fluxMean = 0.0, transientValue = 0.0, sibilanceValue = 0.0;
    double hfLevel = -120.0, hfRef = -120.0, brightness = 0.0, framesSeen = 0.0;
    int kLow = 1, kHigh = 1, kHfLo = 1, kHfHi = 1, kSibLo = 1, kSibHi = 1, kRefLo = 1, kRefHi = 1;
    // Wide-scale envelope (0.25 ERB grid) and its regression prefix sums.
    static constexpr double kGridStepErb = 0.25;
    int gridSize = 0;
    double gridZ0 = 0.0;
    std::vector<float> gridEnv, gridWeight, gridNear, gridTonal; // envelope, trust as surroundings, trust as centre, tonality
    BumpScale narrowScale, wideScale;
    std::vector<float> notePower, noteLevel, noteSeen, noteNarrow, noteWide, noteOffsets;
    float noteMemory = 1.0f, noteTrust = 1.0f; // updates
    float melodicWeight = 1.0f;
    float bumpMemory = 1.0f;            // updates
    double bumpRate = 45.0;             // updates per second
    int bumpEvery = 1, bumpCounter = 0; // the long-term averages take one frame of every bumpEvery
    const simd::Kernels* simdKernels = &simd::portableKernels();
    std::vector<float> excessWide, excessWidePers, excessStatic, excessStaticPers;
    std::vector<double> gS0, gS1, gS2, gT0, gT1, gKind;
    std::vector<int> envPeaks;
};
} // namespace spectrair

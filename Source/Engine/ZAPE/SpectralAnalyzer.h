#pragma once

#include "Engine/ZTCE/ErbKernel.h"

#include <vector>

namespace spectrair
{
/** ZAPE - ZYGOTE Adaptive Perceptual Engine (analysis part, docs/mathematics/dsp_formulation.md §3).

    Works on one power spectrum per frame (one channel, or the linked maximum of all channels) and
    estimates, per bin:
      - L(k):      time-smoothed level, dB (one-pole on power, tau 40 ms)
      - Xi(k):     instantaneous peak excess, dB - every spectral peak (within 18 dB of the local maximum)
                   is compared with a straight line fitted (level vs ERB number, weighted by the
                   neighbours' tonality) through its neighbouring peaks within +-1.5 ERB, EXCLUDING the
                   peak itself; the positive residual is spread over the peak with a
                   Gaussian of 0.12-0.5 ERB (Detail). A harmonic that sits on the envelope of its
                   neighbours gets ~0; a harmonic lifted by a resonance gets its lift (E01/E02).
      - Xp(k):     persistent excess, dB - Xi averaged over tau_p (0.15-1.2 s, Selectivity): a stationary
                   resonance keeps it, a moving formant or a single transient does not.
      - tonal(k):  0..1 tonality of the ERB neighbourhood (1 - spectral flatness); Xi is weighted by
                   S(tonal; 0.13, 0.30) so that the random peaks of noise are not taken for resonances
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
    };

    void prepare (const Config& c);
    void reset() noexcept;

    /** power: numBins values |X(k)|^2 of the current frame (FFT scale). detail 0..1, persistenceTauS. */
    void analyse (const float* power, double detail, double persistenceTauS) noexcept;

    [[nodiscard]] int numBins() const noexcept { return bins; }
    [[nodiscard]] const float* levelDb() const noexcept { return level.data(); }
    [[nodiscard]] const float* instantExcessDb() const noexcept { return excessInst.data(); }
    [[nodiscard]] const float* persistentExcessDb() const noexcept { return excessPers.data(); }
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
    [[nodiscard]] double binHz() const noexcept { return df; }

private:
    void findPeaks() noexcept;
    void computeExcess (double detail) noexcept;

    Config cfg;
    int bins = 0, numPeaks = 0;
    double df = 0.0, frameRate = 0.0, aLevel = 0.0, aFloorRise = 0.0;
    std::vector<float> erbNum, power, level, excessInst, excessPers, tonal, floor, scratch, prevBandDb, bandDb, presenceValue;
    double fullScale = 0.0;
    std::vector<int> peaks, bandOf, bandStart;
    std::vector<float> peakLevel, peakErb, peakWeight;
    ErbKernel kernelTonality;
    int numBands = 0;
    double fluxMean = 0.0, transientValue = 0.0, sibilanceValue = 0.0;
    double hfLevel = -120.0, hfRef = -120.0, brightness = 0.0, framesSeen = 0.0;
    int kLow = 1, kHigh = 1, kHfLo = 1, kHfHi = 1, kSibLo = 1, kSibHi = 1, kRefLo = 1, kRefHi = 1;
};
} // namespace spectrair

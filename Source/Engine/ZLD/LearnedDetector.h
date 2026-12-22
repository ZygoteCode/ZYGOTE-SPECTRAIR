#pragma once

#include "Engine/ZAPE/FormantTracker.h"
#include "Engine/ZAPE/SpectralAnalyzer.h"

#include <array>
#include <vector>

namespace spectrair
{
/** ZLD - learned detector (v0.4, item 15). The hand-made analysis stays: what it measures per band of half an ERB
    (80 Hz to 16 kHz) goes into a small network (two hidden layers, shared by all bands) trained on voices that were
    never used for tuning, with resonances added on purpose, so that the ground truth is known
    (Research/Experiments/v04_learned.py). It returns, per band, how many dB of what is there is an added resonance;
    the usual gain law (threshold, Depth, Max Cut, protections) then works on that number instead of the hand-made
    evidence. No target spectrum, no classifier of the content, nothing proposed to the user: an evidence per band.
    Features (per band): 0-3 instantaneous / persistent / static / wide excess (max over the band), 4 tonality and 5
    presence (means), 6 level above the background (dB, 0..60), 7 formant protection at the centre, 8 voice share,
    9 onset strength, 10 sibilance, 11 log2 of the centre / 1 kHz, 12 cut the hand-made rules ask for (max), 13 level of
    the band below the loudest band of the frame (dB, -80..0), 14 persistent or static excess of the long low-band
    analysis (max, 0 above its range). Allocation-free after prepare(). */
class LearnedDetector
{
public:
    static constexpr int kBands = 74, kFeatures = 15;
    static constexpr double kFirstErb = 2.79, kStepErb = 0.5;

    void prepare (const SpectralAnalyzer& main, const SpectralAnalyzer& low);

    /** The features of the frame just analysed: out[band * kFeatures + feature]. */
    void features (const SpectralAnalyzer& main, const SpectralAnalyzer& low, const FormantTracker& formants, double voice,
                   const float* rulesTargetDb, float* out) const noexcept;

    /** Whether trained weights are built in. */
    [[nodiscard]] static bool available() noexcept;
    /** features -> excess per band (dB, >= 0). */
    void predict (const float* featureRows, float* bandExcessDb) const noexcept;

    /** Bin range [first, last) of a band on the main analysis, and its centre (Hz). */
    [[nodiscard]] int first (int band) const noexcept { return firstBin[(std::size_t) band]; }
    [[nodiscard]] int last (int band) const noexcept { return lastBin[(std::size_t) band]; }
    [[nodiscard]] double centreHz (int band) const noexcept { return centre[(std::size_t) band]; }

private:
    std::array<int, kBands> firstBin {}, lastBin {}, firstLow {}, lastLow {};
    std::array<double, kBands> centre {};
};
} // namespace spectrair

#include "Engine/ZAPE/MaskingModel.h"
#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
namespace
{
constexpr double kFullScaleSpl = 96.0;

double barkOf (double hz) noexcept { return 7.0 * std::asinh (hz / 650.0); }
double hzOf (double z) noexcept { return 650.0 * std::sinh (z / 7.0); }

/** Threshold in quiet (Terhardt 1979), dB SPL; the frequency is clamped to the range of the formula. */
double thresholdInQuiet (double hz) noexcept
{
    const double f = std::clamp (hz, 20.0, 18000.0) / 1000.0;
    return 3.64 * std::pow (f, -0.8) - 6.5 * std::exp (-0.6 * (f - 3.3) * (f - 3.3)) + 1.0e-3 * f * f * f * f;
}

double upperSlope (double hz, double levelSpl) noexcept
{
    return std::max (4.0, 24.0 + 230.0 / std::max (hz, 20.0) - 0.2 * levelSpl);
}
constexpr double kLowerSlope = 27.0;
} // namespace

void MaskingModel::prepare (const SpectralAnalyzer& a)
{
    bins = a.numBins();
    const double top = barkOf ((bins - 1) * a.binHz());
    bands = std::max (1, (int) std::floor (top / kStepBark) + 1);
    bandOf.assign ((std::size_t) bins, 0);
    bandPos.assign ((std::size_t) bins, 0.0f);
    for (int k = 0; k < bins; ++k)
    {
        const double pos = barkOf (k * a.binHz()) / kStepBark;
        bandOf[(std::size_t) k] = std::clamp ((int) pos, 0, bands - 1);
        bandPos[(std::size_t) k] = (float) std::clamp (pos - 0.5, 0.0, (double) bands - 1.0); // band centres at +0.5
    }
    for (auto* v : { &hz, &bark, &quiet, &norm, &excess, &base, &tonal, &spread, &weightBand })
        v->assign ((std::size_t) bands, 0.0);
    for (int b = 0; b < bands; ++b)
    {
        bark[(std::size_t) b] = (b + 0.5) * kStepBark;
        hz[(std::size_t) b] = hzOf (bark[(std::size_t) b]);
        quiet[(std::size_t) b] = dbToPower (thresholdInQuiet (hz[(std::size_t) b]));
    }
    // Normalisation: the spread of a flat pattern at 60 dB SPL, so that spreading keeps a flat spectrum flat.
    for (int j = 0; j < bands; ++j)
    {
        const double up = dbToPower (-upperSlope (hz[(std::size_t) j], 60.0) * kStepBark), down = dbToPower (-kLowerSlope * kStepBark);
        double v = 1.0;
        for (int b = j; b < bands; ++b, v *= up) norm[(std::size_t) b] += v;
        v = down;
        for (int b = j - 1; b >= 0; --b, v *= down) norm[(std::size_t) b] += v;
    }
    binWeight.assign ((std::size_t) bins, 1.0f);
}

void MaskingModel::analyse (const SpectralAnalyzer& a, const float* evidence) noexcept
{
    std::fill (excess.begin(), excess.end(), 0.0);
    std::fill (base.begin(), base.end(), 0.0);
    std::fill (tonal.begin(), tonal.end(), 0.0);
    std::fill (spread.begin(), spread.end(), 0.0);
    const float* L = a.levelDb();
    const float* t = a.tonality();
    const float cal = (float) (kFullScaleSpl - a.fullScaleDb());
    constexpr float kDbToLog2Power = 0.33219281f; // 10^(dB/10) = 2^(dB * this)
    for (int k = 1; k < bins; ++k)
    {
        const std::size_t b = (std::size_t) bandOf[(std::size_t) k];
        const float level = L[k] + cal;
        const float s = std::max (0.0f, evidence[k]);
        const double without = fastExp2 (kDbToLog2Power * (level - s));
        base[b] += without;
        tonal[b] += without * t[k];
        if (s > 0.0f)
            excess[b] += fastExp2 (kDbToLog2Power * level) - without;
    }
    const double down = dbToPower (-kLowerSlope * kStepBark);
    for (int j = 0; j < bands; ++j)
    {
        const double p = base[(std::size_t) j];
        if (p <= 1.0e-6)
            continue;
        const double up = dbToPower (-upperSlope (hz[(std::size_t) j], powerToDb (p)) * kStepBark);
        double v = p;
        for (int b = j; b < bands && v > 1.0e-6; ++b, v *= up) spread[(std::size_t) b] += v;
        v = p * down;
        for (int b = j - 1; b >= 0 && v > 1.0e-6; --b, v *= down) spread[(std::size_t) b] += v;
    }
    for (int b = 0; b < bands; ++b)
    {
        const std::size_t i = (std::size_t) b;
        if (excess[i] <= 0.0)
        {
            weightBand[i] = 0.0; // nothing to hear, nothing to cut
            continue;
        }
        const double tone = clamp01 (tonal[i] / std::max (base[i], 1.0e-30));
        const double offset = tone * std::max (15.5 + bark[i], 24.5) + (1.0 - tone) * 5.5;
        const double threshold = std::max (quiet[i], spread[i] / norm[i] * dbToPower (-offset));
        weightBand[i] = smoothstep (powerToDb (excess[i] / threshold), -3.0, 3.0);
    }
    for (int k = 0; k < bins; ++k)
    {
        // Audible in either of the two half-Bark bands around the bin: keep the cut. (Interpolating let the
        // empty band between two bass partials halve the weight of a clearly audible boom.)
        const int i0 = (int) bandPos[(std::size_t) k], i1 = std::min (bands - 1, i0 + 1);
        binWeight[(std::size_t) k] = (float) std::max (weightBand[(std::size_t) i0], weightBand[(std::size_t) i1]);
    }
}
} // namespace spectrair

#include "Engine/ZLD/LearnedDetector.h"
#include "Engine/ZLD/LearnedWeights.h"
#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
namespace
{
double erbToHz (double e) noexcept { return (std::pow (10.0, e / 21.4) - 1.0) * 1000.0 / 4.37; }
} // namespace

void LearnedDetector::prepare (const SpectralAnalyzer& main, const SpectralAnalyzer& low)
{
    for (int b = 0; b < kBands; ++b)
    {
        const double lo = erbToHz (kFirstErb + b * kStepErb), hi = erbToHz (kFirstErb + (b + 1) * kStepErb);
        centre[(std::size_t) b] = std::sqrt (lo * hi);
        auto range = [&] (const SpectralAnalyzer& a, int& f, int& l) {
            const int n = a.numBins();
            f = std::clamp ((int) std::ceil (lo / a.binHz()), 1, n);
            l = std::clamp ((int) std::ceil (hi / a.binHz()), f, n);
            if (l == f && f < n) // narrower than a bin: the nearest one
                l = f + 1;
        };
        range (main, firstBin[(std::size_t) b], lastBin[(std::size_t) b]);
        range (low, firstLow[(std::size_t) b], lastLow[(std::size_t) b]);
    }
}

void LearnedDetector::features (const SpectralAnalyzer& a, const SpectralAnalyzer& low, const FormantTracker& formants, double voice,
                                const float* rules, float* out) const noexcept
{
    const float* xi = a.instantExcessDb();
    const float* xp = a.persistentExcessDb();
    const float* xs = a.staticExcessDb();
    const float* xw = a.wideExcessDb();
    const float* tonal = a.tonality();
    const float* pres = a.presence();
    const float* level = a.levelDb();
    const float* floor = a.floorDb();
    const float* lowXp = low.persistentExcessDb();
    const float* lowXs = low.staticExcessDb();
    const double lowTop = low.binHz() * (low.numBins() - 1);
    double loudest = -300.0;
    for (int b = 0; b < kBands; ++b)
    {
        float* f = out + b * kFeatures;
        const int k0 = firstBin[(std::size_t) b], k1 = lastBin[(std::size_t) b];
        if (k1 <= k0)
        {
            std::fill (f, f + kFeatures, 0.0f);
            f[13] = -80.0f;
            continue;
        }
        float mxi = 0.0f, mxp = 0.0f, mxs = 0.0f, mxw = 0.0f, mr = 0.0f;
        double st = 0.0, sp = 0.0, sl = 0.0;
        for (int k = k0; k < k1; ++k)
        {
            mxi = std::max (mxi, xi[k]);
            mxp = std::max (mxp, xp[k]);
            mxs = std::max (mxs, xs[k]);
            mxw = std::max (mxw, xw[k]);
            mr = std::max (mr, rules[k]);
            st += tonal[k];
            sp += pres[k];
            sl += std::clamp (level[k] - floor[k], 0.0f, 60.0f);
        }
        const double count = k1 - k0;
        const double hz = centre[(std::size_t) b];
        float lowEvidence = 0.0f;
        if (hz < lowTop)
            for (int k = firstLow[(std::size_t) b]; k < lastLow[(std::size_t) b]; ++k)
                lowEvidence = std::max ({ lowEvidence, lowXp[k], lowXs[k] });
        const int kc = std::clamp ((int) std::lround (hz / a.binHz()), 1, a.numBins() - 1);
        const double region = a.regionDbFs (kc);
        loudest = std::max (loudest, region);
        f[0] = mxi; f[1] = mxp; f[2] = mxs; f[3] = mxw;
        f[4] = (float) (st / count); f[5] = (float) (sp / count); f[6] = (float) (sl / count);
        f[7] = formants.protectionAt (hz);
        f[8] = (float) clamp01 (voice);
        f[9] = (float) a.transient();
        f[10] = (float) a.sibilance();
        f[11] = (float) std::log2 (hz / 1000.0);
        f[12] = mr;
        f[13] = (float) region; // relative to the loudest band below
        f[14] = lowEvidence;
    }
    for (int b = 0; b < kBands; ++b)
    {
        float* f = out + b * kFeatures;
        if (lastBin[(std::size_t) b] > firstBin[(std::size_t) b])
            f[13] = (float) std::clamp (f[13] - loudest, -80.0, 0.0);
    }
}

bool LearnedDetector::available() noexcept
{
    return learned::kTrained;
}

void LearnedDetector::predict (const float* x, float* out) const noexcept
{
    using namespace learned;
    static_assert (kHidden1 == 24 && kHidden2 == 12, "scratch sizes follow the network");
    // Feature-major and normalised; the lanes past the last band hold zeros and are never read back.
    for (int i = 0; i < kFeatures; ++i)
    {
        float* in = input[(std::size_t) i].data();
        for (int b = 0; b < kBands; ++b)
            in[b] = (x[b * kFeatures + i] - kMean[i]) * kInvStd[i];
    }
    // Each unit, for every band at once: the same sums in the same order as one band at a time.
    for (int j = 0; j < kHidden1; ++j)
    {
        float* h = hidden1[(std::size_t) j].data();
        for (int b = 0; b < kLanes; ++b)
            h[b] = kB1[j];
        for (int i = 0; i < kFeatures; ++i)
        {
            const float w = kW1[j * kFeatures + i];
            const float* in = input[(std::size_t) i].data();
            for (int b = 0; b < kLanes; ++b)
                h[b] += w * in[b];
        }
        for (int b = 0; b < kLanes; ++b)
            h[b] = std::max (0.0f, h[b]);
    }
    for (int j = 0; j < kHidden2; ++j)
    {
        float* h = hidden2[(std::size_t) j].data();
        for (int b = 0; b < kLanes; ++b)
            h[b] = kB2[j];
        for (int i = 0; i < kHidden1; ++i)
        {
            const float w = kW2[j * kHidden1 + i];
            const float* in = hidden1[(std::size_t) i].data();
            for (int b = 0; b < kLanes; ++b)
                h[b] += w * in[b];
        }
        for (int b = 0; b < kLanes; ++b)
            h[b] = std::max (0.0f, h[b]);
    }
    for (int b = 0; b < kBands; ++b)
    {
        float y = kB3;
        for (int i = 0; i < kHidden2; ++i)
            y += kW3[i] * hidden2[(std::size_t) i][(std::size_t) b];
        if constexpr (kClassifier)
            out[b] = 1.0f / (1.0f + std::exp (-std::clamp (y, -30.0f, 30.0f))); // probability of an added resonance
        else
            out[b] = y > 20.0f ? y : std::log1p (std::exp (y)); // softplus: a smooth, non-negative excess in dB
    }
}
} // namespace spectrair

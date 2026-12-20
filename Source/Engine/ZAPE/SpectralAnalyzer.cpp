#include "Engine/ZAPE/SpectralAnalyzer.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Psychoacoustics/ErbScale.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
namespace
{
constexpr double kLevelTauS = 0.040;
constexpr double kNeighbourErb = 1.5;
constexpr int kMinNeighbours = 2;
constexpr double kPeakProminenceDb = 2.0;
constexpr double kPeakBelowLocalMaxDb = 18.0; // weaker peaks are valley noise or window side lobes, not partials
constexpr double kFloorRiseDbPerS = 1.0;
} // namespace

void SpectralAnalyzer::prepare (const Config& c)
{
    cfg = c;
    bins = c.fftSize / 2 + 1;
    df = c.sampleRate / c.fftSize;
    frameRate = c.sampleRate / c.hop;
    aLevel = onePoleCoefficient (kLevelTauS, frameRate);
    aFloorRise = kFloorRiseDbPerS / frameRate;
    erbNum.resize ((std::size_t) bins);
    for (int k = 0; k < bins; ++k)
        erbNum[(std::size_t) k] = (float) erb::numberFromHz (k * df);
    for (auto* v : { &power, &level, &excessInst, &excessPers, &tonal, &floor, &scratch, &presenceValue })
        v->assign ((std::size_t) bins, 0.0f);
    // A full-scale sine gives |X|^2 = (N/2 * mean(w))^2 with the sqrt-Hann window (mean 2/pi).
    fullScale = 20.0 * std::log10 (0.5 * c.fftSize * 2.0 / kPi);
    peaks.assign ((std::size_t) bins, 0);
    peakLevel.assign ((std::size_t) bins, 0.0f);
    peakErb.assign ((std::size_t) bins, 0.0f);
    peakWeight.assign ((std::size_t) bins, 0.0f);
    kernelTonality.prepare (bins, c.sampleRate, c.fftSize, 1.0, 3.0); // >= ~15 bins: stable flatness at low frequencies

    // ERB bands (one per ERB number) for flux.
    bandOf.assign ((std::size_t) bins, 0);
    numBands = (int) std::ceil (erbNum.back()) + 1;
    for (int k = 0; k < bins; ++k)
        bandOf[(std::size_t) k] = std::min (numBands - 1, (int) erbNum[(std::size_t) k]);
    bandDb.assign ((std::size_t) numBands, -120.0f);
    prevBandDb.assign ((std::size_t) numBands, -120.0f);

    auto binOf = [this] (double hz) { return std::clamp ((int) std::lround (hz / df), 1, bins - 1); };
    kLow = binOf (40.0);
    kHigh = binOf (std::min (20000.0, 0.47 * c.sampleRate));
    kHfLo = binOf (2000.0);
    kHfHi = binOf (std::min (16000.0, 0.47 * c.sampleRate));
    kSibLo = binOf (4000.0);
    kSibHi = binOf (std::min (11000.0, 0.47 * c.sampleRate));
    kRefLo = binOf (150.0);
    kRefHi = binOf (2000.0);
    reset();
}

void SpectralAnalyzer::reset() noexcept
{
    std::fill (power.begin(), power.end(), 0.0f);
    std::fill (level.begin(), level.end(), -120.0f);
    std::fill (excessInst.begin(), excessInst.end(), 0.0f);
    std::fill (excessPers.begin(), excessPers.end(), 0.0f);
    std::fill (tonal.begin(), tonal.end(), 0.0f);
    std::fill (floor.begin(), floor.end(), -120.0f);
    std::fill (bandDb.begin(), bandDb.end(), -120.0f);
    std::fill (prevBandDb.begin(), prevBandDb.end(), -120.0f);
    numPeaks = 0;
    fluxMean = 0.0;
    transientValue = sibilanceValue = 0.0;
    hfLevel = hfRef = -120.0;
    brightness = 0.0;
    framesSeen = 0.0;
}

void SpectralAnalyzer::findPeaks() noexcept
{
    numPeaks = 0;
    const float* L = level.data();
    for (int k = std::max (2, kLow); k < kHigh - 1; ++k)
    {
        if (! (L[k] > L[k - 1] && L[k] >= L[k + 1]))
            continue;
        // Prominence over the lowest point within +-max(3 bins, 0.25 ERB) on each side.
        const int reach = std::max (3, (int) std::lround (0.25 * erb::bandwidthHz (k * df) / df));
        float minL = L[k], minR = L[k];
        for (int j = k - 1; j >= std::max (0, k - reach); --j)
        {
            if (L[j] > L[k]) break;
            minL = std::min (minL, L[j]);
        }
        for (int j = k + 1; j <= std::min (bins - 1, k + reach); ++j)
        {
            if (L[j] > L[k]) break;
            minR = std::min (minR, L[j]);
        }
        if (L[k] - std::max (minL, minR) < kPeakProminenceDb)
            continue;
        // Only peaks within 18 dB of the local maximum (+-0.5 ERB) count, as candidates and as
        // neighbours: decaying noise in the valleys between partials (found after sibilant bursts)
        // otherwise drags the neighbour line down and makes real partials look like resonances.
        const int span = std::max (3, (int) std::lround (0.5 * erb::bandwidthHz (k * df) / df));
        float localMax = L[k];
        for (int j = std::max (0, k - span); j <= std::min (bins - 1, k + span); ++j)
            localMax = std::max (localMax, L[j]);
        if (L[k] < localMax - kPeakBelowLocalMaxDb)
            continue;
        // Parabolic interpolation of the peak level and position (ERB number).
        const double a = L[k - 1], b = L[k], c = L[k + 1];
        const double den = a - 2.0 * b + c;
        const double shift = (den < -1.0e-9) ? std::clamp (0.5 * (a - c) / den, -0.5, 0.5) : 0.0;
        peaks[(std::size_t) numPeaks] = k;
        peakLevel[(std::size_t) numPeaks] = (float) (b - 0.25 * (a - c) * shift);
        peakErb[(std::size_t) numPeaks] = (float) erb::numberFromHz ((k + shift) * df);
        ++numPeaks;
    }
}

void SpectralAnalyzer::computeExcess (double detail) noexcept
{
    std::fill (excessInst.begin(), excessInst.end(), 0.0f);
    if (numPeaks < kMinNeighbours + 1)
        return;
    // Detail: narrow (0.12 ERB) to broad (0.5 ERB) spreading of each peak's excess.
    const double sigma = 0.5 - 0.38 * clamp01 (detail);
    // Neighbour weights: only tonal neighbours describe the envelope of the partials. Noise peaks
    // (weight ~0) are ignored, so a partial next to a noise region (the top of a harmonic series,
    // decaying noise after a sibilant) is not judged against them.
    for (int j = 0; j < numPeaks; ++j)
        peakWeight[(std::size_t) j] = (float) smoothstep (tonal[(std::size_t) peaks[(std::size_t) j]], 0.13, 0.30);
    int lo = 0, hi = 0;
    for (int i = 0; i < numPeaks; ++i)
    {
        const double e0 = peakErb[(std::size_t) i];
        while (lo < numPeaks && peakErb[(std::size_t) lo] < e0 - kNeighbourErb) ++lo;
        while (hi < numPeaks && peakErb[(std::size_t) hi] <= e0 + kNeighbourErb) ++hi;
        auto fit = [&] (int from, int to, double& intercept) {
            double s0 = 0, s1 = 0, s2 = 0, t0 = 0, t1 = 0;
            for (int j = from; j < to; ++j)
            {
                if (j == i) continue;
                // A neighbour describes the envelope only if its level is comparable (within 18-30 dB):
                // decaying noise 50 dB below the last partials of a series must not drag the line
                // down (diagnosed with analyser telemetry: 27 dB of false excess at 15.8 kHz).
                const double dl = std::abs ((double) peakLevel[(std::size_t) j] - peakLevel[(std::size_t) i]);
                const double w = peakWeight[(std::size_t) j] * (1.0 - smoothstep (dl, 18.0, 30.0));
                const double x = peakErb[(std::size_t) j] - e0, y = peakLevel[(std::size_t) j];
                s0 += w; s1 += w * x; s2 += w * x * x; t0 += w * y; t1 += w * x * y;
            }
            if (s0 < 1.5) // fewer than about two tonal neighbours: no evidence
                return false;
            const double det = s0 * s2 - s1 * s1;
            intercept = (std::abs (det) > 1.0e-9 * std::max (1.0, s0 * s2)) ? (t0 * s2 - s1 * t1) / det : t0 / s0;
            return true;
        };
        double intercept = 0.0;
        if (! fit (lo, hi, intercept)
            && ! fit (std::max (0, i - kMinNeighbours - 1), std::min (numPeaks, i + kMinNeighbours + 2), intercept))
            continue;
        const double excess = peakLevel[(std::size_t) i] - intercept;
        if (excess <= 0.0)
            continue;
        const int k0 = peaks[(std::size_t) i];
        for (int k = k0; k < bins; ++k)
        {
            const double d = (erbNum[(std::size_t) k] - e0) / sigma;
            if (d > 3.0) break;
            excessInst[(std::size_t) k] = std::max (excessInst[(std::size_t) k], (float) (excess * std::exp (-0.5 * d * d)));
        }
        for (int k = k0 - 1; k >= 0; --k)
        {
            const double d = (e0 - erbNum[(std::size_t) k]) / sigma;
            if (d > 3.0) break;
            excessInst[(std::size_t) k] = std::max (excessInst[(std::size_t) k], (float) (excess * std::exp (-0.5 * d * d)));
        }
    }
}

void SpectralAnalyzer::analyse (const float* framePower, double detail, double persistenceTauS) noexcept
{
    framesSeen += 1.0;
    const float aL = (float) aLevel;
    // Band levels of the unsmoothed spectrum (for flux), and time-smoothed level per bin.
    std::fill (bandDb.begin(), bandDb.end(), 0.0f);
    for (int k = 0; k < bins; ++k)
    {
        const float p = std::max (framePower[k], 1.0e-20f);
        bandDb[(std::size_t) bandOf[(std::size_t) k]] += p;
        power[(std::size_t) k] = p + aL * (power[(std::size_t) k] - p);
        level[(std::size_t) k] = (float) powerToDb (power[(std::size_t) k]);
    }

    // Onset strength: positive flux of ERB-band levels, relative to its running mean.
    double flux = 0.0;
    for (int b = 0; b < numBands; ++b)
    {
        const float db = (float) powerToDb (bandDb[(std::size_t) b]);
        if (db > -100.0f)
            flux += std::max (0.0f, db - prevBandDb[(std::size_t) b]);
        prevBandDb[(std::size_t) b] = db;
        bandDb[(std::size_t) b] = db;
    }
    flux /= std::max (1, numBands);
    fluxMean = flux + 0.97 * (fluxMean - flux);
    transientValue = smoothstep (flux - fluxMean, 0.8, 3.0);

    // Noise floor per bin: follows minima immediately, rises slowly.
    for (int k = 0; k < bins; ++k)
    {
        float& f = floor[(std::size_t) k];
        f = (level[(std::size_t) k] < f || framesSeen < 2.0) ? level[(std::size_t) k] : f + (float) aFloorRise;
    }

    // Tonality per ERB neighbourhood: 1 - flatness, with flatness = geometric / arithmetic mean of the
    // smoothed power over a 1-ERB Gaussian neighbourhood.
    for (int k = 0; k < bins; ++k)
        scratch[(std::size_t) k] = (float) std::log (std::max (power[(std::size_t) k], 1.0e-20f));
    kernelTonality.apply (scratch.data(), tonal.data());          // mean log power
    kernelTonality.apply (power.data(), scratch.data());          // mean linear power
    for (int k = 0; k < bins; ++k)
    {
        const double flatness = std::exp ((double) tonal[(std::size_t) k]) / std::max ((double) scratch[(std::size_t) k], 1.0e-20);
        tonal[(std::size_t) k] = (float) clamp01 (1.0 - flatness);
    }

    // Presence: programme rather than background. Tonal bins only need to be above an absolute level
    // (-110 .. -90 dBFS sine-equivalent per bin); noise-like bins must also stand above their own slow minimum,
    // so steady background hiss is never processed, while a stationary partial (whose minimum equals
    // its level) still is.
    for (int k = 0; k < bins; ++k)
    {
        const double abs = smoothstep (level[(std::size_t) k] - fullScale, -110.0, -90.0);
        const double t = tonal[(std::size_t) k];
        const double aboveFloor = smoothstep (level[(std::size_t) k] - floor[(std::size_t) k], 3.0, 9.0);
        presenceValue[(std::size_t) k] = (float) (abs * (t + (1.0 - t) * aboveFloor));
    }

    findPeaks();
    computeExcess (detail);
    // Random peaks of noise (fricatives, cymbals, hiss) are not resonances: weight the excess by the
    // tonality of its neighbourhood. Measured (N = 2048, 48 kHz): white and pink noise 0.08-0.12, a
    // +12 dB Q15 resonance in pink noise 0.37, a harmonic tone 0.97 -> weight S(tonal; 0.13, 0.30).
    // Found with the UI test signal: sibilant bursts produced up to 8 dB of reduction at random
    // high frequencies.
    for (int k = 0; k < bins; ++k)
        excessInst[(std::size_t) k] *= (float) smoothstep (tonal[(std::size_t) k], 0.13, 0.30);

    // Persistence: one-pole average of the instantaneous excess.
    const float aP = (float) onePoleCoefficient (std::max (0.02, persistenceTauS), frameRate);
    for (int k = 0; k < bins; ++k)
    {
        const float x = excessInst[(std::size_t) k];
        excessPers[(std::size_t) k] = x + aP * (excessPers[(std::size_t) k] - x);
    }

    // Frame descriptors: HF band level and reference, brightness (HF vs body), sibilance.
    double pHf = 0, pSib = 0, pRef = 0, logSib = 0;
    for (int k = kHfLo; k <= kHfHi; ++k) pHf += power[(std::size_t) k];
    for (int k = kRefLo; k <= kRefHi; ++k) pRef += power[(std::size_t) k];
    for (int k = kSibLo; k <= kSibHi; ++k)
    {
        const double p = std::max (framePower[k], 1.0e-20f);
        pSib += p;
        logSib += std::log (p);
    }
    const int nSib = kSibHi - kSibLo + 1;
    hfLevel = powerToDb (pHf);
    const double aRef = (hfLevel > hfRef) ? onePoleCoefficient (3.0, frameRate) : onePoleCoefficient (1.0, frameRate);
    hfRef = (framesSeen < 2.0) ? hfLevel : hfLevel + aRef * (hfRef - hfLevel);
    brightness = powerToDb (pHf) - powerToDb (pRef);
    double pAll = 0;
    for (int k = kLow; k <= kHigh; ++k) pAll += std::max (framePower[k], 1.0e-20f);
    const double share = pSib / std::max (pAll, 1.0e-20);
    const double flat = std::exp (logSib / nSib) / std::max (pSib / nSib, 1.0e-20);
    sibilanceValue = smoothstep (share, 0.25, 0.6) * smoothstep (flat, 0.15, 0.4);
}
} // namespace spectrair

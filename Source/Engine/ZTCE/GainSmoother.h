#pragma once

#include "DSP/Core/MathUtils.h"
#include "Engine/ZTCE/ErbKernel.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace spectrair
{
/** ZTCE - ZYGOTE Temporal Coherence Engine for one gain curve (dB, >= 0 for reductions):
      1. frequency smoothing of the target with a Gaussian of 0.25 ERB (no isolated bins: the
         applied filter stays short in time, which limits time aliasing of the STFT product);
      2. per-bin one-pole smoothing in dB with separate attack (gain moving away from 0 dB) and
         release, frequency dependent: tau(f) = tau(1 kHz) * clamp((1 kHz / f)^0.35, 0.5, 2),
         i.e. faster at high frequencies, slower at low ones (a low-frequency period is long);
      3. a per-frame slew limit (dB per second) against fast flutter.
    Allocation-free after prepare(). */
class GainSmoother
{
public:
    void prepare (int numBins, double sampleRate, int fftSize, int hop)
    {
        n = numBins;
        frameRate = sampleRate / hop;
        kernel.prepare (numBins, sampleRate, fftSize, 0.25, 0.8);
        target.assign ((std::size_t) n, 0.0f);
        state.assign ((std::size_t) n, 0.0f);
        tauScale.resize ((std::size_t) n);
        const double df = sampleRate / fftSize;
        for (int k = 0; k < n; ++k)
            tauScale[(std::size_t) k] = (float) std::clamp (std::pow (1000.0 / std::max (k * df, 20.0), 0.35), 0.5, 2.0);
        aAtt.assign ((std::size_t) n, 0.0f);
        aRel.assign ((std::size_t) n, 0.0f);
        cachedAtt = cachedRel = -1.0;
        reset();
    }

    void reset() noexcept { std::fill (state.begin(), state.end(), 0.0f); }

    /** attackScale / releaseScale: optional per-bin multipliers (user bands); pass changed = true when their
        content differs from the last call. */
    void setTimes (double attackMs, double releaseMs, const float* attackScale = nullptr, const float* releaseScale = nullptr, bool changed = false) noexcept
    {
        if (attackMs == cachedAtt && releaseMs == cachedRel && ! changed)
            return;
        cachedAtt = attackMs;
        cachedRel = releaseMs;
        for (int k = 0; k < n; ++k)
        {
            const double sa = attackScale != nullptr ? attackScale[k] : 1.0, sr = releaseScale != nullptr ? releaseScale[k] : 1.0;
            aAtt[(std::size_t) k] = (float) onePoleCoefficient (std::max (0.5, attackMs * sa) * 1.0e-3 * tauScale[(std::size_t) k], frameRate);
            aRel[(std::size_t) k] = (float) onePoleCoefficient (std::max (1.0, releaseMs * sr) * 1.0e-3 * tauScale[(std::size_t) k], frameRate);
        }
    }

    /** rawDb: target curve (|dB|, magnitude of the change). Returns the smoothed curve. */
    const float* process (const float* rawDb, double maxSlewDbPerS) noexcept
    {
        kernel.apply (rawDb, target.data());
        const float maxStep = (float) (maxSlewDbPerS / frameRate);
        for (int k = 0; k < n; ++k)
        {
            const float t = target[(std::size_t) k];
            float& y = state[(std::size_t) k];
            const float a = (t > y) ? aAtt[(std::size_t) k] : aRel[(std::size_t) k];
            const float next = t + a * (y - t);
            y += std::clamp (next - y, -maxStep, maxStep);
        }
        return state.data();
    }

    [[nodiscard]] const float* current() const noexcept { return state.data(); }

private:
    int n = 0;
    double frameRate = 1.0, cachedAtt = -1.0, cachedRel = -1.0;
    ErbKernel kernel;
    std::vector<float> target, state, tauScale, aAtt, aRel;
};
} // namespace spectrair

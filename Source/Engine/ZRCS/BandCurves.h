#pragma once

#include "DSP/Core/MathUtils.h"
#include "Engine/EngineSettings.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace spectrair
{
/** The user's bands and the tilted Max Cut as curves over the bins of one analyser.

      w_b(f)  = exp(-0.5 (log2(f / f_b) / s_b)^2), s_b = width / 2.355     (width: octaves at half height)
      offset  = sum_b w_b sens_b             dB taken off the detection threshold (positive: more sensitive)
      depth   = prod_b (1 + w_b (depth_b - 1))          multiplies the cut, 0..2 per band
      attack  = prod_b attack_b^w_b, release likewise   multiply the global times, 1/4..4 per band
      maxCut  = clamp(Max Cut + tilt log2(f / 1 kHz), 0, 24) dB
    Recomputed only when a value changes (a few exponentials per bin). */
class BandCurves
{
public:
    void prepare (int numBins, double binHz)
    {
        n = numBins;
        log2Hz.resize ((std::size_t) n);
        for (int k = 0; k < n; ++k)
            log2Hz[(std::size_t) k] = (float) std::log2 (std::max (k * binHz, 1.0));
        for (auto* v : { &offset, &listen })
            v->assign ((std::size_t) n, 0.0f);
        for (auto* v : { &depth, &attack, &release, &maxCut })
            v->assign ((std::size_t) n, 1.0f);
        valid = false;
    }

    /** Returns true when the curves changed. */
    bool update (const EngineSettings& s) noexcept
    {
        if (valid && s.bands == bands && s.maxCutDb == cut && s.maxCutTiltDbPerOct == tilt && s.listenBand == listenIndex)
            return false;
        valid = true;
        bands = s.bands;
        cut = s.maxCutDb;
        tilt = s.maxCutTiltDbPerOct;
        listenIndex = s.listenBand;
        std::fill (offset.begin(), offset.end(), 0.0f);
        std::fill (listen.begin(), listen.end(), 0.0f);
        for (auto* v : { &depth, &attack, &release })
            std::fill (v->begin(), v->end(), 1.0f);
        for (int k = 0; k < n; ++k)
            maxCut[(std::size_t) k] = (float) std::clamp (cut + tilt * (log2Hz[(std::size_t) k] - 9.9657843), 0.0, 24.0);
        for (std::size_t b = 0; b < bands.size(); ++b)
        {
            const BandSettings& band = bands[b];
            const bool listened = (int) b + 1 == listenIndex;
            if (! band.on && ! listened)
                continue;
            const double centre = std::log2 (std::max (band.hz, 10.0)), sigma = std::max (band.widthOct, 0.05) / 2.355;
            const double lnAttack = std::log (std::clamp (band.attack, 0.25, 4.0)), lnRelease = std::log (std::clamp (band.release, 0.25, 4.0));
            for (int k = 1; k < n; ++k)
            {
                const double x = (log2Hz[(std::size_t) k] - centre) / sigma;
                if (std::abs (x) > 4.0)
                    continue;
                const double w = std::exp (-0.5 * x * x);
                if (listened)
                    listen[(std::size_t) k] = (float) w;
                if (! band.on)
                    continue;
                offset[(std::size_t) k] += (float) (w * band.sensDb);
                depth[(std::size_t) k] *= (float) (1.0 + w * (std::clamp (band.depth, 0.0, 2.0) - 1.0));
                attack[(std::size_t) k] *= (float) std::exp (w * lnAttack);
                release[(std::size_t) k] *= (float) std::exp (w * lnRelease);
            }
        }
        return true;
    }

    [[nodiscard]] const float* thresholdOffsetDb() const noexcept { return offset.data(); }
    [[nodiscard]] const float* depthScale() const noexcept { return depth.data(); }
    [[nodiscard]] const float* attackScale() const noexcept { return attack.data(); }
    [[nodiscard]] const float* releaseScale() const noexcept { return release.data(); }
    [[nodiscard]] const float* maxCutDb() const noexcept { return maxCut.data(); }
    /** Window of the band being listened to (0 everywhere when none is). */
    [[nodiscard]] const float* listenWeight() const noexcept { return listen.data(); }

private:
    int n = 0, listenIndex = 0;
    bool valid = false;
    double cut = 0.0, tilt = 0.0;
    BandArray bands {};
    std::vector<float> log2Hz, offset, depth, attack, release, maxCut, listen;
};
} // namespace spectrair

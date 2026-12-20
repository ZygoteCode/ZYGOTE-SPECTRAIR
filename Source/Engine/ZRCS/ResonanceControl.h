#pragma once

#include "DSP/Core/MathUtils.h"
#include "Engine/EngineSettings.h"
#include "Engine/ZAPE/SpectralAnalyzer.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
/** ZRCS - ZYGOTE Resonance Control System: target reduction per bin (dB, >= 0) from the analysis.

      s(k)   = (1 - sel) Xi(k) + sel Xp(k)                       resonance evidence (dB of excess)
      th(k)  = th0(sensitivity) - tilt * log2(f / 1 kHz)         threshold (soft mode: relative only)
      r(k)   = 1.5 depth * knee(s - th)                          knee: quadratic, 3 dB (soft) / 0.5 dB (hard)
      r(k)  *= range(f) * presence(k) * (1 - tp * transient) * (1 - cp * moving(k)) * (1 - cp/2 * identity(f))
               moving(k) = 1 - Xp/Xi (a peak that does not persist at its frequency: formant, transient)
               identity(f): 150 Hz - 3 kHz (vowel formant region), weighted by half
      r(k)   = min(r(k) + deEss(k), maxCut)        deEss: De-Ess control x sibilance x HF excess, 4-11 kHz

    Hard mode additionally requires the bin level to exceed a fixed absolute threshold, so it reacts to
    level like a classic dynamic EQ; soft mode is level-independent (the evidence is a level difference). */
class ResonanceControl
{
public:
    static double threshold0 (double sensitivity) noexcept { return 9.0 - 7.5 * clamp01 (sensitivity); }

    static void computeTargets (const SpectralAnalyzer& a, const EngineSettings& s, float* reductionDb) noexcept
    {
        const int n = a.numBins();
        const double df = a.binHz();
        const double sel = clamp01 (s.selectivity);
        const double th0 = threshold0 (s.sensitivity);
        const double knee = (s.detection == DetectionMode::Soft) ? 3.0 : 0.5;
        // Depth 0..1 removes 0..1.5 times the excess above threshold (capped by Max Cut): the measured
        // excess of a resonance underestimates its true lift because its skirt also lifts the neighbours.
        const double depth = 1.5 * clamp01 (s.depth) * clamp01 (s.amount);
        const double tp = clamp01 (s.transientProtection) * a.transient();
        const double cp = clamp01 (s.characterPreservation);
        const double sp = clamp01 (s.deEss) * a.sibilance();
        const double hfExcess = std::clamp (a.hfLevelDb() - a.hfReferenceDb() - 2.0, 0.0, 12.0);
        const float* xi = a.instantExcessDb();
        const float* xp = a.persistentExcessDb();
        const float* L = a.levelDb();
        const float* pres = a.presence();
        const float* lf = a.log2Frequency();
        const double fsDb = a.fullScaleDb();
        for (int k = 0; k < n; ++k)
        {
            const double f = std::max (k * df, 1.0);
            const double range = smoothstep (f, s.lowHz / 1.41, s.lowHz) * (1.0 - smoothstep (f, s.highHz, s.highHz * 1.41));
            if (range <= 0.0 || depth <= 0.0)
            {
                reductionDb[k] = 0.0f;
                continue;
            }
            const double evidence = (1.0 - sel) * xi[k] + sel * xp[k];
            const double th = th0 - s.tiltDbPerOct * lf[k];
            const double over = evidence - th;
            double r;
            if (over <= -0.5 * knee) r = 0.0;
            else if (over >= 0.5 * knee) r = over;
            else r = (over + 0.5 * knee) * (over + 0.5 * knee) / (2.0 * knee);
            r *= depth;
            if (s.detection == DetectionMode::Hard)
                r *= smoothstep (L[k] - fsDb, -48.0, -36.0); // fixed absolute threshold, like a dynamic EQ
            // Never process background: presence combines an absolute gate and, for noise-like bins,
            // the distance from their own slow minimum (SpectralAnalyzer::analyse).
            r *= range * pres[k];
            // Transient protection and character preservation (identity region and moving peaks).
            const double identity = smoothstep (f, 120.0, 220.0) * (1.0 - smoothstep (f, 2200.0, 3500.0));
            const double moving = clamp01 (1.0 - xp[k] / std::max (0.5f, xi[k]));
            r *= (1.0 - tp) * (1.0 - cp * moving) * (1.0 - 0.5 * cp * identity);
            // Sibilance-sensitive attenuation: broadband 4-11 kHz reduction on loud sibilant frames.
            const double sibBand = smoothstep (f, 3200.0, 4500.0) * (1.0 - smoothstep (f, 11000.0, 14000.0));
            r += 0.75 * sp * hfExcess * sibBand * range * clamp01 (s.amount);
            reductionDb[k] = (float) std::min (r, s.maxCutDb);
        }
    }
};
} // namespace spectrair

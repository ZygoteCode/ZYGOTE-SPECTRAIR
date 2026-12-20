#pragma once

#include "DSP/Core/MathUtils.h"
#include "Engine/EngineSettings.h"
#include "Engine/ZAPE/SpectralAnalyzer.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
/** ZHRE (spectral envelope enhancement) driven by ZAPEI (adaptive perceptual enhancement intelligence).

      base(f)  = ceiling * [ midAir * exp(-0.5 (log2(f / 5 kHz) / 0.7)^2)
                           + highAir * S(log2 f; log2 8 kHz, log2 14 kHz) ]
      E(k)     = base(f) * level * presence(k) * bright * sib * amount,  capped at the ceiling

      level    = 1 - 0.7 dyn S(hfLevel - hfRef; -6, 6)       quiet detail up, loud peaks much less
      presence(k)  programme rather than background (SpectralAnalyzer): never lift the noise floor
      bright   = 1 - 0.8 S(brightness; -14, -4) dB            an already bright source gets less
      sib      = 1 - sibilanceProtection * sibilance           no lift on sibilant frames

    The lift is a slowly varying gain on the existing spectrum, so it adds no new frequencies; new
    harmonics come only from the band-limited exciter (HarmonicExciter). */
class SpectralAir
{
public:
    /** Frame-level ZAPEI factor (0..1) shared by the spectral lift and the exciter. */
    static double adaptiveScale (const SpectralAnalyzer& a, const EngineSettings& s) noexcept
    {
        const double level = 1.0 - 0.7 * clamp01 (s.dynamicEnhance) * smoothstep (a.hfLevelDb() - a.hfReferenceDb(), -6.0, 6.0);
        const double bright = 1.0 - 0.8 * smoothstep (a.brightnessDb(), -14.0, -4.0);
        const double sib = 1.0 - clamp01 (s.sibilanceProtection) * a.sibilance();
        return clamp01 (level * bright * sib);
    }

    static void computeTargets (const SpectralAnalyzer& a, const EngineSettings& s, double scale, float* enhanceDb) noexcept
    {
        const int n = a.numBins();
        const double df = a.binHz();
        const double ceiling = std::max (0.0, s.enhanceCeilingDb);
        const double mid = clamp01 (s.midAir), high = clamp01 (s.highAir);
        const float* pres = a.presence();
        const float* lf = a.log2Frequency();   // log2(f / 1 kHz)
        const double l5 = std::log2 (5.0), l8 = std::log2 (8.0), l14 = std::log2 (14.0);
        const double global = scale * clamp01 (s.amount);
        const double fs = df * 2.0 * (n - 1);
        for (int k = 0; k < n; ++k)
        {
            const double f = std::max (k * df, 1.0);
            const double z = (lf[k] - l5) / 0.7;
            const double bell = (std::abs (z) < 4.0) ? fastExp2 ((float) (-0.7213475 * z * z)) : 0.0; // exp(-z^2/2)
            const double base = ceiling * (mid * bell + high * smoothstep (lf[k], l8, l14));
            if (base <= 1.0e-6 || global <= 0.0)
            {
                enhanceDb[k] = 0.0f;
                continue;
            }
            // No lift near Nyquist (taper 0.40 -> 0.45 fs) and never on background noise.
            const double e = base * global * pres[k] * (1.0 - smoothstep (f, 0.40 * fs, 0.45 * fs));
            enhanceDb[k] = (float) std::min (e, ceiling);
        }
    }
};
} // namespace spectrair

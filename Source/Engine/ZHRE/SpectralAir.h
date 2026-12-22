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
    /** Frame-level ZAPEI factor (0..1) of the spectral lift (lift) or of the exciter (lift = false: as in v0.4 in every
        algorithm; the v0.5 guards made the generator louder at the same Harmonic Density). */
    static double adaptiveScale (const SpectralAnalyzer& a, const EngineSettings& s, bool lift = true) noexcept
    {
        const double level = 1.0 - 0.7 * clamp01 (s.dynamicEnhance) * smoothstep (a.hfLevelDb() - a.hfReferenceDb(), -6.0, 6.0);
        const double sib = 1.0 - clamp01 (s.sibilanceProtection) * a.sibilance();
        if (lift && s.algorithm >= 5)
        {
            // v0.5: a bright source still gets less, but at least 40 % (v0.4: 20 %), and the guards no longer multiply:
            // the stricter of level and brightness decides (0.2 x 0.7 x 0.9 left a twelfth of the ceiling).
            const double bright = 1.0 - 0.6 * smoothstep (a.brightnessDb(), -10.0, 0.0);
            return clamp01 (std::min (level, bright) * sib);
        }
        const double bright = 1.0 - 0.8 * smoothstep (a.brightnessDb(), -14.0, -4.0);
        return clamp01 (level * bright * sib);
    }

    static void computeTargets (const SpectralAnalyzer& a, const EngineSettings& s, double scale, float* enhanceDb) noexcept
    {
        const int n = a.numBins();
        const double df = a.binHz();
        const double ceiling = std::max (0.0, s.enhanceCeilingDb);
        const double mid = clamp01 (s.midAir), high = clamp01 (s.highAir);
        const float* pres = a.presence();
        const float* tonality = a.tonality();
        const float* levelDb = a.levelDb();
        const float* floorDb = a.floorDb();
        const float* lf = a.log2Frequency();   // log2(f / 1 kHz)
        const double l5 = std::log2 (5.0), l8 = std::log2 (8.0), l14 = std::log2 (14.0);
        // v0.5: Mid Air sits at 7 kHz, steep below (0.35 octave) and wide above (0.9), High Air rises from 7 to 11 kHz:
        // the lift lands where the air of a voice is (8-16 kHz), hardly on the presence band (2-5 kHz). The bell at 5
        // kHz of v0.4 put 0.62 of its height on 2-5 kHz and only 0.28 on 8-16 kHz.
        // Mid Air Focus moves the bell (5 kHz: the presence of a voice, what Mid Air was until v0.4); High Air stays.
        const bool v5 = s.algorithm >= 5;
        const double l7 = std::log2 (7.0), l11 = std::log2 (11.0);
        const double lMid = std::log2 (std::clamp (s.midAirHz, 1000.0, 16000.0) / 1000.0);
        // v0.5 keeps the brightness guard of v0.4 for the noise-like part of each bin: hiss is bright, and its floor can
        // lag behind it (after digital silence); the partials of a voice get the new range.
        const double brightNoise = 1.0 - 0.8 * smoothstep (a.brightnessDb(), -14.0, -4.0);
        const double global = scale * clamp01 (s.amount);
        const double fs = df * 2.0 * (n - 1);
        for (int k = 0; k < n; ++k)
        {
            const double f = std::max (k * df, 1.0);
            const double z = v5 ? (lf[k] - lMid) / (lf[k] < lMid ? 0.35 : 0.9) : (lf[k] - l5) / 0.7;
            const double bell = (std::abs (z) < 4.0) ? fastExp2 ((float) (-0.7213475 * z * z)) : 0.0; // exp(-z^2/2)
            const double shelf = v5 ? smoothstep (lf[k], l7, l11) : smoothstep (lf[k], l8, l14);
            const double base = ceiling * (mid * bell + high * shelf);
            if (base <= 1.0e-6 || global <= 0.0)
            {
                enhanceDb[k] = 0.0f;
                continue;
            }
            // No lift near Nyquist (taper 0.40 -> 0.45 fs) and never on background noise.
            double e = base * global * pres[k] * (1.0 - smoothstep (f, 0.40 * fs, 0.45 * fs));
            if (v5) // v0.5 noise guard: a noise-like bin gets air only well above its floor (full from 12 dB), and as in v0.4
            {
                const double t = tonality[k];
                e *= t + (1.0 - t) * smoothstep (levelDb[k] - floorDb[k], 3.0, 12.0) * brightNoise;
            }
            enhanceDb[k] = (float) std::min (e, ceiling);
        }
    }
};
} // namespace spectrair

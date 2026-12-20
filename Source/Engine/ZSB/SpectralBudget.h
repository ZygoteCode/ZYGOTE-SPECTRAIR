#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace spectrair
{
/** ZSB - ZYGOTE Spectral Budget (docs/mathematics/dsp_formulation.md §7).

    Transformation vector, normalised by reference scales s_i:
      d = [ D_res / 3 dB, D_bright / 2 dB, D_harm / 0.1, D_trans / 2 dB, D_stereo / 1.5 dB ]
        D_res    energy-weighted mean reduction (dB)
        D_bright |change of the 2-16 kHz energy share| (dB) caused by all spectral gains
        D_harm   generated-harmonics amplitude relative to the signal (ratio)
        D_trans  reduction applied in onset frames (dB, weighted by onset strength)
        D_stereo mean |reduction L - reduction R| (dB)
    Cost J = d^T W d, W = diag(1, 1, 1, 1.5, 1.5) with W_res,bright = W_bright,res = 0.3.

    The cost is a coordination constraint, not a quality measure: when J exceeds the budget J_max,
    the engine scales the enhancement first (lambda_e) and, if that is not enough, the reduction
    (lambda_r), so that the total transformation stays within what the user allowed. */
class SpectralBudget
{
public:
    using Vec = std::array<double, 5>;

    static double cost (const Vec& d) noexcept
    {
        static constexpr double w[5][5] = { { 1.0, 0.3, 0.0, 0.0, 0.0 },
                                            { 0.3, 1.0, 0.0, 0.0, 0.0 },
                                            { 0.0, 0.0, 1.0, 0.0, 0.0 },
                                            { 0.0, 0.0, 0.0, 1.5, 0.0 },
                                            { 0.0, 0.0, 0.0, 0.0, 1.5 } };
        double j = 0.0;
        for (int i = 0; i < 5; ++i)
            for (int k = 0; k < 5; ++k)
                j += d[(std::size_t) i] * w[i][k] * d[(std::size_t) k];
        return j;
    }

    static Vec normalise (double dRes, double dBright, double dHarm, double dTrans, double dStereo) noexcept
    {
        return { dRes / 3.0, dBright / 2.0, dHarm / 0.1, dTrans / 2.0, dStereo / 1.5 };
    }

    /** Budget from the 0..1 control: J_max = 0.25 + 9 b^2; b >= 0.999 means unlimited. */
    static double maxCost (double budget01, double modeScale) noexcept
    {
        if (budget01 >= 0.999)
            return 1.0e9;
        return (0.25 + 9.0 * budget01 * budget01) * modeScale;
    }
};
} // namespace spectrair

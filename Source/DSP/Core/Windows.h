#pragma once

#include "DSP/Core/MathUtils.h"

#include <cmath>
#include <vector>

namespace spectrair
{
/** Periodic Hann window, w[n] = 0.5 - 0.5 cos(2 pi n / N): satisfies COLA for hops N/2, N/4, ... */
inline void makeHann (std::vector<float>& w, int n)
{
    w.resize ((std::size_t) n);
    for (int i = 0; i < n; ++i)
        w[(std::size_t) i] = (float) (0.5 - 0.5 * std::cos (kTwoPi * i / n));
}

/** Square root of the periodic Hann window: used for both analysis and synthesis, so their
    product is a Hann window (weighted overlap-add with perfect reconstruction for hop <= N/2). */
inline void makeSqrtHann (std::vector<float>& w, int n)
{
    makeHann (w, n);
    for (auto& v : w)
        v = std::sqrt (std::max (v, 0.0f));
}

/** A long Hann rise and a short Hann fall towards the newest sample (`fall` samples): the resolution of a long
    window with the reaction time of a shorter one. Its mean is 0.5, the mean of its square 0.375, as for Hann. */
inline void makeAsymmetricHann (std::vector<float>& w, int n, int fall)
{
    w.resize ((std::size_t) n);
    const int rise = n - fall;
    for (int i = 0; i < n; ++i)
        w[(std::size_t) i] = (float) (i < rise ? 0.5 - 0.5 * std::cos (kPi * (i + 0.5) / rise)
                                               : 0.5 + 0.5 * std::cos (kPi * (i - rise + 0.5) / fall));
}
} // namespace spectrair

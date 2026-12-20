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
} // namespace spectrair

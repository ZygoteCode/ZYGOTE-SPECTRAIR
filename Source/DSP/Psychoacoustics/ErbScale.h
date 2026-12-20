#pragma once

#include <cmath>
#include <vector>

namespace spectrair
{
/** Frequency scales used to lay out perceptual analysis bands. They are references for band
    widths, not complete models of hearing (docs/mathematics/dsp_formulation.md).

    ERB (Glasberg & Moore 1990):   ERB(f) = 24.7 (4.37 f / 1000 + 1)   [Hz]
    ERB-number (Cam):              E(f)   = 21.4 log10(4.37 f / 1000 + 1)
    Bark (Traunmuller 1990):       z      = 26.81 f / (1960 + f) - 0.53, with the low/high corrections
    Mel (O'Shaughnessy 1987):      m      = 2595 log10(1 + f / 700) */
namespace erb
{
[[nodiscard]] inline double bandwidthHz (double f) noexcept { return 24.7 * (4.37 * f / 1000.0 + 1.0); }
[[nodiscard]] inline double numberFromHz (double f) noexcept { return 21.4 * std::log10 (4.37 * f / 1000.0 + 1.0); }
[[nodiscard]] inline double hzFromNumber (double e) noexcept { return (std::pow (10.0, e / 21.4) - 1.0) * 1000.0 / 4.37; }

/** Band centres from fLow to fHigh spaced by `step` ERB numbers (step = 1: one band per ERB). */
inline std::vector<double> centres (double fLow, double fHigh, double step)
{
    std::vector<double> c;
    for (double e = numberFromHz (fLow); e <= numberFromHz (fHigh) + 1.0e-9; e += step)
        c.push_back (hzFromNumber (e));
    return c;
}
} // namespace erb

[[nodiscard]] inline double barkFromHz (double f) noexcept
{
    double z = 26.81 * f / (1960.0 + f) - 0.53;
    if (z < 2.0)
        z += 0.15 * (2.0 - z);
    else if (z > 20.1)
        z += 0.22 * (z - 20.1);
    return z;
}

[[nodiscard]] inline double melFromHz (double f) noexcept { return 2595.0 * std::log10 (1.0 + f / 700.0); }
} // namespace spectrair

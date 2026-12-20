#pragma once

#include <algorithm>
#include <cmath>

namespace spectrair
{
inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kTwoPi = 2.0 * kPi;

/** Smallest power handled as a level: -200 dB. Keeps log() finite on silence. */
inline constexpr double kPowerFloor = 1.0e-20;

[[nodiscard]] inline double dbToGain (double db) noexcept { return std::pow (10.0, db / 20.0); }
[[nodiscard]] inline double gainToDb (double g) noexcept { return 20.0 * std::log10 (std::max (std::abs (g), 1.0e-10)); }
[[nodiscard]] inline double powerToDb (double p) noexcept { return 10.0 * std::log10 (std::max (p, kPowerFloor)); }
[[nodiscard]] inline double dbToPower (double db) noexcept { return std::pow (10.0, db / 10.0); }

[[nodiscard]] inline double clamp01 (double x) noexcept { return std::clamp (x, 0.0, 1.0); }

/** Hermite smoothstep: 0 below e0, 1 above e1, C1-continuous in between. */
[[nodiscard]] inline double smoothstep (double x, double e0, double e1) noexcept
{
    const double t = clamp01 ((x - e0) / (e1 - e0));
    return t * t * (3.0 - 2.0 * t);
}

/** Coefficient a of y += (1 - a)(x - y) for a time constant tau (seconds) at the given update rate. */
[[nodiscard]] inline double onePoleCoefficient (double tauSeconds, double updateRate) noexcept
{
    if (tauSeconds <= 0.0 || updateRate <= 0.0)
        return 0.0;
    return std::exp (-1.0 / (tauSeconds * updateRate));
}

[[nodiscard]] inline bool isPowerOfTwo (int n) noexcept { return n > 0 && (n & (n - 1)) == 0; }
} // namespace spectrair

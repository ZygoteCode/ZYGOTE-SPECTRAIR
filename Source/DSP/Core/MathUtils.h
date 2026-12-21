#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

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

/** log2 for analysis statistics: exponent from the float bits plus a degree-6 Chebyshev-node fit of
    log2(m) on m in [1, 2) (max error 2.1e-6, i.e. 6e-6 dB in level terms; verified offline). Positive
    finite inputs only. (A first version used wrong coefficients with 0.3 units of error, which made the
    analysis depend on the input level: found by the level-independence test.) */
[[nodiscard]] inline float fastLog2 (float x) noexcept
{
    std::uint32_t bits;
    std::memcpy (&bits, &x, sizeof bits);
    const float e = (float) ((int) ((bits >> 23) & 0xff) - 127);
    bits = (bits & 0x007fffffu) | 0x3f800000u;
    float m;
    std::memcpy (&m, &bits, sizeof m);
    const float t = m - 1.0f;
    return e + (2.12374089e-06f + t * (1.44247531f + t * (-0.717557872f + t * (0.455527088f + t * (-0.274623258f + t * (0.119298238f - 0.0251232033f * t))))));
}

/** 10 log10(p) for analysis (fast, floored at -200 dB). */
[[nodiscard]] inline float fastPowerToDb (float p) noexcept { return 3.0102999566f * fastLog2 (std::max (p, 1.0e-20f)); }

/** 2^x for analysis statistics (degree-5 fit of 2^f on [0, 1), relative error 1.1e-7; |x| < 126). */
[[nodiscard]] inline float fastExp2 (float x) noexcept
{
    x = std::clamp (x, -126.0f, 126.0f);
    int i = (int) x;            // floor without a library call (SSE2 has no rounding instruction)
    i -= (x < (float) i) ? 1 : 0;
    const float f = x - (float) i;
    const float p = 0.999999896f + f * (0.69315462f + f * (0.24014077f + f * (0.0558632827f + f * (0.00894621467f + f * 0.00189510729f))));
    std::uint32_t bits = (std::uint32_t) (i + 127) << 23;
    float sc;
    std::memcpy (&sc, &bits, sizeof sc);
    return sc * p;
}
} // namespace spectrair

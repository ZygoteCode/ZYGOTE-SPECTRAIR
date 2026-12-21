#pragma once

#include "DSP/Core/MathUtils.h"

#include <cmath>

namespace spectrair
{
/** Second-order IIR section in transposed direct form II (double precision state), with the
    RBJ "Audio EQ Cookbook" designs. Used for band splitting, sidechain filters and test signals. */
class Biquad
{
public:
    enum class Type { LowPass, HighPass, BandPass, Peak, LowShelf, HighShelf };

    void setCoefficients (double b0_, double b1_, double b2_, double a0, double a1_, double a2_) noexcept
    {
        b0 = b0_ / a0; b1 = b1_ / a0; b2 = b2_ / a0; a1 = a1_ / a0; a2 = a2_ / a0;
    }

    /** f: centre / corner frequency (Hz), q: quality factor, gainDb: for Peak and shelves. */
    void design (Type type, double f, double q, double gainDb, double sampleRate) noexcept
    {
        f = std::clamp (f, 1.0, 0.49 * sampleRate);
        q = std::max (q, 1.0e-3);
        const double w0 = kTwoPi * f / sampleRate;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / (2.0 * q);
        const double A = std::pow (10.0, gainDb / 40.0);
        switch (type)
        {
            case Type::LowPass:  setCoefficients ((1 - cw) / 2, 1 - cw, (1 - cw) / 2, 1 + alpha, -2 * cw, 1 - alpha); break;
            case Type::HighPass: setCoefficients ((1 + cw) / 2, -(1 + cw), (1 + cw) / 2, 1 + alpha, -2 * cw, 1 - alpha); break;
            case Type::BandPass: setCoefficients (alpha, 0.0, -alpha, 1 + alpha, -2 * cw, 1 - alpha); break;
            case Type::Peak:     setCoefficients (1 + alpha * A, -2 * cw, 1 - alpha * A, 1 + alpha / A, -2 * cw, 1 - alpha / A); break;
            case Type::LowShelf:
            {
                const double s = 2.0 * std::sqrt (A) * alpha;
                setCoefficients (A * ((A + 1) - (A - 1) * cw + s), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - s),
                                 (A + 1) + (A - 1) * cw + s, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - s);
                break;
            }
            case Type::HighShelf:
            {
                const double s = 2.0 * std::sqrt (A) * alpha;
                setCoefficients (A * ((A + 1) + (A - 1) * cw + s), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - s),
                                 (A + 1) - (A - 1) * cw + s, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - s);
                break;
            }
        }
    }

    void reset() noexcept { z1 = z2 = 0.0; }

    struct Coefficients { double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0; };
    [[nodiscard]] Coefficients coefficients() const noexcept { return { b0, b1, b2, a1, a2 }; }

    [[nodiscard]] double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    /** |H(e^{jw})| at frequency f (Hz). */
    [[nodiscard]] double magnitude (double f, double sampleRate) const noexcept
    {
        const double w = kTwoPi * f / sampleRate;
        const double c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
        const double nr = b0 + b1 * c1 + b2 * c2, ni = -(b1 * s1 + b2 * s2);
        const double dr = 1.0 + a1 * c1 + a2 * c2, di = -(a1 * s1 + a2 * s2);
        return std::sqrt ((nr * nr + ni * ni) / (dr * dr + di * di));
    }

private:
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;
};
} // namespace spectrair

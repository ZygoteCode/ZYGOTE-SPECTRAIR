#pragma once

#include "DSP/Core/MathUtils.h"

namespace spectrair
{
/** One-pole exponential smoother for control values (parameter changes without zipper noise). */
class ExpSmoother
{
public:
    void prepare (double timeConstantSeconds, double updateRate) noexcept { a = onePoleCoefficient (timeConstantSeconds, updateRate); }
    void setImmediate (double v) noexcept { value = target = v; }
    void setTarget (double v) noexcept { target = v; }
    [[nodiscard]] double next() noexcept { value = target + a * (value - target); return value; }
    [[nodiscard]] double current() const noexcept { return value; }

private:
    double a = 0.0, value = 0.0, target = 0.0;
};
} // namespace spectrair

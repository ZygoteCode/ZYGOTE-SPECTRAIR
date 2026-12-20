#include "DSP/Core/MathUtils.h"
#include "DSP/Psychoacoustics/ErbScale.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace spectrair;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE ("ERB bandwidth and ERB number follow Glasberg and Moore (1990)", "[scales]")
{
    CHECK_THAT (erb::bandwidthHz (1000.0), WithinAbs (132.639, 1.0e-3));
    CHECK_THAT (erb::bandwidthHz (0.0), WithinAbs (24.7, 1.0e-9));
    CHECK_THAT (erb::numberFromHz (1000.0), WithinAbs (15.621, 1.0e-3));
    for (double f : { 50.0, 440.0, 1000.0, 4000.0, 16000.0 })
        CHECK_THAT (erb::hzFromNumber (erb::numberFromHz (f)), WithinRel (f, 1.0e-12));
    // 21.4 (log10(88.4) - log10(1.0874)) = 40.88 ERB numbers span 20 Hz to 20 kHz.
    CHECK_THAT (erb::numberFromHz (20000.0) - erb::numberFromHz (20.0), WithinAbs (40.875, 0.01));
}

TEST_CASE ("ERB-spaced centres are monotonic and one ERB apart", "[scales]")
{
    const auto c = erb::centres (50.0, 16000.0, 1.0);
    REQUIRE (c.size() > 30);
    for (std::size_t i = 1; i < c.size(); ++i)
    {
        REQUIRE (c[i] > c[i - 1]);
        CHECK_THAT (erb::numberFromHz (c[i]) - erb::numberFromHz (c[i - 1]), WithinAbs (1.0, 1.0e-9));
    }
}

TEST_CASE ("Bark and Mel scales take their reference values", "[scales]")
{
    CHECK_THAT (barkFromHz (1000.0), WithinAbs (8.53, 0.05));
    CHECK_THAT (melFromHz (1000.0), WithinAbs (1000.0, 0.5));
}

TEST_CASE ("Fast log2 and exp2 used by the analysis are accurate", "[scales]")
{
    double worstLog = 0.0, worstExp = 0.0;
    for (double x = 1.0e-12; x < 1.0e12; x *= 1.0137)
        worstLog = std::max (worstLog, std::abs ((double) fastLog2 ((float) x) - std::log2 ((double) (float) x)));
    for (double v = -60.0; v < 60.0; v += 0.0137)
        worstExp = std::max (worstExp, std::abs ((double) fastExp2 ((float) v) / std::exp2 ((double) (float) v) - 1.0));
    INFO ("worst log2 error " << worstLog << ", worst exp2 relative error " << worstExp);
    CHECK (worstLog < 1.0e-5);
    CHECK (worstExp < 1.0e-6);
}

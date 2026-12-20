#include "DSP/Core/Fft.h"
#include "DSP/Core/MathUtils.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <complex>
#include <random>
#include <vector>

using namespace spectrair;

namespace
{
std::vector<float> noise (int n, unsigned seed)
{
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> u (-1.0f, 1.0f);
    std::vector<float> x ((std::size_t) n);
    for (auto& v : x)
        v = u (rng);
    return x;
}
} // namespace

TEST_CASE ("Real FFT matches a direct DFT", "[fft]")
{
    const int order = GENERATE (2, 3, 5, 8, 10, 12);
    const int n = 1 << order;
    RealFft fft;
    fft.prepare (order);
    const auto x = noise (n, (unsigned) order);
    std::vector<std::complex<float>> spec ((std::size_t) fft.numBins());
    fft.forward (x.data(), spec.data());

    double maxErr = 0.0, maxMag = 0.0;
    for (int k = 0; k <= n / 2; ++k)
    {
        std::complex<double> ref (0.0, 0.0);
        for (int i = 0; i < n; ++i)
            ref += (double) x[(std::size_t) i] * std::polar (1.0, -kTwoPi * k * i / n);
        maxErr = std::max (maxErr, std::abs (ref - std::complex<double> (spec[(std::size_t) k])));
        maxMag = std::max (maxMag, std::abs (ref));
    }
    INFO ("N = " << n << ", max error " << maxErr << " (max |X| " << maxMag << ")");
    REQUIRE (maxErr < 2.0e-6 * n);
}

TEST_CASE ("Inverse real FFT reconstructs the input", "[fft]")
{
    const int order = GENERATE (2, 6, 9, 11, 13);
    const int n = 1 << order;
    RealFft fft;
    fft.prepare (order);
    const auto x = noise (n, 100u + (unsigned) order);
    std::vector<std::complex<float>> spec ((std::size_t) fft.numBins());
    std::vector<float> y ((std::size_t) n);
    fft.forward (x.data(), spec.data());
    fft.inverse (spec.data(), y.data());
    double maxErr = 0.0;
    for (int i = 0; i < n; ++i)
        maxErr = std::max (maxErr, (double) std::abs (x[(std::size_t) i] - y[(std::size_t) i]));
    INFO ("N = " << n << ", max error " << maxErr);
    REQUIRE (maxErr < 1.0e-5);
}

TEST_CASE ("Real FFT of a cosine puts its energy in one bin", "[fft]")
{
    const int order = 10, n = 1 << order, bin = 37;
    RealFft fft;
    fft.prepare (order);
    std::vector<float> x ((std::size_t) n);
    for (int i = 0; i < n; ++i)
        x[(std::size_t) i] = (float) std::cos (kTwoPi * bin * i / n);
    std::vector<std::complex<float>> spec ((std::size_t) fft.numBins());
    fft.forward (x.data(), spec.data());
    REQUIRE (std::abs (std::abs (spec[bin]) - n / 2.0f) < 1.0e-2f);
    for (int k = 0; k <= n / 2; ++k)
        if (k != bin)
            REQUIRE (std::abs (spec[(std::size_t) k]) < 1.0e-2f);
}

// The vectorised kernels against the portable ones (their definition), the FFT against a double-precision
// reference on every size and on both paths. On a CPU without AVX2 the comparisons are skipped.
#include "DSP/Core/Fft.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Simd/Kernels.h"
#include "Engine/ZHRE/HarmonicExciter.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <random>
#include <vector>

using namespace spectrair;

namespace
{
std::vector<float> uniform (int n, float lo, float hi, unsigned seed)
{
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> u (lo, hi);
    std::vector<float> x ((std::size_t) n);
    for (auto& v : x) v = u (rng);
    return x;
}
double worst (const std::vector<float>& a, const std::vector<float>& b)
{
    double d = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) d = std::max (d, (double) std::abs (a[i] - b[i]));
    return d;
}
using Complex = std::complex<double>;
std::vector<Complex> referenceFft (const std::vector<Complex>& x) // recursive radix 2, double precision
{
    const std::size_t n = x.size();
    if (n == 1) return x;
    std::vector<Complex> even (n / 2), odd (n / 2);
    for (std::size_t i = 0; i < n / 2; ++i) { even[i] = x[2 * i]; odd[i] = x[2 * i + 1]; }
    even = referenceFft (even);
    odd = referenceFft (odd);
    std::vector<Complex> y (n);
    for (std::size_t k = 0; k < n / 2; ++k)
    {
        const Complex t = std::polar (1.0, -kTwoPi * (double) k / (double) n) * odd[k];
        y[k] = even[k] + t;
        y[k + n / 2] = even[k] - t;
    }
    return y;
}
/** Forces the portable table while it lives. */
struct PortableOnly
{
    explicit PortableOnly (bool on) { simd::allowAvx2 (! on); }
    ~PortableOnly() { simd::allowAvx2 (true); }
};
} // namespace

TEST_CASE ("Real FFT is accurate to -120 dB on every size, on both paths", "[simd][fft]")
{
    const bool portable = GENERATE (false, true);
    if (! portable && simd::avx2Kernels() == nullptr)
        SKIP ("this CPU has no AVX2");
    const PortableOnly scope (portable);
    for (int order = 5; order <= 15; ++order)
    {
        const int n = 1 << order;
        RealFft fft;
        fft.prepare (order);
        const auto x = uniform (n, -1.0f, 1.0f, (unsigned) order);
        std::vector<Complex> xd (x.begin(), x.end());
        const auto ref = referenceFft (xd);
        std::vector<std::complex<float>> spectrum ((std::size_t) fft.numBins());
        fft.forward (x.data(), spectrum.data());
        double error = 0.0, energy = 0.0;
        for (int k = 0; k <= n / 2; ++k)
        {
            error += std::norm (ref[(std::size_t) k] - Complex (spectrum[(std::size_t) k]));
            energy += std::norm (ref[(std::size_t) k]);
        }
        std::vector<float> y ((std::size_t) n);
        fft.inverse (spectrum.data(), y.data());
        INFO (simd::kernels().name << ", N = " << n << ": error " << 10.0 * std::log10 (error / energy) << " dB, round trip " << worst (x, y));
        CHECK (10.0 * std::log10 (error / energy) < -120.0);
        CHECK (worst (x, y) < 2.0e-6);
    }
}

TEST_CASE ("AVX2 kernels agree with the portable ones", "[simd]")
{
    if (simd::avx2Kernels() == nullptr)
        SKIP ("this CPU has no AVX2");
    const auto& a = simd::portableKernels();
    const auto& b = *simd::avx2Kernels();
    for (int n : { 1, 3, 7, 8, 9, 16, 31, 64, 129, 1025 })
    {
        INFO ("n = " << n);
        const auto size = (std::size_t) n;
        for (int taps : { 1, 11, 12, 63, 64 })
        {
            const auto x = uniform (n + taps, -1.0f, 1.0f, 1), h = uniform (taps, -0.2f, 0.2f, 2);
            std::vector<float> ya (size), yb (size);
            a.fir (x.data(), h.data(), taps, ya.data(), n);
            b.fir (x.data(), h.data(), taps, yb.data(), n);
            CHECK (worst (ya, yb) < 1.0e-6);
        }
        {
            // Loud, quiet and constant stretches: the last take the small-difference branch.
            auto p0 = uniform (n, -4.0f, 4.0f, 3), p1 = uniform (n, -4.0f, 4.0f, 4);
            for (int i = n / 3; i < 2 * n / 3; ++i) p0[(std::size_t) i] = p1[(std::size_t) i] = 0.25f;
            for (double bias : { 0.0, 0.15, 0.6 })
            {
                const double tb = std::tanh (bias), slope = 1.0 - tb * tb, f0 = std::log (std::cosh (bias));
                std::vector<float> ya0 (size), ya1 (size), ra0 (size), ra1 (size), yb0 (size), yb1 (size), rb0 (size), rb1 (size);
                double ua = 0.0, Fa = f0, ub = 0.0, Fb = f0;
                a.shape (p0.data(), p1.data(), ya0.data(), ya1.data(), ra0.data(), ra1.data(), n, bias, tb, slope, ua, Fa);
                b.shape (p0.data(), p1.data(), yb0.data(), yb1.data(), rb0.data(), rb1.data(), n, bias, tb, slope, ub, Fb);
                CHECK (std::max ({ worst (ya0, yb0), worst (ya1, yb1), worst (ra0, rb0), worst (ra1, rb1) }) < 1.0e-6);
                CHECK (ua == ub);
                CHECK (std::abs (Fa - Fb) < 1.0e-14);
            }
        }
        {
            const auto level = uniform (n, -60.0f, 0.0f, 5), tonality = uniform (n, 0.0f, 1.0f, 6), quality = uniform (n, 0.0f, 1.0f, 7);
            std::vector<float> erb (size);
            for (int i = 0; i < n; ++i) erb[(std::size_t) i] = 10.0f + 0.01f * (float) i;
            const auto sa = a.neighbours (level.data(), erb.data(), tonality.data(), quality.data(), 0, n, -20.0f, 10.0f + 0.005f * (float) n, 0.5f);
            const auto sb = b.neighbours (level.data(), erb.data(), tonality.data(), quality.data(), 0, n, -20.0f, 10.0f + 0.005f * (float) n, 0.5f);
            const double tolerance = 1.0e-5 * (1.0 + n);
            for (auto m : { &simd::NeighbourSums::s0, &simd::NeighbourSums::s1, &simd::NeighbourSums::s2, &simd::NeighbourSums::t0,
                            &simd::NeighbourSums::t1, &simd::NeighbourSums::below, &simd::NeighbourSums::above })
                CHECK (std::abs (sa.*m - sb.*m) < 20.0 * tolerance);
        }
        {
            const auto target = uniform (n, 0.0f, 12.0f, 8), attack = uniform (n, 0.1f, 0.9f, 9), release = uniform (n, 0.5f, 0.99f, 10);
            auto ya = uniform (n, 0.0f, 12.0f, 11), yb = ya;
            a.follow (target.data(), ya.data(), attack.data(), release.data(), 1.5f, n);
            b.follow (target.data(), yb.data(), attack.data(), release.data(), 1.5f, n);
            CHECK (worst (ya, yb) < 3.0e-6);
        }
        {
            auto in = uniform (n, 0.0f, 1.0f, 12);
            in[0] = 0.0f;
            auto pa = uniform (n, 0.0f, 1.0f, 13), pb = pa;
            std::vector<float> la (size), lb (size);
            a.level (in.data(), pa.data(), la.data(), 0.3f, 0.7f, n);
            b.level (in.data(), pb.data(), lb.data(), 0.3f, 0.7f, n);
            CHECK (worst (pa, pb) < 1.0e-6);
            CHECK (worst (la, lb) < 3.0e-5);
        }
        {
            const auto lift = uniform (n, 0.0f, 12.0f, 14), cut = uniform (n, 0.0f, 24.0f, 15);
            auto xa = uniform (2 * n + 2, -1.0f, 1.0f, 16), xb = xa; // two values beyond the end must stay
            a.applyGain (xa.data(), lift.data(), cut.data(), n);
            b.applyGain (xb.data(), lift.data(), cut.data(), n);
            CHECK (worst (xa, xb) < 3.0e-6);
            CHECK (xb[2 * size] == xa[2 * size]);
        }
        {
            std::vector<float> position (size);
            for (int i = 0; i < n; ++i) position[(std::size_t) i] = 0.03f * (float) i;
            auto ya = uniform (n, 0.0f, 0.5f, 18), yb = ya;
            const int from = n / 5;
            a.spread (position.data(), ya.data(), from, n, 0.015f * (float) n, 1.0f / 0.3f, 7.0f);
            b.spread (position.data(), yb.data(), from, n, 0.015f * (float) n, 1.0f / 0.3f, 7.0f);
            CHECK (worst (ya, yb) < 3.0e-6);
            const auto x = uniform (n, -90.0f, -10.0f, 19);
            CHECK (a.highest (x.data(), n) == b.highest (x.data(), n));
        }
        {
            std::vector<int> starts, lengths, offsets;
            std::vector<float> weights;
            for (int k = 0; k < n; ++k)
            {
                starts.push_back (std::max (0, k - k % 17));
                lengths.push_back (1 + k % 33);
                offsets.push_back ((int) weights.size());
                const auto w = uniform (lengths.back(), 0.0f, 0.1f, (unsigned) k);
                weights.insert (weights.end(), w.begin(), w.end());
            }
            const auto in = uniform (n + 64, 0.0f, 12.0f, 17);
            std::vector<float> ya (size), yb (size);
            a.sparse (in.data(), ya.data(), starts.data(), lengths.data(), offsets.data(), weights.data(), n);
            b.sparse (in.data(), yb.data(), starts.data(), lengths.data(), offsets.data(), weights.data(), n);
            CHECK (worst (ya, yb) < 1.0e-5);
        }
    }
}

TEST_CASE ("The harmonic generator gives the same samples for every block size, on both paths", "[simd][exciter]")
{
    const bool portable = GENERATE (false, true);
    if (! portable && simd::avx2Kernels() == nullptr)
        SKIP ("this CPU has no AVX2");
    const PortableOnly scope (portable);
    const int n = 6000;
    auto x = uniform (n, -0.4f, 0.4f, 21);
    auto run = [&] (int block, bool useAvx2) {
        const PortableOnly inner (! useAvx2);
        HarmonicExciter e;
        e.prepare (48000.0, true);
        e.setParameters (0.7, 3000.0, 0.4);
        std::vector<float> y ((std::size_t) n), y2 ((std::size_t) n), x2 (x);
        for (auto& v : x2) v *= -0.5f; // the second channel must not touch the first
        for (int i = 0; i < n; i += block)
        {
            const float* in[2] { x.data() + i, x2.data() + i };
            float* out[2] { y.data() + i, y2.data() + i };
            e.process (in, out, block % 2 == 0 ? 2 : 1, std::min (block, n - i));
        }
        return y;
    };
    const auto whole = run (n, ! portable);
    for (int block : { 1, 5, 64, 100, 511 })
    {
        INFO (simd::kernels().name << ", block " << block);
        CHECK (worst (whole, run (block, ! portable)) == 0.0);
    }
    CHECK (worst (whole, run (n, portable && simd::avx2Kernels() != nullptr)) < 2.0e-5); // the other path
}

#pragma once

#include "DSP/Core/Fft.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Filtering/Biquad.h"

#include <cmath>
#include <complex>
#include <random>
#include <vector>

namespace spectrair::test
{
inline std::vector<float> harmonicTone (double f0, int samples, double fs, double slopeDbPerOct = -6.0, double amp = 0.3)
{
    std::vector<double> x ((std::size_t) samples, 0.0);
    std::mt19937 rng (1);
    std::uniform_real_distribution<double> ph (0.0, kTwoPi);
    for (int k = 1; k * f0 < 0.45 * fs; ++k)
    {
        const double a = std::pow (10.0, slopeDbPerOct * std::log2 ((double) k) / 20.0);
        const double p = ph (rng);
        for (int i = 0; i < samples; ++i)
            x[(std::size_t) i] += a * std::sin (kTwoPi * k * f0 * i / fs + p);
    }
    double peak = 1.0e-12;
    for (double v : x) peak = std::max (peak, std::abs (v));
    std::vector<float> out ((std::size_t) samples);
    for (int i = 0; i < samples; ++i)
        out[(std::size_t) i] = (float) (amp * x[(std::size_t) i] / peak);
    return out;
}

inline std::vector<float> sine (double f, int samples, double fs, double amp)
{
    std::vector<float> x ((std::size_t) samples);
    for (int i = 0; i < samples; ++i)
        x[(std::size_t) i] = (float) (amp * std::sin (kTwoPi * f * i / fs));
    return x;
}

inline std::vector<float> noise (int samples, unsigned seed, double amp)
{
    std::mt19937 rng (seed);
    std::normal_distribution<double> n (0.0, 1.0);
    std::vector<float> x ((std::size_t) samples);
    for (auto& v : x) v = (float) (amp * n (rng));
    return x;
}

inline std::vector<float> withResonance (const std::vector<float>& x, double f, double gainDb, double q, double fs)
{
    Biquad b;
    b.design (Biquad::Type::Peak, f, q, gainDb, fs);
    std::vector<float> y (x.size());
    for (std::size_t i = 0; i < x.size(); ++i)
        y[i] = (float) b.process (x[i]);
    return y;
}

/** Level (dB) of the components within +-halfWidthHz of f, from a Hann-windowed power-of-two segment
    starting at `start` (the largest power of two that fits). */
inline double levelAt (const std::vector<float>& x, int start, double f, double fs, double halfWidthHz = 30.0)
{
    int order = 0;
    while ((1 << (order + 1)) <= (int) x.size() - start && order < 16) ++order;
    const int n = 1 << order;
    RealFft fft;
    fft.prepare (order);
    std::vector<float> seg ((std::size_t) n);
    for (int i = 0; i < n; ++i)
        seg[(std::size_t) i] = x[(std::size_t) (start + i)] * (float) (0.5 - 0.5 * std::cos (kTwoPi * i / n));
    std::vector<std::complex<float>> spec ((std::size_t) fft.numBins());
    fft.forward (seg.data(), spec.data());
    const double df = fs / n;
    double p = 0.0;
    for (int k = std::max (1, (int) ((f - halfWidthHz) / df)); k <= std::min (n / 2, (int) ((f + halfWidthHz) / df)); ++k)
        p += std::norm (spec[(std::size_t) k]);
    return powerToDb (p);
}
} // namespace spectrair::test

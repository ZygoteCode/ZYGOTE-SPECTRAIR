#pragma once

#include "DSP/Core/Fft.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Filtering/Biquad.h"
#include "DSP/Psychoacoustics/ErbScale.h"

#include <algorithm>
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

/** A line of different sounds, 0.45 s each: harmonic tones on changing notes, every one with a spectral envelope of its own
    (six random hills and valleys of up to 14 dB over a slope), every sixth sound a breath. Nothing stays in place from sound
    to sound. `held`: the first of them all the time. */
inline std::vector<float> differentSounds (double seconds, double fs, bool held, unsigned seed = 1)
{
    const int n = (int) (seconds * fs), length = (int) (0.45 * fs);
    std::vector<float> x ((std::size_t) n, 0.0f);
    std::mt19937 rng (seed);
    std::uniform_real_distribution<double> u (0.0, 1.0);
    std::normal_distribution<double> gauss (0.0, 1.0);
    Biquad breath;
    breath.design (Biquad::Type::HighPass, 1200.0, 0.7071, 0.0, fs);
    std::vector<double> amplitude, phase;
    double f0 = 0.0;
    for (int start = 0, note = 0; start < n; start += length, ++note)
    {
        const bool breathing = ! held && note % 6 == 5;
        if (note == 0 || ! held)
        {
            f0 = 110.0 * std::exp2 (u (rng));
            double at[6], high[6];
            for (int i = 0; i < 6; ++i) { at[i] = 5.0 + 32.0 * u (rng); high[i] = 28.0 * u (rng) - 14.0; }
            const double slope = -6.0 - 6.0 * u (rng);
            amplitude.clear();
            phase.clear();
            for (int k = 1; k * f0 < 16000.0; ++k)
            {
                const double z = erb::numberFromHz (k * f0);
                double db = slope * std::log2 (k * f0 / 200.0);
                for (int i = 0; i < 6; ++i) db += high[i] * std::exp (-0.5 * (z - at[i]) * (z - at[i]) / 6.25);
                amplitude.push_back (dbToGain (db));
                phase.push_back (kTwoPi * u (rng));
            }
        }
        for (int s = start; s < std::min (n, start + length); ++s)
        {
            const double t = (s - start) / (double) length, envelope = std::min ({ 1.0, 20.0 * t, 20.0 * (1.0 - t) });
            double y = 1.0e-4 * gauss (rng);
            if (breathing)
                y += 0.02 * breath.process (gauss (rng));
            else
                for (std::size_t k = 0; k < amplitude.size(); ++k)
                    y += 0.15 * amplitude[k] * std::sin (kTwoPi * (double) (k + 1) * f0 * s / fs + phase[k]);
            x[(std::size_t) s] = (float) (0.4 * envelope * y);
        }
    }
    return x;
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

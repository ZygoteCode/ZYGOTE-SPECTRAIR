#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace spectrair
{
/** K-weighting of ITU-R BS.1770-5 for any sample rate: the high-shelf "pre-filter" and the RLB high-pass,
    from the analogue parameters used by libebur128 (they reproduce the ITU table at 48 kHz exactly). */
class KWeighting
{
public:
    void prepare (double fs) noexcept
    {
        {
            const double f0 = 1681.974450955533, g = 3.999843853973347, q = 0.7071752369554196;
            const double k = std::tan (kPi * f0 / fs), vh = std::pow (10.0, g / 20.0), vb = std::pow (vh, 0.4996667741545416);
            const double a0 = 1.0 + k / q + k * k;
            b0 = (vh + vb * k / q + k * k) / a0; b1 = 2.0 * (k * k - vh) / a0; b2 = (vh - vb * k / q + k * k) / a0;
            a1 = 2.0 * (k * k - 1.0) / a0; a2 = (1.0 - k / q + k * k) / a0;
        }
        {
            const double f0 = 38.13547087602444, q = 0.5003270373238773, k = std::tan (kPi * f0 / fs);
            const double a0 = 1.0 + k / q + k * k;
            c1 = 2.0 * (k * k - 1.0) / a0; c2 = (1.0 - k / q + k * k) / a0;
        }
        reset();
    }
    void reset() noexcept { s1 = s2 = r1 = r2 = 0.0; }
    /** |H|^2 of both stages at a frequency (after prepare at sampleRate). */
    [[nodiscard]] double powerAt (double hz, double sampleRate) const noexcept
    {
        const double w = kTwoPi * hz / sampleRate, c1w = std::cos (w), c2w = std::cos (2.0 * w), s1w = std::sin (w), s2w = std::sin (2.0 * w);
        auto power = [&] (double n0, double n1, double n2, double d1, double d2) {
            const double nr = n0 + n1 * c1w + n2 * c2w, ni = -(n1 * s1w + n2 * s2w);
            const double dr = 1.0 + d1 * c1w + d2 * c2w, di = -(d1 * s1w + d2 * s2w);
            return (nr * nr + ni * ni) / (dr * dr + di * di);
        };
        return power (b0, b1, b2, a1, a2) * power (1.0, -2.0, 1.0, c1, c2);
    }
    [[nodiscard]] double process (double x) noexcept
    {
        const double y = b0 * x + s1;
        s1 = b1 * x - a1 * y + s2;
        s2 = b2 * x - a2 * y;
        const double z = y + r1;
        r1 = -2.0 * y - c1 * z + r2;
        r2 = y - c2 * z;
        return z;
    }

private:
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, c1 = 0, c2 = 0, s1 = 0, s2 = 0, r1 = 0, r2 = 0;
};

/** Momentary (400 ms), short-term (3 s) and integrated (gated: -70 LUFS absolute, -10 LU relative) loudness of
    a programme of up to 16 channels, BS.1770-5 / EBU Tech 3341, updated every 100 ms. Channel weights are 1 unless
    set (BS.1770: 1.41 for the surround channels, 0 for the LFE).
    Fixed memory: the integrated value uses a histogram of 0.1 LU bins instead of the list of all blocks. */
class LoudnessMeter
{
public:
    static constexpr int kMaxChannels = 16;
    /** Weights of the first n channels (the others keep theirs). */
    void setWeights (const double* w, int n) noexcept
    {
        for (int c = 0; c < std::min (n, kMaxChannels); ++c)
            weights[(std::size_t) c] = w[c];
    }
    void prepare (double sampleRate) noexcept
    {
        blockLength = std::max (1, (int) std::lround (0.1 * sampleRate));
        for (auto& k : filters)
            k.prepare (sampleRate);
        reset();
    }
    void reset() noexcept
    {
        for (auto& k : filters)
            k.reset();
        blocks.fill (0.0);
        counts.fill (0);
        energies.fill (0.0);
        acc = 0.0;
        inBlock = position = filled = 0;
        momentary = shortTerm = integrated = -120.0;
    }
    /** One sample frame; returns the K-weighted energy (sum over the channels of z^2). */
    double process (const float* frame, int numChannels) noexcept
    {
        double e = 0.0;
        for (int c = 0; c < std::min (numChannels, kMaxChannels); ++c)
        {
            const double z = filters[(std::size_t) c].process (frame[c]);
            e += weights[(std::size_t) c] * (z * z);
        }
        acc += e;
        if (++inBlock >= blockLength)
            closeBlock();
        return e;
    }
    [[nodiscard]] double momentaryLufs() const noexcept { return momentary; }
    [[nodiscard]] double shortTermLufs() const noexcept { return shortTerm; }
    [[nodiscard]] double integratedLufs() const noexcept { return integrated; }
    [[nodiscard]] static double lufs (double meanSquare) noexcept { return -0.691 + 10.0 * std::log10 (std::max (meanSquare, 1.0e-12)); }

private:
    void closeBlock() noexcept
    {
        blocks[(std::size_t) position] = acc / blockLength;
        position = (position + 1) % (int) blocks.size();
        filled = std::min (filled + 1, (int) blocks.size());
        acc = 0.0;
        inBlock = 0;
        auto mean = [this] (int count) {
            double sum = 0.0;
            for (int i = 1; i <= count; ++i)
                sum += blocks[(std::size_t) ((position - i + (int) blocks.size()) % (int) blocks.size())];
            return sum / count;
        };
        if (filled < 4)
            return;
        const double block = mean (4); // a 400 ms gating block, 75 % overlap
        momentary = lufs (block);
        shortTerm = lufs (mean (filled));
        if (momentary > -70.0)
        {
            const int bin = std::clamp ((int) ((momentary + 70.0) * 10.0), 0, (int) counts.size() - 1);
            ++counts[(std::size_t) bin];
            energies[(std::size_t) bin] += block;
        }
        auto gated = [this] (double above) {
            double sum = 0.0;
            long long count = 0;
            for (int i = std::clamp ((int) ((above + 70.0) * 10.0), 0, (int) counts.size() - 1); i < (int) counts.size(); ++i)
            {
                sum += energies[(std::size_t) i];
                count += counts[(std::size_t) i];
            }
            return count > 0 ? lufs (sum / (double) count) : -120.0;
        };
        const double ungated = gated (-70.0);
        integrated = ungated > -100.0 ? gated (ungated - 10.0) : -120.0;
    }
    std::array<KWeighting, kMaxChannels> filters;
    std::array<double, kMaxChannels> weights { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 };
    std::array<double, 30> blocks {};
    std::array<long long, 900> counts {};
    std::array<double, 900> energies {};
    double acc = 0.0, momentary = -120.0, shortTerm = -120.0, integrated = -120.0;
    int blockLength = 4800, inBlock = 0, position = 0, filled = 0;
};
} // namespace spectrair

#pragma once

#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#if defined (__SSE2__) || defined (_M_X64) || (defined (_M_IX86_FP) && _M_IX86_FP >= 2)
 #include <emmintrin.h>
 #define SPECTRAIR_SSE2 1
#endif

namespace spectrair
{
/** Dot product of two float arrays (SSE2 is part of every x86-64 CPU). */
[[nodiscard]] inline float dotProduct (const float* a, const float* b, int n) noexcept
{
    int i = 0;
    float sum = 0.0f;
   #if SPECTRAIR_SSE2
    __m128 s0 = _mm_setzero_ps(), s1 = _mm_setzero_ps();
    for (; i + 8 <= n; i += 8)
    {
        s0 = _mm_add_ps (s0, _mm_mul_ps (_mm_loadu_ps (a + i), _mm_loadu_ps (b + i)));
        s1 = _mm_add_ps (s1, _mm_mul_ps (_mm_loadu_ps (a + i + 4), _mm_loadu_ps (b + i + 4)));
    }
    s0 = _mm_add_ps (s0, s1);
    alignas (16) float t[4];
    _mm_store_ps (t, s0);
    sum = t[0] + t[1] + t[2] + t[3];
   #endif
    for (; i < n; ++i)
        sum += a[i] * b[i];
    return sum;
}

/** Contiguous history of the last n samples (each sample is written twice, so the window never wraps). */
class SlidingWindow
{
public:
    void prepare (int length) { n = length; data.assign ((std::size_t) (2 * n), 0.0f); pos = 0; }
    void reset() noexcept { std::fill (data.begin(), data.end(), 0.0f); pos = 0; }
    /** Pushes x and returns the window, oldest first, newest at [n - 1]. */
    const float* push (float x) noexcept
    {
        data[(std::size_t) pos] = data[(std::size_t) (pos + n)] = x;
        const float* w = data.data() + pos + 1;
        pos = (pos + 1 == n) ? 0 : pos + 1;
        return w;
    }

private:
    int n = 0, pos = 0;
    std::vector<float> data;
};

/** Linear-phase low-pass shared by a 2x interpolator and a 2x decimator (Kaiser window, odd length).
    pass and stop are the band edges as fractions of the LOW rate. Interpolator and decimator together
    delay by (taps - 1) samples of the high rate, i.e. (taps - 1) / 2 samples of the low rate. */
struct Fir2x
{
    void design (int length, double pass, double stop, double beta)
    {
        taps = length | 1;
        h.assign ((std::size_t) taps, 0.0f);
        const int mid = (taps - 1) / 2;
        const double fc = 0.25 * (pass + stop); // centre of the transition as a fraction of the high rate
        std::vector<double> d ((std::size_t) taps);
        double sum = 0.0;
        for (int i = 0; i < taps; ++i)
        {
            const int n = i - mid;
            const double sinc = (n == 0) ? 2.0 * fc : std::sin (2.0 * kPi * fc * n) / (kPi * n);
            const double r = (double) n / (mid + 1);
            d[(std::size_t) i] = sinc * besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / besselI0 (beta);
            sum += d[(std::size_t) i];
        }
        for (int i = 0; i < taps; ++i)
            h[(std::size_t) i] = (float) (d[(std::size_t) i] / sum);
        even.clear(); odd.clear(); evenDown.clear(); oddDown.clear();
        for (int i = 0; i < taps; ++i) // polyphase branches: interpolator (gain 2) and decimator (gain 1)
        {
            (i % 2 == 0 ? even : odd).push_back (2.0f * h[(std::size_t) i]);
            (i % 2 == 0 ? evenDown : oddDown).push_back (h[(std::size_t) i]);
        }
    }
    static double besselI0 (double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 40; ++k)
        {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
        }
        return sum;
    }
    int taps = 0;
    std::vector<float> h, even, odd, evenDown, oddDown; // symmetric: the dot product may run in either direction
};

/** Block history for FIR filters: the last `keep` samples of the previous blocks, then the current block. */
template <int keep, int block>
class FirHistory
{
public:
    void reset() noexcept { data.fill (0.0f); }
    /** Where the current block goes (at most `block` samples). */
    [[nodiscard]] float* input() noexcept { return data.data() + keep; }
    /** The sample `keep - back` before the block's first one: start of a window that looks `back` samples back. */
    [[nodiscard]] const float* from (int back) const noexcept { return data.data() + keep - back; }
    /** After a block of n samples: keeps its tail for the next one. */
    void advance (int n) noexcept { std::copy (data.begin() + n, data.begin() + n + keep, data.begin()); }

private:
    std::array<float, (std::size_t) (keep + block)> data {};
};

/** One low-rate sample in, two high-rate samples out (sample by sample: tests and reference). */
class Upsampler2x
{
public:
    void prepare (const Fir2x& f) { window.prepare ((int) f.even.size()); }
    void reset() noexcept { window.reset(); }
    void process (const Fir2x& f, float x, float& first, float& second) noexcept
    {
        const float* w = window.push (x);
        const int ne = (int) f.even.size(), no = (int) f.odd.size();
        first = dotProduct (f.even.data(), w, ne);
        second = dotProduct (f.odd.data(), w + (ne - no), no);
    }

private:
    SlidingWindow window;
};

/** Two high-rate samples in, one low-rate sample out, aligned with the first of the pair (sample by sample). */
class Downsampler2x
{
public:
    void prepare (const Fir2x& f) { window.prepare (f.taps); }
    void reset() noexcept { window.reset(); }
    [[nodiscard]] float process (const Fir2x& f, float first, float second) noexcept
    {
        const float y = dotProduct (f.h.data(), window.push (first), f.taps);
        window.push (second);
        return y;
    }

private:
    SlidingWindow window;
};
} // namespace spectrair

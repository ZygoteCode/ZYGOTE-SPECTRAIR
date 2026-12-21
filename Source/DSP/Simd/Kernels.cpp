#include "DSP/Simd/Kernels.h"
#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <atomic>
#include <cmath>

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
 #include <intrin.h>
#elif defined(__x86_64__) || defined(__i386__)
 #include <cpuid.h>
#endif

namespace spectrair::simd
{
const Kernels* avx2Table() noexcept; // KernelsAvx2.cpp

namespace
{
//==================================================================================================
//  Portable versions: the definitions of the operations.
void fir (const float* x, const float* h, int taps, float* y, int n) noexcept
{
    // Eight outputs at a time, taps outermost: compilers vectorise this without reordering any sum.
    for (int i = 0; i < n; i += 8)
    {
        const int m = std::min (8, n - i);
        float acc[8] {};
        if (m == 8)
            for (int k = 0; k < taps; ++k)
                for (int j = 0; j < 8; ++j)
                    acc[j] += h[k] * x[i + k + j];
        else
            for (int k = 0; k < taps; ++k)
                for (int j = 0; j < m; ++j)
                    acc[j] += h[k] * x[i + k + j];
        for (int j = 0; j < m; ++j)
            y[i + j] = acc[j];
    }
}

void shape (const float* p0, const float* p1, float* y0, float* y1, float* r0, float* r1, int n,
            double bias, double tanhBias, double slope, double& prevU, double& prevF) noexcept
{
    double before = prevU, Fbefore = prevF;
    auto step = [&] (float in, float& y, float& r) {
        const double u = in, a = std::abs (u + bias);
        // F(u) = log(cosh(u + b)) - tanh(b) u, written to stay finite for large |u|
        const double F = a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531 - tanhBias * u;
        const double mid = 0.5 * (u + before), d = u - before;
        const double v = std::abs (d) > 1.0e-5 ? (F - Fbefore) / d : std::tanh (mid + bias) - tanhBias;
        y = (float) (v - slope * mid);
        r = (float) mid;
        before = u;
        Fbefore = F;
    };
    for (int i = 0; i < n; ++i)
    {
        step (p0[i], y0[i], r0[i]);
        step (p1[i], y1[i], r1[i]);
    }
    prevU = before;
    prevF = Fbefore;
}

NeighbourSums neighbours (const float* level, const float* erb, const float* tonality, const float* quality,
                          int from, int to, float level0, float erb0, float tonality0) noexcept
{
    auto falling = [] (float v, float e0, float scale) {
        const float t = std::clamp ((v - e0) * scale, 0.0f, 1.0f);
        return 1.0f - t * t * (3.0f - 2.0f * t);
    };
    NeighbourSums r;
    for (int j = from; j < to; ++j)
    {
        const float x = erb[j] - erb0, y = level[j] - level0;
        const float w = quality[j] * falling (std::abs (tonality[j] - tonality0), 0.25f, 4.0f) * falling (std::abs (y), 18.0f, 1.0f / 12.0f);
        r.s0 += w; r.s1 += w * x; r.s2 += w * x * x; r.t0 += w * y; r.t1 += w * x * y;
        (x < 0.0f ? r.below : r.above) += w;
    }
    return r;
}

void spread (const float* position, float* out, int from, int to, float centre, float scale, float height) noexcept
{
    for (int k = from; k < to; ++k)
    {
        const float z = (position[k] - centre) * scale;
        out[k] = std::max (out[k], height * fastExp2 (-0.72134752f * z * z)); // exp(-z^2 / 2)
    }
}

float highest (const float* x, int n) noexcept
{
    float m = x[0];
    for (int i = 1; i < n; ++i)
        m = std::max (m, x[i]);
    return m;
}

void sparse (const float* in, float* out, const int* starts, const int* lengths, const int* offsets, const float* weights, int n) noexcept
{
    for (int k = 0; k < n; ++k)
    {
        const float* w = weights + offsets[k];
        const float* x = in + starts[k];
        float acc = 0.0f;
        for (int i = 0; i < lengths[k]; ++i)
            acc += w[i] * x[i];
        out[k] = acc;
    }
}

void follow (const float* target, float* state, const float* attack, const float* release, float maxStep, int n) noexcept
{
    for (int k = 0; k < n; ++k)
    {
        const float t = target[k], y = state[k];
        const float next = t + (t > y ? attack[k] : release[k]) * (y - t);
        state[k] = y + std::clamp (next - y, -maxStep, maxStep);
    }
}

void levels (const float* in, float* power, float* level, float rise, float fall, int n) noexcept
{
    for (int k = 0; k < n; ++k)
    {
        const float p = std::max (in[k], 1.0e-20f);
        power[k] = p + (p > power[k] ? rise : fall) * (power[k] - p);
        level[k] = fastPowerToDb (power[k]);
    }
}

void applyGain (float* x, const float* lift, const float* cut, int n) noexcept
{
    for (int k = 0; k < n; ++k)
    {
        const float g = fastExp2 (0.16609640f * (lift[k] - cut[k])); // 10^(dB / 20)
        x[2 * k] *= g;
        x[2 * k + 1] *= g;
    }
}

const Kernels portable { "portable", fir, shape, neighbours, spread, highest, sparse, follow, levels, applyGain, nullptr, nullptr };

//==================================================================================================
/** AVX2, FMA and an operating system that saves the 256-bit registers. */
bool cpuHasAvx2() noexcept
{
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
    int r[4];
    __cpuid (r, 0);
    if (r[0] < 7)
        return false;
    __cpuid (r, 1);
    constexpr int needed = (1 << 12) | (1 << 27) | (1 << 28); // FMA, OSXSAVE, AVX
    if ((r[2] & needed) != needed || (_xgetbv (0) & 6) != 6)
        return false;
    __cpuidex (r, 7, 0);
    return (r[1] & (1 << 5)) != 0;
#elif defined(__x86_64__) || defined(__i386__)
    unsigned a = 0, b = 0, c = 0, d = 0;
    if (! __get_cpuid (1, &a, &b, &c, &d))
        return false;
    constexpr unsigned needed = (1u << 12) | (1u << 27) | (1u << 28);
    if ((c & needed) != needed)
        return false;
    unsigned lo = 0, hi = 0;
    __asm__ ("xgetbv" : "=a" (lo), "=d" (hi) : "c" (0));
    return (lo & 6u) == 6u && __get_cpuid_count (7, 0, &a, &b, &c, &d) && (b & (1u << 5)) != 0;
#else
    return false;
#endif
}

std::atomic<bool> avx2Allowed { true };
} // namespace

const Kernels& portableKernels() noexcept { return portable; }

const Kernels* avx2Kernels() noexcept
{
    static const Kernels* const table = cpuHasAvx2() ? avx2Table() : nullptr;
    return table;
}

void allowAvx2 (bool allowed) noexcept { avx2Allowed.store (allowed); }

const Kernels& kernels() noexcept
{
    const Kernels* fast = avx2Allowed.load() ? avx2Kernels() : nullptr;
    return fast != nullptr ? *fast : portable;
}

//==================================================================================================
int twiddleCount (int m) noexcept
{
    int count = 2 * m;
    for (int n = m, s = 1; n >= 4; n /= 4, s *= 4)
        count += (s == 4 ? 24 : 6) * (n / 4);
    return count;
}

void fillTwiddles (int m, float* table)
{
    auto cosine = [] (double turns) { return (float) std::cos (-kTwoPi * turns); };
    auto sine = [] (double turns) { return (float) std::sin (-kTwoPi * turns); };
    for (int k = 0; k < m; ++k)
    {
        table[k] = cosine (0.5 * k / m);
        table[m + k] = sine (0.5 * k / m);
    }
    float* w = table + 2 * m;
    for (int n = m, s = 1; n >= 4; n /= 4, s *= 4)
    {
        const int q = n / 4;
        if (s <= 4) // whole vectors: eight butterflies of one value, or two of four values
            for (int p = 0; p < q; p += 8 / s)
                for (int e = 1; e <= 3; ++e)
                {
                    for (int i = 0; i < 8; ++i) *w++ = cosine ((double) e * (p + i / s) / n);
                    for (int i = 0; i < 8; ++i) *w++ = sine ((double) e * (p + i / s) / n);
                }
        else
            for (int p = 0; p < q; ++p)
                for (int e = 1; e <= 3; ++e)
                {
                    *w++ = cosine ((double) e * p / n);
                    *w++ = sine ((double) e * p / n);
                }
    }
}
} // namespace spectrair::simd

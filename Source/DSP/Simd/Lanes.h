#pragma once

#include <algorithm>
#include <cmath>

#if defined (__SSE2__) || defined (_M_X64) || (defined (_M_IX86_FP) && _M_IX86_FP >= 2)
 #include <emmintrin.h>
 #define SPECTRAIR_LANES_SSE2 1
#endif

namespace spectrair
{
/** Two doubles, one per channel, for recursive filters that cannot be vectorised along time. SSE2 is part of every
    x86-64 CPU; elsewhere the plain version gives the same results. */
#if SPECTRAIR_LANES_SSE2
struct Lanes
{
    __m128d v;
    Lanes() noexcept : v (_mm_setzero_pd()) {}
    Lanes (__m128d x) noexcept : v (x) {}
    explicit Lanes (double x) noexcept : v (_mm_set1_pd (x)) {}
    Lanes (double a, double b) noexcept : v (_mm_set_pd (b, a)) {}
    void store (float& a, float& b) const noexcept
    {
        const __m128 f = _mm_cvtpd_ps (v);
        a = _mm_cvtss_f32 (f);
        b = _mm_cvtss_f32 (_mm_shuffle_ps (f, f, 1));
    }
    void get (double& a, double& b) const noexcept
    {
        a = _mm_cvtsd_f64 (v);
        b = _mm_cvtsd_f64 (_mm_unpackhi_pd (v, v));
    }
};
inline Lanes operator+ (Lanes a, Lanes b) noexcept { return _mm_add_pd (a.v, b.v); }
inline Lanes operator- (Lanes a, Lanes b) noexcept { return _mm_sub_pd (a.v, b.v); }
inline Lanes operator* (Lanes a, Lanes b) noexcept { return _mm_mul_pd (a.v, b.v); }
inline Lanes operator/ (Lanes a, Lanes b) noexcept { return _mm_div_pd (a.v, b.v); }
inline Lanes squareRoot (Lanes a) noexcept { return _mm_sqrt_pd (a.v); }
inline Lanes highest (Lanes a, Lanes b) noexcept { return _mm_max_pd (a.v, b.v); }
inline Lanes lowest (Lanes a, Lanes b) noexcept { return _mm_min_pd (a.v, b.v); }
#else
struct Lanes
{
    double a = 0.0, b = 0.0;
    Lanes() noexcept = default;
    explicit Lanes (double x) noexcept : a (x), b (x) {}
    Lanes (double x, double y) noexcept : a (x), b (y) {}
    void store (float& x, float& y) const noexcept { x = (float) a; y = (float) b; }
    void get (double& x, double& y) const noexcept { x = a; y = b; }
};
inline Lanes operator+ (Lanes x, Lanes y) noexcept { return { x.a + y.a, x.b + y.b }; }
inline Lanes operator- (Lanes x, Lanes y) noexcept { return { x.a - y.a, x.b - y.b }; }
inline Lanes operator* (Lanes x, Lanes y) noexcept { return { x.a * y.a, x.b * y.b }; }
inline Lanes operator/ (Lanes x, Lanes y) noexcept { return { x.a / y.a, x.b / y.b }; }
inline Lanes squareRoot (Lanes x) noexcept { return { std::sqrt (x.a), std::sqrt (x.b) }; }
inline Lanes highest (Lanes x, Lanes y) noexcept { return { std::max (x.a, y.a), std::max (x.b, y.b) }; }
inline Lanes lowest (Lanes x, Lanes y) noexcept { return { std::min (x.a, y.a), std::min (x.b, y.b) }; }
#endif
} // namespace spectrair

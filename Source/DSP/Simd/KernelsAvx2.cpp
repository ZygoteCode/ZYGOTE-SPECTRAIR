// AVX2 + FMA versions of the kernels. This is the only file compiled for that instruction set, and it runs only
// after Kernels.cpp has checked the CPU. It must not include anything that defines inline functions shared with
// other files (standard library, MathUtils.h): the linker could keep the AVX2 copy for the whole program, which
// would then crash on older CPUs. Hence plain pointers, intrinsics and functions local to this file.

#include "DSP/Simd/Kernels.h"

#if defined(__AVX2__)

#include <immintrin.h>

namespace spectrair::simd
{
namespace
{
#if defined(_MSC_VER)
 #define SPECTRAIR_INLINE static __forceinline
#else
 #define SPECTRAIR_INLINE static inline __attribute__ ((always_inline))
#endif

using F = __m256;
using D = __m256d;

/** Mask with the first n (0..8) of 8 lanes set. */
SPECTRAIR_INLINE __m256i laneMask (int n) noexcept
{
    alignas (32) static const int table[16] = { -1, -1, -1, -1, -1, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0 };
    return _mm256_loadu_si256 ((const __m256i*) (table + 8 - n));
}
// Whole vectors use plain loads and stores, only the remainder goes through a mask: masked stores cost a dozen
// cycles each on several AMD generations.
template <bool whole> SPECTRAIR_INLINE F load (const float* p, __m256i m) noexcept
{
    if constexpr (whole) return _mm256_loadu_ps (p);
    else return _mm256_maskload_ps (p, m);
}
template <bool whole> SPECTRAIR_INLINE void store (float* p, __m256i m, F v) noexcept
{
    if constexpr (whole) _mm256_storeu_ps (p, v);
    else _mm256_maskstore_ps (p, m, v);
}
/** Calls step<true>(k) for whole vectors from k0 to k1 and step<false>(k) for the remainder. */
#define SPECTRAIR_FOR_VECTORS(k, k0, k1, step) \
    { \
        int k = (k0); \
        const __m256i none = _mm256_setzero_si256(); \
        for (; k + 8 <= (k1); k += 8) step.template operator()<true> (k, none); \
        if (k < (k1)) step.template operator()<false> (k, laneMask ((k1) - k)); \
    }

SPECTRAIR_INLINE float sum8 (F v) noexcept
{
    __m128 s = _mm_add_ps (_mm256_castps256_ps128 (v), _mm256_extractf128_ps (v, 1));
    s = _mm_add_ps (s, _mm_movehl_ps (s, s));
    return _mm_cvtss_f32 (_mm_add_ss (s, _mm_movehdup_ps (s)));
}
SPECTRAIR_INLINE F absF (F v) noexcept { return _mm256_andnot_ps (_mm256_set1_ps (-0.0f), v); }

//==================================================================================================
void fir (const float* x, const float* h, int taps, float* y, int n) noexcept
{
    int i = 0;
    for (; i + 16 <= n; i += 16)
    {
        F a = _mm256_setzero_ps(), b = a;
        for (int k = 0; k < taps; ++k)
        {
            const F c = _mm256_broadcast_ss (h + k);
            a = _mm256_fmadd_ps (c, _mm256_loadu_ps (x + i + k), a);
            b = _mm256_fmadd_ps (c, _mm256_loadu_ps (x + i + k + 8), b);
        }
        _mm256_storeu_ps (y + i, a);
        _mm256_storeu_ps (y + i + 8, b);
    }
    // Fewer than sixteen left: the same operations per element, so block sizes do not change the result.
    auto step = [&]<bool whole> (int j, __m256i m) noexcept {
        F a = _mm256_setzero_ps();
        for (int k = 0; k < taps; ++k)
            a = _mm256_fmadd_ps (_mm256_broadcast_ss (h + k), load<whole> (x + j + k, m), a);
        store<whole> (y + j, m, a);
    };
    SPECTRAIR_FOR_VECTORS (j, i, n, step)
}

//==================================================================================================
/** exp(-x) for x >= 0 (4 doubles, relative error about 2e-16; flushes to 0 beyond 700). */
SPECTRAIR_INLINE D expNeg (D x) noexcept
{
    x = _mm256_min_pd (x, _mm256_set1_pd (700.0));
    const D t = _mm256_mul_pd (x, _mm256_set1_pd (-1.4426950408889634074));
    const D n = _mm256_round_pd (t, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    D r = _mm256_fnmadd_pd (n, _mm256_set1_pd (6.93147180369123816490e-01), _mm256_sub_pd (_mm256_setzero_pd(), x));
    r = _mm256_fnmadd_pd (n, _mm256_set1_pd (1.90821492927058770002e-10), r);
    D p = _mm256_set1_pd (2.08767569878681e-09);                      // 1 / 12!
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (2.50521083854417e-08)); // 1 / 11!
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (2.75573192239859e-07));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (2.75573192239859e-06));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (2.48015873015873e-05));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (1.98412698412698e-04));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (1.38888888888888895e-03));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (8.33333333333333322e-03));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (4.16666666666666644e-02));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (1.66666666666666657e-01));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (0.5));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (1.0));
    p = _mm256_fmadd_pd (p, r, _mm256_set1_pd (1.0));
    // 2^n through the exponent bits (n in -1010..0).
    const __m256i e = _mm256_cvtepi32_epi64 (_mm256_cvtpd_epi32 (n));
    return _mm256_mul_pd (p, _mm256_castsi256_pd (_mm256_slli_epi64 (_mm256_add_epi64 (e, _mm256_set1_epi64x (1023)), 52)));
}

/** log(1 + y) for y in [0, 1]. */
SPECTRAIR_INLINE D log1pUnit (D y) noexcept
{
    // s = (m - 1) / (m + 1) with m = 1 + y, halved above sqrt 2 so that |s| <= 0.172: log m = 2 atanh s.
    const D big = _mm256_cmp_pd (y, _mm256_set1_pd (0.41421356237309515), _CMP_GT_OQ);
    const D num = _mm256_blendv_pd (y, _mm256_mul_pd (_mm256_set1_pd (0.5), _mm256_sub_pd (y, _mm256_set1_pd (1.0))), big);
    const D den = _mm256_blendv_pd (_mm256_add_pd (y, _mm256_set1_pd (2.0)), _mm256_mul_pd (_mm256_set1_pd (0.5), _mm256_add_pd (y, _mm256_set1_pd (3.0))), big);
    const D s = _mm256_div_pd (num, den), z = _mm256_mul_pd (s, s);
    D p = _mm256_set1_pd (2.0 / 21.0);
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 19.0));
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 17.0));
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 15.0));
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 13.0));
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 11.0));
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 9.0));
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 7.0));
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 5.0));
    p = _mm256_fmadd_pd (p, z, _mm256_set1_pd (2.0 / 3.0));
    p = _mm256_mul_pd (_mm256_mul_pd (p, z), s);
    const D ln2 = _mm256_and_pd (big, _mm256_set1_pd (0.69314718055994530942));
    return _mm256_add_pd (_mm256_fmadd_pd (_mm256_set1_pd (2.0), s, p), ln2);
}

struct ShapeConstants { D bias, tanhBias, slope; };

/** F(u) = log(cosh(u + b)) - tanh(b) u. */
SPECTRAIR_INLINE D antiderivative (D u, const ShapeConstants& c) noexcept
{
    const D a = _mm256_andnot_pd (_mm256_set1_pd (-0.0), _mm256_add_pd (u, c.bias));
    const D l = log1pUnit (expNeg (_mm256_add_pd (a, a)));
    return _mm256_fnmadd_pd (c.tanhBias, u, _mm256_sub_pd (_mm256_add_pd (a, l), _mm256_set1_pd (0.69314718055994530942)));
}
SPECTRAIR_INLINE D tanhD (D v) noexcept
{
    const D sign = _mm256_and_pd (_mm256_set1_pd (-0.0), v), a = _mm256_andnot_pd (_mm256_set1_pd (-0.0), v);
    const D e = expNeg (_mm256_add_pd (a, a)), one = _mm256_set1_pd (1.0);
    return _mm256_or_pd (sign, _mm256_div_pd (_mm256_sub_pd (one, e), _mm256_add_pd (one, e)));
}

/** One phase: y and r of 4 samples from u, the sample before each, and their antiderivatives. */
SPECTRAIR_INLINE void shapeStep (D u, D Fu, D before, D Fbefore, const ShapeConstants& c, __m128& y, __m128& r) noexcept
{
    const D d = _mm256_sub_pd (u, before), mid = _mm256_mul_pd (_mm256_set1_pd (0.5), _mm256_add_pd (u, before));
    const D small = _mm256_cmp_pd (_mm256_andnot_pd (_mm256_set1_pd (-0.0), d), _mm256_set1_pd (1.0e-5), _CMP_LE_OQ);
    D v = _mm256_div_pd (_mm256_sub_pd (Fu, Fbefore), _mm256_blendv_pd (d, _mm256_set1_pd (1.0), small));
    if (_mm256_movemask_pd (small) != 0)
        v = _mm256_blendv_pd (v, _mm256_sub_pd (tanhD (_mm256_add_pd (mid, c.bias)), c.tanhBias), small);
    y = _mm256_cvtpd_ps (_mm256_fnmadd_pd (c.slope, mid, v));
    r = _mm256_cvtpd_ps (mid);
}

void shape (const float* p0, const float* p1, float* y0, float* y1, float* r0, float* r1, int n,
            double bias, double tanhBias, double slope, double& prevU, double& prevF) noexcept
{
    const ShapeConstants c { _mm256_set1_pd (bias), _mm256_set1_pd (tanhBias), _mm256_set1_pd (slope) };
    D lastU = _mm256_set1_pd (prevU), lastF = _mm256_set1_pd (prevF); // lane 3: the newest odd sample so far
    for (int i = 0; i < n; i += 4)
    {
        const int left = n - i < 4 ? n - i : 4;
        const __m128i m = _mm256_castsi256_si128 (laneMask (left));
        const D a = _mm256_cvtps_pd (left == 4 ? _mm_loadu_ps (p0 + i) : _mm_maskload_ps (p0 + i, m));
        const D b = _mm256_cvtps_pd (left == 4 ? _mm_loadu_ps (p1 + i) : _mm_maskload_ps (p1 + i, m));
        const D Fa = antiderivative (a, c), Fb = antiderivative (b, c);
        // The sample before an even one is the odd one of the previous pair: [last, b0, b1, b2].
        const D bBefore = _mm256_blend_pd (_mm256_permute4x64_pd (b, _MM_SHUFFLE (2, 1, 0, 0)), _mm256_permute4x64_pd (lastU, _MM_SHUFFLE (3, 3, 3, 3)), 1);
        const D FBefore = _mm256_blend_pd (_mm256_permute4x64_pd (Fb, _MM_SHUFFLE (2, 1, 0, 0)), _mm256_permute4x64_pd (lastF, _MM_SHUFFLE (3, 3, 3, 3)), 1);
        __m128 ya, ra, yb, rb;
        shapeStep (a, Fa, bBefore, FBefore, c, ya, ra);
        shapeStep (b, Fb, a, Fa, c, yb, rb);
        if (left == 4)
        {
            _mm_storeu_ps (y0 + i, ya); _mm_storeu_ps (r0 + i, ra);
            _mm_storeu_ps (y1 + i, yb); _mm_storeu_ps (r1 + i, rb);
            lastU = b;
            lastF = Fb;
            continue;
        }
        _mm_maskstore_ps (y0 + i, m, ya); _mm_maskstore_ps (r0 + i, m, ra);
        _mm_maskstore_ps (y1 + i, m, yb); _mm_maskstore_ps (r1 + i, m, rb);
        alignas (32) double u4[4], F4[4];
        _mm256_store_pd (u4, b);
        _mm256_store_pd (F4, Fb);
        prevU = u4[left - 1];
        prevF = F4[left - 1];
        return;
    }
    if (n > 0)
    {
        prevU = _mm_cvtsd_f64 (_mm_unpackhi_pd (_mm256_extractf128_pd (lastU, 1), _mm256_extractf128_pd (lastU, 1)));
        prevF = _mm_cvtsd_f64 (_mm_unpackhi_pd (_mm256_extractf128_pd (lastF, 1), _mm256_extractf128_pd (lastF, 1)));
    }
}

//==================================================================================================
/** 1 - S(v; e0, e1) with scale = 1 / (e1 - e0). */
SPECTRAIR_INLINE F fallingStep (F v, float e0, float scale) noexcept
{
    const F one = _mm256_set1_ps (1.0f);
    const F t = _mm256_min_ps (one, _mm256_max_ps (_mm256_setzero_ps(), _mm256_mul_ps (_mm256_sub_ps (v, _mm256_set1_ps (e0)), _mm256_set1_ps (scale))));
    return _mm256_fnmadd_ps (_mm256_mul_ps (t, t), _mm256_fnmadd_ps (_mm256_set1_ps (2.0f), t, _mm256_set1_ps (3.0f)), one);
}

NeighbourSums neighbours (const float* level, const float* erb, const float* tonality, const float* quality,
                          int from, int to, float level0, float erb0, float tonality0) noexcept
{
    const F l0 = _mm256_set1_ps (level0), e0 = _mm256_set1_ps (erb0), t0v = _mm256_set1_ps (tonality0), zero = _mm256_setzero_ps();
    F s0 = zero, s1 = zero, s2 = zero, t0 = zero, t1 = zero, below = zero;
    auto step = [&]<bool whole> (int j, __m256i m) noexcept {
        const F y = _mm256_sub_ps (load<whole> (level + j, m), l0);
        const F x = _mm256_sub_ps (load<whole> (erb + j, m), e0);
        const F dt = absF (_mm256_sub_ps (load<whole> (tonality + j, m), t0v));
        F w = _mm256_mul_ps (fallingStep (dt, 0.25f, 4.0f), fallingStep (absF (y), 18.0f, 1.0f / 12.0f));
        w = _mm256_mul_ps (w, load<whole> (quality + j, m)); // unused lanes: quality 0
        const F wx = _mm256_mul_ps (w, x);
        s0 = _mm256_add_ps (s0, w);
        s1 = _mm256_add_ps (s1, wx);
        s2 = _mm256_fmadd_ps (wx, x, s2);
        t0 = _mm256_fmadd_ps (w, y, t0);
        t1 = _mm256_fmadd_ps (wx, y, t1);
        below = _mm256_add_ps (below, _mm256_and_ps (w, _mm256_cmp_ps (x, zero, _CMP_LT_OQ)));
    };
    SPECTRAIR_FOR_VECTORS (j, from, to, step)
    NeighbourSums r;
    r.s0 = sum8 (s0); r.s1 = sum8 (s1); r.s2 = sum8 (s2); r.t0 = sum8 (t0); r.t1 = sum8 (t1);
    r.below = sum8 (below);
    r.above = r.s0 - r.below;
    return r;
}

//==================================================================================================
void sparse (const float* in, float* out, const int* starts, const int* lengths, const int* offsets, const float* weights, int n) noexcept
{
    for (int k = 0; k < n; ++k)
    {
        const float* x = in + starts[k];
        const float* w = weights + offsets[k];
        const int len = lengths[k];
        F s = _mm256_setzero_ps();
        int i = 0;
        for (; i + 8 <= len; i += 8)
            s = _mm256_fmadd_ps (_mm256_loadu_ps (w + i), _mm256_loadu_ps (x + i), s);
        if (i < len)
        {
            const __m256i m = laneMask (len - i);
            s = _mm256_fmadd_ps (_mm256_maskload_ps (w + i, m), _mm256_maskload_ps (x + i, m), s);
        }
        out[k] = sum8 (s);
    }
}

void follow (const float* target, float* state, const float* attack, const float* release, float maxStep, int n) noexcept
{
    const F hi = _mm256_set1_ps (maxStep), lo = _mm256_set1_ps (-maxStep);
    auto step = [&]<bool whole> (int k, __m256i m) noexcept {
        const F t = load<whole> (target + k, m), y = load<whole> (state + k, m);
        const F a = _mm256_blendv_ps (load<whole> (release + k, m), load<whole> (attack + k, m), _mm256_cmp_ps (t, y, _CMP_GT_OQ));
        const F next = _mm256_fmadd_ps (a, _mm256_sub_ps (y, t), t);
        store<whole> (state + k, m, _mm256_add_ps (y, _mm256_min_ps (hi, _mm256_max_ps (lo, _mm256_sub_ps (next, y)))));
    };
    SPECTRAIR_FOR_VECTORS (k, 0, n, step)
}

//==================================================================================================
SPECTRAIR_INLINE F log2F (F x) noexcept // the polynomial of fastLog2 (MathUtils.h)
{
    const __m256i bits = _mm256_castps_si256 (x);
    const F e = _mm256_cvtepi32_ps (_mm256_sub_epi32 (_mm256_srli_epi32 (bits, 23), _mm256_set1_epi32 (127)));
    const F m = _mm256_castsi256_ps (_mm256_or_si256 (_mm256_and_si256 (bits, _mm256_set1_epi32 (0x007fffff)), _mm256_set1_epi32 (0x3f800000)));
    const F t = _mm256_sub_ps (m, _mm256_set1_ps (1.0f));
    F p = _mm256_fnmadd_ps (_mm256_set1_ps (0.0251232033f), t, _mm256_set1_ps (0.119298238f));
    p = _mm256_fmadd_ps (p, t, _mm256_set1_ps (-0.274623258f));
    p = _mm256_fmadd_ps (p, t, _mm256_set1_ps (0.455527088f));
    p = _mm256_fmadd_ps (p, t, _mm256_set1_ps (-0.717557872f));
    p = _mm256_fmadd_ps (p, t, _mm256_set1_ps (1.44247531f));
    p = _mm256_fmadd_ps (p, t, _mm256_set1_ps (2.12374089e-06f));
    return _mm256_add_ps (e, p);
}
SPECTRAIR_INLINE F exp2F (F x) noexcept // the polynomial of fastExp2
{
    x = _mm256_min_ps (_mm256_set1_ps (126.0f), _mm256_max_ps (_mm256_set1_ps (-126.0f), x));
    const F fi = _mm256_floor_ps (x), f = _mm256_sub_ps (x, fi);
    F p = _mm256_fmadd_ps (_mm256_set1_ps (0.00189510729f), f, _mm256_set1_ps (0.00894621467f));
    p = _mm256_fmadd_ps (p, f, _mm256_set1_ps (0.0558632827f));
    p = _mm256_fmadd_ps (p, f, _mm256_set1_ps (0.24014077f));
    p = _mm256_fmadd_ps (p, f, _mm256_set1_ps (0.69315462f));
    p = _mm256_fmadd_ps (p, f, _mm256_set1_ps (0.999999896f));
    return _mm256_mul_ps (p, _mm256_castsi256_ps (_mm256_slli_epi32 (_mm256_add_epi32 (_mm256_cvtps_epi32 (fi), _mm256_set1_epi32 (127)), 23)));
}

void spread (const float* position, float* out, int from, int to, float centre, float scale, float height) noexcept
{
    const F c = _mm256_set1_ps (centre), s = _mm256_set1_ps (scale), h = _mm256_set1_ps (height), e = _mm256_set1_ps (-0.72134752f);
    auto step = [&]<bool whole> (int k, __m256i m) noexcept {
        const F z = _mm256_mul_ps (_mm256_sub_ps (load<whole> (position + k, m), c), s);
        const F g = _mm256_mul_ps (h, exp2F (_mm256_mul_ps (_mm256_mul_ps (e, z), z)));
        store<whole> (out + k, m, _mm256_max_ps (load<whole> (out + k, m), g));
    };
    SPECTRAIR_FOR_VECTORS (k, from, to, step)
}

float highest (const float* x, int n) noexcept
{
    F v = _mm256_set1_ps (x[0]);
    int i = 0;
    for (; i + 8 <= n; i += 8)
        v = _mm256_max_ps (v, _mm256_loadu_ps (x + i));
    __m128 r = _mm_max_ps (_mm256_castps256_ps128 (v), _mm256_extractf128_ps (v, 1));
    r = _mm_max_ps (r, _mm_movehl_ps (r, r));
    r = _mm_max_ss (r, _mm_movehdup_ps (r));
    for (; i < n; ++i)
        r = _mm_max_ss (r, _mm_load_ss (x + i));
    return _mm_cvtss_f32 (r);
}

void levels (const float* in, float* power, float* level, float rise, float fall, int n) noexcept
{
    const F floorP = _mm256_set1_ps (1.0e-20f), up = _mm256_set1_ps (rise), down = _mm256_set1_ps (fall), scale = _mm256_set1_ps (3.0102999566f);
    auto step = [&]<bool whole> (int k, __m256i m) noexcept {
        const F p = _mm256_max_ps (load<whole> (in + k, m), floorP), before = load<whole> (power + k, m);
        const F a = _mm256_blendv_ps (down, up, _mm256_cmp_ps (p, before, _CMP_GT_OQ));
        const F s = _mm256_fmadd_ps (a, _mm256_sub_ps (before, p), p);
        store<whole> (power + k, m, s);
        store<whole> (level + k, m, _mm256_mul_ps (scale, log2F (_mm256_max_ps (s, floorP))));
    };
    SPECTRAIR_FOR_VECTORS (k, 0, n, step)
}

void applyGain (float* x, const float* lift, const float* cut, int n) noexcept
{
    const F scale = _mm256_set1_ps (0.16609640f); // 10^(dB / 20) = 2^(dB * this)
    auto step = [&]<bool whole> (int k, __m256i m) noexcept {
        const F g = exp2F (_mm256_mul_ps (scale, _mm256_sub_ps (load<whole> (lift + k, m), load<whole> (cut + k, m))));
        const F lo = _mm256_unpacklo_ps (g, g), hi = _mm256_unpackhi_ps (g, g);
        const F g0 = _mm256_permute2f128_ps (lo, hi, 0x20), g1 = _mm256_permute2f128_ps (lo, hi, 0x31);
        const int left = 2 * (n - k); // floats
        const __m256i m0 = whole ? m : laneMask (left < 8 ? left : 8), m1 = whole ? m : laneMask (left > 8 ? left - 8 : 0);
        float* z = x + 2 * k;
        store<whole> (z, m0, _mm256_mul_ps (g0, load<whole> (z, m0)));
        store<whole> (z + 8, m1, _mm256_mul_ps (g1, load<whole> (z + 8, m1)));
    };
    SPECTRAIR_FOR_VECTORS (k, 0, n, step)
}

//==================================================================================================
//  Complex FFT, split format, Stockham autosort (decimation in frequency), radix 4 with a last radix-2 pass
//  when log2(m) is odd. The data alternate between two buffers, no bit reversal.
//  Table: first the real-FFT twiddles e^{-j pi k / m} (m cosines, m sines), then per radix-4 pass w, w^2, w^3
//  in reading order (fillTwiddles in Kernels.cpp writes the same layout).
struct Quad { F r0, i0, r1, i1, r2, i2, r3, i3; };

SPECTRAIR_INLINE void multiply (F& r, F& i, F wr, F wi) noexcept
{
    const F t = _mm256_fmsub_ps (r, wr, _mm256_mul_ps (i, wi));
    i = _mm256_fmadd_ps (r, wi, _mm256_mul_ps (i, wr));
    r = t;
}
SPECTRAIR_INLINE Quad butterfly (F ar, F ai, F br, F bi, F cr, F ci, F dr, F di) noexcept
{
    const F apcR = _mm256_add_ps (ar, cr), apcI = _mm256_add_ps (ai, ci), amcR = _mm256_sub_ps (ar, cr), amcI = _mm256_sub_ps (ai, ci);
    const F bpdR = _mm256_add_ps (br, dr), bpdI = _mm256_add_ps (bi, di), bmdR = _mm256_sub_ps (br, dr), bmdI = _mm256_sub_ps (bi, di);
    return { _mm256_add_ps (apcR, bpdR), _mm256_add_ps (apcI, bpdI), _mm256_add_ps (amcR, bmdI), _mm256_sub_ps (amcI, bmdR),
             _mm256_sub_ps (apcR, bpdR), _mm256_sub_ps (apcI, bpdI), _mm256_sub_ps (amcR, bmdI), _mm256_add_ps (amcI, bmdR) };
}
SPECTRAIR_INLINE void twiddle (Quad& q, const float* w) noexcept
{
    multiply (q.r1, q.i1, _mm256_loadu_ps (w), _mm256_loadu_ps (w + 8));
    multiply (q.r2, q.i2, _mm256_loadu_ps (w + 16), _mm256_loadu_ps (w + 24));
    multiply (q.r3, q.i3, _mm256_loadu_ps (w + 32), _mm256_loadu_ps (w + 40));
}
/** Writes four vectors as 32 values with the vector index running fastest. */
SPECTRAIR_INLINE void storeInterleaved4 (float* y, F a, F b, F c, F d) noexcept
{
    const F ab0 = _mm256_unpacklo_ps (a, b), ab1 = _mm256_unpackhi_ps (a, b), cd0 = _mm256_unpacklo_ps (c, d), cd1 = _mm256_unpackhi_ps (c, d);
    const F q0 = _mm256_shuffle_ps (ab0, cd0, 0x44), q1 = _mm256_shuffle_ps (ab0, cd0, 0xee);
    const F q2 = _mm256_shuffle_ps (ab1, cd1, 0x44), q3 = _mm256_shuffle_ps (ab1, cd1, 0xee);
    _mm256_storeu_ps (y, _mm256_permute2f128_ps (q0, q1, 0x20));
    _mm256_storeu_ps (y + 8, _mm256_permute2f128_ps (q2, q3, 0x20));
    _mm256_storeu_ps (y + 16, _mm256_permute2f128_ps (q0, q1, 0x31));
    _mm256_storeu_ps (y + 24, _mm256_permute2f128_ps (q2, q3, 0x31));
}
/** Writes four vectors whose halves belong to two consecutive groups of 16 values. */
SPECTRAIR_INLINE void storeHalves (float* y, F a, F b, F c, F d) noexcept
{
    _mm256_storeu_ps (y, _mm256_permute2f128_ps (a, b, 0x20));
    _mm256_storeu_ps (y + 8, _mm256_permute2f128_ps (c, d, 0x20));
    _mm256_storeu_ps (y + 16, _mm256_permute2f128_ps (a, b, 0x31));
    _mm256_storeu_ps (y + 24, _mm256_permute2f128_ps (c, d, 0x31));
}

/** Forward transform of (re, im); the result is in the buffers returned through re and im. Swapping the roles
    of re and im gives the inverse (unscaled). */
void complexForward (float*& re, float*& im, float*& re2, float*& im2, int m, const float* w) noexcept
{
    int n = m, s = 1;
    while (n >= 4)
    {
        const int q = n / 4, step = q * s; // q butterflies, each on s values
        if (s == 1)
            for (int p = 0; p < q; p += 8, w += 48)
            {
                Quad b = butterfly (_mm256_loadu_ps (re + p), _mm256_loadu_ps (im + p), _mm256_loadu_ps (re + p + step), _mm256_loadu_ps (im + p + step),
                                    _mm256_loadu_ps (re + p + 2 * step), _mm256_loadu_ps (im + p + 2 * step), _mm256_loadu_ps (re + p + 3 * step), _mm256_loadu_ps (im + p + 3 * step));
                twiddle (b, w);
                storeInterleaved4 (re2 + 4 * p, b.r0, b.r1, b.r2, b.r3);
                storeInterleaved4 (im2 + 4 * p, b.i0, b.i1, b.i2, b.i3);
            }
        else if (s == 4)
            for (int p = 0; p < q; p += 2, w += 48)
            {
                const int at = 4 * p;
                Quad b = butterfly (_mm256_loadu_ps (re + at), _mm256_loadu_ps (im + at), _mm256_loadu_ps (re + at + step), _mm256_loadu_ps (im + at + step),
                                    _mm256_loadu_ps (re + at + 2 * step), _mm256_loadu_ps (im + at + 2 * step), _mm256_loadu_ps (re + at + 3 * step), _mm256_loadu_ps (im + at + 3 * step));
                twiddle (b, w);
                storeHalves (re2 + 16 * p, b.r0, b.r1, b.r2, b.r3);
                storeHalves (im2 + 16 * p, b.i0, b.i1, b.i2, b.i3);
            }
        else
            for (int p = 0; p < q; ++p, w += 6)
            {
                const F w1r = _mm256_broadcast_ss (w), w1i = _mm256_broadcast_ss (w + 1), w2r = _mm256_broadcast_ss (w + 2);
                const F w2i = _mm256_broadcast_ss (w + 3), w3r = _mm256_broadcast_ss (w + 4), w3i = _mm256_broadcast_ss (w + 5);
                const float* xr = re + s * p;
                const float* xi = im + s * p;
                float* yr = re2 + 4 * s * p;
                float* yi = im2 + 4 * s * p;
                for (int i = 0; i < s; i += 8)
                {
                    Quad b = butterfly (_mm256_loadu_ps (xr + i), _mm256_loadu_ps (xi + i), _mm256_loadu_ps (xr + i + step), _mm256_loadu_ps (xi + i + step),
                                        _mm256_loadu_ps (xr + i + 2 * step), _mm256_loadu_ps (xi + i + 2 * step), _mm256_loadu_ps (xr + i + 3 * step), _mm256_loadu_ps (xi + i + 3 * step));
                    multiply (b.r1, b.i1, w1r, w1i);
                    multiply (b.r2, b.i2, w2r, w2i);
                    multiply (b.r3, b.i3, w3r, w3i);
                    _mm256_storeu_ps (yr + i, b.r0);         _mm256_storeu_ps (yi + i, b.i0);
                    _mm256_storeu_ps (yr + i + s, b.r1);     _mm256_storeu_ps (yi + i + s, b.i1);
                    _mm256_storeu_ps (yr + i + 2 * s, b.r2); _mm256_storeu_ps (yi + i + 2 * s, b.i2);
                    _mm256_storeu_ps (yr + i + 3 * s, b.r3); _mm256_storeu_ps (yi + i + 3 * s, b.i3);
                }
            }
        float* t = re; re = re2; re2 = t;
        t = im; im = im2; im2 = t;
        n = q;
        s *= 4;
    }
    if (n == 2)
    {
        for (int i = 0; i < s; i += 8)
        {
            const F ar = _mm256_loadu_ps (re + i), br = _mm256_loadu_ps (re + i + s), ai = _mm256_loadu_ps (im + i), bi = _mm256_loadu_ps (im + i + s);
            _mm256_storeu_ps (re2 + i, _mm256_add_ps (ar, br));     _mm256_storeu_ps (im2 + i, _mm256_add_ps (ai, bi));
            _mm256_storeu_ps (re2 + i + s, _mm256_sub_ps (ar, br)); _mm256_storeu_ps (im2 + i + s, _mm256_sub_ps (ai, bi));
        }
        float* t = re; re = re2; re2 = t;
        t = im; im = im2; im2 = t;
    }
}

SPECTRAIR_INLINE void loadPairs (const float* x, F& even, F& odd) noexcept
{
    const F a = _mm256_loadu_ps (x), b = _mm256_loadu_ps (x + 8);
    even = _mm256_castpd_ps (_mm256_permute4x64_pd (_mm256_castps_pd (_mm256_shuffle_ps (a, b, 0x88)), 0xd8));
    odd = _mm256_castpd_ps (_mm256_permute4x64_pd (_mm256_castps_pd (_mm256_shuffle_ps (a, b, 0xdd)), 0xd8));
}
SPECTRAIR_INLINE void storePairs (float* x, F even, F odd) noexcept
{
    const F lo = _mm256_unpacklo_ps (even, odd), hi = _mm256_unpackhi_ps (even, odd);
    _mm256_storeu_ps (x, _mm256_permute2f128_ps (lo, hi, 0x20));
    _mm256_storeu_ps (x + 8, _mm256_permute2f128_ps (lo, hi, 0x31));
}
SPECTRAIR_INLINE F reverse (F v) noexcept
{
    const F s = _mm256_shuffle_ps (v, v, 0x1b);
    return _mm256_permute2f128_ps (s, s, 0x01);
}

void realForward (const float* time, float* spectrum, int m, const float* twiddles, float* scratch) noexcept
{
    float* re = scratch;
    float* im = scratch + m;
    float* re2 = scratch + 2 * m;
    float* im2 = scratch + 3 * m;
    for (int i = 0; i < m; i += 8)
    {
        F a, b;
        loadPairs (time + 2 * i, a, b);
        _mm256_storeu_ps (re + i, a);
        _mm256_storeu_ps (im + i, b);
    }
    const float* wr = twiddles;
    const float* wi = twiddles + m;
    complexForward (re, im, re2, im2, m, twiddles + 2 * m);

    spectrum[0] = re[0] + im[0];
    spectrum[1] = 0.0f;
    spectrum[2 * m] = re[0] - im[0];
    spectrum[2 * m + 1] = 0.0f;
    const F half = _mm256_set1_ps (0.5f);
    int k = 1;
    for (; k + 8 <= m; k += 8)
    {
        const F zr = _mm256_loadu_ps (re + k), zi = _mm256_loadu_ps (im + k);
        const F cr = reverse (_mm256_loadu_ps (re + m - k - 7)), ci = reverse (_mm256_loadu_ps (im + m - k - 7));
        const F er = _mm256_mul_ps (half, _mm256_add_ps (zr, cr)), ei = _mm256_mul_ps (half, _mm256_sub_ps (zi, ci));
        const F dr = _mm256_mul_ps (half, _mm256_sub_ps (zr, cr)), di = _mm256_mul_ps (half, _mm256_add_ps (zi, ci));
        const F c = _mm256_loadu_ps (wr + k), s = _mm256_loadu_ps (wi + k);
        // X = E + w (-j D): (c + j s)(di - j dr)
        const F xr = _mm256_fmadd_ps (c, di, _mm256_fmadd_ps (s, dr, er));
        const F xi = _mm256_fmadd_ps (s, di, _mm256_fnmadd_ps (c, dr, ei));
        storePairs (spectrum + 2 * k, xr, xi);
    }
    for (; k < m; ++k)
    {
        const float er = 0.5f * (re[k] + re[m - k]), ei = 0.5f * (im[k] - im[m - k]);
        const float dr = 0.5f * (re[k] - re[m - k]), di = 0.5f * (im[k] + im[m - k]);
        spectrum[2 * k] = er + wr[k] * di + wi[k] * dr;
        spectrum[2 * k + 1] = ei + wi[k] * di - wr[k] * dr;
    }
}

void realInverse (const float* spectrum, float* time, int m, const float* twiddles, float* scratch) noexcept
{
    float* re = scratch;
    float* im = scratch + m;
    float* re2 = scratch + 2 * m;
    float* im2 = scratch + 3 * m;
    const float* wr = twiddles;
    const float* wi = twiddles + m;
    // Z = E + j O with E = (X[k] + X*[m-k]) / 2, O = (X[k] - X*[m-k]) / 2 * conj(w^k); DC and Nyquist are real.
    re[0] = 0.5f * (spectrum[0] + spectrum[2 * m]);
    im[0] = 0.5f * (spectrum[0] - spectrum[2 * m]);
    const F half = _mm256_set1_ps (0.5f);
    int k = 1;
    for (; k + 8 <= m; k += 8)
    {
        F xr, xi, mr, mi;
        loadPairs (spectrum + 2 * k, xr, xi);
        loadPairs (spectrum + 2 * (m - k - 7), mr, mi);
        mr = reverse (mr);
        mi = reverse (mi);
        const F er = _mm256_mul_ps (half, _mm256_add_ps (xr, mr)), ei = _mm256_mul_ps (half, _mm256_sub_ps (xi, mi));
        const F dr = _mm256_mul_ps (half, _mm256_sub_ps (xr, mr)), di = _mm256_mul_ps (half, _mm256_add_ps (xi, mi));
        const F c = _mm256_loadu_ps (wr + k), s = _mm256_loadu_ps (wi + k);
        const F oR = _mm256_fmadd_ps (dr, c, _mm256_mul_ps (di, s)), oI = _mm256_fmsub_ps (di, c, _mm256_mul_ps (dr, s));
        _mm256_storeu_ps (re + k, _mm256_sub_ps (er, oI));
        _mm256_storeu_ps (im + k, _mm256_add_ps (ei, oR));
    }
    for (; k < m; ++k)
    {
        const float xr = spectrum[2 * k], xi = spectrum[2 * k + 1], mr = spectrum[2 * (m - k)], mi = spectrum[2 * (m - k) + 1];
        const float er = 0.5f * (xr + mr), ei = 0.5f * (xi - mi), dr = 0.5f * (xr - mr), di = 0.5f * (xi + mi);
        const float oR = dr * wr[k] + di * wi[k], oI = di * wr[k] - dr * wi[k];
        re[k] = er - oI;
        im[k] = ei + oR;
    }
    complexForward (im, re, im2, re2, m, twiddles + 2 * m);
    const F scale = _mm256_set1_ps (1.0f / (float) m);
    for (int i = 0; i < m; i += 8)
        storePairs (time + 2 * i, _mm256_mul_ps (scale, _mm256_loadu_ps (re + i)), _mm256_mul_ps (scale, _mm256_loadu_ps (im + i)));
}

const Kernels table { "AVX2 + FMA", fir, shape, neighbours, spread, highest, sparse, follow, levels, applyGain, realForward, realInverse };
} // namespace

const Kernels* avx2Table() noexcept { return &table; }
} // namespace spectrair::simd

#else

namespace spectrair::simd
{
const Kernels* avx2Table() noexcept { return nullptr; }
} // namespace spectrair::simd

#endif

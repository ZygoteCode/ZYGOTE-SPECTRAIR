#include "Engine/ZHRE/HarmonicExciter.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Core/Profile.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
void HarmonicExciter::prepare (double sampleRate, bool longFilters)
{
    fs = sampleRate;
    // Outer stage (1x <-> 2x): pass 20 kHz, stop 24 kHz at 48 kHz, so nothing aliases below Nyquist; the
    // short version is centred on Nyquist and folds a little into the top 2 kHz.
    if (longFilters)
        outer.design (kOuterTapsLong, 0.4167, 0.5, 8.5);
    else
        outer.design (kOuterTapsShort, 0.45, 0.55, 7.0);
    // Inner stage (2x <-> 4x): only what would fold into the audible band has to go (fractions of 2 fs).
    inner.design (kInnerTaps, 0.25, 0.75, 8.5);
    simdKernels = &simd::kernels();
    corrCoef = 1.0 - std::exp (-1.0 / (0.0025 * 2.0 * fs)); // two 2.5 ms stages at 2x
    drive01Set = timbreSet = lowInHz = -1.0;
    srcHz = 0.0;
    setParameters (0.5, 3000.0, 0.25);
    reset();
}

void HarmonicExciter::reset() noexcept
{
    for (auto& f : filters)
    {
        for (auto* h : { &f.input, &f.outEven, &f.outOdd }) h->reset();
        for (auto* h : { &f.driven, &f.yEven, &f.yOdd, &f.rEven, &f.rOdd }) h->reset();
        f.prevU = 0.0;
        f.prevF = antiderivative (0.0);
    }
    const Lanes zero (0.0);
    for (auto* section : { &rec.hpIn, &rec.lpIn1, &rec.lpIn2, &rec.hpOut, &rec.hpOut2, &rec.lpOut, &rec.regHp[0], &rec.regHp[1], &rec.regHp[2] })
        section->z1 = section->z2 = zero;
    rec.delayedY = rec.delayedR = zero;
    for (auto& v : rec.corr) v = zero;
    for (auto& v : rec.corr2) v = zero;
    for (auto& v : rec.k) v = zero;
    for (auto& v : rec.kStep) v = zero;
    rec.solveCountdown = 0;
}

void HarmonicExciter::setParameters (double drive01, double sourceHz, double timbre01, double outputHz, bool steep, double inputLowHz) noexcept
{
    if (inputLowHz != lowInHz)
    {
        lowInHz = inputLowHz;
        lowIn = inputLowHz > 0.0 && inputLowHz < 0.45 * fs;
        if (lowIn)
        {
            Biquad f;
            f.design (Biquad::Type::LowPass, inputLowHz, 0.5412, 0.0, 2.0 * fs);
            rec.lpIn1.c = f.coefficients();
            f.design (Biquad::Type::LowPass, inputLowHz, 1.3066, 0.0, 2.0 * fs);
            rec.lpIn2.c = f.coefficients();
        }
    }
    const double out = outputHz > 0.0 ? outputHz : 1.6 * sourceHz;
    if (drive01 != drive01Set)
    {
        drive01Set = drive01;
        drive = 1.0 + 9.0 * clamp01 (drive01);   // 1..10 (about 0..20 dB of drive into the shaper)
    }
    if (timbre01 != timbreSet)
    {
        timbreSet = timbre01;
        bias = kMaxBias * clamp01 (timbre01);
        tanhBias = std::tanh (bias);
        linearSlope = 1.0 - tanhBias * tanhBias;  // f'(0) = sech^2(b)
        for (auto& f : filters)
            f.prevF = antiderivative (f.prevU); // the carried-over value belongs to the old bias
    }
    if (sourceHz != srcHz || out != outHz || steep != steepOut)
    {
        srcHz = sourceHz;
        outHz = out;
        steepOut = steep;
        auto designed = [rate = 2.0 * fs] (Biquad::Type type, double hz, double q) {
            Biquad f;
            f.design (type, hz, q, 0.0, rate);
            return f.coefficients();
        };
        for (auto& r : rec.regHp)
            r.c = designed (Biquad::Type::HighPass, std::min (2.7 * srcHz, 0.4 * fs), 0.7071);
        rec.hpIn.c = designed (Biquad::Type::HighPass, srcHz, 0.7071);
        rec.hpOut.c = designed (Biquad::Type::HighPass, outHz, steep ? 0.5412 : 0.7071);
        rec.hpOut2.c = designed (Biquad::Type::HighPass, outHz, 1.3066);
        rec.lpOut.c = designed (Biquad::Type::LowPass, std::min (0.42 * fs, 20000.0), 0.7071);
    }
}

double HarmonicExciter::antiderivative (double v) const noexcept
{
    // F(u) = log(cosh(u + b)) - tanh(b) u, written to stay finite for large |u|
    const double a = std::abs (v + bias);
    return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531 - tanhBias * v;
}

Lanes HarmonicExciter::decorrelate (Lanes y, Lanes r) noexcept
{
    // Remove what is left in phase with the input: running least-squares fit of y on the regressors.
    static_assert (kRegressors == 4, "the products below are written out");
    const Lanes g0 = r, g1 = rec.regHp[0].process (g0), g2 = rec.regHp[1].process (g1), g3 = rec.regHp[2].process (g2);
    const Lanes products[kProducts] { y * g0, y * g1, y * g2, y * g3, g0 * g0, g0 * g1, g0 * g2, g0 * g3, g1 * g1, g1 * g2, g1 * g3, g2 * g2, g2 * g3, g3 * g3 };
    const Lanes a (corrCoef);
    for (int i = 0; i < kProducts; ++i)
    {
        rec.corr[i] = rec.corr[i] + a * (products[i] - rec.corr[i]);
        rec.corr2[i] = rec.corr2[i] + a * (rec.corr[i] - rec.corr2[i]);
    }
    const Lanes fit = rec.k[0] * g0 + rec.k[1] * g1 + rec.k[2] * g2 + rec.k[3] * g3;
    for (int i = 0; i < kRegressors; ++i)
        rec.k[i] = rec.k[i] + rec.kStep[i];
    if (--rec.solveCountdown <= 0)
    {
        rec.solveCountdown = kSolveInterval;
        solveFit();
    }
    return y - fit;
}

void HarmonicExciter::solveFit() noexcept
{
    // Cholesky solve of (R + reg I) k = r_yg; R is symmetric positive semi-definite, reg makes it definite.
    constexpr int n = kRegressors;
    const Lanes* c = rec.corr2;
    const Lanes R[n][n] { { c[4], c[5], c[6], c[7] }, { c[5], c[8], c[9], c[10] }, { c[6], c[9], c[11], c[12] }, { c[7], c[10], c[12], c[13] } };
    const Lanes reg = Lanes (1.0e-3) * (R[0][0] + R[1][1] + R[2][2] + R[3][3]) + Lanes (1.0e-18);
    Lanes L[n][n], inverse[n];
    for (int i = 0; i < n; ++i)
        for (int j = 0; j <= i; ++j)
        {
            Lanes sum = (j == i) ? R[j][i] + reg : R[j][i];
            for (int m = 0; m < j; ++m)
                sum = sum - L[i][m] * L[j][m];
            if (j == i)
                inverse[i] = Lanes (1.0) / squareRoot (highest (sum, Lanes (1.0e-30)));
            else
                L[i][j] = sum * inverse[j];
        }
    Lanes z[n], solution[n];
    for (int i = 0; i < n; ++i)
    {
        Lanes sum = c[i];
        for (int m = 0; m < i; ++m)
            sum = sum - L[i][m] * z[m];
        z[i] = sum * inverse[i];
    }
    for (int i = n - 1; i >= 0; --i)
    {
        Lanes sum = z[i];
        for (int m = i + 1; m < n; ++m)
            sum = sum - L[m][i] * solution[m];
        solution[i] = lowest (highest (sum * inverse[i], Lanes (-8.0)), Lanes (8.0));
    }
    for (int i = 0; i < n; ++i)
        rec.kStep[i] = (solution[i] - rec.k[i]) * Lanes (1.0 / kSolveInterval);
}

void HarmonicExciter::process (const float* const* in, float* const* out, int numChannels, int n) noexcept
{
    for (int i = 0; i < n; i += kChunk)
        processChunk (in, out, std::min (numChannels, 2), i, std::min (kChunk, n - i));
}

void HarmonicExciter::processChunk (const float* const* in, float* const* out, int numChannels, int at, int n) noexcept
{
    const auto& simd = *simdKernels;
    auto taps = [] (const std::vector<float>& h) { return (int) h.size(); };
    const int m = 2 * n;
    alignas (32) float phase0[2][2 * kChunk] {}, phase1[2][2 * kChunk] {}, y[2][2 * kChunk] {}, r[2][2 * kChunk] {}, odd[2 * kChunk];

    // 1x -> 2x: even and odd output samples; then source band and drive, both channels at once.
    for (int c = 0; c < numChannels; ++c)
    {
        auto& input = filters[(std::size_t) c].input;
        std::copy (in[c] + at, in[c] + at + n, input.input());
        simd.fir (input.from (taps (outer.even) - 1), outer.even.data(), taps (outer.even), phase0[c], n);
        simd.fir (input.from (taps (outer.odd) - 1), outer.odd.data(), taps (outer.odd), phase1[c], n);
        input.advance (n);
    }
    {
        float* d0 = filters[0].driven.input();
        float* d1 = filters[1].driven.input();
        const Lanes gain (drive);
        if (lowIn)
            for (int i = 0; i < n; ++i)
            {
                (gain * rec.lpIn2.process (rec.lpIn1.process (rec.hpIn.process (Lanes (phase0[0][i], phase0[1][i]))))).store (d0[2 * i], d1[2 * i]);
                (gain * rec.lpIn2.process (rec.lpIn1.process (rec.hpIn.process (Lanes (phase1[0][i], phase1[1][i]))))).store (d0[2 * i + 1], d1[2 * i + 1]);
            }
        else
            for (int i = 0; i < n; ++i)
            {
                (gain * rec.hpIn.process (Lanes (phase0[0][i], phase0[1][i]))).store (d0[2 * i], d1[2 * i]);
                (gain * rec.hpIn.process (Lanes (phase1[0][i], phase1[1][i]))).store (d0[2 * i + 1], d1[2 * i + 1]);
            }
    }

    // 2x -> 4x, shaper with antiderivative anti-aliasing, back to 2x (the output and its linear reference).
    auto decimate = [&] (auto& evenHistory, auto& oddHistory, const Fir2x& f, float* result, int count) {
        // Output i is centred between inputs: even branch from (taps - 1) / 2 samples back to now, odd one up to the last.
        const int back = (f.taps - 1) / 2;
        simd.fir (evenHistory.from (back), f.evenDown.data(), taps (f.evenDown), result, count);
        simd.fir (oddHistory.from (back), f.oddDown.data(), taps (f.oddDown), odd, count);
        for (int i = 0; i < count; ++i)
            result[i] += odd[i];
        evenHistory.advance (count);
        oddHistory.advance (count);
    };
    for (int c = 0; c < numChannels; ++c)
    {
        auto& f = filters[(std::size_t) c];
        simd.fir (f.driven.from (taps (inner.even) - 1), inner.even.data(), taps (inner.even), phase0[c], m);
        simd.fir (f.driven.from (taps (inner.odd) - 1), inner.odd.data(), taps (inner.odd), phase1[c], m);
        f.driven.advance (m);
        simd.shape (phase0[c], phase1[c], f.yEven.input(), f.yOdd.input(), f.rEven.input(), f.rOdd.input(), m, bias, tanhBias, linearSlope, f.prevU, f.prevF);
        decimate (f.yEven, f.yOdd, inner, y[c], m);
        decimate (f.rEven, f.rOdd, inner, r[c], m);
    }

    // In-phase part removed, output band.
    {
        SPECTRAIR_SCOPE ("harmonics: recursive part");
        float* even[2] { filters[0].outEven.input(), filters[1].outEven.input() };
        float* odds[2] { filters[0].outOdd.input(), filters[1].outOdd.input() };
        const Lanes back (1.0 / drive);
        for (int i = 0; i < m; ++i)
        {
            Lanes v = decorrelate (rec.delayedY, rec.delayedR) * back;
            rec.delayedY = Lanes (y[0][i], y[1][i]);
            rec.delayedR = Lanes (r[0][i], r[1][i]);
            v = rec.hpOut.process (v);
            if (steepOut)
                v = rec.hpOut2.process (v);
            float** const phase = (i & 1) == 0 ? even : odds;
            rec.lpOut.process (v).store (phase[0][i >> 1], phase[1][i >> 1]);
        }
    }
    for (int c = 0; c < numChannels; ++c)
        decimate (filters[(std::size_t) c].outEven, filters[(std::size_t) c].outOdd, outer, out[c] + at, n);
}
} // namespace spectrair

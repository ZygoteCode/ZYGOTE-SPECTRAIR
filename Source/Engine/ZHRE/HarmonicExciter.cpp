#include "Engine/ZHRE/HarmonicExciter.h"
#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
void HarmonicExciter::prepare (double sampleRate, int maxChannels, bool longFilters)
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
    channels.assign ((std::size_t) maxChannels, Channel {});
    for (auto& ch : channels)
    {
        ch.upOuter.prepare (outer);
        ch.upInner.prepare (inner);
        ch.downOuter.prepare (outer);
        ch.downInner.prepare (inner);
        ch.downRef.prepare (inner);
    }
    corrCoef = 1.0 - std::exp (-1.0 / (0.0025 * 2.0 * fs)); // two 2.5 ms stages at 2x
    drive01Set = timbreSet = -1.0;
    srcHz = 0.0;
    setParameters (0.5, 3000.0, 0.25);
    reset();
}

void HarmonicExciter::reset() noexcept
{
    for (auto& ch : channels)
    {
        ch.hpIn.reset(); ch.hpOut.reset(); ch.hpOut2.reset(); ch.lpOut.reset();
        for (auto& f : ch.regHp)
            f.reset();
        ch.upOuter.reset(); ch.upInner.reset();
        ch.downOuter.reset(); ch.downInner.reset(); ch.downRef.reset();
        ch.delayedY = ch.delayedR = 0.0f;
        ch.prevU = 0.0;
        ch.prevF = antiderivative (0.0);
        for (int i = 0; i < kRegressors; ++i)
        {
            ch.ryg[i] = ch.ryg2[i] = ch.k[i] = ch.kStep[i] = 0.0;
            for (int j = 0; j < kRegressors; ++j)
                ch.rgg[i][j] = ch.rgg2[i][j] = 0.0;
        }
        ch.solveCountdown = 0;
    }
}

void HarmonicExciter::setParameters (double drive01, double sourceHz, double timbre01, double outputHz, bool steep) noexcept
{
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
        for (auto& ch : channels)
            ch.prevF = antiderivative (ch.prevU); // the carried-over value belongs to the old bias
    }
    if (sourceHz != srcHz || out != outHz || steep != steepOut)
    {
        srcHz = sourceHz;
        outHz = out;
        steepOut = steep;
        const double rate = 2.0 * fs;
        for (auto& ch : channels)
        {
            for (auto& f : ch.regHp)
                f.design (Biquad::Type::HighPass, std::min (2.7 * srcHz, 0.4 * fs), 0.7071, 0.0, rate);
            ch.hpIn.design (Biquad::Type::HighPass, srcHz, 0.7071, 0.0, rate);
            ch.hpOut.design (Biquad::Type::HighPass, outHz, steep ? 0.5412 : 0.7071, 0.0, rate);
            ch.hpOut2.design (Biquad::Type::HighPass, outHz, 1.3066, 0.0, rate);
            ch.lpOut.design (Biquad::Type::LowPass, std::min (0.42 * fs, 20000.0), 0.7071, 0.0, rate);
        }
    }
}

double HarmonicExciter::antiderivative (double v) const noexcept
{
    // F(u) = log(cosh(u + b)) - tanh(b) u, written to stay finite for large |u|
    const double a = std::abs (v + bias);
    return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531 - tanhBias * v;
}

double HarmonicExciter::decorrelate (Channel& ch, double y, double r) const noexcept
{
    // Remove what is left in phase with the input: running least-squares fit of y on the regressors.
    double g[kRegressors];
    g[0] = r;
    for (int i = 1; i < kRegressors; ++i)
        g[i] = ch.regHp[i - 1].process (g[i - 1]);
    const double a = corrCoef;
    double fit = 0.0;
    for (int i = 0; i < kRegressors; ++i)
    {
        ch.ryg[i] += a * (y * g[i] - ch.ryg[i]);
        ch.ryg2[i] += a * (ch.ryg[i] - ch.ryg2[i]);
        for (int j = i; j < kRegressors; ++j)
        {
            ch.rgg[i][j] += a * (g[i] * g[j] - ch.rgg[i][j]);
            ch.rgg2[i][j] += a * (ch.rgg[i][j] - ch.rgg2[i][j]);
        }
        fit += ch.k[i] * g[i];
        ch.k[i] += ch.kStep[i];
    }
    if (--ch.solveCountdown <= 0)
    {
        ch.solveCountdown = kSolveInterval;
        solveFit (ch);
    }
    return y - fit;
}

void HarmonicExciter::solveFit (Channel& ch) noexcept
{
    // Cholesky solve of (R + reg I) k = r_yg; R is symmetric positive semi-definite, reg makes it definite.
    constexpr int n = kRegressors;
    double trace = 0.0;
    for (int i = 0; i < n; ++i)
        trace += ch.rgg2[i][i];
    const double reg = 1.0e-3 * trace + 1.0e-18;
    double L[n][n] {};
    for (int i = 0; i < n; ++i)
        for (int j = 0; j <= i; ++j)
        {
            double sum = (j == i) ? ch.rgg2[j][i] + reg : ch.rgg2[j][i];
            for (int m = 0; m < j; ++m)
                sum -= L[i][m] * L[j][m];
            if (j == i)
                L[i][i] = std::sqrt (std::max (sum, 1.0e-30));
            else
                L[i][j] = sum / L[j][j];
        }
    double z[n];
    for (int i = 0; i < n; ++i)
    {
        double sum = ch.ryg2[i];
        for (int m = 0; m < i; ++m)
            sum -= L[i][m] * z[m];
        z[i] = sum / L[i][i];
    }
    double kNew[n];
    for (int i = n - 1; i >= 0; --i)
    {
        double sum = z[i];
        for (int m = i + 1; m < n; ++m)
            sum -= L[m][i] * kNew[m];
        kNew[i] = std::clamp (sum / L[i][i], -8.0, 8.0);
    }
    for (int i = 0; i < n; ++i)
        ch.kStep[i] = (kNew[i] - ch.k[i]) / (double) kSolveInterval;
}

float HarmonicExciter::process (int c, float x) noexcept
{
    Channel& ch = channels[(std::size_t) c];
    float x2[2];
    ch.upOuter.process (outer, x, x2[0], x2[1]);
    float y2[2];
    for (int p = 0; p < 2; ++p)
    {
        const float u2 = (float) (drive * ch.hpIn.process (x2[p]));
        float u4[2], y4[2], r4[2];
        ch.upInner.process (inner, u2, u4[0], u4[1]);
        for (int q = 0; q < 2; ++q)
        {
            // f(u) = tanh(u + b) - tanh(b), first-order ADAA; F(u_{n-1}) is carried over from the last sample.
            const double u = u4[q], r = 0.5 * (u + ch.prevU), Fu = antiderivative (u), d = u - ch.prevU;
            const double y = (std::abs (d) > 1.0e-5) ? (Fu - ch.prevF) / d : std::tanh (r + bias) - tanhBias;
            ch.prevU = u;
            ch.prevF = Fu;
            y4[q] = (float) (y - linearSlope * r);
            r4[q] = (float) r;
        }
        const float yd = ch.downInner.process (inner, y4[0], y4[1]);
        const float rd = ch.downRef.process (inner, r4[0], r4[1]);
        double y = decorrelate (ch, ch.delayedY, ch.delayedR) / drive;
        ch.delayedY = yd;
        ch.delayedR = rd;
        y = ch.hpOut.process (y);
        if (steepOut)
            y = ch.hpOut2.process (y);
        y2[p] = (float) ch.lpOut.process (y);
    }
    return ch.downOuter.process (outer, y2[0], y2[1]);
}
} // namespace spectrair

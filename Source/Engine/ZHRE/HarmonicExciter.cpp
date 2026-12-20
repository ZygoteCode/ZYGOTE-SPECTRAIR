#include "Engine/ZHRE/HarmonicExciter.h"
#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
namespace
{
/** Kaiser-windowed sinc low-pass at a quarter of the (oversampled) rate: a halfband filter. */
std::vector<float> designHalfband (int taps, double beta)
{
    auto besselI0 = [] (double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 30; ++k)
        {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
        }
        return sum;
    };
    std::vector<float> h ((std::size_t) taps);
    const int mid = (taps - 1) / 2;
    double sum = 0.0;
    for (int i = 0; i < taps; ++i)
    {
        const int n = i - mid;
        const double sinc = (n == 0) ? 0.5 : std::sin (kPi * n / 2.0) / (kPi * n);
        const double r = (double) n / mid;
        const double win = besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / besselI0 (beta);
        h[(std::size_t) i] = (float) (sinc * win);
        sum += sinc * win;
    }
    for (auto& v : h)
        v = (float) (v / sum); // unity DC gain
    return h;
}
} // namespace

void HarmonicExciter::prepare (double sampleRate, int maxChannels)
{
    fs = sampleRate;
    halfband = designHalfband (kHalfbandTaps, 7.0);
    channels.assign ((std::size_t) maxChannels, Channel {});
    for (auto& ch : channels)
    {
        ch.upHist.assign ((std::size_t) (2 * kHalfbandTaps), 0.0f);   // doubled: contiguous FIR window
        ch.downHist.assign ((std::size_t) (2 * kHalfbandTaps), 0.0f);
    }
    setParameters (0.5, srcHz);
    reset();
}

void HarmonicExciter::reset() noexcept
{
    for (auto& ch : channels)
    {
        ch.hpIn.reset(); ch.hpOut.reset(); ch.lpOut.reset();
        for (auto& f : ch.regHp)
            f.reset();
        std::fill (ch.upHist.begin(), ch.upHist.end(), 0.0f);
        std::fill (ch.downHist.begin(), ch.downHist.end(), 0.0f);
        ch.upPos = ch.downPos = 0;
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

void HarmonicExciter::setParameters (double drive01, double sourceHz) noexcept
{
    drive = 1.0 + 9.0 * clamp01 (drive01);   // 1..10 (about 0..20 dB of drive into the shaper)
    srcHz = sourceHz;
    const double t = std::tanh (bias);
    linearSlope = 1.0 - t * t;                // f'(0) = sech^2(b)
    corrCoef = 1.0 - std::exp (-1.0 / (0.0025 * 2.0 * fs)); // two 2.5 ms stages at 2x
    for (auto& ch : channels)
    {
        for (auto& f : ch.regHp)
            f.design (Biquad::Type::HighPass, 2.7 * srcHz, 0.7071, 0.0, 2.0 * fs);
        ch.hpIn.design (Biquad::Type::HighPass, srcHz, 0.7071, 0.0, 2.0 * fs);
        ch.hpOut.design (Biquad::Type::HighPass, 1.6 * srcHz, 0.7071, 0.0, 2.0 * fs);
        ch.lpOut.design (Biquad::Type::LowPass, std::min (0.42 * fs, 20000.0), 0.7071, 0.0, 2.0 * fs);
    }
}

double HarmonicExciter::antiderivative (double v) const noexcept
{
    // F(u) = log(cosh(u + b)) - tanh(b) u, written to stay finite for large |u|
    const double a = std::abs (v + bias);
    return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531 - std::tanh (bias) * v;
}

double HarmonicExciter::shapeAdaa (Channel& ch, double u) const noexcept
{
    // f(u) = tanh(u + b) - tanh(b), first-order ADAA; F(u_{n-1}) is carried over from the last sample.
    const double r = 0.5 * (u + ch.prevU);
    const double Fu = antiderivative (u);
    const double d = u - ch.prevU;
    double y;
    if (std::abs (d) > 1.0e-6)
        y = (Fu - ch.prevF) / d;
    else
        y = std::tanh (r + bias) - std::tanh (bias);
    y -= linearSlope * r;
    ch.prevU = u;
    ch.prevF = Fu;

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
    const int taps = kHalfbandTaps;
    const float* h = halfband.data();
    // FIR over a doubled ring: each sample is written at pos and pos + taps, so the newest `taps`
    // samples are always contiguous (no modulo in the inner loop).
    auto fir = [taps, h] (const float* newest) {
        double acc = 0.0;
        for (int i = 0; i < taps; ++i)
            acc += h[i] * newest[-i];
        return acc;
    };
    float out = 0.0f;
    for (int phase = 0; phase < 2; ++phase)
    {
        // Upsample by 2: zero stuffing (x2 gain) through the halfband FIR.
        const float in = (phase == 0) ? 2.0f * x : 0.0f;
        ch.upHist[(std::size_t) ch.upPos] = in;
        ch.upHist[(std::size_t) (ch.upPos + taps)] = in;
        const double up = fir (ch.upHist.data() + ch.upPos + taps);
        ch.upPos = (ch.upPos + 1 == taps) ? 0 : ch.upPos + 1;

        const double xhp = ch.hpIn.process (up);
        const double u = drive * xhp;
        double y = shapeAdaa (ch, u) / drive;
        y = ch.lpOut.process (ch.hpOut.process (y));

        // Downsample by 2: halfband FIR, keep one phase.
        ch.downHist[(std::size_t) ch.downPos] = (float) y;
        ch.downHist[(std::size_t) (ch.downPos + taps)] = (float) y;
        if (phase == 1)
            out = (float) fir (ch.downHist.data() + ch.downPos + taps);
        ch.downPos = (ch.downPos + 1 == taps) ? 0 : ch.downPos + 1;
    }
    return out;
}
} // namespace spectrair

#include "Engine/ZHRE/HarmonicExciter.h"
#include "DSP/Core/MathUtils.h"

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
        std::fill (ch.upHist.begin(), ch.upHist.end(), 0.0f);
        std::fill (ch.downHist.begin(), ch.downHist.end(), 0.0f);
        ch.upPos = ch.downPos = 0;
        ch.prevU = 0.0;
    }
}

void HarmonicExciter::setParameters (double drive01, double sourceHz) noexcept
{
    drive = 1.0 + 9.0 * clamp01 (drive01);   // 1..10 (about 0..20 dB of drive into the shaper)
    srcHz = sourceHz;
    const double t = std::tanh (bias);
    linearSlope = 1.0 - t * t;                // f'(0) = sech^2(b)
    for (auto& ch : channels)
    {
        ch.hpIn.design (Biquad::Type::HighPass, srcHz, 0.7071, 0.0, 2.0 * fs);
        ch.hpOut.design (Biquad::Type::HighPass, 1.6 * srcHz, 0.7071, 0.0, 2.0 * fs);
        ch.lpOut.design (Biquad::Type::LowPass, std::min (0.42 * fs, 20000.0), 0.7071, 0.0, 2.0 * fs);
    }
}

double HarmonicExciter::shapeAdaa (Channel& ch, double u) const noexcept
{
    // f(u) = tanh(u + b) - tanh(b);  F(u) = log(cosh(u + b)) - tanh(b) u
    const double tb = std::tanh (bias);
    auto F = [&] (double v) { const double a = std::abs (v + bias); return a + std::log1p (std::exp (-2.0 * a)) - std::log (2.0) - tb * v; };
    const double d = u - ch.prevU;
    double y;
    if (std::abs (d) > 1.0e-6)
        y = (F (u) - F (ch.prevU)) / d;
    else
        y = std::tanh (0.5 * (u + ch.prevU) + bias) - tb;
    y -= linearSlope * 0.5 * (u + ch.prevU);
    ch.prevU = u;
    return y;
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

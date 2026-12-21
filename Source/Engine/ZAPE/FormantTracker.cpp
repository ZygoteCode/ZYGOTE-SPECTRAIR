#include "Engine/ZAPE/FormantTracker.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Psychoacoustics/ErbScale.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
namespace
{
constexpr double kCeilingHz = 5500.0;   // formant ceiling (adult female voices; Praat's default for women)
constexpr double kPreEmphasis = 0.9;
// Vowel identity lives below 2.8 kHz. Looking up to 3.2 kHz took microphone resonances around 3 kHz for a third
// formant and protected them: half of the cut there was lost on sung voices.
constexpr double kLowestHz = 150.0, kHighestHz = 2800.0, kMaxWidthHz = 600.0;
} // namespace

void FormantTracker::prepare (double sampleRate, int fftSize, int hop)
{
    fs = sampleRate;
    bins = fftSize / 2 + 1;
    df = fs / fftSize;
    kc = std::clamp ((int) std::floor (std::min (kCeilingHz, 0.45 * fs) / df), 8, bins - 1);
    cosLag.assign ((std::size_t) (kOrder + 1) * (std::size_t) (kc + 1), 0.0f);
    sinLag.assign ((std::size_t) (kOrder + 1) * (std::size_t) (kc + 1), 0.0f);
    for (int m = 0; m <= kOrder; ++m)
        for (int k = 0; k <= kc; ++k)
        {
            cosLag[(std::size_t) m * (std::size_t) (kc + 1) + (std::size_t) k] = (float) std::cos (kPi * k * m / kc);
            sinLag[(std::size_t) m * (std::size_t) (kc + 1) + (std::size_t) k] = (float) std::sin (kPi * k * m / kc);
        }
    preEmphasis.assign ((std::size_t) kc + 1, 0.0f);
    for (int k = 0; k <= kc; ++k)
    {
        const double w = kPi * k / kc;
        preEmphasis[(std::size_t) k] = (float) (1.0 + kPreEmphasis * kPreEmphasis - 2.0 * kPreEmphasis * std::cos (w));
    }
    // Gaussian lag window: 60 Hz of bandwidth expansion at the effective rate 2 * ceiling.
    const double fsEff = 2.0 * kc * df;
    for (int m = 0; m <= kOrder; ++m)
    {
        const double x = 2.0 * kPi * 60.0 * m / fsEff;
        lagWindow[(std::size_t) m] = std::exp (-0.5 * x * x);
    }
    envelopeDb.assign ((std::size_t) kc + 1, 0.0f);
    maskNow.assign ((std::size_t) bins, 0.0f);
    maskHeld.assign ((std::size_t) bins, 0.0f);
    const double frameRate = fs / hop;
    voiceLo = std::clamp ((int) std::lround (100.0 / df), 1, bins - 1);
    voiceHi = std::clamp ((int) std::lround (2000.0 / df), voiceLo, bins - 1);
    voiceHalf = 4;
    smoothed.assign ((std::size_t) bins, 0.0);
    prefixLog.assign ((std::size_t) bins + 1, 0.0);
    prefixLin.assign ((std::size_t) bins + 1, 0.0);
    aLevel = onePoleCoefficient (0.040, frameRate);
    const double fullScale = 0.25 * fftSize;     // |X| of a full-scale sine, Hann
    gateLo = fullScale * fullScale * dbToPower (-110.0);
    aConf = onePoleCoefficient (0.06, frameRate);
    maskDecay = std::exp (-1.0 / (0.1 * frameRate));
    reset();
}

void FormantTracker::reset() noexcept
{
    conf = 0.0;
    count = 0;
    std::fill (maskNow.begin(), maskNow.end(), 0.0f);
    std::fill (maskHeld.begin(), maskHeld.end(), 0.0f);
    std::fill (smoothed.begin(), smoothed.end(), 0.0);
}

double FormantTracker::voicedness (const float* power) noexcept
{
    // Mean tonality of 100 Hz-2 kHz: 1 - spectral flatness over +-4 bins (about half an ERB on each side at the
    // top) of the 40 ms smoothed power, counted where the neighbourhood is above -110..-90 dBFS.
    const int a = std::max (0, voiceLo - voiceHalf), b = std::min (bins - 1, voiceHi + voiceHalf);
    for (int k = a; k <= b; ++k)
    {
        double& p = smoothed[(std::size_t) k];
        const double now = std::max ((double) power[k], 1.0e-20);
        p = now + aLevel * (p - now);
        prefixLog[(std::size_t) k + 1] = prefixLog[(std::size_t) k] + fastLog2 ((float) p);
        prefixLin[(std::size_t) k + 1] = prefixLin[(std::size_t) k] + p;
    }
    double sum = 0.0;
    for (int k = voiceLo; k <= voiceHi; ++k)
    {
        const int lo = std::max (a, k - voiceHalf), hi = std::min (b, k + voiceHalf);
        const double width = hi - lo + 1;
        const double meanLog = (prefixLog[(std::size_t) hi + 1] - prefixLog[(std::size_t) lo]) / width;
        const double meanLin = std::max ((prefixLin[(std::size_t) hi + 1] - prefixLin[(std::size_t) lo]) / width, 1.0e-20);
        const double tonal = clamp01 (1.0 - fastExp2 ((float) meanLog) / meanLin);
        sum += tonal * smoothstep (3.0102999566 * fastLog2 ((float) std::max (meanLin / gateLo, 1.0e-20)), 0.0, 20.0);
    }
    return sum / (voiceHi - voiceLo + 1);
}

void FormantTracker::analyse (const float* power) noexcept
{
    // Autocorrelation of the pre-emphasised band below the ceiling (trapezoidal inverse DFT).
    std::array<double, kOrder + 1> r {};
    for (int m = 0; m <= kOrder; ++m)
    {
        const float* c = cosLag.data() + (std::size_t) m * (std::size_t) (kc + 1);
        double acc = 0.5 * (power[0] * preEmphasis[0] * c[0] + power[kc] * preEmphasis[(std::size_t) kc] * c[kc]);
        for (int k = 1; k < kc; ++k)
            acc += (double) power[k] * preEmphasis[(std::size_t) k] * c[k];
        r[(std::size_t) m] = acc * lagWindow[(std::size_t) m];
    }
    count = 0;
    std::fill (maskNow.begin(), maskNow.end(), 0.0f);
    bool valid = r[0] > 1.0e-20;
    std::array<double, kOrder + 1> a {};
    if (valid)
    {
        // Levinson-Durbin with a tiny white-noise correction for numerical safety.
        r[0] *= 1.0001;
        std::array<double, kOrder + 1> tmp {};
        a[0] = 1.0;
        double err = r[0];
        for (int i = 1; i <= kOrder && valid; ++i)
        {
            double acc = r[(std::size_t) i];
            for (int j = 1; j < i; ++j)
                acc += a[(std::size_t) j] * r[(std::size_t) (i - j)];
            const double ki = -acc / err;
            if (std::abs (ki) >= 1.0)
            {
                valid = false;
                break;
            }
            tmp = a;
            for (int j = 1; j < i; ++j)
                a[(std::size_t) j] = tmp[(std::size_t) j] + ki * tmp[(std::size_t) (i - j)];
            a[(std::size_t) i] = ki;
            err *= (1.0 - ki * ki);
        }
    }
    if (valid)
    {
        // Envelope 1/|A(w)|^2 (dB) on the bins below the ceiling, w = pi k / kc.
        for (int k = 0; k <= kc; ++k)
        {
            double re = 1.0, im = 0.0;
            for (int m = 1; m <= kOrder; ++m)
            {
                const std::size_t idx = (std::size_t) m * (std::size_t) (kc + 1) + (std::size_t) k;
                re += a[(std::size_t) m] * cosLag[idx];
                im -= a[(std::size_t) m] * sinLag[idx];
            }
            envelopeDb[(std::size_t) k] = (float) (-10.0 * std::log10 (std::max (re * re + im * im, 1.0e-30)));
        }
        // Candidates: prominent, not too wide envelope peaks between 150 Hz and 2.8 kHz.
        const int k0 = std::max (1, (int) std::ceil (kLowestHz / df)), k1 = std::min (kc - 1, (int) std::floor (kHighestHz / df));
        for (int k = k0; k <= k1 && count < kMaxFormants; ++k)
        {
            const float e = envelopeDb[(std::size_t) k];
            if (! (e > envelopeDb[(std::size_t) k - 1] && e >= envelopeDb[(std::size_t) k + 1]))
                continue;
            int left = k, right = k;
            float valleyL = e, valleyR = e;
            while (left > 0 && envelopeDb[(std::size_t) left - 1] <= envelopeDb[(std::size_t) left])
                valleyL = envelopeDb[(std::size_t) --left];
            while (right < kc && envelopeDb[(std::size_t) right + 1] <= envelopeDb[(std::size_t) right])
                valleyR = envelopeDb[(std::size_t) ++right];
            if (e - std::max (valleyL, valleyR) < 2.0f)
                continue;
            int hl = k, hr = k;
            while (hl > left && envelopeDb[(std::size_t) hl] > e - 3.0f) --hl;
            while (hr < right && envelopeDb[(std::size_t) hr] > e - 3.0f) ++hr;
            const double width = (hr - hl) * df;
            if (width > kMaxWidthHz)
                continue;
            // Parabolic refinement of the peak frequency.
            const double ya = envelopeDb[(std::size_t) k - 1], yb = e, yc = envelopeDb[(std::size_t) k + 1];
            const double den = ya - 2.0 * yb + yc;
            const double shift = (den < -1.0e-9) ? std::clamp (0.5 * (ya - yc) / den, -0.5, 0.5) : 0.0;
            freq[(std::size_t) count] = (k + shift) * df;
            bw[(std::size_t) count] = std::max (width, 2.0 * df);
            ++count;
        }
    }
    // Voice confidence: voiced (tonal, present) low-mid band and a formant structure.
    const double target = smoothstep (voicedness (power), 0.35, 0.6) * (count >= 2 ? 1.0 : 0.3);
    conf = target + aConf * (conf - target);
    for (int i = 0; i < count; ++i)
    {
        const double f0 = freq[(std::size_t) i];
        const double hw = std::max (0.5 * bw[(std::size_t) i], 0.5 * erb::bandwidthHz (f0));
        const int kLo = std::max (0, (int) std::floor ((f0 - 2.0 * hw) / df));
        const int kHi = std::min (bins - 1, (int) std::ceil ((f0 + 2.0 * hw) / df));
        for (int k = kLo; k <= kHi; ++k)
        {
            const double w = 1.0 - smoothstep (std::abs (k * df - f0), hw, 2.0 * hw);
            maskNow[(std::size_t) k] = std::max (maskNow[(std::size_t) k], (float) w);
        }
    }
    const float c = (float) conf, d = (float) maskDecay;
    for (int k = 0; k < bins; ++k)
        maskHeld[(std::size_t) k] = std::max (maskNow[(std::size_t) k] * c, maskHeld[(std::size_t) k] * d);
}

float FormantTracker::protectionAt (double hz) const noexcept
{
    const double pos = hz / df;
    if (pos <= 0.0)
        return maskHeld[0];
    const int i0 = (int) pos;
    if (i0 >= bins - 1)
        return maskHeld[(std::size_t) bins - 1];
    const double t = pos - i0;
    return (float) ((1.0 - t) * maskHeld[(std::size_t) i0] + t * maskHeld[(std::size_t) i0 + 1]);
}
} // namespace spectrair

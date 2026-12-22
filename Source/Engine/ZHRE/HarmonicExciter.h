#pragma once

#include "DSP/Filtering/Biquad.h"
#include "DSP/Filtering/Resampler2x.h"
#include "DSP/Simd/Kernels.h"
#include "DSP/Simd/Lanes.h"

#include <vector>

namespace spectrair
{
/** ZHRE band-limited harmonic generator (parallel, harmonics only).

      x_hp  = HP2(x, f_src)                               source band (default 3 kHz), at 2x the sample rate
      u     = g x_hp,  g = drive                          at 4x
      f(u)  = tanh(u + b) - tanh(b)                       asymmetric soft clip; the bias b sets the balance:
                                                          0: odd harmonics only, 0.6: mostly even (Timbre)
      r     = (u_n + u_{n-1}) / 2                         what ADAA1 makes of a linear term
      y_nl  = ADAA1[f](u) - f'(0) r                       first-order antiderivative anti-aliasing,
                                                          small-signal linear part removed
      y_h   = y_nl - sum_i k_i g_i                        in-phase (Bussgang) part removed, back at 2x
      h     = LP2(HP2(y_h / g, f_out), 0.42 fs)           keep the new upper harmonics (f_out = 1.6 f_src)

    4x oversampling (v0.2): with 2x, loud high tones (5-15 kHz, amplitude 0.5) aliased into the audible band
    at -50 to -60 dB; v0.1 had only been measured at frequencies whose aliases fall on harmonics.

    A compressive shaper minus its small-signal slope still holds a component in phase with its input
    (for a sine of amplitude A the cubic term gives -3/4 c3 A^3 at the fundamental, three times the
    third harmonic). Added in parallel, that component cuts the source band instead of adding
    harmonics, and a weak component is cut twice as much as a strong one (cross-compression), so the
    in-phase gain varies with frequency. The shaper output is decorrelated from its input by a running
    least-squares fit on four regressors g_0 = r, g_i = HP2(g_{i-1}, 2.7 f_src): their different phase
    and magnitude responses let a real fit follow a frequency-dependent in-phase gain without leaving a
    quadrature error (two-pole 2 x 2.5 ms averages, Tikhonov-regularised 4x4 Cholesky solve every 8
    samples, the fit ramped linearly between solves; steps, or product ripple aliased by the solve rate,
    would modulate the input into non-harmonic sidebands). The fit is subtracted before the output
    filters.

    Only the generated harmonics are returned (no copy of the input band), so adding them in parallel
    to the main signal cannot comb-filter it. Latency (integer) is reported by latencySamples() and
    compensated by the engine on the main path. */
class HarmonicExciter
{
public:
    /** longFilters: 127-tap outer filter (no aliasing up to Nyquist); short: 63 taps for low latency, whose
        transition band lets some aliasing through above 20 kHz only. */
    void prepare (double sampleRate, bool longFilters);
    void reset() noexcept;

    /** drive01: 0..1 (1..10x into the shaper); timbre01: 0 odd .. 1 even harmonics; outputHz <= 0: 1.6 x source;
        steep: 4th-order output high-pass; inputLowHz > 0: 4th-order low-pass on what drives the shaper (content above
        about 10 kHz only makes harmonics above the audible band, and near Nyquist its products fold back into it).
        Cheap when nothing changed. */
    void setParameters (double drive01, double sourceHz, double timbre01, double outputHz = 0.0, bool steep = false,
                        double inputLowHz = 0.0) noexcept;

    /** n samples of one or two channels: out receives the generated harmonics (unit gain reference); in and out
        may alias. The result does not depend on how the signal is cut into blocks. */
    void process (const float* const* in, float* const* out, int numChannels, int n) noexcept;

    [[nodiscard]] static constexpr int latencySamples (bool longFilters) noexcept
    {
        return ((longFilters ? kOuterTapsLong : kOuterTapsShort) - 1) / 2 + 6; // inner stage: 24 samples at 4x
    }
    static constexpr int kOuterTapsLong = 127, kOuterTapsShort = 63, kInnerTaps = 23;
    static constexpr int kRegressors = 4;
    static constexpr int kSolveInterval = 8;
    static constexpr double kMaxBias = 0.6;   // tanh''' vanishes near 0.66: even harmonics dominate

private:
    static constexpr int kChunk = 64;                        // input samples per pass
    static constexpr int kOuterHalf = (kOuterTapsLong - 1) / 2, kInnerHalf = (kInnerTaps - 1) / 2;
    static constexpr int kProducts = 14;                     // 4 output / regressor + 10 regressor products
    struct Filters                                           // non-recursive part, per channel
    {
        FirHistory<kOuterHalf, kChunk> input, outEven, outOdd;                     // 1x
        FirHistory<kInnerHalf, 2 * kChunk> driven, yEven, yOdd, rEven, rOdd;       // 2x
        double prevU = 0.0, prevF = 0.0;
    };
    struct Section // one biquad for both channels
    {
        Biquad::Coefficients c;
        Lanes z1, z2;
        [[nodiscard]] Lanes process (Lanes x) noexcept
        {
            const Lanes y = Lanes (c.b0) * x + z1;
            z1 = Lanes (c.b1) * x - Lanes (c.a1) * y + z2;
            z2 = Lanes (c.b2) * x - Lanes (c.a2) * y;
            return y;
        }
    };
    struct Recursive                                         // both channels side by side
    {
        Section hpIn, lpIn1, lpIn2, hpOut, hpOut2, lpOut, regHp[kRegressors - 1];
        Lanes delayedY, delayedR;                  // one 2x sample: makes the total latency an integer
        Lanes corr[kProducts], corr2[kProducts];   // running correlations, through two one-pole stages: the ripple
                                                   // of the products must not alias at the solve rate
        Lanes k[kRegressors], kStep[kRegressors];  // current fit, and its ramp towards the latest solution
        int solveCountdown = 0;
    };
    void processChunk (const float* const* in, float* const* out, int numChannels, int at, int n) noexcept;
    void solveFit() noexcept;
    [[nodiscard]] Lanes decorrelate (Lanes y, Lanes r) noexcept;
    [[nodiscard]] double antiderivative (double v) const noexcept;

    double fs = 48000.0, drive = 1.0, bias = 0.15, tanhBias = 0.0, linearSlope = 1.0, corrCoef = 0.0;
    double srcHz = 0.0, outHz = 0.0, drive01Set = -1.0, timbreSet = -1.0, lowInHz = -1.0;
    bool steepOut = false, lowIn = false;
    Fir2x outer, inner;
    const simd::Kernels* simdKernels = &simd::portableKernels();
    std::array<Filters, 2> filters;
    Recursive rec;
};
} // namespace spectrair

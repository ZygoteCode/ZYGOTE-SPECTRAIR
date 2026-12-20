#pragma once

#include "DSP/Filtering/Biquad.h"

#include <vector>

namespace spectrair
{
/** ZHRE band-limited harmonic generator (parallel, harmonics only).

      x_hp  = HP2(x, f_src)                               source band (default 3 kHz)
      u     = g x_hp,  g = drive                          at 2x the sample rate (halfband FIR)
      f(u)  = tanh(u + b) - tanh(b)                       asymmetric soft clip: odd and even harmonics
      r     = (u_n + u_{n-1}) / 2                         what ADAA1 makes of a linear term
      y_nl  = ADAA1[f](u) - f'(0) r                       first-order antiderivative anti-aliasing,
                                                          small-signal linear part removed
      y_h   = y_nl - sum_i k_i g_i                        in-phase (Bussgang) part removed, see below
      h     = LP2(HP2(y_h / g, 1.6 f_src), 0.42 fs)       keep the new upper harmonics, stay below Nyquist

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
    to the main signal cannot comb-filter it. Latency (integer, from the halfband FIR pair) is
    reported by latencySamples() and compensated by the engine on the main path. */
class HarmonicExciter
{
public:
    void prepare (double sampleRate, int maxChannels);
    void reset() noexcept;
    void setParameters (double drive01, double sourceHz) noexcept;

    /** Processes one sample of channel c and returns the generated harmonics (unit gain reference). */
    [[nodiscard]] float process (int c, float x) noexcept;

    [[nodiscard]] static constexpr int latencySamples() noexcept { return (kHalfbandTaps - 1) / 2; }
    static constexpr int kHalfbandTaps = 63; // at 2x: (63 - 1) / 2 per filter, two filters -> 62 at 2x = 31 at 1x
    static constexpr int kRegressors = 4;
    static constexpr int kSolveInterval = 8;

private:
    struct Channel
    {
        Biquad hpIn, hpOut, lpOut;
        Biquad regHp[kRegressors - 1];
        std::vector<float> upHist, downHist;
        int upPos = 0, downPos = 0;
        double prevU = 0.0, prevF = 0.0;
        double rgg[kRegressors][kRegressors] {};   // running regressor correlations (upper triangle),
        double ryg[kRegressors] {};                // running output / regressor correlations,
        double rgg2[kRegressors][kRegressors] {};  // each through two one-pole stages: the ripple of
        double ryg2[kRegressors] {};               // the products must not alias at the solve rate
        double k[kRegressors] {};                  // current fit
        double kStep[kRegressors] {};              // per-sample ramp towards the latest solution
        int solveCountdown = 0;
    };
    static void solveFit (Channel& ch) noexcept;
    [[nodiscard]] double shapeAdaa (Channel& ch, double u) const noexcept;

    [[nodiscard]] double antiderivative (double v) const noexcept;

    double fs = 48000.0, drive = 1.0, bias = 0.15, linearSlope = 1.0, corrCoef = 0.0;
    double srcHz = 3000.0;
    std::vector<float> halfband;
    std::vector<Channel> channels;
};
} // namespace spectrair

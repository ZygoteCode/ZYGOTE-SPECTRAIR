#pragma once

#include "DSP/Filtering/Biquad.h"

#include <vector>

namespace spectrair
{
/** ZHRE band-limited harmonic generator (parallel, harmonics only).

      x_hp  = HP2(x, f_src)                               source band (default 3 kHz)
      u     = g x_hp,  g = drive                          at 2x the sample rate (halfband FIR)
      f(u)  = tanh(u + b) - tanh(b)                       asymmetric soft clip: odd and even harmonics
      y_nl  = ADAA1[f](u) - f'(0) * (u_n + u_{n-1}) / 2   first-order antiderivative anti-aliasing,
                                                          linear part removed (harmonics only)
      h     = LP2(HP2(y_nl / g, 1.6 f_src), 0.42 fs)      keep the new upper harmonics, stay below Nyquist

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

private:
    struct Channel
    {
        Biquad hpIn, hpOut, lpOut;
        std::vector<float> upHist, downHist;
        int upPos = 0, downPos = 0;
        double prevU = 0.0;
    };
    [[nodiscard]] double shapeAdaa (Channel& ch, double u) const noexcept;

    double fs = 48000.0, drive = 1.0, bias = 0.15, linearSlope = 1.0;
    double srcHz = 3000.0;
    std::vector<float> halfband;
    std::vector<Channel> channels;
};
} // namespace spectrair

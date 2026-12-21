#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace spectrair
{
/** Long-term average spectrum (LTAS) of a programme: mean power density in sixth-octave bands from 20 Hz to 20 kHz,
    dB below a full-scale sine per Hz. Only what passes a loudness gate counts (-70 dB absolute, 30 dB below the mean of
    what is louder), so that pauses, fades and silence do not pull it down.
    Plain data (docs/mathematics/dsp_formulation.md §3.9). */
struct LongTermSpectrum
{
    static constexpr int kBands = 61;
    static constexpr float kNothing = -200.0f;
    std::array<float, kBands> db {};
    double seconds = 0.0;      // of gated programme; 0: empty
    std::array<float, kBands> pauseDb {}; // the same for what the gate left out (pauses, background), kNothing: none
    double pauseSeconds = 0.0;

    [[nodiscard]] bool empty() const noexcept { return seconds <= 0.0; }
    [[nodiscard]] static double hzOf (int band) noexcept { return 20.0 * std::exp2 (band / 6.0); }
    /** Fractional band of a frequency. */
    [[nodiscard]] static double bandOf (double hz) noexcept { return 6.0 * std::log2 (std::max (hz, 1.0) / 20.0); }
};
} // namespace spectrair

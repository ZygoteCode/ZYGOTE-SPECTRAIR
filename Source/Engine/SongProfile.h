#pragma once

#include "DSP/Psychoacoustics/ErbScale.h"
#include "Engine/ZRM/LongTermSpectrum.h"

#include <algorithm>
#include <array>

namespace spectrair
{
/** What a whole song says about its fixed resonances, on a grid that does not depend on sample rate or quality mode:
    ERB numbers 1 to 43 (27 Hz to 23 kHz) in steps of 0.25. Learned once, saved with the session, used from the first
    note on (docs/mathematics/dsp_formulation.md §3.8). Plain data: the audio thread copies it. */
struct SongProfile
{
    static constexpr int kPoints = 169;
    static constexpr double kFirstErb = 1.0, kStepErb = 0.25;
    using Curve = std::array<float, kPoints>;

    /** Bumps of the long-term envelope (dB, >= 0) at the 1-3 ERB (narrow) and 2-6 ERB (wide) scales. */
    struct Evidence
    {
        Curve narrow {}, wide {};         // partials against partials, noise against noise
        Curve narrowAny {}, wideAny {};   // also tones among noise: rings
        Curve noteNarrow {}, noteWide {}; // from the comparison of different notes
        Curve voice {};                   // for voices: narrow peaks of the average level of the partials
    };
    /** One set per analysis: both channels together, their low band, and each channel on its own (Link below 100 %). */
    enum Part { Linked = 0, Low, First, Second, kParts };

    std::array<Evidence, kParts> parts {};
    Curve floor {};                // background: a low percentile of the level of each region, dBFS per Hz
    double seconds = 0.0;          // of programme heard (pauses do not count); 0: empty
    double hfLevelDb = -120.0;     // average level of 2-16 kHz, dB below a full-scale sine
    double voice = 0.0;            // 0..1: share of the programme that is a voice
    double cutoffHz = 0.0;         // where a band-limited recording ends (0: full band)
    int stereoMode = 0;            // of the channels First and Second: 0 left / right, 1 mid / side
    LongTermSpectrum spectrum;     // the song's average tonal balance (for the match with a reference)
    bool keyed = false;            // learned from the sidechain (Key), not from the signal itself

    [[nodiscard]] bool empty() const noexcept { return seconds <= 0.0; }

    [[nodiscard]] static double erbOf (int point) noexcept { return kFirstErb + kStepErb * point; }
    [[nodiscard]] static double hzOf (int point) noexcept { return erb::hzFromNumber (erbOf (point)); }
    /** Value of a curve at any ERB number, linear between the points, constant beyond the ends. */
    [[nodiscard]] static float at (const Curve& c, double erbNumber) noexcept
    {
        const double pos = std::clamp ((erbNumber - kFirstErb) / kStepErb, 0.0, kPoints - 1.0);
        const int i = std::min ((int) pos, kPoints - 2);
        const double t = pos - i;
        return (float) ((1.0 - t) * c[(std::size_t) i] + t * c[(std::size_t) i + 1]);
    }
};
} // namespace spectrair

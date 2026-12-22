#pragma once

#include "Engine/SongProfile.h"
#include "Engine/ZRM/LongTermSpectrum.h"

#include <array>
#include <cmath>

namespace spectrair
{
/** What the user asks of the match with a reference. */
struct MatchSettings
{
    double amount = 0.5;  // 0..1: share of the difference that is corrected
    double rangeDb = 6.0; // largest change at any frequency (soft limit); two thirds of it below 100 Hz
};

/** The correction of the tonal balance towards a reference (ZRM, docs/mathematics/dsp_formulation.md §3.9): one curve,
    computed once from two long-term spectra and then held. It never follows the programme. ToneMatchEq applies it with
    fixed bells a third of an octave apart whose gains are read off the curve; nothing is fitted. Plain data. */
struct ToneMatchCurve
{
    static constexpr int kBells = 29;
    static constexpr double kBellOctaves = 0.5; // width at half gain
    [[nodiscard]] static double bellHz (int j) noexcept { return 25.0 * std::exp2 (j / 3.0); } // 25 Hz .. 16 kHz

    std::array<float, kBells> bellDb {};                         // gain of each filter
    double offsetDb = 0.0;                                       // broadband: the K-weighted loudness stays
    std::array<float, LongTermSpectrum::kBands> wantedDb {};     // the correction asked for (amount and limits included)
    std::array<float, LongTermSpectrum::kBands> differenceDb {}; // reference minus song, smoothed, levels aligned
    std::array<bool, LongTermSpectrum::kBands> compared {};      // both spectra hold this band
    int unsuitable = 0;                                          // bands that would need more than 12 dB of boost
    bool valid = false;

    /** What the filters do at a frequency, dB (offset included). */
    [[nodiscard]] double responseDb (double hz, double sampleRate = 48000.0) const noexcept;
    /** dB of one bell of the bank at a frequency. */
    [[nodiscard]] static double bellResponseDb (double hz, double centreHz, double gainDb, double sampleRate) noexcept;
    /** Q of the bells at a centre frequency (their width compensated for the frequency warping of the filters). */
    [[nodiscard]] static double bellQ (double centreHz, double sampleRate) noexcept;
};

/** profile (may be nullptr): the song's fixed resonances are not boosted. */
[[nodiscard]] ToneMatchCurve designToneMatch (const LongTermSpectrum& song, const LongTermSpectrum& reference, const MatchSettings& settings,
                                              const SongProfile* profile = nullptr) noexcept;

/** The audio side: the bank of bells and the broadband offset, in series, minimum phase (no latency). New curves are
    reached over a ramp; coefficients are updated every 32 samples on a grid that does not depend on the block size.
    Bypassed (bit for bit) while nothing is asked of it. Allocation-free. */
class ToneMatchEq
{
public:
    void prepare (double sampleRate) noexcept;
    /** Everything at the target at once, filters empty. */
    void reset() noexcept;
    /** rampSeconds 0: at once. */
    void setTarget (const ToneMatchCurve& curve, double rampSeconds) noexcept;
    void process (float* const* io, int numChannels, int numSamples) noexcept;
    [[nodiscard]] bool active() const noexcept { return running; }

private:
    static constexpr int kUpdate = 32;
    struct Bell
    {
        double g = 0.0, iq = 1.0, a = 1.0, aTo = 1.0, da = 0.0; // a = 10^(dB/40)
        double a1 = 1.0, a2 = 0.0, a3 = 0.0, mix = 0.0;
        double s1[16] {}, s2[16] {}; // per channel (up to 9.1.6)
    };
    void coefficients (Bell& b) noexcept;
    void advance() noexcept; // one update step of the ramps

    std::array<Bell, ToneMatchCurve::kBells> bells {};
    double fs = 48000.0, gain = 1.0, gainTo = 1.0, dGain = 0.0;
    int left = 0, phase = 0; // ramp steps left; samples into the current update step
    bool running = false;
};
} // namespace spectrair

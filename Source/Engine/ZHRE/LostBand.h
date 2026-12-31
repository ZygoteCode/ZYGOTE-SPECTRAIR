#pragma once

#include "DSP/Filtering/Biquad.h"
#include "DSP/Simd/Lanes.h"
#include "Engine/Channels.h"

#include <array>
#include <cstdint>
#include <vector>

namespace spectrair
{
/** ZHRE lost band (v0.6, docs/mathematics/dsp_formulation.md): the sound above the cutoff of a band-limited recording,
    made anew. BandRestorer finds the cutoff and owns the harmonic generator; this class decides how strong each third of
    an octave above the cutoff has to be, moment by moment, and makes it out of two sources that are always summed:

      breath     the octave below the cutoff multiplied by white noise, the same for every channel: noise that follows
                 the syllables and the pitch pulses of the source and keeps its stereo picture
      harmonics  the output of the harmonic generator, whose sums of partials fall on the partials of the source

    How strong (dB, relative to the octave below the cutoff in the same 13 ms):
      steady material (songs): the slope of the long-term spectrum below the cutoff goes on above it (the rule of v0.2);
      changing material (voices): two straight lines on seven levels below the cutoff, one for sounds whose energy sits
      just below it (consonants, breaths, cymbals) and one for sounds whose energy sits far below (vowels), blended by
      where the energy is now. The lines are least-squares fits on recordings that had not been cut
      (LostBandWeights.h, Research/Experiments/v06_restore_fit.py): averages, not a network.
      Which of the two counts is told by the spread, over seconds, of the local slope just below the cutoff.
    And no more, on average over seconds, than a full recording can have there: the new sound may exceed what the recording has right
    below the cutoff by 8 dB (kMostJumpDb). It only ever lowers all moments alike, so consonants keep their lead over vowels.
    How much of it is harmonics: all but nothing of a noise-like source, and exp (-0.6 d) of the rest, d octaves above the
    cutoff. In uncut speech, singing, guitars and songs alike the spectrum turns to noise with the distance; with this law
    the repetition of the restored band at the pitch period is that of the real one (Research/Experiments/v06_texture.py).

    Nothing is generated below the cutoff, nothing depends on the block size, everything works on samples: the same in
    every quality mode. Allocation-free after prepare(). */
class LostBand
{
public:
    static constexpr int kMaxBands = 8;   // thirds of an octave from the cutoff to 20 kHz (8 from 3.25 kHz)
    static constexpr int kFeatures = 7;   // four half octaves below the cutoff, three equal parts from there to 200 Hz
    static constexpr double kReference = 0.2; // level at which the generator hears its source, whatever the recording's
    /** Long-term density of a band above a cut against that right below it: more than this in about one full recording in a
        hundred (169 recordings, cuts from 3.75 to 11 kHz, Research/Experiments/v06_balance.py --jumps). */
    static constexpr double kMostJumpDb = 8.0;

    /** generatorDelay: samples by which the harmonic generator is late (the breath waits for it; 0: Zero Latency). */
    void prepare (double sampleRate, int maxChannels, int generatorDelay);
    void reset() noexcept;
    /** New cutoff (0: none): redesigns the filters and starts from silence. */
    void setCutoff (double hz) noexcept;
    [[nodiscard]] double cutoffHz() const noexcept { return cutoff; }
    [[nodiscard]] int numBands() const noexcept { return bands; }
    [[nodiscard]] double lowEdge (int band) const noexcept { return edges[(std::size_t) band]; }
    [[nodiscard]] double highEdge (int band) const noexcept { return edges[(std::size_t) band + 1]; }

    /** Once per analysed frame: what the slope rule says of each band (dB relative to the octave below the cutoff), and
        the flatness (geometric over arithmetic mean of the power) of that octave: 0 a tone, about 0.55 noise. ceilingDb: the most each
        band may have on average over seconds (dB relative to that octave). */
    void setSpectrum (const double* slopeRuleDb, const double* ceilingDb, double flatness) noexcept;

    /** Samples until the levels are judged again: a piece given to listen() must not go beyond. */
    [[nodiscard]] int samplesUntilTick() const noexcept { return tickSize - tickPosition; }
    /** First half of a piece of n <= 64 samples: listens to the recording and writes what the generator has to hear. */
    void listen (const float* const* in, float* const* toGenerator, int numChannels, int n) noexcept;
    /** Second half: generated holds the generator's output for what listen() wrote; out receives the lost band (may be the
        same buffers). amount 0..1 is followed within 5 ms. */
    void sing (const float* const* generated, float* const* out, int numChannels, int n, double amount) noexcept;
    /** Nothing is heard of it now (the cutoff may change without a click). */
    [[nodiscard]] bool isSilent() const noexcept { return bands == 0 || amountNow < 1.0e-4; }

    /** State of the last judgement (tests, research). */
    struct Judgement
    {
        double sourceDb = -200.0;                      // octave below the cutoff, all channels
        std::array<double, kFeatures> feature {};      // levels below the cutoff, dB relative to it
        std::array<double, kMaxBands> slope {}, level {}; // slope rule and final estimate, dB relative to it
        std::array<double, kMaxBands> held {};         // what the long-term ceiling takes off, dB (0 or less)
        double spread = 0.0, steady = 0.0, flatness = 0.5;
        long long sample = 0;                          // samples heard when it was made
    };
    [[nodiscard]] const Judgement& judgement() const noexcept { return last; }

    /** What the fitted lines say for a cutoff, from the seven levels (exposed for tests). */
    static void fittedLevels (double cutoffHz, const double* feature, int numBands, double* levelDb) noexcept;

private:
    static constexpr int kPiece = 64, kWindow = 10, kSections = 3, kDelay = 256;
    struct Section
    {
        Biquad::Coefficients c;
        [[nodiscard]] Lanes process (Lanes x, Lanes& z1, Lanes& z2) const noexcept
        {
            const Lanes y = Lanes (c.b0) * x + z1;
            z1 = Lanes (c.b1) * x - Lanes (c.a1) * y + z2;
            z2 = Lanes (c.b2) * x - Lanes (c.a2) * y;
            return y;
        }
    };
    using BandFilter = std::array<Section, kSections>;  // sixth-order Butterworth band-pass
    using BandState = std::array<Lanes, 2 * kSections>;
    static void designBand (BandFilter& filter, double lowHz, double highHz, double sampleRate) noexcept;
    [[nodiscard]] static double powerOfWhite (const BandFilter& filter, double sampleRate, double highPassHz) noexcept;
    [[nodiscard]] static Lanes run (const BandFilter& f, BandState& z, Lanes x) noexcept
    {
        for (int i = 0; i < kSections; ++i)
            x = f[(std::size_t) i].process (x, z[(std::size_t) (2 * i)], z[(std::size_t) (2 * i + 1)]);
        return x;
    }
    struct Pair // the state of two channels
    {
        BandState source, breathHp;
        std::array<BandState, kFeatures> feature;
        std::array<BandState, kMaxBands> breath, harmonic;
        Lanes fast;                                       // power of the source, 5 ms
        std::array<Lanes, kMaxBands> tickPower, power;    // harmonics per band: this tick, 20 ms average
        std::array<Lanes, kMaxBands> gain, gainStep;      // of the harmonics, per channel
        std::array<Lanes, kPiece> noise, envelope;        // of the current piece
        std::array<Lanes, kDelay> delayedSource, delayedEnvelope;
    };
    void tick() noexcept;
    void judge() noexcept;

    double fs = 48000.0, cutoff = 0.0, aFast = 0.0, aPower = 0.0, aLevel = 0.0, aSpread = 0.0, aFlat = 0.0;
    int bands = 0, pairs = 1, delay = 0, tickSize = 64, tickPosition = 0, delayAt = 0;
    std::array<double, kMaxBands + 1> edges {};
    BandFilter sourceFilter, breathHighPass;
    std::array<BandFilter, kFeatures> featureFilter;
    std::array<BandFilter, kMaxBands> bandFilter;
    std::array<double, kMaxBands> whiteShare {}, distance {}; // power of the breath in a band per source power; octaves above the cutoff
    std::vector<Pair> state;
    // The last ticks: power of the source and of the seven bands, all channels together.
    std::array<std::array<double, kFeatures + 1>, kWindow> ring {};
    std::array<double, kFeatures + 1> now {};
    int ringAt = 0;
    std::array<double, kMaxBands> slopeRule {}, ceiling {}, wanted {}, breathGain {}, breathStep {};
    std::array<double, kMaxBands> longBand {};                // power of the estimates and of the source, summed over 3 s of programme
    double longSource = 0.0;
    double flat = 0.5, flatTarget = 0.5, amountNow = 0.0, loudest = 0.0, spreadWeight = 0.0, spreadMean = 0.0, spreadSquare = 0.0;
    bool known = false;                                       // a first judgement has been made since reset()
    std::uint32_t random = 0x9e3779b9u;
    long long heard = 0;
    Judgement last;
};
} // namespace spectrair

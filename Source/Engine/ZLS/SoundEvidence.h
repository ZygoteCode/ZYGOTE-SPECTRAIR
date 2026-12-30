#pragma once

#include "DSP/Core/Fft.h"

#include <array>
#include <complex>
#include <vector>

namespace spectrair
{
/** LEARN's ear (ZLS, v0.6; docs/mathematics/dsp_formulation.md): which bumps of the spectrum belong to the microphone, the
    room or an equaliser, and which to the source?

    A filter adds the same dB to everything that passes it; a source changes. So:
      frame      the envelope through the spectral peaks on a grid of half ERBs, its mean level removed
      expected   what each point should be given all the others that lie more than an ERB away: a linear least-squares
                 prediction fitted on uncoloured recordings (SoundEvidenceWeights.h; averages, not a network). A narrow
                 bump cannot be seen in the points it is predicted from.
      excess     every partial votes where it is: the height of a bump of usual width (Q 8) centred at each place that fits
                 the partials around it best. A high note has few partials and rarely one on the very top of a resonance
      sounds     frames of similar shape are one sound, however long it lasts, and every sound has one vote: a note held
                 for ten seconds says once what it says
      witnesses  voiced sounds and noise-like ones (breaths, consonants) vote apart; a formant shapes mostly the first, a
                 microphone both. Where they contradict each other the lower one counts.
      doubt      what recordings without any added bump show on their own (per person: 2 to 3 dB), and the spread between
                 the sounds divided by their number; with few sounds the spread is the usual one
      belief     probability that a bump was added, and its expected height, against the two other explanations: nothing is
                 there, or a steady bump of the source's own (many singers have one between 6.5 and 12 kHz, each at another
                 frequency and in every song: a bump there is never quite certain)
    After twelve seconds of people, guitars and songs it was never fitted on or tuned with, it tells an added resonance (Q 4 to
    14, 250 Hz to 9 kHz) from their own peaks with an area under the ROC curve of 0.85 to 0.94 at +10 dB, 0.85 to 0.97 at
    +7 dB and 0.71 to 0.87 at +4 dB, by kind of material (Research/Reports/VALIDATION_v0.6.md): good, not infallible.

    Works on audio handed over in pieces of any size, off the audio thread; allocates. JUCE-independent, deterministic. */
class SoundEvidence
{
public:
    static constexpr int kPoints = 75;
    static constexpr double kFirstErb = 3.0, kStepErb = 0.5;
    static constexpr int kPlaces = 2 * kPoints - 1;     // where a bump may be: twice as fine
    static constexpr double kPlaceErb = 0.5 * kStepErb;
    using Curve = std::array<float, kPoints>;
    using Places = std::array<float, kPlaces>;

    /** One analysed frame (kept: the sounds are grouped again whenever a result is asked for). */
    struct Frame
    {
        Curve envelope {};           // dB, mean removed
        Places excess {}, weight {}; // least-squares height of a bump at each place: numerator and denominator
        float flatness = 0.0f, levelDb = -200.0f;
        /** Power of five regions, dBFS: 100 Hz-4 kHz, 4-11 kHz, 150 Hz-2 kHz, 2-16 kHz, 8-16 kHz. */
        enum Region { Body = 0, Sibilant, Warm, Bright, Air, kRegions };
        std::array<float, kRegions> regionDb {};
    };
    /** The tonal balance of the capture, for the knobs that are not about resonances. */
    struct Tone
    {
        int sibilants = 0;             // frames whose energy sits between 4 and 11 kHz
        double sibilantDb = -100.0;    // their louder half, 4-11 kHz, against the body of the louder half of the voiced frames
        double brightnessDb = 0.0;     // 2-16 kHz against 150 Hz-2 kHz, mean of the frames
        double airOverPausesDb = 0.0;  // 8-16 kHz: the average frame against the quietest tenth of them
        double bodyOverPausesDb = 0.0; // the same for the body: dense music has no pauses, and its air falls no further
    };
    /** A place where something sticks out. */
    struct Finding
    {
        double hz = 0.0, heightDb = 0.0, doubtDb = 0.0, probability = 0.0, widthOct = 0.5;
        bool fewVoiced = false, fewNoisy = false; // what more sounds of a kind would clear up
    };
    struct Result
    {
        Places height {}, doubt {}, probability {}; // expected height of a bump where there is one, its standard deviation, belief
        int voicedSounds = 0, noisySounds = 0, frames = 0;
        double seconds = 0.0;                       // of programme (pauses do not count)
        std::vector<Finding> findings;              // most certain first; belief of kShown or more
        [[nodiscard]] bool enough() const noexcept { return voicedSounds + noisySounds >= kSoundsWanted; }
        /** Belief and height at any frequency. */
        [[nodiscard]] double probabilityAt (double hz) const noexcept;
        [[nodiscard]] double heightAt (double hz) const noexcept;
    };
    static constexpr int kSoundsWanted = 5;         // different sounds before anything can be told apart (12 s of a voice or a guitar hold about ten)
    /** Belief from which a place is worth showing, is possible, and is likely. The strengths of LEARN start at the same three:
        FIRM, NATURAL, LIGHT. How many wrong places each lets through: v06_evidence_fit.py exam --levels. */
    static constexpr double kShown = 0.3, kPossible = 0.4, kLikely = 0.6;

    void prepare (double sampleRate);
    void reset() noexcept;
    /** The next n samples of one or two channels. */
    void add (const float* const* audio, int numChannels, int n);
    [[nodiscard]] Result result() const;
    [[nodiscard]] Tone tone() const;
    [[nodiscard]] const std::vector<Frame>& frames() const noexcept { return heard; }
    [[nodiscard]] static double hzOf (int place) noexcept;

private:
    void analyse();
    double fs = 48000.0, hzPerBin = 23.4375;
    int size = 2048, hop = 512, filled = 0;
    RealFft fft;
    std::vector<float> window, scaled;
    std::array<std::vector<float>, 2> ring;           // the last `size` samples, oldest first
    std::vector<std::complex<float>> spectrum;
    std::vector<double> power, level, erbOfBin;
    std::vector<double> peakErb, peakLevel;
    std::vector<Frame> heard;
};
} // namespace spectrair

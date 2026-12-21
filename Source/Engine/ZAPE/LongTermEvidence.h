#pragma once

#include <vector>

namespace spectrair
{
/** The spectral peaks of one frame, as the analyser found them (positions in ERB numbers, levels in dB). */
struct PeakList
{
    const float* level = nullptr;
    const float* erb = nullptr;
    const float* quality = nullptr;
    const float* tonality = nullptr;  // of the neighbourhood of each peak
    const float* presence = nullptr;  // 0..1, programme rather than background
    int count = 0;
};

/** Envelope through the reliable peaks of one frame on a grid of 0.25 ERB, with the prefix sums that make a
    regression over any range of the grid cost O(1). */
class FrameEnvelope
{
public:
    static constexpr double kStepErb = 0.25;

    void prepare (int gridPoints, double firstErb, int maxPeaks);
    /** False when fewer than three peaks describe the envelope. */
    bool build (const PeakList& peaks) noexcept;

    [[nodiscard]] int size() const noexcept { return n; }
    [[nodiscard]] double firstErb() const noexcept { return z0; }

    std::vector<float> level;    // dB, linear between neighbouring peaks
    std::vector<float> weight;   // trust as surroundings: 1 within 1 ERB of a peak, 0.25 within 2
    std::vector<float> centre;   // trust as the centre of a comparison: only close to a peak
    std::vector<float> tonality; // of the nearest peak
    std::vector<double> s0, s1, s2, t0, t1, kind; // prefix sums of w, w x, w x^2, w y, w x y, w tonality

private:
    int n = 0;
    double z0 = 1.0;
    std::vector<int> reliable; // peaks that describe the envelope
};

/** What stays at one frequency while the programme moves: bumps of the long-term peak envelope at two scales, and
    the note profile. One instance follows the programme with a memory of seconds; a second pair, without
    forgetting, learns a whole song (SongProfile.h). docs/mathematics/dsp_formulation.md §3.4, §3.5, §3.8.

    Each frame compares the envelope at a grid point with a straight line through it on both sides (the centre
    excluded), and the SIGNED deviations are averaged: moving peaks (formants, melodies) cancel, fixed bumps stay. */
class LongTermEvidence
{
public:
    /** updatesPerSecond: calls of update() per second of programme. */
    void prepare (int gridPoints, double updatesPerSecond, int maxPeaks);
    void reset() noexcept;

    /** memoryS: seconds of programme that count (0: all of it). unlike: 0..1, how far a tone among noise (or noise among
        tones) may be compared with its surroundings: partials are otherwise compared with partials, noise with
        noise. notes: also update the note profile. */
    void update (const FrameEnvelope& envelope, const PeakList& peaks, double memoryS, double unlike, bool notes) noexcept;

    /** Height of the bumps (dB, >= 0) per grid point: 1-3 ERB and 2-6 ERB scales; the same from the note profile. */
    [[nodiscard]] const std::vector<float>& narrow() const noexcept { return narrowScale.bump; }
    [[nodiscard]] const std::vector<float>& wide() const noexcept { return wideScale.bump; }
    [[nodiscard]] const std::vector<float>& noteNarrow() const noexcept { return notesNarrow; }
    [[nodiscard]] const std::vector<float>& noteWide() const noexcept { return notesWide; }

    /** For voices, and only after a whole song: height of the average level of the partials above the line through its
        close surroundings (0.75 to 1.5 ERB away). Over seconds the average still shows the formants of the vowels just
        sung; over a song they blur, and what is left narrower than that belongs to the microphone or the room. On
        twelve singers this told an added +10 dB resonance from their own peaks far better than the rules above
        (area under the ROC curve 0.88 against 0.65). */
    void updateVoicePeaks() noexcept;
    [[nodiscard]] const std::vector<float>& voicePeaks() const noexcept { return peaksOfVoice; }

private:
    struct Scale
    {
        int inner = 4, outer = 12; // grid steps to the surroundings on each side
        std::vector<float> both, left, right, seen, heard, coverage, bump;
    };
    void updateScale (Scale& scale, const FrameEnvelope& e, double memoryS, double unlike) noexcept;
    void updateNotes (const FrameEnvelope& e, const PeakList& peaks, double memoryS) noexcept;
    void noteBumps (int inner, int outer, std::vector<float>& bump) noexcept;

    int n = 0;
    double rate = 45.0;
    Scale narrowScale, wideScale;
    std::vector<float> notePower, noteLevel, noteSeen, notesNarrow, notesWide, offsets, peaksOfVoice;
    std::vector<int> tonalPeaks;
    std::vector<double> s0, s1, s2, t0, t1;
};
} // namespace spectrair

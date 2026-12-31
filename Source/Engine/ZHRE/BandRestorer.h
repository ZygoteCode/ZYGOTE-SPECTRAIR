#pragma once

#include "Engine/Channels.h"
#include "DSP/Filtering/Biquad.h"
#include "Engine/ZHRE/HarmonicExciter.h"
#include "Engine/ZHRE/LostBand.h"

#include <array>
#include <vector>

namespace spectrair
{
/** ZHRE band restoration: new content above the cutoff of a band-limited recording (lossy files, old or
    telephone recordings), docs/research/.../bandwidth_extension.md.

    Cutoff detection (per frame, from the power spectrum the analysis already has): long-term average of
    250 Hz bands over ~3 s of programme; a cutoff is a drop of at least 25 dB between the three bands below
    and EVERYTHING above it, held for 1.5 s. Natural roll-offs, however dark, lose a few dB over that
    distance and are left alone. The user may also set the frequency.

    Generation up to v0.5: the harmonic generator with an even characteristic takes the octave below the cutoff and
    returns its second harmonics above it (4th-order high-pass at the cutoff); its input is normalised by
    the envelope of the source band, so the result does not depend on the level. Their level follows the
    recording: the spectral slope of that octave (dB/octave, least squares) is continued above the cutoff
    with 6 dB/octave of safety, and the gain keeps generated / source power at that ratio at every moment
    (5 ms trackers, shared by the channels), so transients carry over. On real voices this left vowels 3 to 6 dB too
    loud above the cutoff and consonants up to 8 dB too quiet, with too much of a buzz.

    Generation since v0.6 (algorithm 6): breath and harmonics together, each third of an octave at a level judged from
    moment to moment (LostBand.h). The detector is the same, but also finds the end of telephone recordings (from
    3.25 kHz; the drop has to be 40 dB there, 25 dB from 4.25 kHz, as voices fall steeply at 3 to 4 kHz on their own).

    The amount is always the user's: it does not depend on the detected frequency. No phase multiplication
    or spectral copying (see the patent notes). Allocation-free after prepare(). */
class BandRestorer
{
public:
    /** breathDelay: samples by which the main path waits for the harmonic generator (0: Zero Latency). */
    void prepare (double sampleRate, int fftSize, int hop, int maxChannels, bool longFilters, int breathDelay = 0);
    void reset() noexcept;
    /** amount 0..1; automatic: use the detected cutoff, otherwise manualHz. algorithm: 6 or more for the v0.6 generation,
        less for exactly that of v0.5. */
    void setParameters (double amount, bool automatic, double manualHz, int algorithm = 5) noexcept;

    /** Once per frame: power spectrum of the input (fftSize / 2 + 1 bins, FFT scale). */
    void analyse (const float* power) noexcept;
    /** n samples of every channel; adds nothing itself: out receives the generated content. */
    void process (const float* const* in, float* const* out, int numChannels, int n) noexcept;

    [[nodiscard]] bool active() const noexcept
    {
        return rebuilt ? (amount > 0.0 && cutoff > 0.0) || ! lost.isSilent() : amount > 0.0 && (cutoff > 0.0 || gain > 1.0e-4);
    }
    /** Cutoff in use (0: none) and the one found by the detector (0: none). */
    [[nodiscard]] double cutoffHz() const noexcept { return cutoff; }
    [[nodiscard]] double detectedHz() const noexcept { return detected; }
    /** The cutoff a song is known to have (0: unknown): the detector starts from it after every reset(). */
    void expect (double hz) noexcept { expected = hz; }
    /** The v0.6 generation (tests, research). */
    [[nodiscard]] const LostBand& lostBand() const noexcept { return lost; }

private:
    void selectCutoff (double hz) noexcept;
    void tuneGenerators (double hz) noexcept;
    void judgeSpectrum (const float* power, double slope, double levelAtCutoff, double sourcePower) noexcept;
    void processRebuilt (const float* const* in, float* const* out, int numChannels, int n) noexcept;
    static constexpr double kBandHz = 250.0, kLowestHz = 2000.0, kHighestCutoffHz = 19500.0, kDropDb = 25.0, kTelephoneDropDb = 40.0;
    static constexpr double kSteepVoicesHz = 7000.0; // below this voices may fall as steeply as a filter does
    double fs = 48000.0, df = 23.4375, frameRate = 93.75, aLtas = 0.0, aFast = 0.0, aGain = 0.0;
    double amount = 0.0, manual = 12000.0, cutoff = 0.0, detected = 0.0, candidate = 0.0, ratio = 0.0;
    double heldFor = 0.0, missingFor = 0.0, loudness = 0.0, sourcePower = 0.0, generatedPower = 0.0, gain = 0.0;
    double expected = 0.0;
    bool automatic = true, rebuilt = false; // rebuilt: algorithm 6
    int bands = 0, startFrames = 0;
    LostBand lost;
    std::vector<double> ltas, levelDb;
    std::vector<int> firstBin, lastBin;
    std::vector<HarmonicExciter> generators; // one per pair of channels (allocated in prepare)
    int pairs = 0; // prepared pairs of channels
    std::vector<Biquad> sourceHp;
    std::array<double, 64> sourceHistory {}; // source power at every sample of the current piece
};
} // namespace spectrair

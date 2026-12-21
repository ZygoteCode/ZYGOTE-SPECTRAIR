#pragma once

#include "Engine/EngineSettings.h"

#include <array>
#include <atomic>
#include <vector>

namespace spectrair
{
/** LEARN (ZLS, docs/mathematics/dsp_formulation.md §3.10): tries dozens of settings of the resonance control on a few
    seconds of the user's own audio and proposes three of different strength. Every candidate is a full run of the
    engine over the captured audio, twice: as it is, and with four known resonances (probes) added at places where
    nothing resonates. What is measured, from the cuts alone (no audio is compared with the input):
      removed   share of the excess taken away: at the probes (the cut there minus the cut without them, against their
                height) and at the resonances that the whole capture confirms (its song profile), averaged
      collateral energy-weighted mean cut where the capture holds no resonance, dB
      flutter   mean change of the cut from one frame to the next where it acts, dB
    64 candidates spread evenly over musical ranges (a Halton sequence), then 8 around each of the three picks. The
    picks, the flutter held below 0.3 dB: natural, the most removed with a collateral cut up to 0.25 dB; light, the
    gentlest that removes at least 60 % of that; firm, the most removed up to 0.6 dB, only when that is clearly more than
    natural. Nothing is chosen for the user, nothing is applied on its own. Deterministic: the same audio and
    settings give the same proposals. Runs off the audio thread; allocates. JUCE-independent. */
class SettingsSearch
{
public:
    /** What is searched; everything else stays as the user has it. */
    struct Values
    {
        double depth = 0.5, sensitivity = 0.5, selectivity = 0.5, detail = 0.5, releaseMs = 120.0, character = 0.5;
    };
    struct Proposal
    {
        Values values;
        double removed = 0.0, collateral = 0.0, flutter = 0.0;
        bool valid = false;
    };
    enum Kind { Light = 0, Natural, Firm };
    static constexpr int kRandom = 64, kLocal = 8;

    /** audio: numChannels (1 or 2) pointers to numSamples samples, copied. */
    void prepare (const float* const* audio, int numChannels, int numSamples, double sampleRate, const EngineSettings& base);
    /** Evaluates every candidate with `threads` workers (blocks). Returns false when cancelled. */
    bool run (int threads, const std::atomic<bool>& cancel);
    [[nodiscard]] double progress() const noexcept { return (double) done.load() / (double) (kRandom + 3 * kLocal + 1); }
    [[nodiscard]] const std::array<Proposal, 3>& proposals() const noexcept { return picks; }
    /** The same measures for the user's own settings (for comparison in the interface). */
    [[nodiscard]] const Proposal& current() const noexcept { return now; }
    [[nodiscard]] static EngineSettings apply (const EngineSettings& base, const Values& v) noexcept;

private:
    struct Judge;
    Proposal evaluate (const Values& v) const;
    void pick (const std::vector<Proposal>& all);

    double fs = 48000.0;
    int channels = 1;
    EngineSettings base;
    std::vector<std::vector<float>> clean, probed;
    std::vector<double> probeHz;
    std::vector<float> resonance;   // per bin of the main analysis: dB of excess that the capture confirms
    std::array<Proposal, 3> picks {};
    Proposal now;
    std::atomic<int> done { 0 };
};
} // namespace spectrair

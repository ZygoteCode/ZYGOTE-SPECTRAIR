#pragma once

#include "Engine/EngineSettings.h"
#include "Engine/ZLS/SoundEvidence.h"

#include <array>
#include <atomic>
#include <vector>

namespace spectrair
{
/** LEARN (ZLS, docs/mathematics/dsp_formulation.md): sets the knobs of the resonance control for a few seconds of the user's
    own audio, in three strengths, and says what it found and how sure it is.

      1. SoundEvidence listens to the whole capture: which bumps belong to the microphone, the room or an EQ (not to the
         source), with a belief and a doubt at every frequency.
      2. Each bump that is certain enough gets one of the user bands that are free, right on it: more sensitive, twice as
         deep. A band on an added +10 dB resonance removes four times as much as the default settings and changes nothing
         elsewhere (Research/Reports/VALIDATION_v0.6.md).
      3. 48 settings of six knobs, spread evenly over musical ranges (a Halton sequence), run through the real engine on the
         capture with four known resonances (probes) added at places where nothing sticks out; the finalists also run on the
         capture as it is. Measured from the cuts alone (no audio is compared with the input):
           removed    share of the bumps' height taken away, weighed with the belief in each
           caught     the same for the probes: what happens to a resonance that this passage did not show
           collateral mean cut where nothing is believed to stick out, dB, every ERB counting the same
           worst      the largest such cut over one ERB
           flutter    mean change of the cut from one frame to the next where it acts, dB
      4. Where the engine would still dig into the source, up to two more free bands take the cut back (shields).
      5. The best within the limits of each strength (light, natural, firm), then a few more settings around it.
      6. The other knobs: De-Ess where the consonants are louder than in three of four untreated studio voices; Mid and High
         Air for dark programme whose highs follow it (and are not its background); Restore where the recording ends early.

    Up to v0.5 the judge was the average of the passage over time: it took seven natural peaks of a clean singer for
    resonances. Nothing is chosen for the user, nothing is applied on its own. Deterministic: the same audio and settings
    give the same proposals. Runs off the audio thread; allocates. JUCE-independent. */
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
        BandArray bands {};                       // the user's own, and the ones LEARN sets
        std::array<bool, (std::size_t) kNumBands> set {}; // which of them LEARN sets
        int corrections = 0, shields = 0;         // how many of those sit on a bump, how many protect the source
        double removed = 0.0, caught = 0.0, collateral = 0.0, worst = 0.0, worstHz = 0.0, flutter = 0.0;
        bool valid = false;
    };
    /** The knobs that are not about resonances, by fixed rules (a negative value: leave it as it is). */
    struct Others
    {
        double deEss = -1.0, midAir = -1.0, highAir = -1.0, restore = -1.0; // 0..1
        double cutoffHz = 0.0;       // where the recording ends (0: full band)
        double sibilantOverDb = 0.0; // how much louder than usual the consonants are
        double brightnessDb = 0.0;
        bool hiss = false;           // dark, but its highs are mostly background: no air
    };
    enum Kind { Light = 0, Natural, Firm };
    static constexpr int kRandom = 48, kLocal = 8;
    static constexpr double kTrialSeconds = 8.0;  // the settings are tried on the most varied passage of this length

    /** audio: numChannels (1 or 2) pointers to numSamples samples, copied. free: the bands LEARN may use (those that are off, and
        the ones it set itself before). */
    void prepare (const float* const* audio, int numChannels, int numSamples, double sampleRate, const EngineSettings& base,
                  const std::array<bool, (std::size_t) kNumBands>& free = { true, true, true, true, true, true });
    /** Evaluates every candidate with `threads` workers (blocks). Returns false when cancelled. */
    bool run (int threads, const std::atomic<bool>& cancel);
    /** Only the knobs that follow rules (one run of the engine, for its cutoff detector). */
    void predict();
    [[nodiscard]] double progress() const noexcept;
    [[nodiscard]] const std::array<Proposal, 3>& proposals() const noexcept { return picks; }
    /** The same measures for the user's own settings (for comparison in the interface). */
    [[nodiscard]] const Proposal& current() const noexcept { return now; }
    [[nodiscard]] const Others& others() const noexcept { return rest; }
    /** What the capture says about the recording. */
    [[nodiscard]] const SoundEvidence::Result& heard() const noexcept { return evidence; }
    /** Enough different sounds, and nothing that sticks out and is not the source's own. */
    [[nodiscard]] bool nothingToCorrect() const noexcept { return evidence.enough() && evidence.findings.empty(); }
    [[nodiscard]] static EngineSettings apply (const EngineSettings& base, const Proposal& p) noexcept;

private:
    struct Trial { Proposal p; std::vector<float> cut; double cutoffHz = 0.0; bool withProbes = false; }; // cut: energy-weighted mean per bin, dB
    void predictOthers (const Trial& own);
    /** both: with and without the probes (slower, exact); otherwise with them only, their surroundings left out. */
    [[nodiscard]] Trial evaluate (const Proposal& candidate, bool both) const;
    void judge (Trial& t, const std::vector<BandSettings>& shields) const;
    [[nodiscard]] std::vector<BandSettings> correctionsFor (int kind) const;
    [[nodiscard]] std::vector<BandSettings> shieldsFor (const Trial& t, int kind, int most) const;
    [[nodiscard]] Proposal compose (const Values& v, const std::vector<BandSettings>& corrections, const std::vector<BandSettings>& shields) const;
    [[nodiscard]] double score (const Proposal& p, int kind) const;
    [[nodiscard]] std::vector<Trial> evaluateAll (const std::vector<Proposal>& list, bool both, int threads, const std::atomic<bool>& cancel);

    double fs = 48000.0, binHz = 23.4375;
    int channels = 1, bins = 0;
    EngineSettings base;
    std::array<bool, (std::size_t) kNumBands> free {};
    int freeCount = 0;
    std::vector<std::vector<float>> clean, probed;
    std::vector<double> probeHz;
    SoundEvidence::Result evidence;
    SoundEvidence::Tone tone;
    Others rest;
    std::vector<float> belief, height, erbWeight; // per bin of the main analysis
    std::vector<bool> nearProbe;
    std::array<Proposal, 3> picks {};
    Proposal now;
    std::atomic<int> done { 0 }, total { 1 };     // read by the interface while the search runs
};
} // namespace spectrair

#pragma once

#include "DSP/Core/DelayLine.h"
#include "Engine/SpectrairEngine.h"
#include "Engine/ZLS/SettingsSearch.h"
#include "Parameters/ParameterLayout.h"
#include "Plugin/BackgroundWorker.h"
#include "Plugin/ChannelLayout.h"
#include "Plugin/DisplayData.h"
#include "Presets/PresetManager.h"
#include "Presets/SettingsSlots.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace spectrair
{
/** Lock-free meters published by the audio thread once per block (latest values; peaks are maxima
    since the GUI last read them). */
struct MeterState
{
    std::atomic<float> inputPeak[2] {}, outputPeak[2] {};
    std::atomic<float> meanReductionDb {}, maxReductionDb {}, meanEnhanceDb {}, exciterLevelDb { -120.0f };
    std::atomic<float> budgetCost {}, budgetLimit { 1.0f }, lambdaReduction { 1.0f }, lambdaEnhance { 1.0f };
    std::atomic<float> transient {}, sibilance {};
    std::atomic<int> latencySamples { 0 }, fftSize { 0 }, numChannels { 2 };
    std::atomic<bool> sidechainConnected { false };
    std::atomic<int> linkHeard { 0 };   // instances of the group heard in the last block (instances that talk)
    /** LUFS of input (0) and output (1): momentary, short-term, integrated. */
    std::atomic<float> momentary[2] { -120.0f, -120.0f }, shortTerm[2] { -120.0f, -120.0f }, integrated[2] { -120.0f, -120.0f };
    std::atomic<float> limiterGainDb { 0.0f }, detectedCutoffHz { 0.0f }, voiceConfidence { 0.0f };

    static void raise (std::atomic<float>& a, float v) noexcept
    {
        float current = a.load (std::memory_order_relaxed);
        while (v > current && ! a.compare_exchange_weak (current, v, std::memory_order_relaxed)) {}
    }
    static float take (std::atomic<float>& a) noexcept { return a.exchange (0.0f, std::memory_order_relaxed); }
};

/** ZYGOTE SPECTRAIR audio processor (JUCE side): host callbacks, parameters, state, meters and the
    GUI display feed. All signal processing lives in the JUCE-independent spectrair_dsp library. */
class SpectrairProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    SpectrairProcessor();
    ~SpectrairProcessor() override;

    void prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    const juce::String getName() const override { return "ZYGOTE SPECTRAIR"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParameter; }

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return state; }
    juce::UndoManager& getUndoManager() noexcept { return undoManager; }
    MeterState& getMeters() noexcept { return meters; }
    /** GUI thread: copies the newest spectrum frame if there is one. */
    bool readDisplay (DisplayFrame& out) noexcept { return display.read (out); }
    /** Applies a changed quality mode or limiter, which need new buffers and change the latency (message
        thread; called by a 10 Hz timer, public for tests). */
    void updateSetup();
    /** LEARN (message thread): captures programme (pauses do not count) until enough different sounds were heard - from 8 to
        20 seconds, or exactly as many as asked for - then tries dozens of settings on it in the background and proposes
        three. Nothing changes until one is applied. */
    enum class LearnPhase { Idle, Listening, Trying, Ready };
    static constexpr double kLearnLeastSeconds = 8.0, kLearnMostSeconds = 20.0;
    void startLearn (double seconds = 0.0);
    void cancelLearn();
    [[nodiscard]] LearnPhase learnPhase() const noexcept { return (LearnPhase) learnState.load(); }
    /** 0..1 within the current phase. */
    [[nodiscard]] double learnProgress() const noexcept;
    [[nodiscard]] const std::array<SettingsSearch::Proposal, 3>& learnProposals() const noexcept { return search.proposals(); }
    [[nodiscard]] const SettingsSearch::Proposal& learnCurrent() const noexcept { return search.current(); }
    /** De-Ess, air and Restore, the same for all three. */
    [[nodiscard]] const SettingsSearch::Others& learnOthers() const noexcept { return search.others(); }
    /** What sticks out in the recording and is not the source's own: until the settings are ready, what was heard so far. */
    [[nodiscard]] const SoundEvidence::Result& learnHeard() const noexcept { return learnPhase() == LearnPhase::Ready ? search.heard() : heardSoFar; }
    /** The bands the next LEARN may use: those that are off, and those it set itself and nobody has touched since. */
    [[nodiscard]] std::array<bool, (std::size_t) kNumBands> bandsLearnMayUse() const noexcept;
    /** Applies proposal 0 (light), 1 (natural) or 2 (firm), with the bands it needs and the other knobs: one undo step. */
    void applyLearnProposal (int kind);

    /** SONG PROFILE (message thread). Learning listens to the playing song, or reads a file in the background. */
    void startSongLearning();
    void stopSongLearning();
    [[nodiscard]] bool isLearningSong() const noexcept { return songLearning.load(); }
    void learnSongFromFile (const juce::File& file);
    void clearSong();
    /** The session's profile (empty: none); while learning, the latest snapshot. */
    [[nodiscard]] const SongProfile& songProfile() const noexcept { return song; }
    /** REFERENCE (message thread): a recording whose tonal balance the output approaches (Match Amount, Range). */
    void loadReference (const juce::File& file);
    /** A reference measured elsewhere (tools, tests). */
    void setReference (const LongTermSpectrum& spectrum, const juce::String& name);
    void clearReference();
    [[nodiscard]] const juce::String& referenceName() const noexcept { return referenceTitle; }
    [[nodiscard]] const LongTermSpectrum& referenceSpectrum() const noexcept { return reference; }
    [[nodiscard]] const ToneMatchCurve& matchCurve() const noexcept { return curve; }
    /** What a file job (song or reference) is doing, or the error it ended with; empty when idle. */
    [[nodiscard]] juce::String jobStatus() const;
    [[nodiscard]] bool isJobRunning() const noexcept { return jobRunning.load(); }
    /** For tests and tools: what the 10 Hz timer does. */
    void pollNow() { pollJobs(); }
    /** For tests and tools: waits until the file jobs and the search are done (message thread pumps nothing). */
    void waitForJobs (double maxSeconds = 60.0);
    /** The host restarts playback (a bounce, a jump): with a song profile in use, the next block starts from scratch so
        that every bounce is the same. */
    void reset() override;
    /** Restarts the integrated loudness of both meters at the next block. */
    void resetLoudness() noexcept { loudnessResetRequested.store (true); }

    /** Created on first use, on the message thread (reads preset files). */
    presets::PresetManager& getPresetManager();
    /** The A/B settings: kept here so that they survive closing the window. */
    presets::SettingsSlots& getSlots() noexcept { return slots; }

    /** Instances that talk: this instance's place on the shared board (-1: the board was full). */
    [[nodiscard]] int linkSlot() const noexcept { return boardSlot; }
    /** The host's name for the track (shown to the other instances of the group). */
    void updateTrackProperties (const TrackProperties& properties) override;

protected:
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

private:
    void timerCallback() override { updateSetup(); pollJobs(); }
    void pollJobs();
    void publishSong();
    void updateMatch (bool force);
    void readFile (const juce::File& file, const std::function<void (const float* const*, int, int, double)>& sink, double maxSeconds);
    void publishDisplay() noexcept;
    void applyQuality (QualityMode q, LimiterMode limiter);
    void processBypassDelay (juce::AudioBuffer<float>& main, int numChannels, int numSamples) noexcept;

    juce::UndoManager undoManager { 30000, 30 };
    juce::AudioProcessorValueTreeState state;
    params::ParameterReader reader;
    SpectrairEngine engine;
    EngineSettings settings;
    MeterState meters;
    TripleBuffer<DisplayFrame> display;
    DelayLine bypassDelay;
    juce::AudioParameterBool* bypassParameter = nullptr;
    std::unique_ptr<presets::PresetManager> presetManager;
    presets::SettingsSlots slots { *this };
    // Song profile: the session's copy lives here; the audio thread gets it through songToEngine and returns snapshots
    // of what it learns through songFromEngine.
    SongProfile song, songAudio;
    TripleBuffer<SongProfile> songToEngine, songFromEngine;
    std::atomic<int> songCommand { 0 };          // 1 start, 2 stop (the audio thread acts at its next block)
    std::atomic<bool> songLearning { false }, resetRequested { false };
    bool songUsed = false, songHeld = false, wasPlaying = false; // audio thread
    int snapshotIn = 0;                          // audio thread: samples until the next snapshot while learning
    // Reference and the match curve.
    LongTermSpectrum reference;
    juce::String referenceTitle;
    ToneMatchCurve curve, curveAudio;
    TripleBuffer<ToneMatchCurve> curveToEngine;
    double matchAmountUsed = -1.0, matchRangeUsed = -1.0;
    // Background work: file jobs and the settings search.
    BackgroundWorker jobs;
    std::atomic<bool> jobRunning { false }, jobCancel { false };
    mutable juce::CriticalSection jobLock;
    juce::String jobText;
    std::unique_ptr<SongProfile> jobSong;
    std::unique_ptr<LongTermSpectrum> jobReference;
    juce::String jobReferenceName;
    // LEARN: capture, then search.
    std::vector<std::vector<float>> capture;
    std::atomic<int> captureWritten { 0 }, learnState { 0 };
    std::atomic<bool> capturing { false }, searchDone { false }, searchCancel { false };
    std::atomic<bool> captureEnough { false };   // the message thread has heard enough: stop here
    SongProfile snapshot;                        // message thread: the newest one from the audio thread
    bool songWasLearning = false, captureFixed = false;
    int captureWanted = 0, earRead = 0, earPolls = 0;
    SoundEvidence ear;                           // message thread: counts the different sounds while the capture goes on
    SoundEvidence::Result heardSoFar;
    SettingsSearch search;
    /** The bands LEARN set last (all values as set): as long as they are untouched the next LEARN may use them again. */
    BandArray learnedBands {};
    std::array<bool, (std::size_t) kNumBands> learnedSet {};
    double preparedRate = 0.0;
    int preparedBlock = 0, preparedChannels = 2;
    // Surround: the channels' roles for each Surround Link mode (computed in prepareToPlay), the mode in use.
    std::array<std::array<ChannelRole, kMaxChannels>, 3> rolesByLink {};
    int rolesApplied = -1;
    std::array<std::array<float, 512>, kMaxChannels> dryCopy {}; // audio thread: the input of the current piece
    // Instances that talk: the board slot, what is heard from the group and what is published to it (audio thread).
    int boardSlot = -1;
    std::array<float, LinkBoard::kPoints> keyLevel {}, keyFloor {}, ownLevel {}, ownFloor {};
    long long lastDisplayFrame = -1;
    float bypassMix = 0.0f; // 0 = processed, 1 = bypassed (click-free ramp)
    bool hostBypassedLastBlock = false;
    std::atomic<bool> loudnessResetRequested { false };
};
} // namespace spectrair

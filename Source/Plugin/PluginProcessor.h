#pragma once

#include "DSP/Core/DelayLine.h"
#include "Engine/SpectrairEngine.h"
#include "Parameters/ParameterLayout.h"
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
    /** LEARN (message thread): listens to the next seconds of programme, then proposes settings. */
    void startLearn (double seconds = 8.0);
    void cancelLearn() { engine.learn().cancel(); }
    [[nodiscard]] bool isLearning() { return engine.learn().running(); }
    [[nodiscard]] double learnProgress() { return engine.learn().progress(); }
    /** The proposal, valid once learning has finished; taking it ends the learning. */
    [[nodiscard]] LearnSuggestion takeLearnSuggestion();
    void applyLearnSuggestion (const LearnSuggestion& s);
    /** Restarts the integrated loudness of both meters at the next block. */
    void resetLoudness() noexcept { loudnessResetRequested.store (true); }

    /** Created on first use, on the message thread (reads preset files). */
    presets::PresetManager& getPresetManager();
    /** The A/B settings: kept here so that they survive closing the window. */
    presets::SettingsSlots& getSlots() noexcept { return slots; }

protected:
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

private:
    void timerCallback() override { updateSetup(); }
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
    double preparedRate = 0.0;
    int preparedBlock = 0, preparedChannels = 2;
    long long lastDisplayFrame = -1;
    float bypassMix = 0.0f; // 0 = processed, 1 = bypassed (click-free ramp)
    bool hostBypassedLastBlock = false;
    std::atomic<bool> loudnessResetRequested { false };
};
} // namespace spectrair

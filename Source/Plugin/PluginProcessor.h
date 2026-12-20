#pragma once

#include "DSP/Core/DelayLine.h"
#include "Engine/SpectrairEngine.h"
#include "Parameters/ParameterLayout.h"
#include "Plugin/DisplayData.h"
#include "Presets/PresetManager.h"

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
    /** Created on first use, on the message thread (reads preset files). */
    presets::PresetManager& getPresetManager();

protected:
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

private:
    void timerCallback() override;
    void publishDisplay() noexcept;
    void applyQuality (QualityMode q);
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
    double preparedRate = 0.0;
    int preparedBlock = 0, preparedChannels = 2;
    long long lastDisplayFrame = -1;
    float bypassMix = 0.0f; // 0 = processed, 1 = bypassed (click-free ramp)
    bool hostBypassedLastBlock = false;
};
} // namespace spectrair

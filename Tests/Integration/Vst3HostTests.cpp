// Loads the BUILT "ZYGOTE SPECTRAIR.vst3" through JUCE's VST3 hosting code (Steinberg interfaces), as
// a host would: identity, latency, parameters, bypass, processing at several rates, state.
#include <juce_audio_processors/juce_audio_processors.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#ifndef SPECTRAIR_VST3_PATH
 #error "SPECTRAIR_VST3_PATH must point to the built .vst3 bundle"
#endif

namespace
{
std::unique_ptr<juce::AudioPluginInstance> loadPlugin (double fs, int block)
{
    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> types;
    format.findAllTypesForFile (types, SPECTRAIR_VST3_PATH);
    REQUIRE (types.size() == 1);
    juce::String error;
    auto instance = format.createInstanceFromDescription (*types[0], fs, block, error);
    INFO ("error: " << error);
    REQUIRE (instance != nullptr);
    return instance;
}
} // namespace

TEST_CASE ("The built VST3 is discovered with the right identity", "[vst3]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> types;
    format.findAllTypesForFile (types, SPECTRAIR_VST3_PATH);
    REQUIRE (types.size() == 1);
    CHECK (types[0]->name == "ZYGOTE SPECTRAIR");
    CHECK (types[0]->manufacturerName == "ZygoteCode");
    CHECK_FALSE (types[0]->isInstrument);
}

TEST_CASE ("The built VST3 processes audio in a VST3 host", "[vst3]")
{
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    juce::ScopedJuceInitialiser_GUI juce;
    auto plugin = loadPlugin (fs, 512);
    plugin->setPlayConfigDetails (2, 2, fs, 512);
    plugin->prepareToPlay (fs, 512);
    const int scale = fs > 50000.0 ? 2 : 1;
    CHECK (plugin->getLatencySamples() == 2048 * scale - 1 + 31); // Balanced (default)
    CHECK (plugin->getParameters().size() >= 37);
    CHECK (plugin->getBypassParameter() != nullptr);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    juce::Random rng (3);
    for (int b = 0; b < (int) (fs / 512.0); ++b)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                buffer.setSample (c, i, 0.3f * (rng.nextFloat() * 2.0f - 1.0f));
        plugin->processBlock (buffer, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                REQUIRE (std::isfinite (buffer.getSample (c, i)));
    }
    plugin->releaseResources();
}

TEST_CASE ("Plugin state survives a host save / load cycle", "[vst3]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto a = loadPlugin (48000.0, 256);
    auto& params = a->getParameters();
    REQUIRE (params.size() > 3);
    params[0]->setValueNotifyingHost (0.83f);
    params[2]->setValueNotifyingHost (0.27f);
    juce::MemoryBlock state;
    a->getStateInformation (state);
    auto b = loadPlugin (48000.0, 256);
    b->setStateInformation (state.getData(), (int) state.getSize());
    CHECK (std::abs (b->getParameters()[0]->getValue() - 0.83f) < 1.0e-3f);
    CHECK (std::abs (b->getParameters()[2]->getValue() - 0.27f) < 1.0e-3f);
}

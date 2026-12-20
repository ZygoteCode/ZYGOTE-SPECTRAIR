// Plugin integration tests (JUCE side): parameters, state, latency, bypass, bus layouts, presets.
#include "Parameters/ParameterLayout.h"
#include "Plugin/PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <set>

using namespace spectrair;

namespace
{
void setParam (SpectrairProcessor& p, const char* pid, float value)
{
    auto* param = p.getValueTreeState().getParameter (pid);
    REQUIRE (param != nullptr);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

juce::AudioBuffer<float> noise (int channels, int samples, int seed)
{
    juce::AudioBuffer<float> b (channels, samples);
    juce::Random r ((juce::int64) seed);
    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < samples; ++i)
            b.setSample (c, i, 0.2f * (r.nextFloat() * 2.0f - 1.0f));
    return b;
}
} // namespace

TEST_CASE ("The processor exposes every parameter with sensible defaults", "[plugin]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    CHECK (p.getParameters().size() == 37);
    CHECK (p.getBypassParameter() != nullptr);
    std::set<juce::String> ids;
    for (auto* param : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (param))
            CHECK (ids.insert (r->getParameterID()).second);
    auto value = [&] (const char* pid) { auto* q = p.getValueTreeState().getParameter (pid); return q->convertFrom0to1 (q->getValue()); };
    CHECK (value (params::id::depth) == 0.5f);
    CHECK (value (params::id::midAir) == 0.0f);
    CHECK (juce::roundToInt (value (params::id::mode)) == 2);     // Hybrid Intelligence
    CHECK (juce::roundToInt (value (params::id::quality)) == 2);  // Balanced
}

TEST_CASE ("Reported latency matches the engine in every quality mode", "[plugin][latency]")
{
    const int q = GENERATE (0, 1, 2, 3, 4);
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    setParam (p, params::id::quality, (float) q);
    p.setPlayConfigDetails (2, 2, fs, 512);
    p.prepareToPlay (fs, 512);
    int order = 0, overlap = 0;
    SpectrairEngine::qualityGeometry ((QualityMode) q, fs, order, overlap);
    CHECK (p.getLatencySamples() == (1 << order) - 1 + HarmonicExciter::latencySamples());
}

TEST_CASE ("Bypass outputs the input delayed by the reported latency", "[plugin][bypass]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 480);
    p.prepareToPlay (48000.0, 480);
    setParam (p, params::id::depth, 1.0f);
    setParam (p, params::id::highAir, 0.8f);
    setParam (p, params::id::bypass, 1.0f);
    const int lat = p.getLatencySamples();
    const auto input = noise (2, 48000, 4);
    juce::AudioBuffer<float> out (2, 48000);
    juce::MidiBuffer midi;
    for (int start = 0; start < 48000; start += 480)
    {
        juce::AudioBuffer<float> block (2, 480);
        for (int c = 0; c < 2; ++c)
            block.copyFrom (c, 0, input, c, start, 480);
        p.processBlock (block, midi);
        for (int c = 0; c < 2; ++c)
            out.copyFrom (c, start, block, c, 0, 480);
    }
    for (int i = 2 * lat + 1000; i < 48000; ++i) // after the 10 ms ramp
        REQUIRE (std::abs (out.getSample (0, i) - input.getSample (0, i - lat)) < 1.0e-6f);

    // Host bypass keeps the latency too.
    SpectrairProcessor h;
    h.setPlayConfigDetails (2, 2, 48000.0, 480);
    h.prepareToPlay (48000.0, 480);
    juce::AudioBuffer<float> hb (2, 4800);
    for (int c = 0; c < 2; ++c)
        hb.copyFrom (c, 0, input, c, 0, 4800);
    h.processBlockBypassed (hb, midi);
    for (int i = lat; i < 4800; ++i)
        REQUIRE (hb.getSample (1, i) == input.getSample (1, i - lat));
}

TEST_CASE ("State survives a save / load cycle and missing parameters take their defaults", "[plugin][state]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor a;
    setParam (a, params::id::depth, 0.8f);
    setParam (a, params::id::highHz, 9000.0f);
    setParam (a, params::id::mode, 5.0f);
    juce::MemoryBlock blob;
    a.getStateInformation (blob);
    SpectrairProcessor b;
    setParam (b, params::id::sensitivity, 0.9f); // must return to the default when the session lacks it? (it is present)
    b.setStateInformation (blob.getData(), (int) blob.getSize());
    auto value = [] (SpectrairProcessor& p, const char* pid) { auto* q = p.getValueTreeState().getParameter (pid); return q->convertFrom0to1 (q->getValue()); };
    CHECK (std::abs (value (b, params::id::depth) - 0.8f) < 1.0e-3f);
    CHECK (std::abs (value (b, params::id::highHz) - 9000.0f) < 1.0f);
    CHECK (juce::roundToInt (value (b, params::id::mode)) == 5);
    CHECK (std::abs (value (b, params::id::sensitivity) - 0.5f) < 1.0e-3f);

    // A session saved without a parameter (older version): that parameter takes its default.
    auto xml = juce::AudioProcessor::getXmlFromBinary (blob.getData(), (int) blob.getSize());
    REQUIRE (xml != nullptr);
    for (auto* child = xml->getFirstChildElement(); child != nullptr; child = child->getNextElement())
        if (child->getStringAttribute ("id") == params::id::depth)
        {
            xml->removeChildElement (child, true);
            break;
        }
    juce::MemoryBlock older;
    juce::AudioProcessor::copyXmlToBinary (*xml, older);
    SpectrairProcessor c;
    setParam (c, params::id::depth, 0.9f);
    c.setStateInformation (older.getData(), (int) older.getSize());
    CHECK (std::abs (value (c, params::id::depth) - 0.5f) < 1.0e-3f);
}

TEST_CASE ("Main and sidechain bus layouts", "[plugin][buses]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    auto layout = p.getBusesLayout();
    layout.inputBuses.getReference (0) = juce::AudioChannelSet::mono();
    layout.outputBuses.getReference (0) = juce::AudioChannelSet::mono();
    CHECK (p.checkBusesLayoutSupported (layout));
    layout.inputBuses.getReference (0) = juce::AudioChannelSet::stereo();
    CHECK_FALSE (p.checkBusesLayoutSupported (layout)); // in != out
    layout.outputBuses.getReference (0) = juce::AudioChannelSet::stereo();
    CHECK (p.checkBusesLayoutSupported (layout));
    layout.inputBuses.getReference (1) = juce::AudioChannelSet::disabled();
    CHECK (p.checkBusesLayoutSupported (layout));
    layout.inputBuses.getReference (1) = juce::AudioChannelSet::create5point1();
    CHECK_FALSE (p.checkBusesLayoutSupported (layout));
}

TEST_CASE ("Every factory preset is valid, loads and processes audio safely", "[plugin][presets]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    auto& manager = p.getPresetManager();
    const auto& presets = manager.getPresets();
    int factory = 0;
    std::set<juce::String> names, categories;
    juce::MidiBuffer midi;
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        if (! presets[(std::size_t) i].factory)
            continue;
        ++factory;
        const auto& info = presets[(std::size_t) i];
        INFO ("preset " << info.name);
        CHECK (names.insert (info.name).second);
        categories.insert (info.category);
        CHECK (info.description.isNotEmpty());
        CHECK (info.intendedSource.isNotEmpty());
        CHECK (info.intendedResult.isNotEmpty());
        CHECK (info.intensity.isNotEmpty());
        CHECK (info.limitations.isNotEmpty());
        CHECK (info.notes.isNotEmpty());
        REQUIRE (manager.load (i));
        auto buffer = noise (2, 512, i);
        for (int b = 0; b < 4; ++b)
        {
            p.processBlock (buffer, midi);
            for (int c = 0; c < 2; ++c)
                for (int s = 0; s < 512; ++s)
                    REQUIRE (std::isfinite (buffer.getSample (c, s)));
        }
    }
    CHECK (factory >= 250);
    CHECK (categories.size() >= 36);
}

// Plugin integration tests (JUCE side): parameters, state, latency, bypass, bus layouts, presets.
#include "Parameters/ParameterLayout.h"
#include "Plugin/PluginProcessor.h"
#include "UI/PresetBrowser.h"
#include "UI/SpectrumDisplay.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <functional>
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

float getParam (SpectrairProcessor& p, const juce::String& pid)
{
    auto* param = p.getValueTreeState().getParameter (pid);
    REQUIRE (param != nullptr);
    return param->convertFrom0to1 (param->getValue());
}

/** A 200 Hz harmonic tone whose partials near 3 kHz are lifted by up to 12 dB (Gaussian, 150 Hz wide). */
void processResonantTone (SpectrairProcessor& p, double seconds, double fs = 48000.0)
{
    const int block = 480;
    juce::AudioBuffer<float> b (2, block);
    juce::MidiBuffer midi;
    double t = 0.0;
    for (int n = 0; n < (int) (seconds * fs / block); ++n)
    {
        for (int i = 0; i < block; ++i, t += 1.0 / fs)
        {
            double v = 0.0;
            for (int k = 1; k <= 60; ++k)
            {
                const double d = (200.0 * k - 3000.0) / 150.0;
                v += std::pow (10.0, 12.0 * std::exp (-0.5 * d * d) / 20.0) / k * std::sin (juce::MathConstants<double>::twoPi * 200.0 * k * t);
            }
            b.setSample (0, i, (float) (0.1 * v));
            b.setSample (1, i, (float) (0.1 * v));
        }
        p.processBlock (b, midi);
    }
}
} // namespace

TEST_CASE ("The processor exposes every parameter with sensible defaults", "[plugin]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    CHECK (p.getParameters().size() == 94); // 37 of v0.1, 12 of v0.2, 6 bands of 7, 3 of v0.3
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
    const int q = GENERATE (0, 1, 2, 3, 4, 5);
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    setParam (p, params::id::quality, (float) q);
    p.setPlayConfigDetails (2, 2, fs, 512);
    p.prepareToPlay (fs, 512);
    CHECK (p.getLatencySamples() == SpectrairEngine::latencyFor ((QualityMode) q, fs));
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

TEST_CASE ("The true-peak limiter changes the reported latency, the soft clipper does not", "[plugin][limiter]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    const int normal = p.getLatencySamples();
    setParam (p, params::id::limiter, 1.0f);
    p.updateSetup();
    CHECK (p.getLatencySamples() == normal);
    setParam (p, params::id::limiter, 2.0f);
    p.updateSetup();
    CHECK (p.getLatencySamples() == normal + 88);
    setParam (p, params::id::quality, 1.0f);
    p.updateSetup();
    CHECK (p.getLatencySamples() == SpectrairEngine::latencyFor (QualityMode::LowLatency, 48000.0) + 88);
}

TEST_CASE ("A/B slots keep both settings and the morph blends between them", "[plugin][ab]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    auto& slots = p.getSlots();
    CHECK_FALSE (slots.isReady());
    setParam (p, params::id::depth, 0.2f);
    setParam (p, params::id::quality, 1.0f);
    slots.toggle(); // B starts as a copy of A
    CHECK (slots.active() == 1);
    CHECK (getParam (p, params::id::depth) == 0.2f);
    setParam (p, params::id::depth, 0.8f);
    setParam (p, params::id::restoreAuto, 0.0f);
    setParam (p, params::id::quality, 3.0f);
    slots.toggle();
    CHECK (std::abs (getParam (p, params::id::depth) - 0.2f) < 1.0e-3f);
    CHECK (getParam (p, params::id::restoreAuto) == 1.0f);
    CHECK (juce::roundToInt (getParam (p, params::id::quality)) == 3); // not part of the comparison
    slots.beginMorph();
    slots.morph (0.5f);
    CHECK (std::abs (getParam (p, params::id::depth) - 0.5f) < 1.0e-3f);
    CHECK (getParam (p, params::id::restoreAuto) == 0.0f); // switches change half way
    slots.morph (0.25f);
    CHECK (std::abs (getParam (p, params::id::depth) - 0.35f) < 1.0e-3f);
    CHECK (getParam (p, params::id::restoreAuto) == 1.0f);
    // From a blend, A/B goes to the other end and the blend is not written into a slot.
    slots.toggle();
    CHECK (std::abs (getParam (p, params::id::depth) - 0.8f) < 1.0e-3f);
    slots.toggle();
    CHECK (std::abs (getParam (p, params::id::depth) - 0.2f) < 1.0e-3f);
}

TEST_CASE ("The preset browser searches, auditions, compares and goes back", "[plugin][presets][browser]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    auto& manager = p.getPresetManager();
    const auto& all = manager.getPresets();
    REQUIRE (all.size() >= 250);
    // Values computed without loading are the values that loading sets.
    for (int i : { 0, 100, 200 })
    {
        const auto values = manager.valuesOf (i);
        REQUIRE (values.size() == (size_t) p.getParameters().size());
        REQUIRE (manager.load (i));
        for (int k = 0; k < p.getParameters().size(); ++k)
            CHECK (std::abs (p.getParameters()[k]->getValue() - values[(size_t) k]) < 1.0e-5f);
    }
    CHECK (presets::PresetManager::matches (all[0], all[0].name.toUpperCase()));
    CHECK (presets::PresetManager::matches (all[0], all[0].category + " " + all[0].name));
    CHECK_FALSE (presets::PresetManager::matches (all[0], all[0].name + " zzz"));

    setParam (p, params::id::depth, 0.123f);
    ui::PresetBrowser browser (manager, p.getSlots());
    browser.setSize (900, 400);
    browser.open();
    CHECK (browser.shown().size() == all.size());
    browser.setSearch ("vocal air");
    CHECK (browser.shown().size() >= 3);
    CHECK (browser.shown().size() < 80);
    for (int i : browser.shown())
        CHECK (presets::PresetManager::matches (all[(size_t) i], "vocal air"));
    // Escape: back to the settings before the browser was opened.
    manager.load (browser.shown().front());
    CHECK (browser.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)));
    CHECK (std::abs (getParam (p, params::id::depth) - 0.123f) < 1.0e-3f);
    CHECK_FALSE (browser.isVisible());
}

TEST_CASE ("Learn tries settings on the captured audio and applies a proposal as one undo step", "[plugin][learn]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 480);
    p.prepareToPlay (48000.0, 480);
    p.startLearn (3.0);
    CHECK (p.learnPhase() == SpectrairProcessor::LearnPhase::Listening);
    processResonantTone (p, 3.2);
    p.waitForJobs();
    REQUIRE (p.learnPhase() == SpectrairProcessor::LearnPhase::Ready);
    const auto& picks = p.learnProposals();
    for (int i = 0; i < 3; ++i)
        INFO ("proposal " << i << ": removed " << picks[(std::size_t) i].removed << ", collateral " << picks[(std::size_t) i].collateral << " dB");
    REQUIRE (picks[0].valid);
    // A strong resonance: the proposals remove more than the settings LEARN started from.
    CHECK (picks[0].removed > p.learnCurrent().removed);
    const float before = getParam (p, params::id::depth);
    p.applyLearnProposal (0);
    CHECK (std::abs (getParam (p, params::id::depth) - (float) picks[0].values.depth) < 1.0e-3f);
    CHECK (std::abs (getParam (p, params::id::selectivity) - (float) picks[0].values.selectivity) < 1.0e-3f);
    CHECK (p.getUndoManager().undo());
    CHECK (std::abs (getParam (p, params::id::depth) - before) < 1.0e-3f);
}

TEST_CASE ("The song profile and the reference live in the session, not in presets or A/B", "[plugin][song]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor a;
    a.setPlayConfigDetails (2, 2, 48000.0, 480);
    a.prepareToPlay (48000.0, 480);
    a.startSongLearning();
    processResonantTone (a, 0.1); // the audio thread starts learning at its next block
    processResonantTone (a, 4.0);
    a.stopSongLearning();
    processResonantTone (a, 0.1);
    a.waitForJobs();
    REQUIRE_FALSE (a.isLearningSong());
    REQUIRE_FALSE (a.songProfile().empty());
    CHECK (a.songProfile().seconds > 3.0);
    CHECK_FALSE (a.songProfile().spectrum.empty());
    // Two parameters: presets and A/B leave them alone.
    CHECK (params::isExcludedFromPresets (params::id::useSong));
    CHECK (params::isExcludedFromPresets (params::id::matchAmount));

    juce::MemoryBlock blob;
    a.getStateInformation (blob);
    SpectrairProcessor b;
    b.setStateInformation (blob.getData(), (int) blob.getSize());
    CHECK (std::abs (b.songProfile().seconds - a.songProfile().seconds) < 0.01);
    CHECK (b.songProfile().parts[SongProfile::Linked].narrow == a.songProfile().parts[SongProfile::Linked].narrow);
    CHECK (b.songProfile().spectrum.db == a.songProfile().spectrum.db);
    // Presets carry none of it.
    const auto json = b.getPresetManager().captureCurrent ("x", "User", {});
    CHECK_FALSE (json.contains ("SONG"));
    b.clearSong();
    CHECK (b.songProfile().empty());
}

TEST_CASE ("With a song profile in use every playback gives the same output", "[plugin][song]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 480);
    p.prepareToPlay (48000.0, 480);
    p.startSongLearning();
    processResonantTone (p, 3.0);
    p.stopSongLearning();
    processResonantTone (p, 0.1);
    p.waitForJobs();
    REQUIRE_FALSE (p.songProfile().empty());
    // The same two seconds, played twice: the host restarts playback before each.
    auto play = [&p] {
        p.reset();
        const int block = 480;
        std::vector<float> out;
        juce::AudioBuffer<float> b (2, block);
        juce::MidiBuffer midi;
        double t = 0.0;
        for (int n = 0; n < 200; ++n)
        {
            for (int i = 0; i < block; ++i, t += 1.0 / 48000.0)
            {
                double v = 0.0;
                for (int k = 1; k <= 60; ++k)
                    v += std::sin (juce::MathConstants<double>::twoPi * 200.0 * k * t) / k;
                b.setSample (0, i, (float) (0.1 * v));
                b.setSample (1, i, (float) (0.1 * v));
            }
            p.processBlock (b, midi);
            out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + block);
        }
        return out;
    };
    const auto first = play();
    processResonantTone (p, 1.0); // something else in between
    const auto second = play();
    CHECK (first == second);
}

TEST_CASE ("A/B survives closing the window", "[plugin][ab]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    setParam (p, params::id::depth, 0.2f);
    auto abButton = [] (juce::Component& editor) -> juce::Button* {
        std::function<juce::Button* (juce::Component&)> find = [&] (juce::Component& c) -> juce::Button* {
            if (auto* b = dynamic_cast<juce::TextButton*> (&c); b != nullptr && (b->getButtonText() == "A" || b->getButtonText() == "B"))
                return b;
            for (auto* child : c.getChildren())
                if (auto* b = find (*child))
                    return b;
            return nullptr;
        };
        return find (editor);
    };
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        auto* ab = abButton (*editor);
        REQUIRE (ab != nullptr);
        ab->onClick(); // B: a copy of A, as the user does it
        setParam (p, params::id::depth, 0.7f);
    }
    std::unique_ptr<juce::AudioProcessorEditor> again (p.createEditor());
    CHECK (p.getSlots().isReady());
    p.getSlots().toggle();
    CHECK (std::abs (getParam (p, params::id::depth) - 0.2f) < 1.0e-3f);
}

TEST_CASE ("The display marks the resonance being cut and names its note", "[plugin][display]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    SpectrairProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 480);
    p.prepareToPlay (48000.0, 480);
    processResonantTone (p, 2.5);
    DisplayFrame f;
    REQUIRE (p.readDisplay (f));
    REQUIRE (f.numMarkers >= 1);
    INFO ("marker " << f.markers[0].hz << " Hz, " << f.markers[0].cutDb << " dB");
    CHECK (std::abs (f.markers[0].hz - 3000.0f) < 6.0f);
    CHECK (f.markers[0].cutDb > 2.0f);
    CHECK (ui::SpectrumDisplay::noteName (440.0f) == "A4");
    CHECK (ui::SpectrumDisplay::noteName (261.63f) == "C4");
    CHECK (ui::SpectrumDisplay::noteName (3000.0f) == "F#7 +23");
}

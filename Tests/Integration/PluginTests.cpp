// Plugin integration tests (JUCE side): parameters, state, latency, bypass, bus layouts, presets.
#include "Parameters/ParameterLayout.h"
#include "Plugin/BackgroundWorker.h"
#include "Plugin/PluginProcessor.h"
#include "Support/TestSignals.h"
#include "UI/PresetBrowser.h"
#include "UI/SpectrumDisplay.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <complex>
#include <functional>
#include <memory>
#include <set>
#include <stdexcept>
#include <thread>

#if JUCE_WINDOWS
 #include <windows.h>

 #include <tlhelp32.h>
#endif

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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
    CHECK (p.getParameters().size() == 104); // 37 of v0.1, 12 of v0.2, 6 bands of 7, 3 of v0.3, 7 of v0.4, 3 of v0.5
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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
    setParam (p, params::id::quality, (float) q);
    p.setPlayConfigDetails (2, 2, fs, 512);
    p.prepareToPlay (fs, 512);
    CHECK (p.getLatencySamples() == SpectrairEngine::latencyFor ((QualityMode) q, fs));
}

TEST_CASE ("Bypass outputs the input delayed by the reported latency", "[plugin][bypass]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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
    auto hOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& h = *hOwner;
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
    auto aOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& a = *aOwner;
    setParam (a, params::id::depth, 0.8f);
    setParam (a, params::id::highHz, 9000.0f);
    setParam (a, params::id::mode, 5.0f);
    juce::MemoryBlock blob;
    a.getStateInformation (blob);
    auto bOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& b = *bOwner;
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
    auto cOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& c = *cOwner;
    setParam (c, params::id::depth, 0.9f);
    c.setStateInformation (older.getData(), (int) older.getSize());
    CHECK (std::abs (value (c, params::id::depth) - 0.5f) < 1.0e-3f);
}

TEST_CASE ("Main and sidechain bus layouts", "[plugin][buses]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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

namespace
{
/** Plays x (looped) through the plug-in for a while, with the timer's work done as in a host. */
void play (SpectrairProcessor& p, const std::vector<float>& x, double seconds)
{
    juce::AudioBuffer<float> buffer (2, 480);
    juce::MidiBuffer midi;
    const int blocks = (int) (seconds * 100.0);
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < 480; ++i)
            for (int c = 0; c < 2; ++c)
                buffer.setSample (c, i, x[(std::size_t) ((b * 480 + i) % (int) x.size())]);
        p.processBlock (buffer, midi);
        if (b % 10 == 9)
            p.pollNow();
    }
}
} // namespace

TEST_CASE ("LEARN counts different sounds, then sets knobs and bands as one undo step and leaves the user's bands alone", "[plugin][learn]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
    setParam (p, params::id::quality, 0.0f); // Eco: the search is shorter
    p.setPlayConfigDetails (2, 2, 48000.0, 480);
    p.prepareToPlay (48000.0, 480);
    // The user's own band stays what it is.
    using P = params::BandParameter;
    setParam (p, params::bandId (0, P::Hz).toRawUTF8(), 500.0f);
    setParam (p, params::bandId (0, P::Depth).toRawUTF8(), 0.4f);
    setParam (p, params::bandId (0, P::On).toRawUTF8(), 1.0f);

    const auto x = test::withResonance (test::differentSounds (12.0, 48000.0, false), 3200.0, 11.0, 8.0, 48000.0);
    p.startLearn();
    CHECK (p.learnPhase() == SpectrairProcessor::LearnPhase::Listening);
    play (p, x, 5.0);
    CHECK (p.learnPhase() == SpectrairProcessor::LearnPhase::Listening); // eight seconds at least
    CHECK (p.learnHeard().voicedSounds + p.learnHeard().noisySounds >= 2);
    play (p, x, 15.5);                                                   // and twenty at most
    CHECK (p.learnPhase() != SpectrairProcessor::LearnPhase::Listening);
    p.waitForJobs (600.0); // the search of dozens of settings takes minutes when the machine is busy
    REQUIRE (p.learnPhase() == SpectrairProcessor::LearnPhase::Ready);
    const auto& natural = p.learnProposals()[1];
    REQUIRE (natural.valid);
    INFO ("natural: removed " << natural.removed << " (now " << p.learnCurrent().removed << "), " << natural.corrections << " bands, " << natural.shields << " shields");
    CHECK (natural.corrections >= 1);
    CHECK (natural.removed > p.learnCurrent().removed);
    CHECK_FALSE (natural.set[0]);

    const float depthBefore = getParam (p, params::id::depth);
    p.applyLearnProposal (1);
    CHECK (std::abs (getParam (p, params::id::depth) - (float) natural.values.depth) < 1.0e-3f);
    int learned = 0, onIt = 0;
    for (int b = 0; b < kNumBands; ++b)
        if (natural.set[(std::size_t) b])
        {
            ++learned;
            CHECK (getParam (p, params::bandId (b, P::On).toRawUTF8()) > 0.5f);
            onIt += std::abs (std::log2 (getParam (p, params::bandId (b, P::Hz).toRawUTF8()) / 3200.0f)) < 0.15f && getParam (p, params::bandId (b, P::Depth).toRawUTF8()) > 1.0f ? 1 : 0;
        }
    CHECK (learned == natural.corrections + natural.shields);
    CHECK (onIt == 1);
    CHECK (std::abs (getParam (p, params::bandId (0, P::Hz).toRawUTF8()) - 500.0f) < 1.0f);
    CHECK (std::abs (getParam (p, params::bandId (0, P::Depth).toRawUTF8()) - 0.4f) < 1.0e-3f);

    // The session remembers which bands are LEARN's: the next LEARN may use them again, not the user's.
    juce::MemoryBlock blob;
    p.getStateInformation (blob);
    auto secondOwner = std::make_unique<SpectrairProcessor>();
    auto& second = *secondOwner;
    second.setStateInformation (blob.getData(), (int) blob.getSize());
    second.setPlayConfigDetails (2, 2, 48000.0, 480);
    second.prepareToPlay (48000.0, 480);
    CHECK (second.bandsLearnMayUse()[0] == false);
    for (int b = 1; b < kNumBands; ++b)
        CHECK (second.bandsLearnMayUse()[(std::size_t) b]);
    for (int b = 1; b < kNumBands; ++b)
        if (natural.set[(std::size_t) b])
        {
            setParam (second, params::bandId (b, P::Depth).toRawUTF8(), 0.77f); // touched by hand: it is the user's now
            CHECK_FALSE (second.bandsLearnMayUse()[(std::size_t) b]);
            break;
        }

    CHECK (p.getUndoManager().undo());
    CHECK (std::abs (getParam (p, params::id::depth) - depthBefore) < 1.0e-3f);
    for (int b = 1; b < kNumBands; ++b)
        CHECK (getParam (p, params::bandId (b, P::On).toRawUTF8()) < 0.5f);
}

TEST_CASE ("The song profile and the reference live in the session, not in presets or A/B", "[plugin][song]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto aOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& a = *aOwner;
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
    auto bOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& b = *bOwner;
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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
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

TEST_CASE ("Surround layouts up to 9.1.6, the roles of their channels, the LFE untouched", "[plugin][surround]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto pOwner = std::make_unique<SpectrairProcessor>(); // on the heap, as hosts create them
    auto& p = *pOwner;
    auto layout = p.getBusesLayout();
    layout.inputBuses.getReference (1) = juce::AudioChannelSet::disabled();
    for (const auto& set : { juce::AudioChannelSet::create5point1(), juce::AudioChannelSet::create7point1(),
                             juce::AudioChannelSet::create7point1point4(), juce::AudioChannelSet::create9point1point6() })
    {
        layout.inputBuses.getReference (0) = set;
        layout.outputBuses.getReference (0) = set;
        INFO (set.getDescription());
        CHECK (p.checkBusesLayoutSupported (layout));
    }
    layout.inputBuses.getReference (0) = juce::AudioChannelSet::ambisonic (1);
    layout.outputBuses.getReference (0) = juce::AudioChannelSet::ambisonic (1);
    CHECK_FALSE (p.checkBusesLayoutSupported (layout));

    // 7.1.4: L R C LFE Lss Rss Lrs Rrs Ltf Rtf Ltr Rtr.
    const auto set = juce::AudioChannelSet::create7point1point4();
    ChannelRole roles[kMaxChannels];
    REQUIRE (channelRoles (set, params::SurroundLink::Pairs, roles) == 12);
    const int lfe = set.getChannelIndexForType (juce::AudioChannelSet::LFE);
    CHECK_FALSE (roles[lfe].processed);
    const int ls = set.getChannelIndexForType (juce::AudioChannelSet::leftSurroundSide), rs = set.getChannelIndexForType (juce::AudioChannelSet::rightSurroundSide);
    CHECK (roles[ls].group == roles[rs].group);
    CHECK (roles[ls].loudnessWeight == 1.41);
    const int c = set.getChannelIndexForType (juce::AudioChannelSet::centre), l = set.getChannelIndexForType (juce::AudioChannelSet::left);
    CHECK (roles[c].group != roles[l].group);
    std::set<int> pairGroups;
    for (int i = 0; i < 12; ++i)
        if (roles[i].processed)
            pairGroups.insert (roles[i].group);
    CHECK (pairGroups.size() == 6); // five pairs and the centre
    REQUIRE (channelRoles (set, params::SurroundLink::Each, roles) == 12);
    pairGroups.clear();
    for (int i = 0; i < 12; ++i)
        if (roles[i].processed)
            pairGroups.insert (roles[i].group);
    CHECK (pairGroups.size() == 11);

    // Processing: the LFE is the input delayed by the latency, a pair fed the same signal stays identical.
    layout.inputBuses.getReference (0) = set;
    layout.outputBuses.getReference (0) = set;
    REQUIRE (p.setBusesLayout (layout));
    p.prepareToPlay (48000.0, 480);
    const int latency = p.getLatencySamples();
    std::vector<float> lfeIn, lfeOut, left, right;
    juce::MidiBuffer midi;
    for (int n = 0; n < 200; ++n)
    {
        auto b = noise (12, 480, n);
        for (int i = 0; i < 480; ++i)
            b.setSample (set.getChannelIndexForType (juce::AudioChannelSet::right), i, b.getSample (l, i));
        lfeIn.insert (lfeIn.end(), b.getReadPointer (lfe), b.getReadPointer (lfe) + 480);
        p.processBlock (b, midi);
        lfeOut.insert (lfeOut.end(), b.getReadPointer (lfe), b.getReadPointer (lfe) + 480);
        left.insert (left.end(), b.getReadPointer (l), b.getReadPointer (l) + 480);
        right.insert (right.end(), b.getReadPointer (set.getChannelIndexForType (juce::AudioChannelSet::right)),
                      b.getReadPointer (set.getChannelIndexForType (juce::AudioChannelSet::right)) + 480);
    }
    for (std::size_t i = 0; i + (std::size_t) latency < lfeIn.size(); ++i)
        REQUIRE (lfeOut[i + (std::size_t) latency] == lfeIn[i]);
    CHECK (left == right);
}

TEST_CASE ("Instances that talk: a background in the group of a lead makes room for it, other groups do not", "[plugin][link]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    LinkBoard::shared().clearForTests();
    // On the heap, as a host creates them (four processors do not fit on the test thread's stack).
    auto leadOwner = std::make_unique<SpectrairProcessor>(), bedOwner = std::make_unique<SpectrairProcessor>(),
         strangerOwner = std::make_unique<SpectrairProcessor>(), plainOwner = std::make_unique<SpectrairProcessor>();
    auto& lead = *leadOwner;
    auto& bed = *bedOwner;
    auto& stranger = *strangerOwner;
    auto& plain = *plainOwner;
    for (auto* q : { &lead, &bed, &stranger, &plain })
    {
        q->setPlayConfigDetails (1, 1, 48000.0, 480);
        q->prepareToPlay (48000.0, 480);
    }
    // The board slots were taken by the constructors (cleared above only for what earlier tests left).
    REQUIRE (lead.linkSlot() >= 0);
    setParam (lead, params::id::linkGroup, 1.0f);       // A
    setParam (lead, params::id::linkRole, 0.0f);        // Lead
    setParam (bed, params::id::linkGroup, 1.0f);
    setParam (bed, params::id::linkRole, 2.0f);         // Background
    setParam (bed, params::id::makeRoom, 1.0f);
    setParam (stranger, params::id::linkGroup, 2.0f);   // B
    setParam (stranger, params::id::linkRole, 2.0f);
    setParam (stranger, params::id::makeRoom, 1.0f);
    // The lead: 40 partials between 1 and 3 kHz in syllables of 300 ms (a crude voice, band-limited by construction),
    // about as dense as the bed in its band. The bed: white noise.
    const int total = 300 * 480;
    std::vector<float> voice ((std::size_t) total, 0.0f);
    juce::Random r (5);
    for (int k = 0; k < 40; ++k)
    {
        const double f = 1000.0 + 2000.0 * r.nextDouble(), phase = juce::MathConstants<double>::twoPi * r.nextDouble();
        for (int i = 0; i < total; ++i)
            voice[(std::size_t) i] += (float) (0.15 / 40.0 * std::sin (juce::MathConstants<double>::twoPi * f * i / 48000.0 + phase));
    }
    for (int i = 0; i < total; ++i)
    {
        const int t = i % 24000;
        voice[(std::size_t) i] *= (float) (t < 14400 ? juce::jmin (1.0, t / 480.0, (14400 - t) / 480.0) : 0.0);
    }
    auto energyAt = [] (const std::vector<float>& x, double hz) { // DFT power over the last second, +-100 Hz
        const int n = 48000, start = (int) x.size() - n;
        double e = 0.0;
        for (double f = hz - 100.0; f <= hz + 100.0; f += 25.0)
        {
            std::complex<double> acc;
            for (int i = 0; i < n; ++i)
                acc += (double) x[(std::size_t) (start + i)] * std::polar (1.0, -juce::MathConstants<double>::twoPi * f * i / 48000.0);
            e += std::norm (acc);
        }
        return 10.0 * std::log10 (e + 1.0e-30);
    };
    std::vector<float> withRoom, without, strangerOut;
    juce::MidiBuffer midi;
    for (int n = 0; n < 300; ++n)
    {
        juce::AudioBuffer<float> v (1, 480), w (1, 480);
        for (int i = 0; i < 480; ++i)
        {
            v.setSample (0, i, voice[(std::size_t) (n * 480 + i)]);
            w.setSample (0, i, 0.1f * (r.nextFloat() * 2.0f - 1.0f));
        }
        juce::AudioBuffer<float> w2 (w), w3 (w);
        lead.processBlock (v, midi);
        bed.processBlock (w, midi);
        plain.processBlock (w2, midi);
        stranger.processBlock (w3, midi);
        withRoom.insert (withRoom.end(), w.getReadPointer (0), w.getReadPointer (0) + 480);
        without.insert (without.end(), w2.getReadPointer (0), w2.getReadPointer (0) + 480);
        strangerOut.insert (strangerOut.end(), w3.getReadPointer (0), w3.getReadPointer (0) + 480);
    }
    CHECK (bed.getMeters().linkHeard.load() == 1);
    CHECK (stranger.getMeters().linkHeard.load() == 0);
    const double dip = energyAt (withRoom, 1800.0) - energyAt (without, 1800.0);
    const double high = energyAt (withRoom, 12000.0) - energyAt (without, 12000.0);
    INFO ("room at 1.8 kHz " << dip << " dB, at 12 kHz " << high << " dB");
    CHECK (dip < -1.5);
    CHECK (high > -0.5);
    CHECK (strangerOut == without);
}

TEST_CASE ("The learned voice detector is on in new instances and off in sessions of v0.3", "[plugin][state][learned]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto freshOwner = std::make_unique<SpectrairProcessor>();
    CHECK (getParam (*freshOwner, params::id::learnedVoice) > 0.5f);
    // A session saved without the parameter (as v0.3 did) keeps the sound it had.
    juce::MemoryBlock blob;
    freshOwner->getStateInformation (blob);
    auto xml = juce::AudioProcessor::getXmlFromBinary (blob.getData(), (int) blob.getSize());
    REQUIRE (xml != nullptr);
    for (auto* child = xml->getFirstChildElement(); child != nullptr;)
    {
        auto* next = child->getNextElement();
        if (child->getStringAttribute ("id") == params::id::learnedVoice)
            xml->removeChildElement (child, true);
        child = next;
    }
    juce::MemoryBlock old;
    juce::AudioProcessor::copyXmlToBinary (*xml, old);
    auto loadedOwner = std::make_unique<SpectrairProcessor>();
    loadedOwner->setStateInformation (old.getData(), (int) old.getSize());
    CHECK (getParam (*loadedOwner, params::id::learnedVoice) < 0.5f);
}

TEST_CASE ("New instances run the newest algorithm, sessions keep the one they were made with", "[plugin][state][algorithm]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto freshOwner = std::make_unique<SpectrairProcessor>();
    CHECK (juce::roundToInt (getParam (*freshOwner, params::id::algorithm)) == 2); // v0.6
    CHECK (params::isExcludedFromPresets (params::id::algorithm));                 // a preset never switches it
    juce::MemoryBlock blob;
    freshOwner->getStateInformation (blob);
    auto xml = juce::AudioProcessor::getXmlFromBinary (blob.getData(), (int) blob.getSize());
    REQUIRE (xml != nullptr);
    for (auto* child = xml->getFirstChildElement(); child != nullptr;)
    {
        auto* next = child->getNextElement();
        if (child->getStringAttribute ("id") == params::id::algorithm)
            xml->removeChildElement (child, true);
        child = next;
    }
    juce::MemoryBlock old;
    juce::AudioProcessor::copyXmlToBinary (*xml, old);
    auto loadedOwner = std::make_unique<SpectrairProcessor>();
    loadedOwner->setStateInformation (old.getData(), (int) old.getSize());
    CHECK (juce::roundToInt (getParam (*loadedOwner, params::id::algorithm)) == 0); // v0.4, as saved
    // Saved again, it stays v0.4.
    juce::MemoryBlock again;
    loadedOwner->getStateInformation (again);
    auto thirdOwner = std::make_unique<SpectrairProcessor>();
    thirdOwner->setStateInformation (again.getData(), (int) again.getSize());
    CHECK (juce::roundToInt (getParam (*thirdOwner, params::id::algorithm)) == 0);
    // A session of v0.5 says "1", as v0.5.0 wrote it: it stays on that engine now that there is a third one.
    auto five = juce::AudioProcessor::getXmlFromBinary (blob.getData(), (int) blob.getSize());
    REQUIRE (five != nullptr);
    for (auto* child : five->getChildIterator())
        if (child->getStringAttribute ("id") == params::id::algorithm)
            child->setAttribute ("value", "1.0");
    juce::MemoryBlock fromFive;
    juce::AudioProcessor::copyXmlToBinary (*five, fromFive);
    auto fifthOwner = std::make_unique<SpectrairProcessor>();
    fifthOwner->setStateInformation (fromFive.getData(), (int) fromFive.getSize());
    CHECK (juce::roundToInt (getParam (*fifthOwner, params::id::algorithm)) == 1);
    EngineSettings settings;
    params::ParameterReader (fifthOwner->getValueTreeState()).read (settings);
    CHECK (settings.algorithm == 5);
}

TEST_CASE ("Presets saved by v0.4 keep their Mid Air at 5 kHz, factory presets say where it is", "[plugin][presets][focus]")
{
    juce::ScopedJuceInitialiser_GUI juce;
    auto owner = std::make_unique<SpectrairProcessor>();
    auto& p = *owner;
    auto& manager = p.getPresetManager();
    CHECK (getParam (p, params::id::midAirHz) == 7000.0f); // exactly: the engine runs the curve it was measured with
    setParam (p, params::id::midAir, 0.4f);

    // Saved by this version: Mid Air Focus is in the file.
    const auto now = manager.captureCurrent ("now", "User", {});
    setParam (p, params::id::midAirHz, 4000.0f);
    REQUIRE (manager.applyJson (now, "now").wasOk());
    CHECK (getParam (p, params::id::midAirHz) == 7000.0f);

    // Saved by v0.4: every parameter but the ones of v0.5.
    juce::var root;
    REQUIRE (juce::JSON::parse (now, root).wasOk());
    for (const char* pid : { params::id::midAirHz, params::id::deepRange })
        root["parameters"].getDynamicObject()->removeProperty (pid);
    REQUIRE (manager.applyJson (juce::JSON::toString (root), "old").wasOk());
    CHECK (getParam (p, params::id::midAirHz) == 5000.0f);
    CHECK (std::abs (getParam (p, params::id::midAir) - 0.4f) < 1.0e-3f);
    CHECK (getParam (p, params::id::deepRange) < 0.5f);

    // Factory presets name only what they change.
    const auto& all = manager.getPresets();
    int seen = 0;
    for (int i = 0; i < (int) all.size(); ++i)
        if (all[(size_t) i].factory && (all[(size_t) i].name == "Presence Lift" || all[(size_t) i].name == "Airy Vocal"))
        {
            REQUIRE (manager.load (i));
            CHECK (getParam (p, params::id::midAirHz) == (all[(size_t) i].name == "Presence Lift" ? 5000.0f : 7000.0f));
            ++seen;
        }
    CHECK (seen == 2);
}

TEST_CASE ("Background work runs in order, survives a failing job and is never cut short", "[plugin][threads]")
{
    std::vector<int> order; // written by one worker thread at a time, read after finish()
    std::atomic<bool> ended { false };
    {
        BackgroundWorker worker;
        CHECK (worker.count() == 0);
        for (int i = 0; i < 3; ++i)
            worker.add ([&order, i] { order.push_back (i); });
        worker.add ([] { throw std::runtime_error ("a job that fails"); });
        worker.add ([&order] { order.push_back (3); });
        for (int i = 0; i < 2000 && worker.count() > 0; ++i)
            std::this_thread::sleep_for (std::chrono::milliseconds (5));
        REQUIRE (worker.count() == 0);

        // Longer than the 500 ms that a juce::ThreadPool grants before it kills its thread; what has not started is dropped.
        std::atomic<bool> started { false };
        worker.add ([&] {
            started = true;
            std::this_thread::sleep_for (std::chrono::milliseconds (900));
            ended = true;
        });
        worker.add ([&order] { order.push_back (99); });
        while (! started)
            std::this_thread::yield();
    }
    CHECK (ended.load());
    CHECK (order == std::vector<int> { 0, 1, 2, 3 });
}

#if JUCE_WINDOWS
TEST_CASE ("An instance starts no thread of its own until it has background work", "[plugin][threads]")
{
    // Every thread that a plug-in starts has to end when the instance goes, inside the host's process: none is safer.
    const auto threads = [] {
        const auto snapshot = CreateToolhelp32Snapshot (TH32CS_SNAPTHREAD, 0);
        REQUIRE (snapshot != INVALID_HANDLE_VALUE);
        THREADENTRY32 entry {};
        entry.dwSize = sizeof (entry);
        int n = 0;
        for (BOOL ok = Thread32First (snapshot, &entry); ok; ok = Thread32Next (snapshot, &entry))
            n += entry.th32OwnerProcessID == GetCurrentProcessId() ? 1 : 0;
        CloseHandle (snapshot);
        return n;
    };
    juce::ScopedJuceInitialiser_GUI juce;
    auto first = std::make_unique<SpectrairProcessor>(); // brings JUCE's own shared threads (timers) to life
    const int before = threads();
    std::vector<std::unique_ptr<SpectrairProcessor>> more;
    for (int i = 0; i < 6; ++i)
        more.push_back (std::make_unique<SpectrairProcessor>());
    const int with = threads();
    INFO (before << " threads with one instance, " << with << " with seven");
    CHECK (with < before + 6); // a thread or two of the system may come and go
}
#endif

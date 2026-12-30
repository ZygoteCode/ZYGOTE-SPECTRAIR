#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"
#include "Engine/SessionData.h"
#include "Engine/ZRM/SpectrumAverage.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <thread>

#if JUCE_WINDOWS
 #include <windows.h>
#endif

namespace spectrair
{
SpectrairProcessor::SpectrairProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      state (*this, &undoManager, "ZYGOTE_SPECTRAIR", params::createLayout()),
      reader (state)
{
    bypassParameter = dynamic_cast<juce::AudioParameterBool*> (state.getParameter (params::id::bypass));
    boardSlot = LinkBoard::shared().join();
    startTimerHz (10);
}

SpectrairProcessor::~SpectrairProcessor()
{
    LinkBoard::shared().leave (boardSlot);
    stopTimer();
    jobCancel = searchCancel = true;
    jobs.finish();
}

presets::PresetManager& SpectrairProcessor::getPresetManager()
{
    if (presetManager == nullptr)
        presetManager = std::make_unique<presets::PresetManager> (state);
    return *presetManager;
}

bool SpectrairProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (in != out || ! isSupportedMainLayout (in))
        return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

void SpectrairProcessor::prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock)
{
    preparedRate = sampleRate;
    preparedBlock = juce::jmax (1, maximumExpectedSamplesPerBlock);
    preparedChannels = juce::jlimit (1, kMaxChannels, getMainBusNumInputChannels());
    const auto layout = getChannelLayoutOfBus (true, 0);
    for (int m = 0; m < 3; ++m)
    {
        rolesByLink[(std::size_t) m] = {};
        if (layout.size() == preparedChannels)
            channelRoles (layout, (params::SurroundLink) m, rolesByLink[(std::size_t) m].data());
    }
    applyQuality (reader.quality(), reader.limiter());
}

void SpectrairProcessor::applyQuality (QualityMode q, LimiterMode limiter)
{
    // What a song learned so far is kept; LEARN starts again (the rate may change).
    if (songLearning.exchange (false))
    {
        engine.captureSong (song);
        songCommand = 0;
    }
    if (capturing.exchange (false) || learnState.load() == (int) LearnPhase::Listening)
        learnState = (int) LearnPhase::Idle;
    engine.prepare (preparedRate, preparedBlock, preparedChannels, q, limiter);
    rolesApplied = (int) reader.surroundLink();
    engine.setChannelRoles (rolesByLink[(std::size_t) rolesApplied].data(), preparedChannels);
    engine.setToneMatch (curve);
    publishSong();
    reader.read (settings);
    engine.setSettings (settings);
    bypassDelay.prepare (preparedChannels, engine.latencySamples() + 1);
    bypassDelay.setDelay (engine.latencySamples());
    setLatencySamples (engine.latencySamples());
    meters.latencySamples.store (engine.latencySamples());
    meters.fftSize.store (engine.fftSize());
    meters.numChannels.store (preparedChannels);
    lastDisplayFrame = -1;
}

void SpectrairProcessor::releaseResources() {}

void SpectrairProcessor::updateTrackProperties (const TrackProperties& properties)
{
    if (properties.name.has_value())
        LinkBoard::shared().setName (boardSlot, properties.name->toRawUTF8());
}

void SpectrairProcessor::updateSetup()
{
    // Quality modes and the true-peak limiter change the latency: re-prepare on the message thread with
    // the audio callback suspended (never allocate on the audio thread). Soft clipping needs neither.
    const bool limiterChanged = (reader.limiter() == LimiterMode::TruePeak) != (engine.preparedLimiter() == LimiterMode::TruePeak);
    if (preparedRate > 0.0 && (reader.quality() != engine.preparedQuality() || limiterChanged))
    {
        suspendProcessing (true);
        applyQuality (reader.quality(), reader.limiter());
        suspendProcessing (false);
    }
}

void SpectrairProcessor::startLearn (double seconds)
{
    if (preparedRate <= 0.0 || learnState.load() == (int) LearnPhase::Trying)
        return;
    capturing = false;
    captureFixed = seconds > 0.0;
    captureWanted = (int) ((captureFixed ? seconds : kLearnMostSeconds) * preparedRate);
    // The first two channels (a surround layout: its front left and right): the search runs the engine on them.
    capture.assign ((std::size_t) juce::jmin (2, preparedChannels), std::vector<float> ((std::size_t) captureWanted, 0.0f)); // before the audio thread may write
    captureWritten = 0;
    captureEnough = false;
    ear.prepare (preparedRate);
    earRead = earPolls = 0;
    heardSoFar = {};
    learnState = (int) LearnPhase::Listening;
    capturing.store (true, std::memory_order_release);
}

void SpectrairProcessor::cancelLearn()
{
    capturing = false;
    searchCancel = true;
    if (learnState.load() != (int) LearnPhase::Trying)
        learnState = (int) LearnPhase::Idle;
}

double SpectrairProcessor::learnProgress() const noexcept
{
    switch (learnPhase())
    {
        case LearnPhase::Listening:
        {
            const double seconds = captureWritten.load() / juce::jmax (1.0, preparedRate);
            return captureFixed ? (captureWanted > 0 ? (double) captureWritten.load() / captureWanted : 0.0) : juce::jmin (1.0, seconds / kLearnLeastSeconds);
        }
        case LearnPhase::Trying: return search.progress();
        case LearnPhase::Ready: return 1.0;
        case LearnPhase::Idle: break;
    }
    return 0.0;
}

std::array<bool, (std::size_t) kNumBands> SpectrairProcessor::bandsLearnMayUse() const noexcept
{
    EngineSettings s;
    reader.read (s);
    std::array<bool, (std::size_t) kNumBands> free {};
    auto close = [] (double a, double b, double tolerance) { return std::abs (a - b) <= tolerance; };
    for (std::size_t b = 0; b < free.size(); ++b)
    {
        const auto& x = s.bands[b];
        const auto& y = learnedBands[b];
        free[b] = ! x.on || (learnedSet[b] && close (x.hz, y.hz, 0.01 * y.hz) && close (x.sensDb, y.sensDb, 0.11) && close (x.depth, y.depth, 0.011)
                             && close (x.widthOct, y.widthOct, 0.02 * y.widthOct) && close (x.attack, y.attack, 0.02) && close (x.release, y.release, 0.02));
    }
    return free;
}

void SpectrairProcessor::applyLearnProposal (int kind)
{
    const auto& proposals = search.proposals();
    if (learnPhase() != LearnPhase::Ready || kind < 0 || kind > 2 || ! proposals[(std::size_t) kind].valid)
        return;
    const auto& proposal = proposals[(std::size_t) kind];
    const auto& v = proposal.values;
    const auto& o = search.others();
    EngineSettings current;
    reader.read (current);
    const auto free = bandsLearnMayUse();
    // One undo step: the value tree takes over parameter changes from a timer, or at once in copyState().
    state.copyState();
    undoManager.beginNewTransaction ("Learn");
    auto set = [this] (const juce::String& pid, double value) {
        if (auto* p = state.getParameter (pid))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
            p->endChangeGesture();
        }
    };
    set (params::id::depth, v.depth);
    set (params::id::sensitivity, v.sensitivity);
    set (params::id::selectivity, v.selectivity);
    set (params::id::detail, v.detail);
    set (params::id::release, v.releaseMs);
    set (params::id::character, v.character);
    using P = params::BandParameter;
    for (int b = 0; b < kNumBands; ++b)
    {
        const std::size_t i = (std::size_t) b;
        if (! free[i])
            continue; // the user's own
        learnedSet[i] = proposal.set[i];
        if (! proposal.set[i])
        {
            if (current.bands[i].on)
                set (params::bandId (b, P::On), 0.0);
            continue;
        }
        const auto& band = proposal.bands[i];
        set (params::bandId (b, P::Hz), band.hz);
        set (params::bandId (b, P::Sens), band.sensDb);
        set (params::bandId (b, P::Depth), band.depth);
        set (params::bandId (b, P::Width), band.widthOct);
        set (params::bandId (b, P::Attack), band.attack);
        set (params::bandId (b, P::Release), band.release);
        set (params::bandId (b, P::On), 1.0);
    }
    reader.read (current); // as the parameters hold them (their steps)
    learnedBands = current.bands;
    if (o.deEss >= 0.0) set (params::id::deEss, o.deEss);
    // Air is only ever proposed upwards: dark programme gets some, bright programme keeps what the user set.
    if (o.midAir > 0.0) set (params::id::midAir, o.midAir);
    if (o.highAir > 0.0) set (params::id::highAir, o.highAir);
    if (o.restore > 0.0)
    {
        set (params::id::restoreAuto, 1.0);
        set (params::id::restore, o.restore);
    }
    state.copyState();
    undoManager.beginNewTransaction();
}

void SpectrairProcessor::processBypassDelay (juce::AudioBuffer<float>& main, int numChannels, int numSamples) noexcept
{
    for (int i = 0; i < numSamples; ++i)
    {
        for (int c = 0; c < numChannels; ++c)
            main.setSample (c, i, bypassDelay.process (c, main.getSample (c, i)));
        bypassDelay.advance();
    }
}

void SpectrairProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto main = getBusBuffer (buffer, true, 0);
    const int numChannels = juce::jmin (main.getNumChannels(), preparedChannels);
    const int numSamples = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;
    if (hostBypassedLastBlock)
    {
        engine.reset(); // the engine's buffers hold audio from before the host bypass
        hostBypassedLastBlock = false;
    }

    for (int c = 0; c < juce::jmin (2, numChannels); ++c)
        MeterState::raise (meters.inputPeak[c], main.getMagnitude (c, 0, numSamples));

    reader.read (settings);
    engine.setSettings (settings);
    if (const int link = (int) reader.surroundLink(); link != rolesApplied)
    {
        engine.setChannelRoles (rolesByLink[(std::size_t) link].data(), preparedChannels);
        rolesApplied = link;
    }
    if (loudnessResetRequested.exchange (false))
        engine.resetLoudness();

    // Song profile: a new one (or none) from the message thread, the Use switch, learning, snapshots.
    bool newSong = false;
    if (songToEngine.read (songAudio))
    {
        songHeld = ! songAudio.empty();
        newSong = true;
    }
    const bool useSong = songHeld && reader.useSong();
    if (newSong || useSong != songUsed)
    {
        engine.useSong (useSong ? &songAudio : nullptr);
        songUsed = useSong;
    }
    switch (songCommand.exchange (0))
    {
        case 1: engine.startSong(); snapshotIn = 0; break;
        case 2:
            engine.stopSong();
            engine.captureSong (songFromEngine.writeBuffer());
            songFromEngine.publish();
            songLearning.store (false, std::memory_order_release);
            break;
        default: break;
    }
    if (engine.learningSong() && (snapshotIn -= numSamples) <= 0)
    {
        engine.captureSong (songFromEngine.writeBuffer());
        songFromEngine.publish();
        snapshotIn = (int) (0.5 * preparedRate);
    }
    // With a song profile in use every playback starts from scratch: the same bounce, the same result.
    long long blockStart = -1; // timeline position while playing (instances that talk)
    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
        {
            const bool playing = position->getIsPlaying();
            if (playing && ! wasPlaying)
                resetRequested = true;
            wasPlaying = playing;
            if (playing && position->getTimeInSamples().hasValue())
                blockStart = *position->getTimeInSamples();
        }
    // Instances that talk: the members of the group that rank above this one, heard as a sidechain.
    const int group = reader.linkGroup();
    LinkBoard::shared().setMembership (boardSlot, group, (int) reader.linkRole());
    {
        const int heard = group > 0 ? LinkBoard::shared().combine (boardSlot, group, (int) reader.linkRole(), blockStart, preparedRate,
                                                                    keyLevel.data(), keyFloor.data()) : 0;
        engine.setLinkKey (heard > 0 ? keyLevel.data() : nullptr, keyFloor.data(), reader.makeRoom());
        meters.linkHeard.store (heard, std::memory_order_relaxed);
    }
    if (resetRequested.exchange (false) && songUsed)
        engine.reset();
    if (curveToEngine.read (curveAudio))
        engine.setToneMatch (curveAudio);

    // LEARN: the dry input, pauses left out.
    if (capturing.load (std::memory_order_acquire))
    {
        double energy = 0.0;
        for (int c = 0; c < numChannels; ++c)
            for (int i = 0; i < numSamples; ++i)
                energy += (double) main.getSample (c, i) * main.getSample (c, i);
        if (energy / (numChannels * numSamples) > 1.0e-6) // -60 dBFS
        {
            const int at = captureWritten.load(), n = juce::jmin (numSamples, captureWanted - at);
            for (int c = 0; c < (int) capture.size(); ++c)
                std::copy_n (main.getReadPointer (juce::jmin (c, numChannels - 1)), n, capture[(std::size_t) c].data() + at);
            captureWritten.store (at + n, std::memory_order_release);
            if (at + n >= captureWanted || captureEnough.load (std::memory_order_acquire))
                capturing.store (false, std::memory_order_release);
        }
    }

    // Sidechain (optional second input bus).
    const float* scPtr[2] { nullptr, nullptr };
    int scChannels = 0;
    if (getBusCount (true) > 1)
    {
        auto sc = getBusBuffer (buffer, true, 1);
        scChannels = juce::jmin (2, sc.getNumChannels());
        for (int c = 0; c < scChannels; ++c)
            scPtr[c] = sc.getReadPointer (c);
    }
    meters.sidechainConnected.store (scChannels > 0, std::memory_order_relaxed);

    // The engine always runs (its state stays warm); the plug-in bypass crossfades, click-free over
    // 10 ms, to the dry signal delayed by the same latency (the delay line is always fed).
    const float targetMix = reader.bypassed() ? 1.0f : 0.0f;
    const float step = 1.0f / (0.01f * (float) preparedRate);
    for (int start = 0; start < numSamples; start += 512)
    {
        const int len = juce::jmin (512, numSamples - start);
        for (int c = 0; c < numChannels; ++c)
            for (int i = 0; i < len; ++i)
                dryCopy[(std::size_t) c][(std::size_t) i] = main.getSample (c, start + i);
        float* ptr[kMaxChannels] {};
        for (int c = 0; c < numChannels; ++c)
            ptr[c] = main.getWritePointer (c) + start;
        const float* scBlock[2] { scPtr[0] != nullptr ? scPtr[0] + start : nullptr, scPtr[1] != nullptr ? scPtr[1] + start : nullptr };
        engine.process (ptr, numChannels, len, scChannels > 0 ? scBlock : nullptr, scChannels);
        for (int i = 0; i < len; ++i)
        {
            bypassMix = juce::jlimit (0.0f, 1.0f, bypassMix + (targetMix > bypassMix ? step : (targetMix < bypassMix ? -step : 0.0f)));
            for (int c = 0; c < numChannels; ++c)
            {
                const float dry = bypassDelay.process (c, dryCopy[(std::size_t) c][(std::size_t) i]);
                if (bypassMix > 0.0f)
                    ptr[c][i] = (1.0f - bypassMix) * ptr[c][i] + bypassMix * dry;
            }
            bypassDelay.advance();
        }
    }

    if (group > 0)
    {
        engine.linkSpectrum (ownLevel.data(), ownFloor.data());
        LinkBoard::shared().publish (boardSlot, blockStart, blockStart >= 0 ? blockStart + numSamples : -1, preparedRate, ownLevel.data(), ownFloor.data());
    }
    for (int c = 0; c < juce::jmin (2, numChannels); ++c)
        MeterState::raise (meters.outputPeak[c], main.getMagnitude (c, 0, numSamples));
    const LoudnessMeter* loudness[2] { &engine.inputLoudness(), &engine.outputLoudness() };
    for (int i = 0; i < 2; ++i)
    {
        meters.momentary[i].store ((float) loudness[i]->momentaryLufs(), std::memory_order_relaxed);
        meters.shortTerm[i].store ((float) loudness[i]->shortTermLufs(), std::memory_order_relaxed);
        meters.integrated[i].store ((float) loudness[i]->integratedLufs(), std::memory_order_relaxed);
    }
    meters.limiterGainDb.store (juce::Decibels::gainToDecibels (engine.limiterGain()), std::memory_order_relaxed);
    meters.detectedCutoffHz.store ((float) engine.bandRestorer().detectedHz(), std::memory_order_relaxed);
    meters.voiceConfidence.store ((float) engine.formantTracker().confidence(), std::memory_order_relaxed);
    const auto& t = engine.telemetry();
    meters.meanReductionDb.store (t.meanReductionDb, std::memory_order_relaxed);
    meters.maxReductionDb.store (t.maxReductionDb, std::memory_order_relaxed);
    meters.meanEnhanceDb.store (t.meanEnhanceDb, std::memory_order_relaxed);
    meters.exciterLevelDb.store (t.exciterLevelDb, std::memory_order_relaxed);
    meters.budgetCost.store (t.budgetCost, std::memory_order_relaxed);
    meters.budgetLimit.store (t.budgetLimit, std::memory_order_relaxed);
    meters.lambdaReduction.store (t.lambdaReduction, std::memory_order_relaxed);
    meters.lambdaEnhance.store (t.lambdaEnhance, std::memory_order_relaxed);
    meters.transient.store (t.transient, std::memory_order_relaxed);
    meters.sibilance.store (t.sibilance, std::memory_order_relaxed);
    publishDisplay();
}

void SpectrairProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // Host bypass: keep the reported latency so that the session stays time-aligned.
    auto main = getBusBuffer (buffer, true, 0);
    processBypassDelay (main, juce::jmin (main.getNumChannels(), preparedChannels), buffer.getNumSamples());
    hostBypassedLastBlock = true;
}

void SpectrairProcessor::publishDisplay() noexcept
{
    if (engine.framesProcessed() == lastDisplayFrame)
        return;
    lastDisplayFrame = engine.framesProcessed();
    auto& f = display.writeBuffer();
    const int nb = engine.numBins();
    const double df = engine.sampleRate() / engine.fftSize();
    const float* in = engine.displayInputDb();
    const float* red = engine.displayReductionDb();
    const float* enh = engine.displayEnhanceDb();
    const double fullScale = 20.0 * std::log10 (0.5 * engine.fftSize() * 2.0 / juce::MathConstants<double>::pi);
    // Markers: local maxima of the cut, at the frequency of the strongest partial under them.
    f.numMarkers = 0;
    for (int k = 2; k < nb - 2; ++k)
    {
        if (red[k] < 1.0f || red[k] < red[k - 1] || red[k] <= red[k + 1])
            continue;
        int best = k;
        for (int j = juce::jmax (1, k - 2); j <= juce::jmin (nb - 2, k + 2); ++j)
            if (in[j] > in[best]) best = j;
        const double a = in[best - 1], b = in[best], c = in[best + 1], den = a - 2.0 * b + c;
        const double shift = den < -1.0e-9 ? juce::jlimit (-0.5, 0.5, 0.5 * (a - c) / den) : 0.0;
        const DisplayFrame::Marker m { (float) ((best + shift) * df), red[k] };
        int at = juce::jmin (f.numMarkers, DisplayFrame::kMarkers - 1);
        if (f.numMarkers == DisplayFrame::kMarkers && m.cutDb <= f.markers[(std::size_t) at].cutDb)
            continue;
        for (; at > 0 && f.markers[(std::size_t) at - 1].cutDb < m.cutDb; --at)
            f.markers[(std::size_t) at] = f.markers[(std::size_t) at - 1];
        f.markers[(std::size_t) at] = m;
        f.numMarkers = juce::jmin (f.numMarkers + 1, DisplayFrame::kMarkers);
    }
    for (int i = 0; i < DisplayFrame::kPoints; ++i)
    {
        const double fLo = DisplayFrame::frequencyOf (juce::jmax (0, i - 1)) * 0.5 + DisplayFrame::frequencyOf (i) * 0.5;
        const double fHi = DisplayFrame::frequencyOf (juce::jmin (DisplayFrame::kPoints - 1, i + 1)) * 0.5 + DisplayFrame::frequencyOf (i) * 0.5;
        int k0 = juce::jlimit (1, nb - 1, (int) std::floor (fLo / df)), k1 = juce::jlimit (1, nb - 1, (int) std::ceil (fHi / df));
        if (k1 < k0) k1 = k0;
        double inDb, r = 0.0, e = 0.0;
        if (fHi - fLo < df) // the point is narrower than a bin: interpolate, a staircase would suggest detail
        {
            const double pos = juce::jlimit (1.0, nb - 2.0, DisplayFrame::frequencyOf (i) / df);
            const int a = (int) pos;
            const double t = pos - a;
            auto between = [a, t] (const float* v) { return (1.0 - t) * v[a] + t * v[a + 1]; };
            inDb = between (in) - fullScale;
            r = between (red);
            e = between (enh);
        }
        else
        {
            double p = 0.0;
            for (int k = k0; k <= k1; ++k)
            {
                p += fastExp2 (0.33219281f * in[k]);
                r = juce::jmax (r, (double) red[k]);
                e = juce::jmax (e, (double) enh[k]);
            }
            inDb = 10.0 * std::log10 (p / (k1 - k0 + 1) + 1.0e-20) - fullScale;
        }
        f.inputDb[(std::size_t) i] = (float) inDb;
        f.reductionDb[(std::size_t) i] = (float) r;
        f.enhanceDb[(std::size_t) i] = (float) e;
        f.outputDb[(std::size_t) i] = (float) (inDb - r + e);
    }
    f.lowHz = (float) settings.lowHz;
    f.highHz = (float) settings.highHz;
    f.valid = true;
    display.publish();
}

void SpectrairProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto tree = state.copyState();
    tree.setProperty ("stateVersion", params::kStateVersion, nullptr);
    // The song profile and the reference belong to the session (never to presets or A/B).
    if (! song.empty())
    {
        const auto bytes = session::write (song);
        juce::ValueTree child ("SONG");
        child.setProperty ("data", juce::Base64::toBase64 (bytes.data(), bytes.size()), nullptr);
        tree.appendChild (child, nullptr);
    }
    if (! reference.empty())
    {
        const auto bytes = session::write (reference);
        juce::ValueTree child ("REFERENCE");
        child.setProperty ("name", referenceTitle, nullptr);
        child.setProperty ("data", juce::Base64::toBase64 (bytes.data(), bytes.size()), nullptr);
        tree.appendChild (child, nullptr);
    }
    if (std::any_of (learnedSet.begin(), learnedSet.end(), [] (bool on) { return on; }))
    {
        juce::ValueTree child ("LEARNED"); // the bands LEARN set: the next LEARN may use them again if they are untouched
        for (std::size_t b = 0; b < learnedSet.size(); ++b)
            if (learnedSet[b])
            {
                const auto& x = learnedBands[b];
                child.setProperty ("band" + juce::String ((int) b + 1), juce::StringArray { juce::String (x.hz, 2), juce::String (x.sensDb, 2), juce::String (x.depth, 3),
                                   juce::String (x.widthOct, 4), juce::String (x.attack, 3), juce::String (x.release, 3) }.joinIntoString (" "), nullptr);
            }
        tree.appendChild (child, nullptr);
    }
    if (auto xml = tree.createXml())
        copyXmlToBinary (*xml, destData);
}

void SpectrairProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;
    auto tree = juce::ValueTree::fromXml (*xml);
    auto decode = [] (const juce::ValueTree& child) {
        juce::MemoryOutputStream bytes;
        juce::Base64::convertFromBase64 (bytes, child.getProperty ("data").toString());
        return bytes.getMemoryBlock();
    };
    SongProfile loadedSong;
    LongTermSpectrum loadedReference;
    juce::String loadedName;
    if (const auto child = tree.getChildWithName ("SONG"); child.isValid())
    {
        const auto block = decode (child);
        session::read ((const std::uint8_t*) block.getData(), block.getSize(), loadedSong);
        tree.removeChild (child, nullptr);
    }
    if (const auto child = tree.getChildWithName ("REFERENCE"); child.isValid())
    {
        const auto block = decode (child);
        if (session::read ((const std::uint8_t*) block.getData(), block.getSize(), loadedReference))
            loadedName = child.getProperty ("name").toString();
        tree.removeChild (child, nullptr);
    }
    learnedSet = {};
    if (const auto child = tree.getChildWithName ("LEARNED"); child.isValid())
    {
        for (std::size_t b = 0; b < learnedSet.size(); ++b)
        {
            const auto values = juce::StringArray::fromTokens (child.getProperty ("band" + juce::String ((int) b + 1)).toString(), " ", {});
            if (values.size() != 6)
                continue;
            learnedSet[b] = true;
            learnedBands[b] = { true, values[0].getDoubleValue(), values[1].getDoubleValue(), values[2].getDoubleValue(), values[3].getDoubleValue(),
                                values[4].getDoubleValue(), values[5].getDoubleValue() };
        }
        tree.removeChild (child, nullptr);
    }
    song = loadedSong;
    reference = loadedReference;
    referenceTitle = loadedName;
    publishSong();
    juce::StringArray present;
    for (const auto& child : tree)
        present.add (child.getProperty ("id").toString());
    state.replaceState (tree);
    // Parameters missing from the session (saved by an older version) start from their defaults, except those that
    // would change its sound: the learned voice detector (off in sessions of v0.3) and the algorithm (v0.4 in sessions
    // of v0.4 and older). Both can be switched.
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (! present.contains (ranged->getParameterID()))
            {
                const auto& pid = ranged->getParameterID();
                const bool keepsOldSound = pid == params::id::learnedVoice || pid == params::id::algorithm;
                ranged->setValueNotifyingHost (keepsOldSound ? 0.0f : ranged->getDefaultValue());
            }
    updateMatch (true);
}

//==================================================================================================
void SpectrairProcessor::reset()
{
    resetRequested = true;
}

void SpectrairProcessor::publishSong()
{
    songToEngine.writeBuffer() = song;
    songToEngine.publish();
}

void SpectrairProcessor::updateMatch (bool force)
{
    const double a = reader.matchAmount(), r = reader.matchRange();
    if (! force && a == matchAmountUsed && r == matchRangeUsed)
        return;
    matchAmountUsed = a;
    matchRangeUsed = r;
    curve = (reference.empty() || song.spectrum.empty()) ? ToneMatchCurve {} : designToneMatch (song.spectrum, reference, { a, r }, &song);
    curveToEngine.writeBuffer() = curve;
    curveToEngine.publish();
}

void SpectrairProcessor::startSongLearning()
{
    if (songLearning.load() || preparedRate <= 0.0)
        return;
    songLearning = true;
    songWasLearning = true;
    songCommand = 1;
}

void SpectrairProcessor::stopSongLearning()
{
    if (songLearning.load())
        songCommand = 2;
}

void SpectrairProcessor::clearSong()
{
    stopSongLearning();
    song = {};
    publishSong();
    updateMatch (true);
}

void SpectrairProcessor::setReference (const LongTermSpectrum& spectrum, const juce::String& name)
{
    reference = spectrum;
    referenceTitle = name;
    updateMatch (true);
}

void SpectrairProcessor::clearReference()
{
    reference = {};
    referenceTitle = {};
    updateMatch (true);
}

juce::String SpectrairProcessor::jobStatus() const
{
    const juce::ScopedLock lock (jobLock);
    return jobText;
}

void SpectrairProcessor::readFile (const juce::File& file, const std::function<void (const float* const*, int, int, double)>& sink, double maxSeconds)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> in (formats.createReaderFor (file));
    if (in == nullptr)
        throw std::runtime_error ("not an audio file this plug-in can read");
    const int channels = (int) juce::jlimit (1u, 2u, in->numChannels);
    const auto total = juce::jmin (in->lengthInSamples, (juce::int64) (maxSeconds * in->sampleRate));
    juce::AudioBuffer<float> block (channels, 65536);
    for (juce::int64 at = 0; at < total && ! jobCancel.load(); at += block.getNumSamples())
    {
        const int n = (int) juce::jmin ((juce::int64) block.getNumSamples(), total - at);
        in->read (&block, 0, n, at, true, channels > 1);
        sink (block.getArrayOfReadPointers(), channels, n, in->sampleRate);
    }
}

void SpectrairProcessor::learnSongFromFile (const juce::File& file)
{
    if (jobRunning.exchange (true))
        return;
    EngineSettings s;
    reader.read (s);
    {
        const juce::ScopedLock lock (jobLock);
        jobText = "Learning the song from " + file.getFileName() + "...";
    }
    jobCancel = false;
    jobs.add ([this, file, s] {
        try
        {
            std::unique_ptr<SpectrairEngine> listener;
            std::vector<float*> pointers;
            std::vector<std::vector<float>> copy;
            readFile (file, [&] (const float* const* in, int channels, int n, double rate) {
                if (listener == nullptr)
                {
                    listener = std::make_unique<SpectrairEngine>();
                    listener->prepare (rate, 65536, channels, s.quality);
                    listener->setSettings (s);
                    listener->startSong();
                    copy.assign ((std::size_t) channels, std::vector<float> (65536));
                    pointers.resize ((std::size_t) channels);
                }
                for (int c = 0; c < channels; ++c)
                {
                    std::copy_n (in[c], n, copy[(std::size_t) c].data()); // learning changes nothing, but process() works in place
                    pointers[(std::size_t) c] = copy[(std::size_t) c].data();
                }
                listener->process (pointers.data(), channels, n);
            }, 20.0 * 60.0);
            auto result = std::make_unique<SongProfile>();
            if (listener != nullptr)
                listener->captureSong (*result);
            const juce::ScopedLock lock (jobLock);
            if (result->empty())
                jobText = "Nothing to learn in " + file.getFileName() + " (silent?)";
            else
            {
                jobText = "Song learned from " + file.getFileName();
                jobSong = std::move (result);
            }
        }
        catch (const std::exception& e)
        {
            const juce::ScopedLock lock (jobLock);
            jobText = "Could not read " + file.getFileName() + ": " + e.what();
        }
        jobRunning = false;
    });
}

void SpectrairProcessor::loadReference (const juce::File& file)
{
    if (jobRunning.exchange (true))
        return;
    {
        const juce::ScopedLock lock (jobLock);
        jobText = "Measuring " + file.getFileName() + "...";
    }
    jobCancel = false;
    jobs.add ([this, file] {
        try
        {
            std::unique_ptr<ReferenceAnalyzer> analyzer;
            readFile (file, [&] (const float* const* in, int channels, int n, double rate) {
                if (analyzer == nullptr)
                {
                    analyzer = std::make_unique<ReferenceAnalyzer>();
                    analyzer->prepare (rate, channels);
                }
                analyzer->add (in, n);
            }, 20.0 * 60.0);
            auto result = std::make_unique<LongTermSpectrum>();
            if (analyzer != nullptr)
                analyzer->result (*result);
            const juce::ScopedLock lock (jobLock);
            if (result->empty())
                jobText = file.getFileName() + " holds nothing to match (silent?)";
            else
            {
                jobText = {};
                jobReference = std::move (result);
                jobReferenceName = file.getFileNameWithoutExtension();
            }
        }
        catch (const std::exception& e)
        {
            const juce::ScopedLock lock (jobLock);
            jobText = "Could not read " + file.getFileName() + ": " + e.what();
        }
        jobRunning = false;
    });
}

void SpectrairProcessor::pollJobs()
{
    // Snapshots of the song being learned; at its end the profile goes to the engine.
    if (songFromEngine.read (snapshot))
        song = snapshot;
    if (songWasLearning && ! songLearning.load (std::memory_order_acquire))
    {
        songWasLearning = false;
        if (songFromEngine.read (snapshot))
            song = snapshot;
        publishSong();
        updateMatch (true);
    }
    {
        const juce::ScopedLock lock (jobLock);
        if (jobSong != nullptr)
        {
            song = *jobSong;
            jobSong.reset();
            publishSong();
            updateMatch (true);
        }
        if (jobReference != nullptr)
        {
            reference = *jobReference;
            referenceTitle = jobReferenceName;
            jobReference.reset();
            updateMatch (true);
        }
    }
    updateMatch (false);

    // LEARN: while it listens, the different sounds are counted; once there are enough (or 20 s) the search runs in the
    // background.
    if (learnPhase() == LearnPhase::Listening && captureWanted > 0)
    {
        const bool finished = ! capturing.load (std::memory_order_acquire);
        const int written = captureWritten.load (std::memory_order_acquire);
        if (written > earRead)
        {
            std::vector<const float*> pointers;
            for (const auto& c : capture)
                pointers.push_back (c.data() + earRead);
            ear.add (pointers.data(), (int) pointers.size(), written - earRead);
            earRead = written;
        }
        if (++earPolls % 3 == 0 || finished)
            heardSoFar = ear.result();
        const double seconds = written / preparedRate;
        if (! captureFixed && seconds >= kLearnLeastSeconds
            && heardSoFar.voicedSounds + heardSoFar.noisySounds >= SoundEvidence::kSoundsWanted + 5)
            captureEnough.store (true, std::memory_order_release);
        if (finished && written > 0)
        {
            EngineSettings s;
            reader.read (s);
            learnState = (int) LearnPhase::Trying;
            searchDone = false;
            searchCancel = false;
            const double rate = preparedRate;
            const auto free = bandsLearnMayUse();
            jobs.add ([this, s, rate, written, free] {
#if JUCE_WINDOWS
                SetThreadPriority (GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
                std::vector<const float*> pointers;
                for (const auto& c : capture)
                    pointers.push_back (c.data());
                search.prepare (pointers.data(), (int) capture.size(), written, rate, s, free);
                const int threads = (int) juce::jlimit (1u, 6u, std::thread::hardware_concurrency() > 2 ? std::thread::hardware_concurrency() - 2 : 1u);
                searchDone = search.run (threads, searchCancel);
            });
        }
    }
    if (learnPhase() == LearnPhase::Trying && jobs.count() == 0)
        learnState = (int) (searchDone.load() ? LearnPhase::Ready : LearnPhase::Idle);
}

void SpectrairProcessor::waitForJobs (double maxSeconds)
{
    // Each wait lasts at most maxSeconds (a LEARN search on a busy machine can take minutes).
    const int steps = juce::jmax (1, (int) (maxSeconds * 100.0));
    for (int i = 0; i < steps && (jobs.count() > 0 || jobRunning.load()); ++i)
        juce::Thread::sleep (10);
    pollJobs();
    for (int i = 0; i < steps && jobs.count() > 0; ++i)
        juce::Thread::sleep (10);
    pollJobs();
}

juce::AudioProcessorEditor* SpectrairProcessor::createEditor()
{
    return new SpectrairEditor (*this);
}
} // namespace spectrair

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new spectrair::SpectrairProcessor();
}

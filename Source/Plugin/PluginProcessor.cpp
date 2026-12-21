#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"

#include <cmath>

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
    startTimerHz (10);
}

SpectrairProcessor::~SpectrairProcessor()
{
    stopTimer();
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
    if (in != out)
        return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo())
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
    preparedChannels = juce::jlimit (1, 2, getMainBusNumInputChannels());
    applyQuality (reader.quality(), reader.limiter());
}

void SpectrairProcessor::applyQuality (QualityMode q, LimiterMode limiter)
{
    engine.prepare (preparedRate, preparedBlock, preparedChannels, q, limiter);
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
    if (preparedRate > 0.0)
        engine.learn().start (seconds, preparedRate / engine.hopSize());
}

LearnSuggestion SpectrairProcessor::takeLearnSuggestion()
{
    const auto s = engine.learn().suggest (engine.bandRestorer().detectedHz());
    if (s.valid)
        engine.learn().cancel();
    return s;
}

void SpectrairProcessor::applyLearnSuggestion (const LearnSuggestion& s)
{
    if (! s.valid)
        return;
    // One undo step: the value tree takes over parameter changes from a timer, or at once in copyState().
    state.copyState();
    undoManager.beginNewTransaction ("Learn");
    auto set = [this] (const char* pid, double value) {
        if (auto* p = state.getParameter (pid))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
            p->endChangeGesture();
        }
    };
    set (params::id::depth, s.depth);
    set (params::id::sensitivity, s.sensitivity);
    set (params::id::deEss, s.deEss);
    // Air is only ever proposed upwards: a dark programme gets some, a bright one keeps what the user set.
    if (s.midAir > 0.0) set (params::id::midAir, s.midAir);
    if (s.highAir > 0.0) set (params::id::highAir, s.highAir);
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
    if (loudnessResetRequested.exchange (false))
        engine.resetLoudness();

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
    float dryCopy[2][512];
    for (int start = 0; start < numSamples; start += 512)
    {
        const int len = juce::jmin (512, numSamples - start);
        for (int c = 0; c < numChannels; ++c)
            for (int i = 0; i < len; ++i)
                dryCopy[c][i] = main.getSample (c, start + i);
        float* ptr[2] { main.getWritePointer (0) + start, numChannels > 1 ? main.getWritePointer (1) + start : nullptr };
        const float* scBlock[2] { scPtr[0] != nullptr ? scPtr[0] + start : nullptr, scPtr[1] != nullptr ? scPtr[1] + start : nullptr };
        engine.process (ptr, numChannels, len, scChannels > 0 ? scBlock : nullptr, scChannels);
        for (int i = 0; i < len; ++i)
        {
            bypassMix = juce::jlimit (0.0f, 1.0f, bypassMix + (targetMix > bypassMix ? step : (targetMix < bypassMix ? -step : 0.0f)));
            for (int c = 0; c < numChannels; ++c)
            {
                const float dry = bypassDelay.process (c, dryCopy[c][i]);
                if (bypassMix > 0.0f)
                    ptr[c][i] = (1.0f - bypassMix) * ptr[c][i] + bypassMix * dry;
            }
            bypassDelay.advance();
        }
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
    if (auto xml = tree.createXml())
        copyXmlToBinary (*xml, destData);
}

void SpectrairProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;
    auto tree = juce::ValueTree::fromXml (*xml);
    juce::StringArray present;
    for (const auto& child : tree)
        present.add (child.getProperty ("id").toString());
    state.replaceState (tree);
    // Parameters missing from the session (saved by an older version) start from their defaults.
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (! present.contains (ranged->getParameterID()))
                ranged->setValueNotifyingHost (ranged->getDefaultValue());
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

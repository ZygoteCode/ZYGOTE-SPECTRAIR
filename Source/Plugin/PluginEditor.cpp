#include "Plugin/PluginEditor.h"

#include "UI/Preferences.h"

namespace spectrair
{
using namespace ui;

//==================================================================================================
void ActivityPanel::update()
{
    auto ease = [] (float& v, float target, float k) { v += k * (target - v); };
    ease (reduction, meters.meanReductionDb.load(), 0.3f);
    ease (maxReduction, meters.maxReductionDb.load(), 0.3f);
    ease (lift, meters.meanEnhanceDb.load(), 0.3f);
    ease (harmonics, juce::jmax (-60.0f, meters.exciterLevelDb.load()), 0.3f);
    ease (cost, meters.budgetCost.load(), 0.3f);
    limit = juce::jmax (0.01f, meters.budgetLimit.load());
    ease (lambdaR, meters.lambdaReduction.load(), 0.3f);
    ease (lambdaE, meters.lambdaEnhance.load(), 0.3f);
    ease (transient, meters.transient.load(), 0.5f);
    ease (sibilance, meters.sibilance.load(), 0.5f);
    ease (voice, meters.voiceConfidence.load(), 0.3f);
    ease (limiterDb, meters.limiterGainDb.load(), 0.5f);
    for (int i = 0; i < 2; ++i)
    {
        lufs[i][0] = meters.momentary[i].load();
        lufs[i][1] = meters.shortTerm[i].load();
        lufs[i][2] = meters.integrated[i].load();
        inPeak[i] = juce::jmax (MeterState::take (meters.inputPeak[i]), inPeak[i] * 0.85f);
        outPeak[i] = juce::jmax (MeterState::take (meters.outputPeak[i]), outPeak[i] * 0.85f);
    }
    repaint();
}

void ActivityPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat(), 8.0f);
    auto r = getLocalBounds().reduced (12, 10);
    g.setFont (displayFont (12.0f));
    g.setColour (colours::textSecondary);
    g.drawText ("ENGINE ACTIVITY", r.removeFromTop (18), juce::Justification::centredLeft);
    r.removeFromTop (4);

    auto bar = [&] (const juce::String& name, float value01, juce::Colour c, const juce::String& readout) {
        auto row = r.removeFromTop (34);
        g.setFont (font (11.5f));
        g.setColour (colours::textSecondary);
        g.drawText (name, row.removeFromTop (15), juce::Justification::centredLeft);
        g.setColour (colours::textPrimary);
        g.drawText (readout, row.withTrimmedTop (-15).removeFromTop (15), juce::Justification::centredRight);
        auto track = row.removeFromTop (8).toFloat();
        g.setColour (colours::panelRaised);
        g.fillRoundedRectangle (track, 3.0f);
        g.setColour (c);
        g.fillRoundedRectangle (track.withWidth (track.getWidth() * juce::jlimit (0.0f, 1.0f, value01)), 3.0f);
        r.removeFromTop (4);
    };
    bar ("Resonance reduction", maxReduction / 12.0f, colours::reduction, juce::String (reduction, 1) + " / " + juce::String (maxReduction, 1) + " dB");
    bar ("Spectral air", lift / 3.0f, colours::enhance, juce::String (lift, 2) + " dB");
    bar ("Harmonics", (harmonics + 60.0f) / 50.0f, colours::harmonics, harmonics <= -59.0f ? juce::String ("off") : juce::String (harmonics, 1) + " dB");
    bar ("Spectral budget", cost / limit, colours::budget, juce::String (juce::roundToInt (100.0f * juce::jmin (cost / limit, 9.99f))) + " %");
    g.setFont (font (11.0f));
    g.setColour (colours::textMuted);
    g.drawText ("scaling  reduction " + juce::String (juce::roundToInt (lambdaR * 100.0f)) + " %   air " + juce::String (juce::roundToInt (lambdaE * 100.0f)) + " %",
                r.removeFromTop (16), juce::Justification::centredLeft);
    r.removeFromTop (4);

    auto led = [&] (const juce::String& name, float v, juce::Colour c) {
        auto row = r.removeFromTop (17);
        auto dot = row.removeFromLeft (14).toFloat().withSizeKeepingCentre (9.0f, 9.0f);
        g.setColour (colours::panelRaised);
        g.fillEllipse (dot);
        g.setColour (c.withAlpha (juce::jlimit (0.08f, 1.0f, v)));
        g.fillEllipse (dot);
        g.setColour (colours::textSecondary);
        g.drawText (name, row.withTrimmedLeft (6), juce::Justification::centredLeft);
    };
    led ("Onset / transient", transient, colours::protect);
    led ("Sibilance", sibilance, colours::sibilance);
    led ("Voice (formants tracked)", voice, colours::protect);
    r.removeFromTop (6);

    // Peak meters (in / out, two channels each) and loudness.
    auto meterArea = r.removeFromLeft (76);
    r.removeFromLeft (10);
    g.setFont (font (11.0f));
    auto drawMeter = [&] (juce::Rectangle<int> m, float peak) {
        const float db = juce::jlimit (-60.0f, 6.0f, gainToDb (peak));
        auto f = m.toFloat();
        g.setColour (colours::panelRaised);
        g.fillRoundedRectangle (f, 2.0f);
        const float h = f.getHeight() * (db + 60.0f) / 66.0f;
        g.setColour (db > -1.0f ? colours::meterHigh : db > -12.0f ? colours::meterMid : colours::meterLow);
        g.fillRoundedRectangle (f.withTop (f.getBottom() - h), 2.0f);
    };
    auto inArea = meterArea.removeFromLeft (meterArea.getWidth() / 2);
    g.setColour (colours::textMuted);
    g.drawText ("IN", inArea.removeFromBottom (14), juce::Justification::centred);
    g.drawText ("OUT", meterArea.removeFromBottom (14), juce::Justification::centred);
    for (int c = 0; c < 2; ++c)
    {
        drawMeter (inArea.withSizeKeepingCentre (26, inArea.getHeight()).removeFromLeft (12).translated (c * 14, 0), inPeak[c]);
        drawMeter (meterArea.withSizeKeepingCentre (26, meterArea.getHeight()).removeFromLeft (12).translated (c * 14, 0), outPeak[c]);
    }

    auto rowText = [&] (const juce::String& name, const juce::String& a, const juce::String& b, juce::Colour c) {
        auto row = r.removeFromTop (16);
        g.setColour (colours::textMuted);
        g.drawText (name, row.removeFromLeft (34), juce::Justification::centredLeft);
        g.setColour (c);
        g.drawText (a, row.removeFromLeft (row.getWidth() / 2), juce::Justification::centredRight);
        g.drawText (b, row, juce::Justification::centredRight);
    };
    auto number = [] (float v) { return v <= -70.0f ? juce::String ("-") : juce::String (v, 1); };
    rowText ("LUFS", "in", "out", colours::textMuted);
    const char* rows[] = { "M", "S", "I" };
    for (int i = 0; i < 3; ++i)
        rowText (rows[i], number (lufs[0][i]), number (lufs[1][i]), i == 2 ? colours::textPrimary : colours::textSecondary);
    if (limiterDb < -0.05f)
        rowText ("Limit", {}, juce::String (limiterDb, 1) + " dB", colours::meterHigh);
}

//==================================================================================================
void Backdrop::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    // Logo: wordmark with the two module colours (reduction / air).
    auto logo = juce::Rectangle<float> (16.0f, 12.0f, 250.0f, 40.0f);
    g.setFont (displayFont (22.0f));
    g.setColour (colours::textPrimary);
    g.drawText ("ZYGOTE", logo.removeFromLeft (92.0f), juce::Justification::centredLeft);
    g.setColour (colours::enhance);
    g.drawText ("SPECTRAIR", logo, juce::Justification::centredLeft);
    g.setFont (font (10.0f));
    g.setColour (colours::textMuted);
    g.drawText ("control the harsh / preserve the character / reconstruct the air",
                juce::Rectangle<float> (16.0f, 44.0f, 300.0f, 12.0f), juce::Justification::centredLeft);
    auto accent = juce::Rectangle<float> (16.0f, 58.0f, 70.0f, 2.0f);
    g.setColour (colours::reduction);
    g.fillRect (accent.removeFromLeft (35.0f));
    g.setColour (colours::enhance);
    g.fillRect (accent);
}

//==================================================================================================
SpectrairEditor::SpectrairEditor (SpectrairProcessor& p)
    : AudioProcessorEditor (p), processor (p), state (p.getValueTreeState()),
      presetBar (p.getPresetManager(), p.getValueTreeState()),
      modes (p.getValueTreeState(), params::id::mode, [this] (int i) { applyModeDefaults (i); }),
      spectrum (p.getValueTreeState()),
      activity (p.getMeters()),
      bypass (p.getValueTreeState(), params::id::bypass, "BYPASS", "Bypass the processing (latency is kept, click-free)"),
      gainMatch (p.getValueTreeState(), params::id::gainMatch, "Gain match", "Match the loudness (LUFS) of the output to the input for honest comparisons"),
      restoreAuto (p.getValueTreeState(), params::id::restoreAuto, "Auto", "Restore from the detected end of the recording's band; off: from the frequency of the knob"),
      adaptiveLink (p.getValueTreeState(), params::id::adaptiveLink, "Adaptive link", "Links the channels at the frequencies where they carry the same signal, so that cuts do not move the stereo image"),
      slots (p.getSlots()),
      browser (p.getPresetManager(), slots)
{
    setLookAndFeel (&lookAndFeel);
    colours::setColourBlindSafe (Preferences::colourBlindSafe());
    addAndMakeVisible (content);
    for (auto* c : std::initializer_list<juce::Component*> { &presetBar, &modes, &spectrum, &activity, &abButton, &undoButton, &redoButton,
                                                             &quality, &bypass, &status, &historyButton })
        content.addAndMakeVisible (c);
    content.addChildComponent (browser);
    presetBar.onBrowse = [this] { if (browser.isVisible()) browser.setVisible (false); else browser.open(); };
    browser.onSlotsChanged = [this] { updateSlots(); };

    // Combo boxes bound to choice parameters.
    auto bindCombo = [this] (juce::ComboBox& box, const char* pid, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att,
                             const juce::String& prefix, const juce::String& tip) {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (pid)))
            for (int i = 0; i < choice->choices.size(); ++i)
                box.addItem (prefix + choice->choices[i], i + 1);
        box.setTooltip (tip);
        box.setTitle (tip);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, pid, box);
    };
    bindCombo (quality, params::id::quality, qualityAtt, {}, "Processing quality: analysis resolution and latency (shown in the status bar). Zero Latency uses filters driven by the analysis: for playing live, its cuts react about 20-30 ms later");
    bindCombo (detection, params::id::detection, detectionAtt, "Detection: ", "Soft: level-independent detection. Hard: fixed absolute threshold, like a dynamic EQ");
    bindCombo (scMode, params::id::scMode, scModeAtt, "Sidechain: ", "Key: detect on the sidechain. Unmask: make room where the sidechain plays");
    bindCombo (stereoMode, params::id::stereoMode, stereoModeAtt, {}, "Process left/right or mid/side");
    bindCombo (monitor, params::id::monitor, monitorAtt, "Listen: ", "Listen to the output, the difference, only what is removed or only what is added");
    bindCombo (limiterMode, params::id::limiter, limiterAtt, "Limiter: ", "Output protection: soft clipper (no latency) or true-peak limiter (adds 1.6 ms)");

    abButton.setTooltip ("Switch between two settings (A/B). The other slot starts as a copy of the current settings");
    undoButton.setTooltip ("Undo the last parameter change");
    redoButton.setTooltip ("Redo");
    abButton.onClick = [this] { slots.toggle(); updateSlots(); };
    undoButton.onClick = [this] { processor.getUndoManager().undo(); };
    redoButton.onClick = [this] { processor.getUndoManager().redo(); };
    copyButton.setTooltip ("Copy the current settings to the clipboard (preset JSON)");
    pasteButton.setTooltip ("Paste settings from the clipboard");
    copyButton.onClick = [this] { copySettings(); };
    pasteButton.onClick = [this] { pasteSettings(); };
    historyButton.setTooltip ("Show the reduction and lift of the last seconds as a waterfall (H)");
    historyButton.onClick = [this] { spectrum.setHistory (! spectrum.isHistory()); };

    // Macro row.
    struct K { juce::String id; const char* name; const juce::Colour* colour; const char* tip; };
    const K macros[] = {
        { params::id::depth, "Depth", &colours::reduction, "How much of each detected resonance is removed" },
        { params::id::sensitivity, "Sensitivity", &colours::reduction, "How small an excess still counts as a resonance (lower threshold)" },
        { params::id::detail, "Detail", &colours::reduction, "Broad (low) or narrow (high) corrections; below 50 % wide resonances are detected too" },
        { params::id::selectivity, "Selectivity", &colours::reduction, "High: act only on resonances that persist at a frequency; low: also on brief peaks" },
        { params::id::midAir, "Mid Air", &colours::enhance, "Presence lift around 5 kHz, dynamic and protected" },
        { params::id::highAir, "High Air", &colours::enhance, "Air shelf above about 10 kHz, dynamic and protected" },
        { params::id::density, "Harmonic Density", &colours::harmonics, "Band-limited harmonic generation above 3 kHz" },
        { params::id::budget, "Spectral Budget", &colours::budget, "How much total transformation the engine may apply (100 % = unlimited)" },
        { params::id::mix, "Mix", &colours::accent, "Dry/wet balance (latency compensated)" },
        { params::id::output, "Output", &colours::accent, "Output level" },
    };
    auto makeKnob = [this] (const K& k) { return new Knob (state, k.id, k.name, *k.colour, k.tip); };
    for (const auto& k : macros)
        content.addAndMakeVisible (macro.add (makeKnob (k)));

    // Pages.
    const std::vector<K> pageKnobs[kPages] = {
        { { params::id::attack, "Attack", &colours::reduction, "Reduction attack at 1 kHz (faster above, slower below)" },
          { params::id::release, "Release", &colours::reduction, "Reduction release at 1 kHz" },
          { params::id::maxCut, "Max Cut", &colours::reduction, "The reduction never exceeds this at 1 kHz" },
          { params::id::maxCutTilt, "Max Cut Tilt", &colours::reduction, "Tilts the limit of the reduction: positive allows deeper cuts in the highs than in the lows" },
          { params::id::tilt, "Tilt", &colours::reduction, "Detection sensitivity tilt around 1 kHz (positive = more sensitive above)" },
          { params::id::lowHz, "Low Limit", &colours::reduction, "Lowest processed frequency (also: drag the line in the display)" },
          { params::id::highHz, "High Limit", &colours::reduction, "Highest processed frequency (also: drag the line in the display)" },
          { params::id::deEss, "De-Ess", &colours::sibilance, "Broadband 4-11 kHz reduction on loud sibilant frames" } },
        {},
        { { params::id::excitation, "Excitation", &colours::harmonics, "Drive of the harmonic generator" },
          { params::id::timbre, "Timbre", &colours::harmonics, "Generated harmonics: odd (0 %, edgier) to mostly even (100 %, rounder)" },
          { params::id::ceiling, "Ceiling", &colours::enhance, "Maximum spectral lift at any frequency" },
          { params::id::dynamicEnhance, "Dynamic", &colours::enhance, "How strongly the lift favours quiet detail over loud peaks" },
          { params::id::restore, "Restore", &colours::sidechain, "Generates the missing band above the cutoff of band-limited recordings (lossy files, old recordings)" },
          { params::id::restoreHz, "Restore From", &colours::sidechain, "Cutoff to restore from when Auto is off" } },
        { { params::id::character, "Character", &colours::protect, "Protects moving peaks and, on voices, the tracked formants" },
          { params::id::transientProtection, "Transients", &colours::protect, "Suspends reduction on onsets" },
          { params::id::sibilanceProtection, "Sibilance", &colours::protect, "Keeps air and harmonics off sibilant frames" },
          { params::id::audible, "Audible Only", &colours::protect, "Leaves alone the resonances that the rest of the sound masks" },
          { params::id::amount, "Amount", &colours::budget, "Global processing amount" } },
        { { params::id::scAmount, "SC Amount", &colours::sidechain, "Strength of the unmasking reduction" },
          { params::id::scHp, "SC High-Pass", &colours::sidechain, "Sidechain high-pass filter" },
          { params::id::scLp, "SC Low-Pass", &colours::sidechain, "Sidechain low-pass filter" },
          { params::id::link, "Stereo Link", &colours::accent, "Shared analysis between channels (0 % = independent)" },
          { params::id::msDepth, "M/S Depth", &colours::accent, "Mid/Side mode: where the reduction works (left: Mid only, right: Side only)" },
          { params::id::msAir, "M/S Air", &colours::accent, "Mid/Side mode: where air and harmonics go (left: Mid only, right: Side only)" } },
        { { params::id::drive, "Detector Drive", &colours::accent, "Drives the analysis only (useful for quiet sources)" },
          { params::id::limiterCeiling, "Limiter Ceiling", &colours::meterHigh, "Ceiling of the output protection (dBTP for the true-peak limiter)" } },
    };
    for (int i = 0; i < kPages; ++i)
        for (const auto& k : pageKnobs[i])
            content.addChildComponent (pages[(std::size_t) i].add (makeKnob (k)));

    // Bands page: one set of knobs per band, the selected one is shown.
    using P = params::BandParameter;
    for (int b = 0; b < kNumBands; ++b)
    {
        const K knobs[] = {
            { params::bandId (b, P::Hz), "Frequency", &colours::budget, "Centre of the band (also: drag its node in the display)" },
            { params::bandId (b, P::Sens), "Sensitivity", &colours::budget, "More (+) or less (-) sensitive detection around this frequency" },
            { params::bandId (b, P::Depth), "Depth", &colours::budget, "Scales the cut around this frequency (0 % = leave this region alone)" },
            { params::bandId (b, P::Width), "Focus", &colours::budget, "Width of the band in octaves (also: mouse wheel over the node)" },
            { params::bandId (b, P::Attack), "Attack", &colours::budget, "Multiplies the global attack around this frequency" },
            { params::bandId (b, P::Release), "Release", &colours::budget, "Multiplies the global release around this frequency" },
        };
        for (const auto& k : knobs)
            content.addChildComponent (bandKnobs[(std::size_t) b].add (makeKnob (k)));
        auto* button = bandButtons.add (new juce::TextButton (juce::String (b + 1)));
        button->setTitle ("Band " + juce::String (b + 1));
        button->onClick = [this, b] { selectBand (b); };
        content.addChildComponent (button);
        pageExtras.push_back ({ button, 1 });
        content.addChildComponent (bandOn.add (new Toggle (state, params::bandId (b, P::On), "On", "Switch this band on (also: double-click in the display)")));
    }
    bandListen.setTooltip ("Hear only what is removed inside this band (L)");
    bandListen.onClick = [this] {
        if (auto* listen = state.getParameter (params::id::listenBand))
        {
            const int now = juce::roundToInt (listen->convertFrom0to1 (listen->getValue())), wanted = spectrum.selectedBand() + 1;
            listen->setValueNotifyingHost (listen->convertTo0to1 (now == wanted ? 0.0f : (float) wanted));
        }
    };
    bandText.setText ("Double-click in the display to add a band, drag its node, use the wheel for its focus. Right-click for more.", juce::dontSendNotification);
    spectrum.onBandSelected = [this] (int b) { selectBand (b); };

    // Learn. It runs in the processor: closing the window does not stop it.
    learning = processor.isLearning();
    learnButton.setTooltip ("Listen to 8 seconds of the programme and propose Depth, Sensitivity, De-Ess and air (fixed rules, nothing changes until you apply)");
    learnButton.onClick = [this] {
        if (learning) processor.cancelLearn(); else processor.startLearn();
        learning = processor.isLearning();
        suggestion = {};
        updateLearn();
    };
    learnApply.setTooltip ("Apply the proposed settings (one undo step)");
    learnApply.onClick = [this] { processor.applyLearnSuggestion (suggestion); };

    // Morph between the slots A and B.
    morphSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    morphSlider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    morphSlider.setRange (0.0, 1.0, 0.001);
    morphSlider.setColour (juce::Slider::trackColourId, colours::accent.withAlpha (0.6f));
    morphSlider.setColour (juce::Slider::backgroundColourId, colours::panelRaised);
    morphSlider.setColour (juce::Slider::thumbColourId, colours::metalLight);
    morphSlider.setTitle ("Morph between settings A and B");
    morphSlider.setTooltip ("Blend from settings A (left) to B (right). Fill B with the A/B button or with COMPARE in the preset browser");
    morphSlider.onDragStart = [this] { slots.beginMorph(); };
    morphSlider.onValueChange = [this] { slots.morph ((float) morphSlider.getValue()); updateSlots(); };
    safeColours.setTooltip ("Module colours that stay distinct with colour blindness (Okabe-Ito palette), kept for all sessions");
    safeColours.setToggleState (Preferences::colourBlindSafe(), juce::dontSendNotification);
    safeColours.onClick = [this] { setColourBlindSafe (safeColours.getToggleState()); };
    loudnessReset.setTooltip ("Restart the integrated loudness measurement");
    loudnessReset.onClick = [this] { processor.resetLoudness(); };

    for (auto* l : { &learnText, &cutoffText, &bandText, &morphLabel })
    {
        l->setFont (font (12.0f));
        l->setColour (juce::Label::textColourId, colours::textSecondary);
        l->setJustificationType (juce::Justification::topLeft);
        l->setMinimumHorizontalScale (1.0f);
    }
    cutoffText.setJustificationType (juce::Justification::centredLeft);
    morphLabel.setJustificationType (juce::Justification::centredLeft);
    const std::pair<juce::Component*, int> extras[] = {
        { &detection, 0 }, { &bandListen, 1 }, { &bandText, 1 }, { &restoreAuto, 2 }, { &cutoffText, 2 }, { &learnButton, 3 }, { &learnApply, 3 },
        { &learnText, 3 }, { &scMode, 4 }, { &stereoMode, 4 }, { &adaptiveLink, 4 }, { &monitor, 5 }, { &limiterMode, 5 }, { &gainMatch, 5 },
        { &copyButton, 5 }, { &pasteButton, 5 }, { &morphSlider, 5 }, { &morphLabel, 5 }, { &safeColours, 5 }, { &loudnessReset, 5 }
    };
    for (const auto& e : extras)
    {
        content.addChildComponent (e.first);
        pageExtras.push_back (e);
    }

    const char* pageNames[] = { "RESONANCE", "BANDS", "AIR & RESTORE", "INTELLIGENCE", "SIDECHAIN & STEREO", "OUTPUT & MONITOR" };
    for (int i = 0; i < kPages; ++i)
    {
        auto* b = pageButtons.add (new juce::TextButton (pageNames[i]));
        b->setClickingTogglesState (false);
        b->setTitle (juce::String (pageNames[i]) + " page");
        b->onClick = [this, i] { showPage (i); };
        content.addAndMakeVisible (b);
    }
    status.setFont (font (12.0f));
    status.setColour (juce::Label::textColourId, colours::textMuted);
    updateSlots();
    updateLearn();
    showPage (0);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) kWidth / kHeight);
    setResizeLimits (kWidth * 3 / 4, kHeight * 3 / 4, kWidth * 8 / 5, kHeight * 8 / 5);
    setSize (kWidth, kHeight);
    startTimerHz (30);
}

SpectrairEditor::~SpectrairEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SpectrairEditor::selectBand (int b)
{
    spectrum.selectBand (b);
    showPage (1);
}

void SpectrairEditor::showPage (int index)
{
    currentPage = juce::jlimit (0, kPages - 1, index);
    for (int i = 0; i < kPages; ++i)
    {
        pageButtons[i]->setToggleState (i == currentPage, juce::dontSendNotification);
        for (auto* c : pages[(std::size_t) i])
            c->setVisible (i == currentPage);
    }
    spectrum.setBandEditing (currentPage == 1);
    for (const auto& [component, page] : pageExtras)
        component->setVisible (page == currentPage);
    for (int b = 0; b < kNumBands; ++b)
    {
        const bool shown = currentPage == 1 && b == spectrum.selectedBand();
        bandOn[b]->setVisible (shown);
        for (auto* c : bandKnobs[(std::size_t) b])
            c->setVisible (shown);
    }
    resized();
}

void SpectrairEditor::setColourBlindSafe (bool safe)
{
    colours::setColourBlindSafe (safe);
    Preferences::setColourBlindSafe (safe);
    auto refresh = [] (auto& knobs) { for (auto* k : knobs) k->refreshColours(); };
    refresh (macro);
    for (auto& set : pages) refresh (set);
    for (auto& set : bandKnobs) refresh (set);
    content.repaint();
}

void SpectrairEditor::updateSlots()
{
    abButton.setButtonText (slots.active() == 0 ? "A" : "B");
    morphSlider.setEnabled (slots.isReady());
    morphSlider.setValue (slots.position(), juce::dontSendNotification);
    const auto b = slots.nameOfB();
    morphLabel.setText (slots.isReady() ? "Morph  A  to  B" + (b.isNotEmpty() ? "  (" + b + ")" : juce::String())
                                        : juce::String ("Morph: fill slot B first (A/B button, or COMPARE in the preset browser)"), juce::dontSendNotification);
}

void SpectrairEditor::updateLearn()
{
    learnApply.setEnabled (suggestion.valid);
    if (learning)
    {
        learnButton.setButtonText ("LISTENING  " + juce::String (juce::roundToInt (100.0 * processor.learnProgress())) + " %");
        learnText.setText ("Play a typical, loud part. Pauses do not count.", juce::dontSendNotification);
        return;
    }
    learnButton.setButtonText ("LEARN");
    if (! suggestion.valid)
    {
        learnText.setText ("LEARN listens to 8 seconds and proposes settings. Nothing changes until you press APPLY.", juce::dontSendNotification);
        return;
    }
    auto pct = [] (double v) { return juce::String (juce::roundToInt (100.0 * v)) + " %"; };
    juce::String t;
    t << "Normal peaks " << juce::String (suggestion.background, 1) << " dB, strongest " << juce::String (suggestion.strongest, 1) << " dB above their neighbours.\n"
      << "Proposal: Depth " << pct (suggestion.depth) << ", Sensitivity " << pct (suggestion.sensitivity) << ", De-Ess " << pct (suggestion.deEss);
    if (suggestion.midAir > 0.0 || suggestion.highAir > 0.0)
        t << ", Mid / High Air " << pct (suggestion.midAir) << " / " << pct (suggestion.highAir) << " (dark programme)";
    t << ".";
    if (suggestion.restoreHz > 0.0)
        t << "\nThe recording ends at " << juce::String (suggestion.restoreHz / 1000.0, 1) << " kHz: consider Restore.";
    learnText.setText (t, juce::dontSendNotification);
}

void SpectrairEditor::applyModeDefaults (int modeIndex)
{
    // Recommended starting points per mode (docs/architecture/z_spectra_architecture.md §5).
    struct V { const char* id; float value; };
    auto set = [this] (std::initializer_list<V> values) {
        for (const auto& v : values)
            if (auto* p = state.getParameter (v.id))
                p->setValueNotifyingHost (p->convertTo0to1 (v.value));
    };
    switch (modeIndex)
    {
        case 0: set ({ { params::id::depth, 0.55f }, { params::id::midAir, 0.0f }, { params::id::highAir, 0.0f }, { params::id::density, 0.0f }, { params::id::budget, 0.6f } }); break;
        case 1: set ({ { params::id::depth, 0.0f }, { params::id::midAir, 0.35f }, { params::id::highAir, 0.35f }, { params::id::density, 0.2f }, { params::id::budget, 0.6f } }); break;
        case 2: set ({ { params::id::depth, 0.5f }, { params::id::midAir, 0.25f }, { params::id::highAir, 0.3f }, { params::id::density, 0.15f }, { params::id::budget, 0.6f } }); break;
        case 3: set ({ { params::id::depth, 0.45f }, { params::id::character, 0.8f }, { params::id::sibilanceProtection, 0.8f }, { params::id::deEss, 0.2f }, { params::id::midAir, 0.2f }, { params::id::highAir, 0.25f } }); break;
        case 4: set ({ { params::id::depth, 0.5f }, { params::id::character, 0.4f }, { params::id::selectivity, 0.6f }, { params::id::midAir, 0.15f }, { params::id::highAir, 0.2f } }); break;
        case 5: set ({ { params::id::depth, 0.3f }, { params::id::maxCut, 4.0f }, { params::id::ceiling, 2.0f }, { params::id::budget, 0.35f }, { params::id::midAir, 0.1f }, { params::id::highAir, 0.15f }, { params::id::density, 0.0f } }); break;
        case 6: set ({ { params::id::depth, 0.9f }, { params::id::budget, 1.0f }, { params::id::density, 0.6f }, { params::id::midAir, 0.6f }, { params::id::highAir, 0.6f } }); break;
        default: break;
    }
}

void SpectrairEditor::copySettings()
{
    juce::SystemClipboard::copyTextToClipboard (processor.getPresetManager().captureCurrent ("Clipboard", "User", {}));
}

void SpectrairEditor::pasteSettings()
{
    const auto r = processor.getPresetManager().applyJson (juce::SystemClipboard::getTextFromClipboard(), "Pasted settings");
    if (r.failed())
        status.setText ("Paste failed: " + r.getErrorMessage(), juce::dontSendNotification);
}

void SpectrairEditor::refreshFromProcessor()
{
    DisplayFrame f;
    if (processor.readDisplay (f))
        spectrum.setFrame (f);
    activity.update();
    presetBar.update();

    // Group parameter changes into undo transactions every half second.
    if (++gestureFrames >= 15)
    {
        gestureFrames = 0;
        processor.getUndoManager().beginNewTransaction();
    }
    undoButton.setEnabled (processor.getUndoManager().canUndo());
    redoButton.setEnabled (processor.getUndoManager().canRedo());

    if (learning)
    {
        if (! processor.isLearning())
        {
            suggestion = processor.takeLearnSuggestion();
            learning = false;
        }
        updateLearn();
    }
    const auto& m = processor.getMeters();
    if (currentPage == 1)
    {
        const int listening = juce::roundToInt (state.getRawParameterValue (params::id::listenBand)->load()) - 1;
        bandListen.setToggleState (listening == spectrum.selectedBand(), juce::dontSendNotification);
        for (int b = 0; b < kNumBands; ++b)
            bandButtons[b]->setToggleState (b == spectrum.selectedBand(), juce::dontSendNotification);
    }
    if (currentPage == 2)
    {
        const float cut = m.detectedCutoffHz.load();
        cutoffText.setText (cut > 0.0f ? "The recording ends at " + juce::String (cut / 1000.0f, 1) + " kHz" : juce::String ("No cutoff found: full band"), juce::dontSendNotification);
    }
    historyButton.setToggleState (spectrum.isHistory(), juce::dontSendNotification);

    const double sr = processor.getSampleRate();
    const int lat = m.latencySamples.load();
    status.setText ("Latency " + juce::String (lat) + " samples" + (sr > 0 ? " (" + juce::String (1000.0 * lat / sr, 1) + " ms)" : juce::String())
                        + "   |   FFT " + juce::String (m.fftSize.load()) + "   |   " + juce::String (sr / 1000.0, 1) + " kHz   |   sidechain "
                        + (m.sidechainConnected.load() ? "connected" : "not connected") + "   |   ZYGOTE SPECTRAIR " ZYGOTE_VERSION_STRING,
                    juce::dontSendNotification);
}

void SpectrairEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
}

void SpectrairEditor::resized()
{
    content.setBounds (0, 0, kWidth, kHeight);
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / kWidth, (float) getHeight() / kHeight));

    auto r = juce::Rectangle<int> (0, 0, kWidth, kHeight).reduced (14, 10);
    auto header = r.removeFromTop (52);
    header.removeFromLeft (300); // logo and tagline (painted by the backdrop)
    bypass.setBounds (header.removeFromRight (110).reduced (0, 9));
    header.removeFromRight (8);
    quality.setBounds (header.removeFromRight (140).reduced (0, 8));
    header.removeFromRight (8);
    redoButton.setBounds (header.removeFromRight (60).reduced (0, 8));
    undoButton.setBounds (header.removeFromRight (60).reduced (2, 8));
    abButton.setBounds (header.removeFromRight (40).reduced (2, 8));
    header.removeFromRight (10);
    presetBar.setBounds (header.reduced (0, 6));
    r.removeFromTop (6);
    modes.setBounds (r.removeFromTop (30));
    r.removeFromTop (8);

    status.setBounds (r.removeFromBottom (18));
    r.removeFromBottom (4);
    auto pageArea = r.removeFromBottom (150);
    r.removeFromBottom (6);
    auto macroRow = r.removeFromBottom (118);
    r.removeFromBottom (6);
    browser.setBounds (r);
    activity.setBounds (r.removeFromRight (230));
    r.removeFromRight (8);
    spectrum.setBounds (r);
    historyButton.setBounds (r.getX() + 46, r.getY() + 10, 78, 20);

    const int n = macro.size();
    const int w = macroRow.getWidth() / n;
    for (int i = 0; i < n; ++i)
        macro[i]->setBounds (macroRow.getX() + i * w, macroRow.getY(), w, macroRow.getHeight());

    auto tabs = pageArea.removeFromTop (26);
    const int tw = tabs.getWidth() / kPages;
    for (int i = 0; i < kPages; ++i)
        pageButtons[i]->setBounds (tabs.getX() + i * tw, tabs.getY(), tw - 4, tabs.getHeight());
    pageArea.removeFromTop (6);
    const int kw = pageArea.getWidth() / 9;
    auto rows = [] (juce::Rectangle<int> column, std::initializer_list<juce::Component*> cs) {
        column.removeFromTop (6);
        for (auto* c : cs)
        {
            c->setBounds (column.removeFromTop (28));
            column.removeFromTop (8);
        }
    };

    if (currentPage == 1)
    {
        auto left = pageArea.removeFromLeft (kw + 44).reduced (2, 6);
        auto numbers = left.removeFromTop (28);
        const int bw = numbers.getWidth() / kNumBands;
        for (auto* b : bandButtons)
            b->setBounds (numbers.removeFromLeft (bw).reduced (1, 0));
        left.removeFromTop (8);
        auto line = left.removeFromTop (28);
        for (auto* t : bandOn)
            t->setBounds (line.withWidth (64));
        bandListen.setBounds (line.withTrimmedLeft (70));
        pageArea.removeFromLeft (10);
        for (auto& set : bandKnobs)
        {
            auto a = pageArea;
            for (auto* c : set)
                c->setBounds (a.removeFromLeft (kw));
        }
        bandText.setBounds (pageArea.withTrimmedLeft (6 * kw + 12).reduced (0, 12));
        return;
    }
    for (auto* c : pages[(std::size_t) currentPage])
        c->setBounds (pageArea.removeFromLeft (kw));
    pageArea.removeFromLeft (10);
    if (currentPage == 0)
        rows (pageArea, { &detection });
    if (currentPage == 2)
    {
        restoreAuto.setBounds (pageArea.getX(), pageArea.getY() + 12, 90, 28);
        cutoffText.setBounds (pageArea.getX(), pageArea.getY() + 48, pageArea.getWidth(), 24);
    }
    if (currentPage == 3)
    {
        rows (pageArea.removeFromLeft (150), { &learnButton, &learnApply });
        pageArea.removeFromLeft (12);
        learnText.setBounds (pageArea.reduced (0, 4));
    }
    if (currentPage == 4)
        rows (pageArea.removeFromLeft (180), { &scMode, &stereoMode, &adaptiveLink });
    if (currentPage == 5)
    {
        rows (pageArea.removeFromLeft (190), { &monitor, &limiterMode, &gainMatch });
        pageArea.removeFromLeft (16);
        auto middle = pageArea.removeFromLeft (400);
        middle.removeFromTop (4);
        morphLabel.setBounds (middle.removeFromTop (22));
        morphSlider.setBounds (middle.removeFromTop (30));
        middle.removeFromTop (12);
        auto line = middle.removeFromTop (28);
        copyButton.setBounds (line.removeFromLeft (90));
        line.removeFromLeft (8);
        pasteButton.setBounds (line.removeFromLeft (90));
        pageArea.removeFromLeft (16);
        rows (pageArea.removeFromLeft (170), { &safeColours, &loudnessReset });
    }
}
} // namespace spectrair

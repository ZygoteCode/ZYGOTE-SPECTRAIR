#include "Plugin/PluginEditor.h"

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
    for (int c = 0; c < 2; ++c)
    {
        inPeak[c] = juce::jmax (MeterState::take (meters.inputPeak[c]), inPeak[c] * 0.85f);
        outPeak[c] = juce::jmax (MeterState::take (meters.outputPeak[c]), outPeak[c] * 0.85f);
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
    r.removeFromTop (6);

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
    r.removeFromTop (6);

    auto led = [&] (const juce::String& name, float v, juce::Colour c) {
        auto row = r.removeFromTop (20);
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
    r.removeFromTop (8);

    // Peak meters (in / out, two channels each).
    auto meterArea = r.removeFromTop (juce::jmin (r.getHeight(), 70));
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
      activity (p.getMeters()),
      bypass (p.getValueTreeState(), params::id::bypass, "BYPASS", "Bypass the processing (latency is kept, click-free)"),
      gainMatch (p.getValueTreeState(), params::id::gainMatch, "Gain match", "Match the output level to the input level for honest A/B comparisons")
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (content);
    for (auto* c : std::initializer_list<juce::Component*> { &presetBar, &modes, &spectrum, &activity, &abButton, &undoButton, &redoButton,
                                                             &quality, &bypass, &status })
        content.addAndMakeVisible (c);

    // Combo boxes bound to choice parameters.
    auto bindCombo = [this] (juce::ComboBox& box, const char* pid, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att,
                             const juce::String& tip) {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (pid)))
            box.addItemList (choice->choices, 1);
        box.setTooltip (tip);
        box.setTitle (tip);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, pid, box);
    };
    bindCombo (quality, params::id::quality, qualityAtt, "Processing quality: FFT size, overlap and latency (shown in the status bar)");
    bindCombo (detection, params::id::detection, detectionAtt, "Soft: level-independent detection. Hard: fixed absolute threshold, like a dynamic EQ");
    bindCombo (scMode, params::id::scMode, scModeAtt, "Sidechain: Key = detect on the sidechain; Unmask = make room where the sidechain plays");
    bindCombo (stereoMode, params::id::stereoMode, stereoModeAtt, "Process left/right or mid/side");
    bindCombo (monitor, params::id::monitor, monitorAtt, "Listen to the output, the difference, only what is removed or only what is added");

    abButton.setTooltip ("Switch between two settings (A/B). The other slot starts as a copy of the current settings");
    undoButton.setTooltip ("Undo the last parameter change");
    redoButton.setTooltip ("Redo");
    abButton.onClick = [this] { switchAB(); };
    undoButton.onClick = [this] { processor.getUndoManager().undo(); };
    redoButton.onClick = [this] { processor.getUndoManager().redo(); };
    copyButton.setTooltip ("Copy the current settings to the clipboard (preset JSON)");
    pasteButton.setTooltip ("Paste settings from the clipboard");
    copyButton.onClick = [this] { copySettings(); };
    pasteButton.onClick = [this] { pasteSettings(); };

    // Macro row.
    struct K { const char* id; const char* name; juce::Colour c; const char* tip; };
    const K macros[] = {
        { params::id::depth, "Depth", colours::reduction, "How much of each detected resonance is removed" },
        { params::id::sensitivity, "Sensitivity", colours::reduction, "How small an excess still counts as a resonance (lower threshold)" },
        { params::id::detail, "Detail", colours::reduction, "Broad (low) or narrow (high) resonance shapes" },
        { params::id::selectivity, "Selectivity", colours::reduction, "High: act only on resonances that persist at a frequency; low: also on brief peaks" },
        { params::id::midAir, "Mid Air", colours::enhance, "Presence lift around 5 kHz, dynamic and protected" },
        { params::id::highAir, "High Air", colours::enhance, "Air shelf above about 10 kHz, dynamic and protected" },
        { params::id::density, "Harmonic Density", colours::harmonics, "Band-limited harmonic generation above 3 kHz" },
        { params::id::budget, "Spectral Budget", colours::budget, "How much total transformation the engine may apply (100 % = unlimited)" },
        { params::id::mix, "Mix", colours::accent, "Dry/wet balance (latency compensated)" },
        { params::id::output, "Output", colours::accent, "Output level" },
    };
    for (const auto& k : macros)
        content.addAndMakeVisible (macro.add (new Knob (state, k.id, k.name, k.c, k.tip)));

    // Pages.
    const K resonance[] = {
        { params::id::attack, "Attack", colours::reduction, "Reduction attack at 1 kHz (faster above, slower below)" },
        { params::id::release, "Release", colours::reduction, "Reduction release at 1 kHz" },
        { params::id::maxCut, "Max Cut", colours::reduction, "The reduction never exceeds this at any frequency" },
        { params::id::tilt, "Tilt", colours::reduction, "Detection sensitivity tilt around 1 kHz (positive = more sensitive above)" },
        { params::id::lowHz, "Low Limit", colours::reduction, "Lowest processed frequency" },
        { params::id::highHz, "High Limit", colours::reduction, "Highest processed frequency" },
        { params::id::deEss, "De-Ess", colours::sibilance, "Broadband 4-11 kHz reduction on loud sibilant frames" },
    };
    const K air[] = {
        { params::id::excitation, "Excitation", colours::harmonics, "Drive of the harmonic generator" },
        { params::id::ceiling, "Ceiling", colours::enhance, "Maximum spectral lift at any frequency" },
        { params::id::dynamicEnhance, "Dynamic", colours::enhance, "How strongly the lift favours quiet detail over loud peaks" },
    };
    const K intelligence[] = {
        { params::id::character, "Character", colours::protect, "Protects moving peaks (formants) and the vowel-formant region" },
        { params::id::transientProtection, "Transients", colours::protect, "Suspends reduction on onsets" },
        { params::id::sibilanceProtection, "Sibilance", colours::protect, "Keeps air and harmonics off sibilant frames" },
        { params::id::amount, "Amount", colours::budget, "Global processing amount" },
    };
    const K sidechain[] = {
        { params::id::scAmount, "SC Amount", colours::sidechain, "Strength of the unmasking reduction" },
        { params::id::scHp, "SC High-Pass", colours::sidechain, "Sidechain high-pass filter" },
        { params::id::scLp, "SC Low-Pass", colours::sidechain, "Sidechain low-pass filter" },
        { params::id::link, "Stereo Link", colours::accent, "Shared analysis between channels (0 % = independent)" },
    };
    const K output[] = {
        { params::id::drive, "Detector Drive", colours::accent, "Drives the analysis only (useful for quiet sources)" },
    };
    auto addKnobs = [this] (int page, const K* ks, int n) {
        for (int i = 0; i < n; ++i)
            pages[(std::size_t) page].add (new Knob (state, ks[i].id, ks[i].name, ks[i].c, ks[i].tip));
    };
    addKnobs (0, resonance, (int) std::size (resonance));
    addKnobs (1, air, (int) std::size (air));
    addKnobs (2, intelligence, (int) std::size (intelligence));
    addKnobs (3, sidechain, (int) std::size (sidechain));
    addKnobs (4, output, (int) std::size (output));
    for (auto& page : pages)
        for (auto* c : page)
            content.addChildComponent (c);
    for (auto* c : std::initializer_list<juce::Component*> { &detection, &scMode, &stereoMode, &monitor, &gainMatch, &copyButton, &pasteButton })
        content.addChildComponent (c);

    const char* pageNames[] = { "RESONANCE", "AIR", "INTELLIGENCE", "SIDECHAIN & STEREO", "OUTPUT & MONITOR" };
    for (int i = 0; i < 5; ++i)
    {
        auto* b = pageButtons.add (new juce::TextButton (pageNames[i]));
        b->setClickingTogglesState (false);
        b->setTitle (juce::String (pageNames[i]) + " page");
        b->onClick = [this, i] { showPage (i); };
        content.addAndMakeVisible (b);
    }
    showPage (0);

    status.setFont (font (12.0f));
    status.setColour (juce::Label::textColourId, colours::textMuted);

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

void SpectrairEditor::showPage (int index)
{
    currentPage = index;
    for (int i = 0; i < 5; ++i)
    {
        pageButtons[i]->setToggleState (i == index, juce::dontSendNotification);
        for (auto* c : pages[(std::size_t) i])
            c->setVisible (i == index);
    }
    detection.setVisible (index == 0);
    scMode.setVisible (index == 3);
    stereoMode.setVisible (index == 3);
    monitor.setVisible (index == 4);
    gainMatch.setVisible (index == 4);
    copyButton.setVisible (index == 4);
    pasteButton.setVisible (index == 4);
    resized();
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

void SpectrairEditor::switchAB()
{
    auto current = state.copyState();
    if (! abSlot.isValid())
        abSlot = current.createCopy();
    auto other = abSlot;
    abSlot = current.createCopy();
    state.replaceState (other.createCopy());
    showingB = ! showingB;
    abButton.setButtonText (showingB ? "B" : "A");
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

    const auto& m = processor.getMeters();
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
    activity.setBounds (r.removeFromRight (230));
    r.removeFromRight (8);
    spectrum.setBounds (r);

    const int n = macro.size();
    const int w = macroRow.getWidth() / n;
    for (int i = 0; i < n; ++i)
        macro[i]->setBounds (macroRow.getX() + i * w, macroRow.getY(), w, macroRow.getHeight());

    auto tabs = pageArea.removeFromTop (26);
    const int tw = tabs.getWidth() / 5;
    for (int i = 0; i < 5; ++i)
        pageButtons[i]->setBounds (tabs.getX() + i * tw, tabs.getY(), tw - 4, tabs.getHeight());
    pageArea.removeFromTop (6);
    auto& page = pages[(std::size_t) currentPage];
    const int slots = 9;
    const int kw = pageArea.getWidth() / slots;
    int slot = 0;
    for (auto* c : page)
        c->setBounds (pageArea.getX() + (slot++) * kw, pageArea.getY(), kw, pageArea.getHeight());
    auto extra = juce::Rectangle<int> (pageArea.getX() + slot * kw, pageArea.getY() + 30, pageArea.getRight() - (pageArea.getX() + slot * kw), 26);
    auto place = [&extra] (juce::Component& c, int width) { c.setBounds (extra.removeFromLeft (width).reduced (4, 0)); extra.removeFromLeft (6); };
    if (currentPage == 0) place (detection, 150);
    if (currentPage == 3) { place (scMode, 150); place (stereoMode, 150); }
    if (currentPage == 4) { place (monitor, 180); place (gainMatch, 150); place (copyButton, 80); place (pasteButton, 80); }
}
} // namespace spectrair

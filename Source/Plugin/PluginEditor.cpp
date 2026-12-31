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
      learnedVoice (p.getValueTreeState(), params::id::learnedVoice, "Learned voice", "On voices, a detector trained on singers and speakers weighs each cut: less on what is natural to the voice, more on what was added"),
      surgicalBass (p.getValueTreeState(), params::id::surgicalBass, "Surgical bass", "Below 250 Hz, cuts by narrow filters that follow the long analysis (a few Hz wide): more precise, also deeper where a note is taken for a resonance"),
      deepRange (p.getValueTreeState(), params::id::deepRange, "Deep range", "Above 50 % Depth goes deeper: what passes the threshold loses its whole excess, not only the part above it (up to 50 % nothing changes)"),
      useSong (p.getValueTreeState(), params::id::useSong, "Use", "Use the learned song profile: fixed resonances are cut from the first note, the same in every bounce"),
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
    bindCombo (limiterMode, params::id::limiter, limiterAtt, "Limiter: ", "Output protection: soft clipper (no latency) or true-peak limiter (adds 1.8 ms)");
    bindCombo (algorithm, params::id::algorithm, algorithmAtt, "Algorithm: ",
               "v0.6: the current engine (its Restore is new). v0.5 and v0.4: exactly those engines, sample for sample; sessions keep the one they were made with");
    bindCombo (linkGroup, params::id::linkGroup, linkGroupAtt, "Group: ", "Instances that talk: instances of ZYGOTE SPECTRAIR in the same group make room for each other, without sidechain routing");
    bindCombo (linkRole, params::id::linkRole, linkRoleAtt, "Role: ", "Lead: the others make room for it. Support: makes room for the Leads. Background: makes room for Leads and Supports");
    bindCombo (surroundLink, params::id::surroundLink, surroundLinkAtt, "Surround: ", "More than two channels: one analysis for all of them, one per pair of mirrored speakers, or one per channel. The LFE is never processed");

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
        { params::id::midAir, "Mid Air", &colours::enhance, "Lift around Mid Air Focus (AIR & RESTORE; 7 kHz unless moved, 5 kHz for presence), dynamic and protected" },
        { params::id::highAir, "High Air", &colours::enhance, "Air shelf, full from about 11 kHz, dynamic and protected" },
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
        { { params::id::midAirHz, "Mid Air Focus", &colours::enhance, "Where Mid Air lifts: 7 kHz for air that leaves 2-5 kHz alone, 5 kHz for presence (Algorithm v0.4: always 5 kHz)" },
          { params::id::excitation, "Excitation", &colours::harmonics, "Drive of the harmonic generator" },
          { params::id::timbre, "Timbre", &colours::harmonics, "Generated harmonics: odd (0 %, edgier) to mostly even (100 %, rounder)" },
          { params::id::ceiling, "Ceiling", &colours::enhance, "Maximum spectral lift at any frequency" },
          { params::id::dynamicEnhance, "Dynamic", &colours::enhance, "How strongly the lift favours quiet detail over loud peaks" },
          { params::id::restore, "Restore", &colours::sidechain, "Fills the missing band above the cutoff of band-limited recordings (lossy files, telephones, voice messages, old recordings) with breath and harmonics; at 100 % as strong as a full recording usually has it" },
          { params::id::restoreHz, "Restore From", &colours::sidechain, "Cutoff to restore from when Auto is off" } },
        { { params::id::character, "Character", &colours::protect, "Protects moving peaks and, on voices, the tracked formants" },
          { params::id::transientProtection, "Transients", &colours::protect, "Suspends reduction on onsets" },
          { params::id::sibilanceProtection, "Sibilance", &colours::protect, "Keeps air and harmonics off sibilant frames" },
          { params::id::audible, "Audible Only", &colours::protect, "Leaves alone the resonances that the rest of the sound masks" },
          { params::id::tonalFocus, "Tonal Focus", &colours::protect, "Cuts only the sustained part of each frequency: attacks, consonants and breath pass untouched (a new note is cut after about 40 ms)" },
          { params::id::amount, "Amount", &colours::budget, "Global processing amount" } },
        { { params::id::scAmount, "SC Amount", &colours::sidechain, "Strength of the unmasking reduction" },
          { params::id::scHp, "SC High-Pass", &colours::sidechain, "Sidechain high-pass filter" },
          { params::id::scLp, "SC Low-Pass", &colours::sidechain, "Sidechain low-pass filter" },
          { params::id::link, "Stereo Link", &colours::accent, "Shared analysis between channels (0 % = independent)" },
          { params::id::msDepth, "M/S Depth", &colours::accent, "Mid/Side mode: where the reduction works (left: Mid only, right: Side only)" },
          { params::id::msAir, "M/S Air", &colours::accent, "Mid/Side mode: where air and harmonics go (left: Mid only, right: Side only)" } },
        { { params::id::drive, "Detector Drive", &colours::accent, "Drives the analysis only (useful for quiet sources)" },
          { params::id::limiterCeiling, "Limiter Ceiling", &colours::meterHigh, "Ceiling of the output protection (dBTP for the true-peak limiter)" } },
        { { params::id::matchAmount, "Match Amount", &colours::sidechain, "How much of the difference from the reference's tonal balance is corrected" },
          { params::id::matchRange, "Match Range", &colours::sidechain, "The largest change at any frequency (two thirds of it below 100 Hz)" } },
        { { params::id::makeRoom, "Make Room", &colours::sidechain, "How much room this instance makes where the instances above it in its group play (like Unmask)" } },
        {},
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
    learnButton.setTooltip ("Listen to 8 to 20 seconds of the programme, find what the microphone, the room or an EQ adds to it, try dozens of settings on it and propose three (nothing changes until you pick one)");
    learnButton.onClick = [this] {
        const auto phase = processor.learnPhase();
        if (phase == SpectrairProcessor::LearnPhase::Listening || phase == SpectrairProcessor::LearnPhase::Trying)
            processor.cancelLearn();
        else
            processor.startLearn();
        updateLearn();
    };
    const char* pickNames[] = { "LIGHT", "NATURAL", "FIRM" };
    const char* pickTips[] = { "Corrects only what is likely or sure, and hardly touches anything else (one undo step)",
                               "Also what is possible: a balance of removal and care (one undo step)", "Also what is doubtful: removes the most, with more change elsewhere (one undo step)" };
    for (int i = 0; i < 3; ++i)
    {
        learnPick[(std::size_t) i].setButtonText (pickNames[i]);
        learnPick[(std::size_t) i].setTooltip (pickTips[i]);
        learnPick[(std::size_t) i].onClick = [this, i] { processor.applyLearnProposal (i); };
    }

    // Song profile and reference.
    songLearn.setTooltip ("Listen to the whole song while it plays (press again to stop): its fixed resonances are then cut from the first note, the same in every bounce");
    songLearn.onClick = [this] { if (processor.isLearningSong()) processor.stopSongLearning(); else processor.startSongLearning(); updateSong(); };
    songFile.setTooltip ("Learn the song from an audio file instead (WAV, AIFF, FLAC, OGG, MP3); you can also drop it on the left half of the window");
    songFile.onClick = [this] { chooseFile ("Learn the song from a file", [this] (const juce::File& f) { processor.learnSongFromFile (f); }); };
    songClear.setTooltip ("Forget the song profile");
    songClear.onClick = [this] { processor.clearSong(); updateSong(); };
    refLoad.setTooltip ("A recording whose tonal balance you like: the output moves towards it (Match Amount, Range). You can also drop it on the right half of the window");
    refLoad.onClick = [this] { chooseFile ("Choose a reference recording", [this] (const juce::File& f) { processor.loadReference (f); }); };
    refClear.setTooltip ("Remove the reference: the tonal balance is left as it is");
    refClear.onClick = [this] { processor.clearReference(); updateSong(); };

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

    learnedVoiceText.setText ("A detector trained on singers and speakers weighs each cut on voices. LEARN has a page of its own.", juce::dontSendNotification);
    for (auto* l : { &learnedVoiceText, &cutoffText, &bandText, &morphLabel, &songText, &refText, &linkText })
    {
        l->setFont (font (12.0f));
        l->setColour (juce::Label::textColourId, colours::textSecondary);
        l->setJustificationType (juce::Justification::topLeft);
        l->setMinimumHorizontalScale (1.0f);
    }
    cutoffText.setJustificationType (juce::Justification::centredLeft);
    morphLabel.setJustificationType (juce::Justification::centredLeft);
    const std::pair<juce::Component*, int> extras[] = {
        { &detection, 0 }, { &surgicalBass, 0 }, { &deepRange, 0 }, { &bandListen, 1 }, { &bandText, 1 }, { &restoreAuto, 2 }, { &cutoffText, 2 }, { &learnView, kLearnPage }, { &learnButton, kLearnPage },
        { &learnPick[0], kLearnPage }, { &learnPick[1], kLearnPage }, { &learnPick[2], kLearnPage }, { &learnedVoice, 3 }, { &learnedVoiceText, 3 }, { &scMode, 4 }, { &stereoMode, 4 }, { &adaptiveLink, 4 }, { &monitor, 5 },
        { &limiterMode, 5 }, { &algorithm, 5 }, { &gainMatch, 5 }, { &copyButton, 5 }, { &pasteButton, 5 }, { &morphSlider, 5 }, { &morphLabel, 5 }, { &safeColours, 5 },
        { &loudnessReset, 5 }, { &songLearn, 6 }, { &songFile, 6 }, { &songClear, 6 }, { &useSong, 6 }, { &songText, 6 }, { &refLoad, 6 },
        { &refClear, 6 }, { &refText, 6 }, { &linkGroup, 7 }, { &linkRole, 7 }, { &surroundLink, 7 }, { &linkText, 7 }
    };
    for (const auto& e : extras)
    {
        content.addChildComponent (e.first);
        pageExtras.push_back (e);
    }

    const char* pageNames[] = { "RESONANCE", "BANDS", "AIR & RESTORE", "INTELLIGENCE", "SIDECHAIN & STEREO", "OUTPUT & MONITOR", "SONG & REFERENCE",
                                "LINK & SURROUND", "LEARN" };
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
    updateSong();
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
    updateLearn(); // what LEARN found is drawn in the display while its page is open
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
    using Phase = SpectrairProcessor::LearnPhase;
    const auto phase = processor.learnPhase();
    learnPhaseShown = (int) phase;
    const auto& picks = processor.learnProposals();
    const auto& heard = processor.learnHeard();
    const int percent = juce::roundToInt (100.0 * processor.learnProgress());
    for (int i = 0; i < 3; ++i)
        learnPick[(std::size_t) i].setEnabled (phase == Phase::Ready && picks[(std::size_t) i].valid);
    learnButton.setButtonText (phase == Phase::Listening ? juce::String ("LISTENING") : phase == Phase::Trying ? "TRYING  " + juce::String (percent) + " %" : juce::String ("LEARN"));

    LearnView::Content c;
    std::vector<SpectrumDisplay::Place> places;
    auto pct = [] (double v) { return juce::String (juce::roundToInt (100.0 * v)) + " %"; };
    if (phase != Phase::Idle)
    {
        c.voiced = heard.voicedSounds;
        c.noisy = heard.noisySounds;
        c.wanted = SoundEvidence::kSoundsWanted + 5;
        c.seconds = heard.seconds;
        for (const auto& f : heard.findings)
        {
            if (f.heightDb < 2.5)
                continue;
            juce::String hint;
            if (f.probability < SoundEvidence::kLikely)
                hint = f.fewVoiced ? "other notes or words would tell" : f.fewNoisy ? "a breath or an s would tell" : "";
            c.rows.push_back ({ f.hz, f.heightDb, f.probability, hint });
            places.push_back ({ f.hz, f.widthOct, f.heightDb, f.probability });
        }
    }
    switch (phase)
    {
        case Phase::Idle:
            c.message = "LEARN sets the knobs for you. It listens until it has heard enough different sounds (8 to 20 seconds, pauses do not count), finds what the "
                        "microphone, the room or an EQ adds to them and says how sure it is, then tries dozens of settings on what it heard and proposes three. "
                        "Nothing changes until you pick one.";
            break;
        case Phase::Listening:
            c.listening = true;
            c.message = "Play a typical part. Different notes and words count, not seconds: a held note says once what it says. A breath and a few consonants help to tell the "
                        "microphone from the voice. Press again to cancel.";
            break;
        case Phase::Trying:
            c.message = "Trying settings on what it heard, in the background (press to cancel).";
            break;
        case Phase::Ready:
        {
            const auto& o = processor.learnOthers();
            if (c.rows.empty())
                c.message << (heard.enough() ? "Nothing sticks out that is not the source's own: no correction needed. The settings on the right only even out single notes."
                                             : "Nothing sticks out, but it heard only a few different sounds: with other notes or words it can tell more.") << "\n";
            else
                c.message << "Pick a strength: one click, one undo step. ";
            juce::StringArray more;
            if (o.deEss > 0.0) more.add ("De-Ess " + pct (o.deEss) + " (s sounds or cymbals " + juce::String (o.sibilantOverDb, 1) + " dB above the s of a usual voice)");
            else if (o.deEss == 0.0 && processor.getValueTreeState().getRawParameterValue (params::id::deEss)->load() > 0.005f)
                more.add ("De-Ess 0 % (its s sounds are no louder than usual)");
            if (o.midAir > 0.0 || o.highAir > 0.0) more.add ("Mid / High Air " + pct (juce::jmax (0.0, o.midAir)) + " / " + pct (juce::jmax (0.0, o.highAir)) + " (dark)");
            if (o.restore > 0.0) more.add ("Restore " + pct (o.restore) + " (the recording ends at " + LearnView::frequency (o.cutoffHz) + ")");
            if (! more.isEmpty()) c.message << "With each: " << more.joinIntoString (", ") << ".";
            else if (o.hiss) c.message << "Dark, but its highs are mostly background noise: no air proposed.";
            const auto& now = processor.learnCurrent();
            const char* tips[] = { "Corrects only what is likely or sure, and hardly touches anything else", "Also what is possible: a balance of removal and care", "Also what is doubtful: removes the most, with more change elsewhere" };
            for (int i = 0; i < 3; ++i)
            {
                const auto& q = picks[(std::size_t) i];
                auto& lines = c.strengths[(std::size_t) i];
                if (! q.valid)
                {
                    learnPick[(std::size_t) i].setTooltip (juce::String (tips[i]) + ": nothing to gain over the gentler ones here");
                    lines.add ("nothing to gain here");
                    continue;
                }
                if (c.rows.empty()) lines.add ("cuts " + pct (q.caught) + " of a test peak");
                else lines.add ("takes " + pct (q.removed) + " of it away");
                lines.add (juce::String (q.collateral, 2) + " dB on the rest");
                juce::String bands;
                if (q.corrections > 0) bands << q.corrections << (q.corrections == 1 ? " band on it" : " bands on it");
                if (q.shields > 0) bands << (bands.isEmpty() ? "" : ", ") << q.shields << (q.shields == 1 ? " shield" : " shields");
                lines.add (bands.isEmpty() ? juce::String ("no bands") : bands);
                learnPick[(std::size_t) i].setTooltip (juce::String (tips[i]) + ". Depth " + pct (q.values.depth) + ", Sensitivity " + pct (q.values.sensitivity)
                                                       + ", Selectivity " + pct (q.values.selectivity) + ", Detail " + pct (q.values.detail) + ", Release "
                                                       + juce::String (juce::roundToInt (q.values.releaseMs)) + " ms, Character " + pct (q.values.character)
                                                       + ". A band makes the cut deeper right on what sticks out; a shield takes it back where the source itself would be cut. "
                                                         "Your present settings: " + (c.rows.empty() ? pct (now.caught) + " of a test peak" : pct (now.removed) + " of it") + ", "
                                                       + juce::String (now.collateral, 2) + " dB on the rest (one undo step)");
            }
            break;
        }
    }
    learnView.setContent (std::move (c));
    spectrum.setPlaces (currentPage == kLearnPage ? std::move (places) : std::vector<SpectrumDisplay::Place> {});
}

void SpectrairEditor::updateSong()
{
    const auto& song = processor.songProfile();
    const bool learningSong = processor.isLearningSong();
    songLearn.setButtonText (learningSong ? "STOP LEARNING" : "LEARN SONG");
    songLearn.setToggleState (learningSong, juce::dontSendNotification);
    songFile.setEnabled (! processor.isJobRunning() && ! learningSong);
    refLoad.setEnabled (! processor.isJobRunning());
    songClear.setEnabled (! song.empty() || learningSong);
    juce::String t;
    auto minutes = [] (double seconds) { return juce::String ((int) seconds / 60) + ":" + juce::String ((int) seconds % 60).paddedLeft ('0', 2); };
    if (learningSong)
        t << "Listening to the song: " << minutes (song.seconds) << " of programme so far. Play it to the end, then press STOP LEARNING.";
    else if (song.empty())
        t << "No song profile. LEARN SONG and play the song once (or learn it from its file): its fixed resonances are then cut from the "
             "first note, the same in every bounce.";
    else
    {
        // The strongest fixed resonance it knows (narrow bumps of the linked analysis).
        const auto& e = song.parts[SongProfile::Linked];
        int best = 0;
        for (int i = 0; i < SongProfile::kPoints; ++i)
            if (std::max (e.narrow[(std::size_t) i], e.wide[(std::size_t) i]) > std::max (e.narrow[(std::size_t) best], e.wide[(std::size_t) best]))
                best = i;
        const double strongest = std::max (e.narrow[(std::size_t) best], e.wide[(std::size_t) best]);
        t << "Song profile: " << minutes (song.seconds) << " of programme" << (song.voice >= 0.5 ? ", a voice" : juce::String());
        const double hz = SongProfile::hzOf (best);
        if (strongest >= 3.0)
            t << ". Strongest fixed resonance near " << (hz >= 1000.0 ? juce::String (hz / 1000.0, 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz")
              << ", " << juce::String (strongest, 1) << " dB.";
        else
            t << ". No strong fixed resonance.";
    }
    const auto job = processor.jobStatus();
    if (job.isNotEmpty())
        t << "\n" << job;
    songText.setText (t, juce::dontSendNotification);

    juce::String r;
    const auto& curve = processor.matchCurve();
    if (processor.referenceName().isEmpty())
        r << "No reference. Load a recording whose tonal balance you like: the output moves towards it.";
    else
    {
        r << "Reference: " << processor.referenceName() << ".";
        if (song.spectrum.empty())
            r << " Learn the song first: the match compares the two averages.";
        else if (curve.valid)
        {
            float most = 0.0f;
            for (float v : curve.wantedDb)
                most = std::abs (v) > std::abs (most) ? v : most;
            r << " Largest change " << juce::String (most, 1) << " dB.";
            if (curve.unsuitable > 0)
                r << " Some bands differ by more than 12 dB and are left alone: the reference may not suit this song.";
        }
    }
    refClear.setEnabled (processor.referenceName().isNotEmpty());
    refText.setText (r, juce::dontSendNotification);
}

void SpectrairEditor::updateLink()
{
    const int group = juce::roundToInt (state.getRawParameterValue (params::id::linkGroup)->load());
    const int role = juce::roundToInt (state.getRawParameterValue (params::id::linkRole)->load());
    const char* roles[] = { "Lead", "Support", "Background" };
    juce::String t;
    std::vector<float> overlay;
    if (group <= 0)
        t << "Instances that talk: choose a group (A to H) on every instance that should make room for another, and a role: the Leads "
             "are made room for, the Backgrounds make room. No sidechain routing.";
    else
    {
        LinkBoard::Member members[LinkBoard::kSlots];
        const int n = LinkBoard::shared().members (group, members, LinkBoard::kSlots);
        t << "Group " << juce::String::charToString ((juce::juce_wchar) ('A' + group - 1)) << ": " << n << (n == 1 ? " instance" : " instances");
        for (int i = 0; i < n; ++i)
        {
            const auto& m = members[i];
            juce::String name = juce::String::fromUTF8 (m.name);
            if (m.slot == processor.linkSlot())
                name = name.isEmpty() ? juce::String ("this one") : name + " (this one)";
            else if (name.isEmpty())
                name = "an instance";
            t << (i == 0 ? " - " : ", ") << name << ": " << roles[juce::jlimit (0, 2, m.role)] << (m.fresh ? "" : " (silent)");
        }
        const int heard = processor.getMeters().linkHeard.load();
        t << ".\n" << (role == 0 ? juce::String ("As a Lead it makes room for nobody.")
                                  : heard > 0 ? "It makes room where " + juce::String (heard) + (heard == 1 ? " instance above it plays" : " instances above it play") + " (dashed line)."
                                              : juce::String ("Nothing above it in this group is playing."));
        // The combined spectrum of what it makes room for, as a shape in the display.
        float level[LinkBoard::kPoints], floor[LinkBoard::kPoints];
        const double rate = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 48000.0;
        if (role > 0 && LinkBoard::shared().combine (processor.linkSlot(), group, role, -1, rate, level, floor) > 0)
        {
            float top = -300.0f;
            for (float v : level)
                top = juce::jmax (top, v);
            for (int i = 0; i < DisplayFrame::kPoints; ++i)
            {
                const double pos = juce::jlimit (0.0, LinkBoard::kPoints - 1.001, std::log2 (DisplayFrame::frequencyOf (i) / LinkBoard::kLowestHz) / LinkBoard::kStepOct);
                const int j = (int) pos;
                const float a = (float) (pos - j);
                overlay.push_back (level[j] + a * (level[j + 1] - level[j]) - top);
            }
        }
    }
    const int channels = processor.getMeters().numChannels.load();
    if (channels > 2)
    {
        const char* linkModes[] = { "one analysis for all of them", "one analysis per pair of mirrored speakers", "one analysis per channel" };
        const int link = juce::roundToInt (state.getRawParameterValue (params::id::surroundLink)->load());
        t << "\n\nSurround: " << channels << " channels, " << linkModes[juce::jlimit (0, 2, link)] << "; the LFE passes untouched.";
    }
    else
        t << "\n\nSurround Link applies to layouts with more than two channels (5.1 up to 9.1.6).";
    linkText.setText (t, juce::dontSendNotification);
    spectrum.setLinkSpectrum (std::move (overlay));
}

void SpectrairEditor::chooseFile (const juce::String& title, std::function<void (const juce::File&)> then)
{
    chooser = std::make_unique<juce::FileChooser> (title, juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, then] (const juce::FileChooser& c) {
        if (c.getResult().existsAsFile())
        {
            then (c.getResult());
            showPage (6);
            updateSong();
        }
    });
}

bool SpectrairEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3"))
            return true;
    return false;
}

void SpectrairEditor::filesDropped (const juce::StringArray& files, int x, int)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3"))
        {
            if (x < getWidth() / 2)
                processor.learnSongFromFile (juce::File (f));
            else
                processor.loadReference (juce::File (f));
            showPage (6);
            updateSong();
            return;
        }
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

    const auto phase = processor.learnPhase();
    if ((int) phase != learnPhaseShown || phase == SpectrairProcessor::LearnPhase::Listening || phase == SpectrairProcessor::LearnPhase::Trying)
        updateLearn();
    if (currentPage == 6 && ++songFrames >= 10) // three times a second
    {
        songFrames = 0;
        updateSong();
    }
    if (++linkFrames >= 6) // five times a second: the other instances of the group, in the text and in the display
    {
        linkFrames = 0;
        updateLink();
    }
    // The match curve in the display, when it changes.
    const auto& curve = processor.matchCurve();
    if (curve.bellDb != matchShown || curve.offsetDb != matchOffsetShown)
    {
        matchShown = curve.bellDb;
        matchOffsetShown = curve.offsetDb;
        std::vector<float> db;
        if (curve.valid)
        {
            const double rate = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 48000.0;
            for (int i = 0; i < DisplayFrame::kPoints; ++i)
                db.push_back ((float) curve.responseDb (DisplayFrame::frequencyOf (i), rate));
        }
        spectrum.setMatchCurve (std::move (db));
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
    if (currentPage == 6)
    {
        auto left = pageArea.removeFromLeft (pageArea.getWidth() / 2 - 8);
        auto buttons = left.removeFromLeft (150);
        buttons.removeFromTop (4);
        for (auto* c : std::initializer_list<juce::Component*> { &songLearn, &songFile })
        {
            c->setBounds (buttons.removeFromTop (26));
            buttons.removeFromTop (6);
        }
        auto line = buttons.removeFromTop (26);
        useSong.setBounds (line.removeFromLeft (70));
        songClear.setBounds (line.withTrimmedLeft (6));
        left.removeFromLeft (12);
        songText.setBounds (left.reduced (0, 4));
        pageArea.removeFromLeft (16);
        auto right = pageArea;
        auto refButtons = right.removeFromLeft (150);
        refButtons.removeFromTop (4);
        refLoad.setBounds (refButtons.removeFromTop (26));
        refButtons.removeFromTop (6);
        refClear.setBounds (refButtons.removeFromTop (26));
        for (auto* c : pages[6])
            c->setBounds (right.removeFromLeft (kw));
        right.removeFromLeft (8);
        refText.setBounds (right.reduced (0, 4));
        return;
    }
    for (auto* c : pages[(std::size_t) currentPage])
        c->setBounds (pageArea.removeFromLeft (kw));
    pageArea.removeFromLeft (10);
    if (currentPage == 7)
    {
        rows (pageArea.removeFromLeft (200), { &linkGroup, &linkRole, &surroundLink });
        pageArea.removeFromLeft (16);
        linkText.setBounds (pageArea.reduced (0, 6));
    }
    if (currentPage == 0)
        rows (pageArea, { &detection, &surgicalBass, &deepRange });
    if (currentPage == 2)
    {
        restoreAuto.setBounds (pageArea.getX(), pageArea.getY() + 12, 90, 28);
        cutoffText.setBounds (pageArea.getX(), pageArea.getY() + 48, pageArea.getWidth(), 24);
    }
    if (currentPage == 3)
    {
        pageArea.removeFromTop (10);
        learnedVoice.setBounds (pageArea.removeFromTop (28).withWidth (150));
        learnedVoiceText.setBounds (pageArea.reduced (0, 4));
    }
    if (currentPage == kLearnPage)
    {
        auto column = pageArea.removeFromLeft (150);
        column.removeFromTop (2);
        learnButton.setBounds (column.removeFromTop (34));
        pageArea.removeFromLeft (18);
        learnView.setBounds (pageArea.withTrimmedTop (2));
        for (int i = 0; i < 3; ++i)
            learnPick[(std::size_t) i].setBounds (learnView.buttonArea (i).translated (learnView.getX(), learnView.getY()));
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
        rows (pageArea.removeFromLeft (170), { &safeColours, &loudnessReset, &algorithm });
    }
}
} // namespace spectrair

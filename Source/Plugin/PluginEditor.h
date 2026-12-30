#pragma once

#include "Plugin/PluginProcessor.h"
#include "Presets/SettingsSlots.h"
#include "UI/Controls.h"
#include "UI/LearnView.h"
#include "UI/PresetBar.h"
#include "UI/PresetBrowser.h"
#include "UI/SpectrumDisplay.h"
#include "UI/ZygoteLookAndFeel.h"

#include <utility>
#include <vector>

namespace spectrair
{
/** Activity panel: reduction, lift, harmonics, budget usage, onset, sibilance and voice activity, peak and
    loudness meters (LUFS: momentary, short-term, integrated), output protection. */
class ActivityPanel final : public juce::Component
{
public:
    explicit ActivityPanel (MeterState& m) : meters (m) { setTitle ("Engine activity"); }
    void update();
    void paint (juce::Graphics&) override;

private:
    MeterState& meters;
    float reduction = 0.0f, maxReduction = 0.0f, lift = 0.0f, harmonics = -120.0f, cost = 0.0f, limit = 1.0f, lambdaR = 1.0f, lambdaE = 1.0f;
    float transient = 0.0f, sibilance = 0.0f, voice = 0.0f, limiterDb = 0.0f, inPeak[2] {}, outPeak[2] {};
    float lufs[2][3] { { -120.0f, -120.0f, -120.0f }, { -120.0f, -120.0f, -120.0f } };
};

/** Fixed-size layout surface (scaled as a whole when the editor is resized): background and logo. */
class Backdrop final : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
};

class SpectrairEditor final : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit SpectrairEditor (SpectrairProcessor&);
    ~SpectrairEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Pulls meters and the spectrum from the processor (called by the GUI timer; public for tools). */
    void refreshFromProcessor();
    /** 0 Resonance, 1 Bands, 2 Air, 3 Intelligence, 4 Sidechain & Stereo, 5 Output & Monitor, 6 Song & Reference,
        7 Link & Surround, 8 Learn. */
    void showPage (int index);
    void selectBand (int band);
    void openPresetBrowser() { browser.open(); }
    void showHistory (bool show) { spectrum.setHistory (show); }

    static constexpr int kPages = 9, kLearnPage = 8;

    /** Audio files dropped on the window: on its left half they teach the song, on its right half they become the
        reference. */
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;
    static constexpr int kWidth = 1180, kHeight = 800;

private:
    void timerCallback() override { refreshFromProcessor(); }
    void applyModeDefaults (int modeIndex);
    void updateSlots();
    void updateLearn();
    void updateSong();
    void updateLink();
    void chooseFile (const juce::String& title, std::function<void (const juce::File&)> then);
    void setColourBlindSafe (bool safe);
    void copySettings();
    void pasteSettings();

    SpectrairProcessor& processor;
    juce::AudioProcessorValueTreeState& state;
    ui::ZygoteLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltips { this, 600 };
    Backdrop content;

    ui::PresetBar presetBar;
    ui::ModeSelector modes;
    ui::SpectrumDisplay spectrum;
    ActivityPanel activity;
    juce::TextButton abButton { "A" }, undoButton { "UNDO" }, redoButton { "REDO" }, copyButton { "COPY" }, pasteButton { "PASTE" };
    juce::ComboBox quality, detection, scMode, stereoMode, monitor, limiterMode, linkGroup, linkRole, surroundLink, algorithm;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> qualityAtt, detectionAtt, scModeAtt, stereoModeAtt, monitorAtt, limiterAtt,
        linkGroupAtt, linkRoleAtt, surroundLinkAtt, algorithmAtt;
    ui::Toggle bypass, gainMatch, restoreAuto, adaptiveLink, learnedVoice, surgicalBass, deepRange;
    juce::OwnedArray<ui::Knob> macro;
    std::array<juce::OwnedArray<ui::Knob>, (std::size_t) kPages> pages;
    juce::OwnedArray<juce::TextButton> pageButtons;
    int currentPage = 0;
    juce::Label status;

    // Bands page: six sets of knobs, the set of the selected band is shown.
    std::array<juce::OwnedArray<ui::Knob>, (std::size_t) kNumBands> bandKnobs;
    juce::OwnedArray<juce::TextButton> bandButtons;
    juce::OwnedArray<ui::Toggle> bandOn;
    juce::TextButton bandListen { "LISTEN" }, historyButton { "HISTORY" };

    juce::ToggleButton safeColours { "Colour-blind safe" };
    juce::TextButton learnButton { "LEARN" }, loudnessReset { "RESET LUFS" };
    std::array<juce::TextButton, 3> learnPick;
    juce::Label cutoffText, bandText, morphLabel;
    ui::LearnView learnView;
    juce::Label learnedVoiceText;
    juce::Slider morphSlider;
    int learnPhaseShown = -1, songFrames = 0;
    // Song & reference page.
    juce::TextButton songLearn { "LEARN SONG" }, songFile { "FROM FILE..." }, songClear { "CLEAR" };
    juce::TextButton refLoad { "LOAD REFERENCE..." }, refClear { "CLEAR" };
    ui::Toggle useSong;
    juce::Label songText, refText, linkText;
    std::unique_ptr<juce::FileChooser> chooser;
    std::array<float, ToneMatchCurve::kBells> matchShown {};
    double matchOffsetShown = 0.0;
    int linkFrames = 0;
    presets::SettingsSlots& slots; // the processor's: A/B survives closing the window
    ui::PresetBrowser browser;

    std::vector<std::pair<juce::Component*, int>> pageExtras; // components other than knobs, with their page
    int gestureFrames = 0;
};
} // namespace spectrair

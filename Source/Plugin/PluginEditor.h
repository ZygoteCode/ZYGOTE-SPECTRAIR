#pragma once

#include "Plugin/PluginProcessor.h"
#include "Presets/SettingsSlots.h"
#include "UI/Controls.h"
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

class SpectrairEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SpectrairEditor (SpectrairProcessor&);
    ~SpectrairEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Pulls meters and the spectrum from the processor (called by the GUI timer; public for tools). */
    void refreshFromProcessor();
    /** 0 Resonance, 1 Bands, 2 Air, 3 Intelligence, 4 Sidechain & Stereo, 5 Output & Monitor. */
    void showPage (int index);
    void selectBand (int band);
    void openPresetBrowser() { browser.open(); }
    void showHistory (bool show) { spectrum.setHistory (show); }

    static constexpr int kPages = 6;
    static constexpr int kWidth = 1180, kHeight = 800;

private:
    void timerCallback() override { refreshFromProcessor(); }
    void applyModeDefaults (int modeIndex);
    void updateSlots();
    void updateLearn();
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
    juce::ComboBox quality, detection, scMode, stereoMode, monitor, limiterMode;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> qualityAtt, detectionAtt, scModeAtt, stereoModeAtt, monitorAtt, limiterAtt;
    ui::Toggle bypass, gainMatch, restoreAuto, adaptiveLink;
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
    juce::TextButton learnButton { "LEARN" }, learnApply { "APPLY" }, loudnessReset { "RESET LUFS" };
    juce::Label learnText, cutoffText, bandText, morphLabel;
    juce::Slider morphSlider;
    LearnSuggestion suggestion;
    bool learning = false;
    presets::SettingsSlots slots;
    ui::PresetBrowser browser;

    std::vector<std::pair<juce::Component*, int>> pageExtras; // components other than knobs, with their page
    int gestureFrames = 0;
};
} // namespace spectrair

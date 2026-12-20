#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/Controls.h"
#include "UI/PresetBar.h"
#include "UI/SpectrumDisplay.h"
#include "UI/ZygoteLookAndFeel.h"

namespace spectrair
{
/** Activity panel: reduction, lift, harmonics, budget usage, onset and sibilance activity, peaks. */
class ActivityPanel final : public juce::Component
{
public:
    explicit ActivityPanel (MeterState& m) : meters (m) { setTitle ("Engine activity"); }
    void update();
    void paint (juce::Graphics&) override;

private:
    MeterState& meters;
    float reduction = 0.0f, maxReduction = 0.0f, lift = 0.0f, harmonics = -120.0f, cost = 0.0f, limit = 1.0f, lambdaR = 1.0f, lambdaE = 1.0f;
    float transient = 0.0f, sibilance = 0.0f, inPeak[2] {}, outPeak[2] {};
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
    /** 0 Resonance, 1 Air, 2 Intelligence, 3 Sidechain & Stereo, 4 Output & Monitor. */
    void showPage (int index);

    static constexpr int kWidth = 1180, kHeight = 800;

private:
    void timerCallback() override { refreshFromProcessor(); }
    void applyModeDefaults (int modeIndex);
    void switchAB();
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
    juce::ComboBox quality, detection, scMode, stereoMode, monitor;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> qualityAtt, detectionAtt, scModeAtt, stereoModeAtt, monitorAtt;
    ui::Toggle bypass, gainMatch;
    juce::OwnedArray<ui::Knob> macro;
    std::array<juce::OwnedArray<juce::Component>, 5> pages;
    juce::OwnedArray<juce::TextButton> pageButtons;
    int currentPage = 0;
    juce::Label status;
    juce::ValueTree abSlot;
    bool showingB = false;
    int gestureFrames = 0;
};
} // namespace spectrair

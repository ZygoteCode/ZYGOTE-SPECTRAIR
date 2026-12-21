#pragma once

#include "UI/Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <functional>

namespace spectrair::ui
{
/** Rotary control bound to a parameter: name label, value read-out, tooltip, keyboard focus,
    double-click to reset to the parameter's default. */
class Knob final : public juce::Component
{
public:
    /** accent must be one of the palette colours (ui::colours): the knob follows a palette change. */
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& parameterId, const juce::String& name,
          const juce::Colour& accent, const juce::String& tooltip);

    void resized() override;
    void refreshColours();

    juce::Slider slider;

private:
    const juce::Colour& accentSource;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Toggle bound to a boolean parameter. */
class Toggle final : public juce::Component
{
public:
    Toggle (juce::AudioProcessorValueTreeState& state, const juce::String& parameterId, const juce::String& text,
            const juce::String& tooltip);
    void resized() override { button.setBounds (getLocalBounds()); }

    juce::ToggleButton button;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

/** Segmented selector for the operating mode. Click: switch mode and load its recommended
    settings. Ctrl/Cmd-click: switch the DSP strategy only. */
class ModeSelector final : public juce::Component
{
public:
    ModeSelector (juce::AudioProcessorValueTreeState& state, const char* parameterId,
                  std::function<void (int)> onLoadRecommended);
    void resized() override;

private:
    void select (int index, bool loadRecommended);
    void refresh (int index);

    juce::AudioProcessorValueTreeState& state;
    juce::RangedAudioParameter* parameter = nullptr;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    juce::OwnedArray<juce::TextButton> buttons;
    std::function<void (int)> loadRecommended;
};

} // namespace spectrair::ui

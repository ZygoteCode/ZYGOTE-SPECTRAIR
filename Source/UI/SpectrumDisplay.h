#pragma once

#include "Plugin/DisplayData.h"
#include "UI/Theme.h"

namespace spectrair::ui
{
/** Main spectral display: input spectrum (filled), output spectrum (line), and below a strip with the
    applied reduction (down, coral) and spectral lift (up, cyan); regions outside the processing range
    are shaded. Hover shows frequency, input/output level and the change at that frequency. */
class SpectrumDisplay final : public juce::Component
{
public:
    SpectrumDisplay();
    void setFrame (const DisplayFrame& f);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    float xOf (float hz) const noexcept;
    float hzOf (float x) const noexcept;
    float yLevel (float db) const noexcept;
    float yChange (float db) const noexcept;

    DisplayFrame frame;
    std::array<float, DisplayFrame::kPoints> smoothIn {}, smoothOut {};
    juce::Rectangle<float> plot, strip;
    float hoverX = -1.0f;
};
} // namespace spectrair::ui

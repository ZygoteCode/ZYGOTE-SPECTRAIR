#pragma once

#include "Parameters/ParameterLayout.h"
#include "Plugin/DisplayData.h"
#include "UI/Theme.h"

#include <functional>
#include <vector>

namespace spectrair::ui
{
/** Main spectral display and editor.

    Shows the input spectrum (filled), the output spectrum (line), the resonances being cut (frequency, note
    and cut) and below a strip with the applied reduction (down) and spectral lift (up); or, as history, the
    reduction and lift of the last seconds as a waterfall.

    Mouse: drag the limit lines; drag a band node (frequency, sensitivity), wheel over it for its width,
    double-click to add a band or to switch one off, right-click for its menu; Ctrl + wheel zooms around the
    cursor, Shift + wheel moves the view, double-click on the frequency axis resets it.
    Keyboard (when focused): 1-6 choose a band, Space switches it on or off, arrows move it, + and - change
    its width, L listens to it, H shows the history, 0 resets the zoom. */
class SpectrumDisplay final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit SpectrumDisplay (juce::AudioProcessorValueTreeState& state);

    void setFrame (const DisplayFrame& f);
    void selectBand (int band);
    [[nodiscard]] int selectedBand() const noexcept { return selected; }
    void setHistory (bool show);
    /** Also shows the node of the selected band while it is switched off (the bands page is open). */
    void setBandEditing (bool editing) { bandEditing = editing; repaint(); }
    [[nodiscard]] bool isHistory() const noexcept { return history; }
    /** The correction of the match with a reference, dB at the display's points (empty: none). */
    void setMatchCurve (std::vector<float> db) { match = std::move (db); repaint(); }
    /** Instances that talk: the shape of what this instance makes room for, dB below its highest point at the display's
        points (empty: none). */
    void setLinkSpectrum (std::vector<float> db) { if (db != linked) { linked = std::move (db); repaint(); } }
    /** Places that LEARN found (empty: none): a soft column as wide as the bump, stronger the surer it is, with its height. */
    struct Place
    {
        double hz = 0.0, widthOct = 0.5, heightDb = 0.0, belief = 0.0;
        bool operator== (const Place&) const = default;
    };
    void setPlaces (std::vector<Place> p) { if (p != places) { places = std::move (p); repaint(); } }
    /** Called when the user selects a band here (0-based). */
    std::function<void (int)> onBandSelected;

    /** "F#7 +12": nearest equal-tempered note (A4 = 440 Hz) and the deviation in cents. */
    static juce::String noteName (float hz);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }

private:
    enum class Drag { None, Low, High, Band };
    float xOf (float hz) const noexcept;
    float hzOf (float x) const noexcept;
    float yLevel (float db) const noexcept;
    float yChange (float db) const noexcept;
    float ySens (float db) const noexcept;
    float sensOf (float y) const noexcept;
    float value (const juce::String& id) const;
    void set (const juce::String& id, float v, bool gesture = false);
    float band (int b, params::BandParameter p) const { return value (params::bandId (b, p)); }
    int bandAt (juce::Point<float> p) const;
    bool nodeShown (int b) const { return band (b, params::BandParameter::On) > 0.5f || (b == selected && (bandEditing || hasKeyboardFocus (false))); }
    void showBandMenu (int b);
    void zoomAround (float x, float factor);
    void paintAxes (juce::Graphics&);
    void paintSpectra (juce::Graphics&);
    void paintHistory (juce::Graphics&);
    void paintBands (juce::Graphics&);
    void paintMarkers (juce::Graphics&);
    void paintPlaces (juce::Graphics&);
    void pushHistory();

    juce::AudioProcessorValueTreeState& state;
    DisplayFrame frame;
    std::array<float, DisplayFrame::kPoints> smoothIn {}, smoothOut {};
    juce::Rectangle<float> plot, strip;
    juce::Image waterfall;
    float hoverX = -1.0f, viewLow = 20.0f, viewHigh = 20000.0f;
    int selected = 0, hoverBand = -1;
    Drag drag = Drag::None;
    bool history = false, bandEditing = false;
    std::vector<float> match, linked;
    std::vector<Place> places;
};
} // namespace spectrair::ui

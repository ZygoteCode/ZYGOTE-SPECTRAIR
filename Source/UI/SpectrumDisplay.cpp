#include "UI/SpectrumDisplay.h"

#include <cmath>

namespace spectrair::ui
{
namespace
{
constexpr float kMinDb = -96.0f, kMaxDb = -6.0f, kChangeRange = 12.0f;
constexpr float kLowHz = 20.0f, kHighHz = 20000.0f;
} // namespace

SpectrumDisplay::SpectrumDisplay()
{
    setTitle ("Spectrum display");
    setDescription ("Input and output spectrum, applied resonance reduction and spectral lift");
    smoothIn.fill (kMinDb);
    smoothOut.fill (kMinDb);
}

void SpectrumDisplay::setFrame (const DisplayFrame& f)
{
    frame = f;
    // Light visual smoothing (the DSP data are exact; this only steadies the drawing).
    for (int i = 0; i < DisplayFrame::kPoints; ++i)
    {
        smoothIn[(std::size_t) i] += 0.45f * (juce::jlimit (kMinDb - 10.0f, 0.0f, f.inputDb[(std::size_t) i]) - smoothIn[(std::size_t) i]);
        smoothOut[(std::size_t) i] += 0.45f * (juce::jlimit (kMinDb - 10.0f, 0.0f, f.outputDb[(std::size_t) i]) - smoothOut[(std::size_t) i]);
    }
    repaint();
}

void SpectrumDisplay::resized()
{
    auto r = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    r.removeFromLeft (30.0f);   // dB labels
    r.removeFromBottom (16.0f); // Hz labels
    strip = r.removeFromBottom (r.getHeight() * 0.30f);
    r.removeFromBottom (6.0f);
    plot = r;
}

float SpectrumDisplay::xOf (float hz) const noexcept
{
    return plot.getX() + plot.getWidth() * std::log (hz / kLowHz) / std::log (kHighHz / kLowHz);
}

float SpectrumDisplay::hzOf (float x) const noexcept
{
    return kLowHz * std::pow (kHighHz / kLowHz, (x - plot.getX()) / plot.getWidth());
}

float SpectrumDisplay::yLevel (float db) const noexcept
{
    return juce::jmap (juce::jlimit (kMinDb, kMaxDb, db), kMinDb, kMaxDb, plot.getBottom(), plot.getY());
}

float SpectrumDisplay::yChange (float db) const noexcept
{
    return juce::jmap (juce::jlimit (-kChangeRange, kChangeRange, db), -kChangeRange, kChangeRange, strip.getBottom(), strip.getY());
}

void SpectrumDisplay::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat(), 8.0f);
    g.setFont (font (11.0f));

    // Grids.
    for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = xOf (hz);
        g.setColour (colours::panelEdge.withAlpha (0.7f));
        g.drawVerticalLine ((int) x, plot.getY(), strip.getBottom());
        g.setColour (colours::textMuted);
        const auto label = hz >= 1000.0f ? juce::String ((int) (hz / 1000.0f)) + "k" : juce::String ((int) hz);
        g.drawText (label, juce::Rectangle<float> (x - 20.0f, strip.getBottom() + 2.0f, 40.0f, 14.0f), juce::Justification::centred);
    }
    for (float db : { -84.0f, -72.0f, -60.0f, -48.0f, -36.0f, -24.0f, -12.0f })
    {
        const float y = yLevel (db);
        g.setColour (colours::panelEdge.withAlpha (0.5f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (colours::textMuted);
        g.drawText (juce::String ((int) db), juce::Rectangle<float> (plot.getX() - 34.0f, y - 7.0f, 30.0f, 14.0f), juce::Justification::centredRight);
    }
    // Change strip: zero line and +-6/12 dB.
    for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
    {
        const float y = yChange (db);
        g.setColour (db == 0.0f ? colours::textMuted : colours::panelEdge.withAlpha (0.5f));
        g.drawHorizontalLine ((int) y, strip.getX(), strip.getRight());
        if (db != 0.0f)
        {
            g.setColour (colours::textMuted);
            g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), juce::Rectangle<float> (strip.getX() - 34.0f, y - 7.0f, 30.0f, 14.0f),
                        juce::Justification::centredRight);
        }
    }

    // Outside the processing range.
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    const float xLo = xOf (juce::jmax (kLowHz, frame.lowHz)), xHi = xOf (juce::jmin (kHighHz, frame.highHz));
    g.fillRect (juce::Rectangle<float> (plot.getX(), plot.getY(), xLo - plot.getX(), strip.getBottom() - plot.getY()));
    g.fillRect (juce::Rectangle<float> (xHi, plot.getY(), plot.getRight() - xHi, strip.getBottom() - plot.getY()));

    if (frame.valid)
    {
        // Input spectrum (filled).
        juce::Path in;
        in.startNewSubPath (plot.getX(), plot.getBottom());
        for (int i = 0; i < DisplayFrame::kPoints; ++i)
            in.lineTo (xOf (DisplayFrame::frequencyOf (i)), yLevel (smoothIn[(std::size_t) i]));
        in.lineTo (plot.getRight(), plot.getBottom());
        in.closeSubPath();
        g.setGradientFill (juce::ColourGradient (colours::spectrumIn.brighter (0.25f), 0.0f, plot.getY(), colours::spectrumIn.withAlpha (0.35f), 0.0f, plot.getBottom(), false));
        g.fillPath (in);

        // Output spectrum (line).
        juce::Path out;
        for (int i = 0; i < DisplayFrame::kPoints; ++i)
        {
            const float x = xOf (DisplayFrame::frequencyOf (i)), y = yLevel (smoothOut[(std::size_t) i]);
            if (i == 0) out.startNewSubPath (x, y); else out.lineTo (x, y);
        }
        g.setColour (colours::spectrumOut.withAlpha (0.9f));
        g.strokePath (out, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved));

        // Reduction (down) and lift (up) in the strip.
        juce::Path red, enh;
        const float y0 = yChange (0.0f);
        red.startNewSubPath (strip.getX(), y0);
        enh.startNewSubPath (strip.getX(), y0);
        for (int i = 0; i < DisplayFrame::kPoints; ++i)
        {
            const float x = xOf (DisplayFrame::frequencyOf (i));
            red.lineTo (x, yChange (-frame.reductionDb[(std::size_t) i]));
            enh.lineTo (x, yChange (frame.enhanceDb[(std::size_t) i]));
        }
        red.lineTo (strip.getRight(), y0);
        enh.lineTo (strip.getRight(), y0);
        red.closeSubPath();
        enh.closeSubPath();
        g.setColour (colours::reduction.withAlpha (0.35f));
        g.fillPath (red);
        g.setColour (colours::reduction);
        g.strokePath (red, juce::PathStrokeType (1.2f));
        g.setColour (colours::enhance.withAlpha (0.30f));
        g.fillPath (enh);
        g.setColour (colours::enhance);
        g.strokePath (enh, juce::PathStrokeType (1.2f));
    }
    else
    {
        g.setColour (colours::textMuted);
        g.setFont (font (14.0f));
        g.drawText ("Waiting for audio", plot, juce::Justification::centred);
    }

    // Legend.
    g.setFont (font (11.0f));
    auto legend = juce::Rectangle<float> (plot.getRight() - 300.0f, plot.getY() + 4.0f, 296.0f, 14.0f);
    auto item = [&] (juce::Colour c, const juce::String& t, float w) {
        auto r = legend.removeFromLeft (w);
        g.setColour (c);
        g.fillRoundedRectangle (r.removeFromLeft (10.0f).reduced (0.0f, 3.0f), 2.0f);
        g.setColour (colours::textSecondary);
        g.drawText (t, r.withTrimmedLeft (4.0f), juce::Justification::centredLeft);
    };
    item (colours::spectrumIn.brighter (0.4f), "input", 58.0f);
    item (colours::spectrumOut, "output", 62.0f);
    item (colours::reduction, "reduction", 84.0f);
    item (colours::enhance, "air lift", 80.0f);

    // Hover read-out.
    if (hoverX >= plot.getX() && hoverX <= plot.getRight() && frame.valid)
    {
        const float hz = hzOf (hoverX);
        const int i = juce::jlimit (0, DisplayFrame::kPoints - 1,
                                    juce::roundToInt (std::log (hz / 20.0f) / std::log (1000.0f) * (DisplayFrame::kPoints - 1)));
        g.setColour (colours::textPrimary.withAlpha (0.35f));
        g.drawVerticalLine ((int) hoverX, plot.getY(), strip.getBottom());
        const auto text = (hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz")
                          + "   in " + juce::String (frame.inputDb[(std::size_t) i], 1) + " dB   change "
                          + juce::String (frame.enhanceDb[(std::size_t) i] - frame.reductionDb[(std::size_t) i], 1) + " dB";
        auto box = juce::Rectangle<float> (juce::jmin (hoverX + 8.0f, plot.getRight() - 250.0f), plot.getY() + 22.0f, 246.0f, 18.0f);
        g.setColour (colours::panelRaised.withAlpha (0.92f));
        g.fillRoundedRectangle (box, 4.0f);
        g.setColour (colours::textPrimary);
        g.drawText (text, box.reduced (6.0f, 0.0f), juce::Justification::centredLeft);
    }
}

void SpectrumDisplay::mouseMove (const juce::MouseEvent& e)
{
    hoverX = (float) e.x;
    repaint();
}

void SpectrumDisplay::mouseExit (const juce::MouseEvent&)
{
    hoverX = -1.0f;
    repaint();
}
} // namespace spectrair::ui

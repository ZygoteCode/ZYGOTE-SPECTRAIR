#include "UI/SpectrumDisplay.h"
#include "Engine/ZLS/SoundEvidence.h"

#include <cmath>

namespace spectrair::ui
{
using P = params::BandParameter;
namespace
{
constexpr float kMinDb = -96.0f, kMaxDb = -6.0f, kChangeRange = 12.0f, kSensRange = 12.0f;
constexpr float kLowHz = 20.0f, kHighHz = 20000.0f;
constexpr int kHistoryRows = 240;

juce::String hzText (float hz)
{
    return hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz";
}
int pointOf (float hz)
{
    return juce::jlimit (0, DisplayFrame::kPoints - 1, juce::roundToInt (std::log (hz / kLowHz) / std::log (kHighHz / kLowHz) * (DisplayFrame::kPoints - 1)));
}
} // namespace

SpectrumDisplay::SpectrumDisplay (juce::AudioProcessorValueTreeState& s) : state (s), waterfall (juce::Image::ARGB, DisplayFrame::kPoints, kHistoryRows, true)
{
    setTitle ("Spectrum display and band editor");
    setDescription ("Keys 1 to 6 choose a band, space switches it on or off, arrow keys move its frequency and sensitivity, "
                    "plus and minus change its width, L listens to it, H shows the history, 0 resets the zoom");
    setTooltip ("Double-click: add a band. Drag nodes and limit lines. Wheel over a node: width. Right-click a node: menu. Ctrl + wheel: zoom");
    setWantsKeyboardFocus (true);
    smoothIn.fill (kMinDb);
    smoothOut.fill (kMinDb);
}

juce::String SpectrumDisplay::noteName (float hz)
{
    if (hz < 16.0f)
        return {};
    const double midi = 69.0 + 12.0 * std::log2 (hz / 440.0);
    const int note = juce::roundToInt (midi), cents = juce::roundToInt (100.0 * (midi - note));
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return juce::String (names[((note % 12) + 12) % 12]) + juce::String (note / 12 - 1) + (cents != 0 ? (cents > 0 ? " +" : " ") + juce::String (cents) : juce::String());
}

//==================================================================================================
float SpectrumDisplay::value (const juce::String& id) const
{
    if (const auto* v = state.getRawParameterValue (id))
        return v->load();
    return 0.0f;
}

void SpectrumDisplay::set (const juce::String& id, float v, bool gesture)
{
    if (auto* p = state.getParameter (id))
    {
        if (gesture) p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        if (gesture) p->endChangeGesture();
    }
}

void SpectrumDisplay::selectBand (int b)
{
    selected = juce::jlimit (0, kNumBands - 1, b);
    repaint();
}

void SpectrumDisplay::setHistory (bool show)
{
    history = show;
    repaint();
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
    pushHistory();
    repaint();
}

void SpectrumDisplay::pushHistory()
{
    // One row per GUI frame, newest at the top: brightness = input level, colour = cut or lift.
    waterfall.moveImageSection (0, 1, 0, 0, DisplayFrame::kPoints, kHistoryRows - 1);
    juce::Image::BitmapData row (waterfall, 0, 0, DisplayFrame::kPoints, 1, juce::Image::BitmapData::writeOnly);
    for (int i = 0; i < DisplayFrame::kPoints; ++i)
    {
        const float level = juce::jlimit (0.0f, 1.0f, (frame.inputDb[(std::size_t) i] - kMinDb) / (kMaxDb - kMinDb));
        const float cut = juce::jlimit (0.0f, 1.0f, frame.reductionDb[(std::size_t) i] / 6.0f), lift = juce::jlimit (0.0f, 1.0f, frame.enhanceDb[(std::size_t) i] / 6.0f);
        auto c = colours::panel.interpolatedWith (colours::spectrumOut, 0.45f * level * level);
        c = c.interpolatedWith (colours::enhance, 0.8f * std::sqrt (lift)).interpolatedWith (colours::reduction, std::sqrt (cut));
        row.setPixelColour (i, 0, c);
    }
}

void SpectrumDisplay::resized()
{
    auto r = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    r.removeFromLeft (30.0f);   // dB labels
    r.removeFromBottom (16.0f); // Hz labels
    strip = r.removeFromBottom (r.getHeight() * 0.28f);
    r.removeFromBottom (6.0f);
    plot = r;
}

float SpectrumDisplay::xOf (float hz) const noexcept
{
    return plot.getX() + plot.getWidth() * std::log (hz / viewLow) / std::log (viewHigh / viewLow);
}
float SpectrumDisplay::hzOf (float x) const noexcept
{
    return viewLow * std::pow (viewHigh / viewLow, (x - plot.getX()) / plot.getWidth());
}
float SpectrumDisplay::yLevel (float db) const noexcept
{
    return juce::jmap (juce::jlimit (kMinDb, kMaxDb, db), kMinDb, kMaxDb, plot.getBottom(), plot.getY());
}
float SpectrumDisplay::yChange (float db) const noexcept
{
    return juce::jmap (juce::jlimit (-kChangeRange, kChangeRange, db), -kChangeRange, kChangeRange, strip.getBottom(), strip.getY());
}
float SpectrumDisplay::ySens (float db) const noexcept { return plot.getCentreY() - db / kSensRange * 0.40f * plot.getHeight(); }
float SpectrumDisplay::sensOf (float y) const noexcept
{
    return juce::jlimit (-kSensRange, kSensRange, (plot.getCentreY() - y) / (0.40f * plot.getHeight()) * kSensRange);
}

//==================================================================================================
void SpectrumDisplay::paintAxes (juce::Graphics& g)
{
    g.setFont (font (11.0f));
    const bool zoomed = viewHigh / viewLow < 200.0f;
    for (float decade : { 10.0f, 100.0f, 1000.0f, 10000.0f })
        for (int m = 1; m < 10; ++m)
        {
            const float hz = decade * (float) m;
            if (hz < viewLow || hz > viewHigh)
                continue;
            const float x = xOf (hz);
            const bool labelled = m == 1 || m == 2 || m == 5 || zoomed;
            g.setColour (colours::panelEdge.withAlpha (labelled ? 0.7f : 0.3f));
            g.drawVerticalLine ((int) x, plot.getY(), strip.getBottom());
            if (labelled)
            {
                g.setColour (colours::textMuted);
                g.drawText (hz >= 1000.0f ? juce::String (juce::roundToInt (hz / 1000.0f)) + "k" : juce::String (juce::roundToInt (hz)),
                            juce::Rectangle<float> (x - 20.0f, strip.getBottom() + 2.0f, 40.0f, 14.0f), juce::Justification::centred);
            }
        }
    if (! history)
        for (float db : { -84.0f, -72.0f, -60.0f, -48.0f, -36.0f, -24.0f, -12.0f })
        {
            const float y = yLevel (db);
            g.setColour (colours::panelEdge.withAlpha (0.5f));
            g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
            g.setColour (colours::textMuted);
            g.drawText (juce::String ((int) db), juce::Rectangle<float> (plot.getX() - 34.0f, y - 7.0f, 30.0f, 14.0f), juce::Justification::centredRight);
        }
    for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
    {
        const float y = yChange (db);
        g.setColour (db == 0.0f ? colours::textMuted : colours::panelEdge.withAlpha (0.5f));
        g.drawHorizontalLine ((int) y, strip.getX(), strip.getRight());
        if (db != 0.0f)
        {
            g.setColour (colours::textMuted);
            g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), juce::Rectangle<float> (strip.getX() - 34.0f, y - 7.0f, 30.0f, 14.0f), juce::Justification::centredRight);
        }
    }
}

void SpectrumDisplay::paintHistory (juce::Graphics& g)
{
    const float full = std::log (kHighHz / kLowHz);
    const float a = std::log (viewLow / kLowHz) / full * DisplayFrame::kPoints, b = std::log (viewHigh / kLowHz) / full * DisplayFrame::kPoints;
    g.saveState();
    g.reduceClipRegion (plot.toNearestInt());
    g.drawImageTransformed (waterfall, juce::AffineTransform::scale (plot.getWidth() / (b - a), plot.getHeight() / kHistoryRows)
                                           .translated (plot.getX() - a * plot.getWidth() / (b - a), plot.getY()));
    g.restoreState();
    g.setFont (font (11.0f));
    g.setColour (colours::textMuted);
    for (int s = 0; s <= 8; s += 2) // about 30 rows per second
    {
        const float y = plot.getY() + plot.getHeight() * (float) (30 * s) / kHistoryRows;
        g.drawText (s == 0 ? "now" : "-" + juce::String (s) + " s", juce::Rectangle<float> (plot.getX() - 34.0f, juce::jmin (y, plot.getBottom() - 12.0f), 30.0f, 12.0f), juce::Justification::centredRight);
    }
}

void SpectrumDisplay::paintSpectra (juce::Graphics& g)
{
    juce::Path in, out, red, enh;
    in.startNewSubPath (xOf (kLowHz), plot.getBottom());
    const float y0 = yChange (0.0f);
    red.startNewSubPath (xOf (kLowHz), y0);
    enh.startNewSubPath (xOf (kLowHz), y0);
    for (int i = 0; i < DisplayFrame::kPoints; ++i)
    {
        const float x = xOf (DisplayFrame::frequencyOf (i));
        in.lineTo (x, yLevel (smoothIn[(std::size_t) i]));
        const float yo = yLevel (smoothOut[(std::size_t) i]);
        if (i == 0) out.startNewSubPath (x, yo); else out.lineTo (x, yo);
        red.lineTo (x, yChange (-frame.reductionDb[(std::size_t) i]));
        enh.lineTo (x, yChange (frame.enhanceDb[(std::size_t) i]));
    }
    in.lineTo (xOf (kHighHz), plot.getBottom());
    in.closeSubPath();
    for (auto* path : { &red, &enh })
    {
        path->lineTo (xOf (kHighHz), y0);
        path->closeSubPath();
    }
    if (! history)
    {
        g.setGradientFill (juce::ColourGradient (colours::spectrumIn.brighter (0.25f), 0.0f, plot.getY(), colours::spectrumIn.withAlpha (0.35f), 0.0f, plot.getBottom(), false));
        g.fillPath (in);
        g.setColour (colours::spectrumOut.withAlpha (0.9f));
        g.strokePath (out, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved));
    }
    g.setColour (colours::reduction.withAlpha (0.35f));
    g.fillPath (red);
    g.setColour (colours::reduction);
    g.strokePath (red, juce::PathStrokeType (1.2f));
    g.setColour (colours::enhance.withAlpha (0.30f));
    g.fillPath (enh);
    g.setColour (colours::enhance);
    g.strokePath (enh, juce::PathStrokeType (1.2f));
    if (match.size() == (std::size_t) DisplayFrame::kPoints)
    {
        // The match with a reference: a fixed curve, on the scale of the strip.
        juce::Path curve;
        for (int i = 0; i < DisplayFrame::kPoints; ++i)
        {
            const float x = xOf (DisplayFrame::frequencyOf (i)), y = yChange (match[(std::size_t) i]);
            if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
        }
        juce::Path dashed;
        const float dashes[] = { 5.0f, 3.0f };
        juce::PathStrokeType (1.5f).createDashedStroke (dashed, curve, dashes, 2);
        g.setColour (colours::sidechain);
        g.fillPath (dashed);
        g.setFont (font (10.0f));
        g.drawText ("match", juce::Rectangle<float> (plot.getRight() - 44.0f, yChange (match.back()) - 14.0f, 40.0f, 12.0f), juce::Justification::centredRight);
    }
    if (linked.size() == (std::size_t) DisplayFrame::kPoints)
    {
        // Instances that talk: where the instances above this one play, as a shape over the top of the plot (48 dB).
        juce::Path shape;
        const float top = plot.getY() + 4.0f, depth = 0.45f * plot.getHeight();
        for (int i = 0; i < DisplayFrame::kPoints; ++i)
        {
            const float x = xOf (DisplayFrame::frequencyOf (i));
            const float y = top + depth * juce::jlimit (0.0f, 1.0f, -linked[(std::size_t) i] / 48.0f);
            if (i == 0) shape.startNewSubPath (x, y); else shape.lineTo (x, y);
        }
        juce::Path dashed;
        const float dashes[] = { 2.0f, 3.0f };
        juce::PathStrokeType (1.4f).createDashedStroke (dashed, shape, dashes, 2);
        g.setColour (colours::accent.withAlpha (0.85f));
        g.fillPath (dashed);
        g.setFont (font (10.0f));
        g.drawText ("room for", juce::Rectangle<float> (plot.getX() + 6.0f, top, 70.0f, 12.0f), juce::Justification::centredLeft);
    }
}

void SpectrumDisplay::paintBands (juce::Graphics& g)
{
    // Combined sensitivity curve of the active bands, then the nodes.
    bool any = false;
    for (int b = 0; b < kNumBands; ++b)
        any = any || band (b, P::On) > 0.5f;
    if (any)
    {
        juce::Path curve;
        for (float x = plot.getX(); x <= plot.getRight(); x += 3.0f)
        {
            const float lf = std::log2 (hzOf (x));
            float db = 0.0f;
            for (int b = 0; b < kNumBands; ++b)
                if (band (b, P::On) > 0.5f)
                {
                    const float z = (lf - std::log2 (band (b, P::Hz))) / (band (b, P::Width) / 2.355f);
                    db += band (b, P::Sens) * std::exp (-0.5f * z * z);
                }
            const float y = ySens (juce::jlimit (-kSensRange, kSensRange, db));
            if (x == plot.getX()) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
        }
        g.setColour (colours::budget.withAlpha (0.55f));
        g.strokePath (curve, juce::PathStrokeType (1.3f));
    }
    const int listening = juce::roundToInt (value (params::id::listenBand)) - 1;
    for (int b = 0; b < kNumBands; ++b)
    {
        const bool on = band (b, P::On) > 0.5f;
        if (! nodeShown (b) && b != listening)
            continue;
        const float hz = band (b, P::Hz), x = xOf (hz), y = ySens (band (b, P::Sens));
        if (x < plot.getX() - 1.0f || x > plot.getRight() + 1.0f)
            continue;
        if (b == selected && on) // width at half height
        {
            const float w = band (b, P::Width), xa = xOf (hz * std::pow (2.0f, -0.5f * w)), xb = xOf (hz * std::pow (2.0f, 0.5f * w));
            g.setColour (colours::budget.withAlpha (0.10f));
            g.fillRect (juce::Rectangle<float> (xa, plot.getY(), xb - xa, plot.getHeight()));
        }
        const auto node = juce::Rectangle<float> (0.0f, 0.0f, 18.0f, 18.0f).withCentre ({ x, y });
        const auto colour = b == listening ? colours::sidechain : colours::budget;
        g.setColour (on ? colour.withAlpha (b == selected ? 1.0f : 0.65f) : colours::panelRaised.withAlpha (0.8f));
        g.fillEllipse (node);
        g.setColour (b == selected || b == hoverBand ? colours::textPrimary : colours::panelEdge);
        g.drawEllipse (node, b == selected ? 1.8f : 1.0f);
        g.setFont (font (11.0f, true));
        g.setColour (on ? colours::background : colours::textMuted);
        g.drawText (juce::String (b + 1), node, juce::Justification::centred);
    }
    if (listening >= 0)
    {
        g.setColour (colours::sidechain);
        g.setFont (font (12.0f, true));
        g.drawText ("LISTENING TO WHAT BAND " + juce::String (listening + 1) + " REMOVES", plot.withTrimmedTop (22.0f).withHeight (16.0f), juce::Justification::centred);
    }
}

void SpectrumDisplay::paintPlaces (juce::Graphics& g)
{
    for (const auto& p : places)
    {
        const float x0 = xOf ((float) (p.hz * std::exp2 (-0.5 * p.widthOct))), x1 = xOf ((float) (p.hz * std::exp2 (0.5 * p.widthOct)));
        const auto area = juce::Rectangle<float> (x0, plot.getY(), juce::jmax (3.0f, x1 - x0), plot.getHeight()).getIntersection (plot);
        if (area.isEmpty())
            continue;
        const auto colour = p.belief >= SoundEvidence::kLikely ? colours::protect : p.belief >= SoundEvidence::kPossible ? colours::harmonics : colours::textMuted;
        juce::ColourGradient fade (colour.withAlpha ((float) (0.10 + 0.22 * p.belief)), area.getX(), area.getY(), colour.withAlpha (0.0f), area.getX(), area.getBottom(), false);
        g.setGradientFill (fade);
        g.fillRect (area);
        const float x = xOf ((float) p.hz);
        g.setColour (colour.withAlpha (0.8f));
        g.drawVerticalLine (juce::roundToInt (x), plot.getY() + 34.0f, plot.getBottom());
        auto box = juce::Rectangle<float> (x - 34.0f, plot.getY() + 20.0f, 68.0f, 14.0f);
        box.setX (juce::jlimit (plot.getX(), plot.getRight() - box.getWidth(), box.getX()));
        g.setColour (colours::background.withAlpha (0.75f));
        g.fillRoundedRectangle (box, 3.0f);
        g.setFont (font (10.5f));
        g.setColour (colours::textPrimary);
        g.drawText ("+" + juce::String (p.heightDb, 1) + " dB", box, juce::Justification::centred);
    }
}

void SpectrumDisplay::paintMarkers (juce::Graphics& g)
{
    // Strongest first; a label that would cover another one is left out.
    std::vector<float> used;
    g.setFont (font (10.5f));
    for (int i = 0; i < frame.numMarkers; ++i)
    {
        const auto& m = frame.markers[(std::size_t) i];
        if (m.hz < viewLow || m.hz > viewHigh)
            continue;
        const float x = xOf (m.hz);
        bool free = true;
        for (float u : used)
            free = free && std::abs (u - x) > 62.0f;
        if (! free)
            continue;
        used.push_back (x);
        const float y = strip.getY() - 1.0f;
        juce::Path tip;
        tip.addTriangle (x - 4.0f, y - 6.0f, x + 4.0f, y - 6.0f, x, y);
        g.setColour (colours::reduction);
        g.fillPath (tip);
        auto box = juce::Rectangle<float> (x - 30.0f, y - 33.0f, 60.0f, 26.0f);
        box.setX (juce::jlimit (plot.getX(), plot.getRight() - box.getWidth(), box.getX()));
        g.setColour (colours::background.withAlpha (0.72f));
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (colours::textPrimary);
        g.drawText (hzText (m.hz), box.removeFromTop (13.0f), juce::Justification::centred);
        g.setColour (colours::textSecondary);
        g.drawText (noteName (m.hz).upToFirstOccurrenceOf (" ", false, false) + "  -" + juce::String (m.cutDb, 1), box, juce::Justification::centred);
    }
}

void SpectrumDisplay::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat(), 8.0f);
    if (hasKeyboardFocus (false))
    {
        g.setColour (colours::accent.withAlpha (0.7f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 8.0f, 1.2f);
    }
    if (history)
        paintHistory (g);
    paintAxes (g);

    g.saveState();
    g.reduceClipRegion (juce::Rectangle<float>::leftTopRightBottom (plot.getX(), plot.getY(), plot.getRight(), strip.getBottom()).toNearestInt());
    if (frame.valid)
        paintSpectra (g);
    else
    {
        g.setColour (colours::textMuted);
        g.setFont (font (14.0f));
        g.drawText ("Waiting for audio", plot, juce::Justification::centred);
    }

    // Processing range: shaded outside, with draggable lines.
    const float lowHz = value (params::id::lowHz), highHz = value (params::id::highHz);
    const float xLo = xOf (juce::jmax (kLowHz, lowHz)), xHi = xOf (juce::jmin (kHighHz, highHz));
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (plot.getX(), plot.getY(), juce::jmax (plot.getX(), xLo), strip.getBottom()));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (plot.getRight(), xHi), plot.getY(), plot.getRight(), strip.getBottom()));
    for (const float x : { xLo, xHi })
    {
        const bool hot = (drag == Drag::Low && x == xLo) || (drag == Drag::High && x == xHi) || (hoverX >= 0.0f && std::abs (hoverX - x) < 6.0f);
        g.setColour (colours::reduction.withAlpha (hot ? 0.95f : 0.45f));
        g.fillRect (juce::Rectangle<float> (x - 0.75f, plot.getY(), 1.5f, strip.getBottom() - plot.getY()));
        g.fillRoundedRectangle (juce::Rectangle<float> (6.0f, 18.0f).withCentre ({ x, plot.getCentreY() }), 2.0f);
    }
    if (frame.valid && ! history)
        paintMarkers (g);
    if (! places.empty())
        paintPlaces (g);
    paintBands (g);
    g.restoreState();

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
        const int i = pointOf (hz);
        g.setColour (colours::textPrimary.withAlpha (0.35f));
        g.drawVerticalLine ((int) hoverX, plot.getY(), strip.getBottom());
        const auto text = hzText (hz) + "  " + noteName (hz) + "   in " + juce::String (frame.inputDb[(std::size_t) i], 1) + " dB   change "
                          + juce::String (frame.enhanceDb[(std::size_t) i] - frame.reductionDb[(std::size_t) i], 1) + " dB";
        auto box = juce::Rectangle<float> (juce::jmin (hoverX + 8.0f, plot.getRight() - 300.0f), plot.getY() + 22.0f, 296.0f, 18.0f);
        g.setColour (colours::panelRaised.withAlpha (0.92f));
        g.fillRoundedRectangle (box, 4.0f);
        g.setColour (colours::textPrimary);
        g.drawText (text, box.reduced (6.0f, 0.0f), juce::Justification::centredLeft);
    }
}

//==================================================================================================
int SpectrumDisplay::bandAt (juce::Point<float> p) const
{
    int found = -1;
    float best = 13.0f;
    for (int b = 0; b < kNumBands; ++b)
    {
        if (! nodeShown (b))
            continue;
        const float d = p.getDistanceFrom ({ xOf (band (b, P::Hz)), ySens (band (b, P::Sens)) });
        if (d < best || (d < 13.0f && b == selected))
        {
            best = d;
            found = b;
        }
    }
    return found;
}

void SpectrumDisplay::mouseMove (const juce::MouseEvent& e)
{
    hoverX = (float) e.x;
    hoverBand = bandAt (e.position);
    const float lo = xOf (juce::jmax (kLowHz, value (params::id::lowHz))), hi = xOf (juce::jmin (kHighHz, value (params::id::highHz)));
    const bool limit = std::abs (e.position.x - lo) < 6.0f || std::abs (e.position.x - hi) < 6.0f;
    setMouseCursor (hoverBand >= 0 ? juce::MouseCursor::PointingHandCursor : limit ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    repaint();
}

void SpectrumDisplay::mouseExit (const juce::MouseEvent&)
{
    hoverX = -1.0f;
    hoverBand = -1;
    repaint();
}

void SpectrumDisplay::mouseDown (const juce::MouseEvent& e)
{
    drag = Drag::None;
    const int b = bandAt (e.position);
    if (b >= 0)
    {
        selected = b;
        if (onBandSelected) onBandSelected (b);
        if (e.mods.isPopupMenu())
        {
            showBandMenu (b);
            return;
        }
        drag = Drag::Band;
        for (auto what : { P::Hz, P::Sens })
            state.getParameter (params::bandId (b, what))->beginChangeGesture();
    }
    else
    {
        const float lo = xOf (juce::jmax (kLowHz, value (params::id::lowHz))), hi = xOf (juce::jmin (kHighHz, value (params::id::highHz)));
        if (std::abs (e.position.x - lo) < 6.0f) drag = Drag::Low;
        else if (std::abs (e.position.x - hi) < 6.0f) drag = Drag::High;
        if (drag != Drag::None)
            state.getParameter (drag == Drag::Low ? params::id::lowHz : params::id::highHz)->beginChangeGesture();
    }
    repaint();
}

void SpectrumDisplay::mouseDrag (const juce::MouseEvent& e)
{
    const float hz = juce::jlimit (kLowHz, kHighHz, hzOf (juce::jlimit (plot.getX(), plot.getRight(), e.position.x)));
    if (drag == Drag::Band)
    {
        set (params::bandId (selected, P::Hz), hz);
        const float sens = sensOf (e.position.y);
        set (params::bandId (selected, P::Sens), std::abs (sens) < 0.35f ? 0.0f : sens); // snaps to the neutral line
    }
    else if (drag == Drag::Low)
        set (params::id::lowHz, juce::jmin (hz, 0.9f * value (params::id::highHz)));
    else if (drag == Drag::High)
        set (params::id::highHz, juce::jmax (hz, 1.1f * value (params::id::lowHz)));
    hoverX = e.position.x;
    repaint();
}

void SpectrumDisplay::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::Band)
        for (auto what : { P::Hz, P::Sens })
            state.getParameter (params::bandId (selected, what))->endChangeGesture();
    else if (drag != Drag::None)
        state.getParameter (drag == Drag::Low ? params::id::lowHz : params::id::highHz)->endChangeGesture();
    drag = Drag::None;
    repaint();
}

void SpectrumDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.position.y > strip.getBottom())
    {
        viewLow = kLowHz;
        viewHigh = kHighHz;
        repaint();
        return;
    }
    if (! plot.contains (e.position))
        return;
    int b = bandAt (e.position);
    if (b >= 0 && band (b, P::On) > 0.5f)
    {
        set (params::bandId (b, P::On), 0.0f, true);
        return;
    }
    if (b < 0)
        for (int i = 0; i < kNumBands && b < 0; ++i)
            if (band (i, P::On) < 0.5f)
                b = i;
    if (b < 0)
        return; // all six are in use
    set (params::bandId (b, P::Hz), hzOf (e.position.x), true);
    set (params::bandId (b, P::Sens), sensOf (e.position.y), true);
    set (params::bandId (b, P::On), 1.0f, true);
    selected = b;
    if (onBandSelected) onBandSelected (b);
    repaint();
}

void SpectrumDisplay::zoomAround (float x, float factor)
{
    const float centre = std::log (hzOf (x)), lo = std::log (viewLow), hi = std::log (viewHigh);
    const float minimum = std::log (3.0f); // not closer than about an octave and a half
    float a = centre + (lo - centre) * factor, b = centre + (hi - centre) * factor;
    if (b - a < minimum)
        return;
    viewLow = juce::jmax (kLowHz, std::exp (a));
    viewHigh = juce::jmin (kHighHz, std::exp (b));
}

void SpectrumDisplay::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float delta = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : w.deltaX;
    if (e.mods.isCtrlDown() || e.mods.isCommandDown())
        zoomAround (e.position.x, std::pow (2.0f, -0.8f * delta));
    else if (e.mods.isShiftDown())
    {
        const float ratio = std::pow (viewHigh / viewLow, 0.25f * delta), span = viewHigh / viewLow;
        viewLow = juce::jlimit (kLowHz, kHighHz / span, viewLow * ratio);
        viewHigh = viewLow * span;
    }
    else if (const int b = bandAt (e.position); b >= 0)
        set (params::bandId (b, P::Width), juce::jlimit (0.1f, 4.0f, band (b, P::Width) * std::pow (2.0f, 0.8f * delta)), true);
    repaint();
}

void SpectrumDisplay::showBandMenu (int b)
{
    juce::PopupMenu menu, depth;
    menu.addSectionHeader ("Band " + juce::String (b + 1) + ", " + hzText (band (b, P::Hz)));
    menu.addItem (1, "On", true, band (b, P::On) > 0.5f);
    menu.addItem (2, "Listen to what it removes", true, juce::roundToInt (value (params::id::listenBand)) == b + 1);
    const float now = band (b, P::Depth);
    for (int i = 0; i <= 4; ++i)
        depth.addItem (10 + i, juce::String (50 * i) + " %", true, std::abs (now - 0.5f * (float) i) < 0.01f);
    menu.addSubMenu ("Depth in this band", depth);
    menu.addItem (3, "Reset this band");
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, b] (int r) {
        if (r == 1) set (params::bandId (b, P::On), band (b, P::On) > 0.5f ? 0.0f : 1.0f, true);
        if (r == 2) set (params::id::listenBand, juce::roundToInt (value (params::id::listenBand)) == b + 1 ? 0.0f : (float) (b + 1), true);
        if (r >= 10) set (params::bandId (b, P::Depth), 0.5f * (float) (r - 10), true);
        if (r == 3)
            for (int i = 0; i < 7; ++i)
                if (auto* p = state.getParameter (params::bandId (b, (P) i)))
                    set (params::bandId (b, (P) i), p->convertFrom0to1 (p->getDefaultValue()), true);
        repaint();
    });
}

bool SpectrumDisplay::keyPressed (const juce::KeyPress& k)
{
    const auto c = k.getTextCharacter();
    if (c >= '1' && c <= '6')
    {
        selected = (int) (c - '1');
        if (onBandSelected) onBandSelected (selected);
    }
    else if (k == juce::KeyPress::spaceKey) set (params::bandId (selected, P::On), band (selected, P::On) > 0.5f ? 0.0f : 1.0f, true);
    else if (k.isKeyCode (juce::KeyPress::leftKey)) set (params::bandId (selected, P::Hz), juce::jmax (kLowHz, band (selected, P::Hz) * 0.97f), true);
    else if (k.isKeyCode (juce::KeyPress::rightKey)) set (params::bandId (selected, P::Hz), juce::jmin (kHighHz, band (selected, P::Hz) * 1.03f), true);
    else if (k.isKeyCode (juce::KeyPress::upKey)) set (params::bandId (selected, P::Sens), juce::jmin (kSensRange, band (selected, P::Sens) + 0.5f), true);
    else if (k.isKeyCode (juce::KeyPress::downKey)) set (params::bandId (selected, P::Sens), juce::jmax (-kSensRange, band (selected, P::Sens) - 0.5f), true);
    else if (c == '+') set (params::bandId (selected, P::Width), juce::jmin (4.0f, band (selected, P::Width) * 1.1f), true);
    else if (c == '-') set (params::bandId (selected, P::Width), juce::jmax (0.1f, band (selected, P::Width) / 1.1f), true);
    else if (c == 'l' || c == 'L') set (params::id::listenBand, juce::roundToInt (value (params::id::listenBand)) == selected + 1 ? 0.0f : (float) (selected + 1), true);
    else if (c == 'h' || c == 'H') history = ! history;
    else if (c == '0') { viewLow = kLowHz; viewHigh = kHighHz; }
    else return false;
    repaint();
    return true;
}
} // namespace spectrair::ui

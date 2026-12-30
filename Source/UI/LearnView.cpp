#include "UI/LearnView.h"

namespace spectrair::ui
{
namespace
{
constexpr int kColumn = 148, kGap = 10, kRow = 19, kMostRows = 4;
}

LearnView::LearnView()
{
    setTitle ("What LEARN heard");
    setInterceptsMouseClicks (false, false);
}

void LearnView::setContent (Content c)
{
    if (c == content)
        return;
    content = std::move (c);
    // The same for screen readers.
    juce::String spoken;
    for (const auto& r : content.rows)
        spoken << frequency (r.hz) << ", " << juce::String (r.heightDb, 1) << " dB, " << certainty (r.belief) << ". ";
    setDescription (spoken + content.message);
    repaint();
}

juce::Rectangle<int> LearnView::column (int strength) const
{
    const int width = 3 * kColumn + 2 * kGap;
    return { getWidth() - width + strength * (kColumn + kGap), 0, kColumn, getHeight() };
}

juce::Rectangle<int> LearnView::buttonArea (int strength) const { return column (strength).removeFromTop (30).reduced (0, 2); }

void LearnView::paint (juce::Graphics& g)
{
    auto left = getLocalBounds().withRight (column (0).getX() - 18);
    if (content.listening)
    {
        // Different sounds against how many are wanted, not seconds.
        auto line = left.removeFromTop (24);
        g.setFont (font (12.0f));
        g.setColour (colours::textSecondary);
        g.drawText ("different sounds", line.removeFromLeft (100), juce::Justification::centredLeft);
        auto track = line.removeFromLeft (150).toFloat().withSizeKeepingCentre (150.0f, 8.0f);
        const float each = track.getWidth() / (float) juce::jmax (1, content.wanted);
        for (int i = 0; i < content.wanted; ++i)
        {
            g.setColour (i < content.voiced ? colours::protect : i < content.voiced + content.noisy ? colours::sibilance : colours::panelRaised);
            g.fillRoundedRectangle (track.withX (track.getX() + (float) i * each).withWidth (each - 2.0f), 2.0f);
        }
        line.removeFromLeft (10);
        g.setColour (colours::textPrimary);
        g.drawText ("voiced " + juce::String (content.voiced) + ",  breaths and consonants " + juce::String (content.noisy) + ",  " + juce::String (content.seconds, 1) + " s heard",
                    line, juce::Justification::centredLeft);
        left.removeFromTop (4);
    }
    int shown = 0;
    for (const auto& r : content.rows)
    {
        if (shown++ >= kMostRows || left.getHeight() < kRow)
            break;
        auto line = left.removeFromTop (kRow);
        const auto colour = r.belief >= SoundEvidence::kLikely ? colours::protect : r.belief >= SoundEvidence::kPossible ? colours::harmonics : colours::textMuted;
        g.setFont (font (13.0f, true));
        g.setColour (colours::textPrimary);
        g.drawText (frequency (r.hz), line.removeFromLeft (76), juce::Justification::centredLeft);
        g.setFont (font (13.0f));
        g.setColour (colours::reduction);
        g.drawText ("+" + juce::String (r.heightDb, 1) + " dB", line.removeFromLeft (62), juce::Justification::centredLeft);
        auto track = line.removeFromLeft (74).toFloat().withSizeKeepingCentre (70.0f, 6.0f);
        g.setColour (colours::panelRaised);
        g.fillRoundedRectangle (track, 3.0f);
        g.setColour (colour);
        g.fillRoundedRectangle (track.withWidth (track.getWidth() * (float) juce::jlimit (0.05, 1.0, r.belief)), 3.0f);
        line.removeFromLeft (8);
        g.setFont (font (12.0f));
        g.drawText (certainty (r.belief) + " (" + juce::String (juce::roundToInt (100.0 * r.belief)) + " %)", line.removeFromLeft (92), juce::Justification::centredLeft);
        g.setColour (colours::textMuted);
        g.drawText (r.hint, line, juce::Justification::centredLeft);
    }
    if (shown > 0)
        left.removeFromTop (4);
    g.setFont (font (12.0f));
    g.setColour (colours::textSecondary);
    g.drawFittedText (content.message, left, juce::Justification::topLeft, juce::jmax (1, left.getHeight() / 15), 1.0f);

    for (int i = 0; i < 3; ++i)
    {
        auto c = column (i);
        c.removeFromTop (34);
        for (const auto& text : content.strengths[(std::size_t) i])
        {
            g.setColour (colours::textSecondary);
            g.drawText (text, c.removeFromTop (16), juce::Justification::centred);
        }
    }
}
} // namespace spectrair::ui

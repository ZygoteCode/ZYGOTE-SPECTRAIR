#pragma once

#include "Engine/ZLS/SoundEvidence.h"
#include "UI/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <vector>

namespace spectrair::ui
{
/** What LEARN shows: how many different sounds it has heard, the places that stick out with how sure it is of each, what it
    says about the rest, and under each strength what its settings do. Plain data in, painting only. */
class LearnView final : public juce::Component
{
public:
    struct Row
    {
        double hz = 0.0, heightDb = 0.0, belief = 0.0; // belief 0..1
        juce::String hint;                             // what would make it surer (empty: nothing)
        bool operator== (const Row&) const = default;
    };
    struct Content
    {
        bool listening = false;
        int voiced = 0, noisy = 0, wanted = 10;        // different sounds: notes and vowels, breaths and consonants
        double seconds = 0.0;
        std::vector<Row> rows;
        juce::String message;
        std::array<juce::StringArray, 3> strengths;    // the lines under LIGHT, NATURAL, FIRM (empty: not offered)
        bool operator== (const Content&) const = default;
    };

    LearnView();
    void setContent (Content c);
    /** Where the button of a strength goes. */
    [[nodiscard]] juce::Rectangle<int> buttonArea (int strength) const;
    void paint (juce::Graphics&) override;

    /** In a word: LIGHT corrects from "likely" on, NATURAL from "possible", FIRM all that is shown. */
    static juce::String certainty (double belief) { return belief >= 0.85 ? "sure" : belief >= SoundEvidence::kLikely ? "likely" : belief >= SoundEvidence::kPossible ? "possible" : "doubtful"; }
    static juce::String frequency (double hz) { return hz >= 1000.0 ? juce::String (hz / 1000.0, hz >= 10000.0 ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz"; }

private:
    [[nodiscard]] juce::Rectangle<int> column (int strength) const;
    Content content;
};
} // namespace spectrair::ui

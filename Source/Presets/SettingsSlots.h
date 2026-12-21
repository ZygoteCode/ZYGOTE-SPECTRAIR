#pragma once

#include "Parameters/ParameterLayout.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <cmath>
#include <vector>

namespace spectrair::presets
{
/** Two complete settings, A and B, for comparison and morphing (message thread).
    Values are normalised, one per parameter of the processor; parameters that presets do not touch
    (bypass, quality, monitoring, output protection) stay as they are.
    Morphing writes the parameters themselves, so the knobs move and the host can record the result.
    Continuous controls run along their own (perceptual) ranges; switches change half way. */
class SettingsSlots
{
public:
    using Values = std::vector<float>;
    explicit SettingsSlots (juce::AudioProcessor& p) : processor (p) {}

    /** All parameter values now, normalised. */
    [[nodiscard]] Values current() const
    {
        Values v;
        for (auto* p : processor.getParameters())
            v.push_back (p->getValue());
        return v;
    }
    /** Applies values captured with current() (parameters that presets do not touch stay as they are). */
    void apply (const Values& values)
    {
        const auto& ps = processor.getParameters();
        for (int i = 0; i < ps.size() && i < (int) values.size(); ++i)
        {
            auto* p = dynamic_cast<juce::RangedAudioParameter*> (ps[i]);
            if (p == nullptr || params::isExcludedFromPresets (p->getParameterID()) || std::abs (p->getValue() - values[(std::size_t) i]) < 1.0e-6f)
                continue;
            p->beginChangeGesture();
            p->setValueNotifyingHost (values[(std::size_t) i]);
            p->endChangeGesture();
        }
    }

    /** Fills both slots; B (what is being heard) becomes the active one. */
    void compare (Values a, Values b, const juce::String& nameOfB)
    {
        slots[0] = std::move (a);
        slots[1] = std::move (b);
        labelB = nameOfB;
        at (1.0f);
    }
    [[nodiscard]] bool isReady() const noexcept { return ! slots[0].empty() && ! slots[1].empty(); }
    [[nodiscard]] int active() const noexcept { return shown; }
    [[nodiscard]] float position() const noexcept { return where; }
    /** Name of the preset in slot B, if it came from the preset browser. */
    [[nodiscard]] juce::String nameOfB() const { return labelB; }

    /** Keeps the present settings in the active slot and shows the other one (a copy at first use).
        A blend in between belongs to neither slot and is not kept. */
    void toggle()
    {
        beginMorph();
        const int other = 1 - shown;
        if (slots[(std::size_t) other].empty())
            slots[(std::size_t) other] = slots[(std::size_t) shown];
        at ((float) other);
        apply (slots[(std::size_t) shown]);
    }
    /** Call when a morph starts: edits made at the A or B end are kept in that slot. */
    void beginMorph()
    {
        if (where == (float) shown)
            slots[(std::size_t) shown] = current();
    }
    /** 0: A, 1: B. */
    void morph (float t)
    {
        if (! isReady())
            return;
        t = juce::jlimit (0.0f, 1.0f, t);
        const auto& a = slots[0];
        const auto& b = slots[1];
        Values v (juce::jmin (a.size(), b.size()));
        for (std::size_t i = 0; i < v.size(); ++i)
        {
            const bool stepped = dynamic_cast<juce::AudioParameterFloat*> (processor.getParameters()[(int) i]) == nullptr;
            v[i] = stepped ? (t < 0.5f ? a[i] : b[i]) : a[i] + t * (b[i] - a[i]);
        }
        at (t);
        apply (v);
    }

private:
    void at (float t)
    {
        where = t;
        if (t <= 0.0f) shown = 0;
        if (t >= 1.0f) shown = 1;
    }
    juce::AudioProcessor& processor;
    std::array<Values, 2> slots;
    juce::String labelB;
    int shown = 0;
    float where = 0.0f;
};
} // namespace spectrair::presets

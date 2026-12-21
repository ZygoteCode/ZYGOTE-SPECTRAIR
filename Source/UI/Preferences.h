#pragma once

#include "Presets/PresetManager.h"

namespace spectrair::ui
{
/** Interface preferences of the person at the screen, not of the session: shared by all instances, stored in
    <documents>/ZYGOTE SPECTRAIR/interface.json. Message thread only. */
struct Preferences
{
    static bool colourBlindSafe() { return (bool) read().getProperty ("colourBlindSafe", false); }
    static void setColourBlindSafe (bool on)
    {
        auto v = read();
        if (! v.isObject())
            v = juce::var (new juce::DynamicObject());
        v.getDynamicObject()->setProperty ("colourBlindSafe", on);
        const auto f = file();
        if (f.getParentDirectory().createDirectory().wasOk())
            f.replaceWithText (juce::JSON::toString (v));
    }

private:
    static juce::File file() { return presets::PresetManager::getRootDirectory().getChildFile ("interface.json"); }
    static juce::var read()
    {
        juce::var v;
        if (const auto f = file(); f.existsAsFile())
            juce::JSON::parse (f.loadFileAsString(), v);
        return v;
    }
};
} // namespace spectrair::ui

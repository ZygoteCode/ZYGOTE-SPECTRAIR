#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace spectrair::ui
{
/** Visual identity shared with ZYGOTE COMP: dark graphite, restrained metal, one accent colour per engine module.
    Text colours keep at least ~7:1 contrast against the panels (WCAG AAA for body text). */
namespace colours
{
    inline const juce::Colour background   { 0xff15171b };
    inline const juce::Colour panel        { 0xff1d2026 };
    inline const juce::Colour panelRaised  { 0xff252930 };
    inline const juce::Colour panelEdge    { 0xff32373f };
    inline const juce::Colour metalLight   { 0xffc9ced6 };
    inline const juce::Colour metalDark    { 0xff4a5059 };
    inline const juce::Colour textPrimary  { 0xffe8eaee };
    inline const juce::Colour textSecondary{ 0xffa3aab5 };
    inline const juce::Colour textMuted    { 0xff6f7782 };
    inline const juce::Colour accent       { 0xff62c6e4 }; // main accent (leveling)
    inline const juce::Colour leveler      { 0xff62c6e4 };
    inline const juce::Colour peak         { 0xfff0aa3c };
    inline juce::Colour sibilance    { 0xffad86f5 };
    inline const juce::Colour plosive      { 0xffe8615a };
    inline const juce::Colour lift         { 0xff5fd394 };
    inline const juce::Colour articulation { 0xfff2d65e };
    inline const juce::Colour syllable     { 0xfff27fb2 }; // H: syllable-synchronous gain
    inline const juce::Colour distance     { 0xff8fb8ff }; // I: distance compensation
    // SPECTRAIR module colours (same family as the ZYGOTE COMP palette).
    inline juce::Colour reduction    { 0xffef6f5e }; // ZRCS resonance reduction
    inline juce::Colour enhance      { 0xff62c6e4 }; // ZHRE spectral air
    inline juce::Colour harmonics    { 0xfff2d65e }; // ZHRE harmonic generator
    inline juce::Colour budget       { 0xffad86f5 }; // ZSB / ZSCI intelligence
    inline juce::Colour protect      { 0xff5fd394 }; // protections
    inline juce::Colour sidechain    { 0xff8fb8ff }; // sidechain
    inline const juce::Colour spectrumIn   { 0xff3c4652 }; // input spectrum fill
    inline const juce::Colour spectrumOut  { 0xffdfe5ec }; // output spectrum line
    inline juce::Colour meterLow     { 0xff4fbf8a };
    inline juce::Colour meterMid     { 0xffe2c24f };
    inline juce::Colour meterHigh    { 0xffe8615a };

    /** Module colours: the ZYGOTE palette, or one that stays distinct with red-green and blue-yellow colour
        blindness (Okabe and Ito 2008, brightened where needed for the dark background). Message thread only. */
    inline void setColourBlindSafe (bool safe)
    {
        auto pick = [safe] (juce::uint32 normal, juce::uint32 okabeIto) { return juce::Colour (safe ? okabeIto : normal); };
        reduction = pick (0xffef6f5e, 0xffe69f00);
        enhance   = pick (0xff62c6e4, 0xff56b4e9);
        harmonics = pick (0xfff2d65e, 0xfff0e442);
        budget    = pick (0xffad86f5, 0xffcc79a7);
        protect   = pick (0xff5fd394, 0xff1fbf95);
        sidechain = pick (0xff8fb8ff, 0xff7aa7ff);
        sibilance = pick (0xffad86f5, 0xffcc79a7);
        meterLow  = pick (0xff4fbf8a, 0xff56b4e9);
        meterMid  = pick (0xffe2c24f, 0xfff0e442);
        meterHigh = pick (0xffe8615a, 0xffd55e00);
    }
} // namespace colours

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Segoe UI", height, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font displayFont (float height)
{
    return juce::Font (juce::FontOptions ("Segoe UI Semibold", height, juce::Font::plain)).withExtraKerningFactor (0.06f);
}

/** Draws a recessed panel with a soft top highlight. */
inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 8.0f)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, corner);
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.035f), r.getX(), r.getY(),
                                juce::Colours::transparentWhite, r.getX(), r.getY() + r.getHeight() * 0.35f, false);
    g.setGradientFill (sheen);
    g.fillRoundedRectangle (r, corner);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
}

inline float gainToDb (float g) { return g > 1.0e-6f ? 20.0f * std::log10 (g) : -120.0f; }

} // namespace spectrair::ui

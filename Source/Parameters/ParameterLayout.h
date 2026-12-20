#pragma once

#include "Engine/EngineSettings.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace spectrair::params
{
/** Parameter IDs are part of the saved state and of the preset format: never rename them. */
namespace id
{
    // Resonance
    inline constexpr const char* depth = "depth";
    inline constexpr const char* sensitivity = "sensitivity";
    inline constexpr const char* detail = "detail";
    inline constexpr const char* selectivity = "selectivity";
    inline constexpr const char* attack = "attack";
    inline constexpr const char* release = "release";
    inline constexpr const char* maxCut = "maxCut";
    inline constexpr const char* lowHz = "lowHz";
    inline constexpr const char* highHz = "highHz";
    inline constexpr const char* tilt = "tilt";
    inline constexpr const char* detection = "detection";
    inline constexpr const char* deEss = "deEss";
    // Air & presence
    inline constexpr const char* midAir = "midAir";
    inline constexpr const char* highAir = "highAir";
    inline constexpr const char* density = "density";
    inline constexpr const char* excitation = "excitation";
    inline constexpr const char* ceiling = "ceiling";
    inline constexpr const char* dynamicEnhance = "dynamicEnhance";
    // Intelligence
    inline constexpr const char* budget = "budget";
    inline constexpr const char* character = "character";
    inline constexpr const char* transientProtection = "transientProtection";
    inline constexpr const char* sibilanceProtection = "sibilanceProtection";
    inline constexpr const char* amount = "amount";
    inline constexpr const char* mode = "mode";
    inline constexpr const char* quality = "quality";
    // Stereo
    inline constexpr const char* stereoMode = "stereoMode";
    inline constexpr const char* link = "link";
    // Sidechain
    inline constexpr const char* scMode = "scMode";
    inline constexpr const char* scAmount = "scAmount";
    inline constexpr const char* scHp = "scHp";
    inline constexpr const char* scLp = "scLp";
    // Output
    inline constexpr const char* mix = "mix";
    inline constexpr const char* output = "output";
    inline constexpr const char* gainMatch = "gainMatch";
    inline constexpr const char* monitor = "monitor";
    inline constexpr const char* drive = "drive";
    inline constexpr const char* bypass = "bypass";
} // namespace id

/** Version of the saved state (bumped when the meaning of a stored value changes). */
inline constexpr int kStateVersion = 1;

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

/** Parameters that presets neither store nor change (session- or monitoring-related). */
bool isExcludedFromPresets (const juce::String& parameterId);

/** Mode and quality names (parameter choice order). */
juce::StringArray modeNames();
juce::StringArray qualityNames();

/** Reads all parameters into EngineSettings (audio thread, lock-free: cached raw parameter pointers). */
class ParameterReader
{
public:
    explicit ParameterReader (juce::AudioProcessorValueTreeState& state);
    void read (EngineSettings& s) const noexcept;
    [[nodiscard]] QualityMode quality() const noexcept;
    [[nodiscard]] bool bypassed() const noexcept;

private:
    std::atomic<float>* p (const char* pid) const;
    juce::AudioProcessorValueTreeState& state;
    std::atomic<float>* depth, * sensitivity, * detail, * selectivity, * attack, * release, * maxCut, * lowHz, * highHz, * tilt,
        * detection, * deEss, * midAir, * highAir, * density, * excitation, * ceiling, * dynamicEnhance, * budget, * character,
        * transientProtection, * sibilanceProtection, * amount, * mode, * qualityP, * stereoMode, * link, * scMode, * scAmount,
        * scHp, * scLp, * mix, * output, * gainMatch, * monitor, * drive, * bypass;
};
} // namespace spectrair::params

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
    // v0.2
    inline constexpr const char* maxCutTilt = "maxCutTilt";
    inline constexpr const char* audible = "audible";
    inline constexpr const char* timbre = "timbre";
    inline constexpr const char* restore = "restore";
    inline constexpr const char* restoreAuto = "restoreAuto";
    inline constexpr const char* restoreHz = "restoreHz";
    inline constexpr const char* adaptiveLink = "adaptiveLink";
    inline constexpr const char* msDepth = "msDepth";
    inline constexpr const char* msAir = "msAir";
    inline constexpr const char* listenBand = "listenBand";
    inline constexpr const char* limiter = "limiter";
    inline constexpr const char* limiterCeiling = "limiterCeiling";
    // v0.3 (session: neither presets nor A/B change them)
    inline constexpr const char* useSong = "useSong";
    inline constexpr const char* matchAmount = "matchAmount";
    inline constexpr const char* matchRange = "matchRange";
    // v0.4 (session: neither presets nor A/B change them)
    inline constexpr const char* surroundLink = "surroundLink";
    inline constexpr const char* linkGroup = "linkGroup";
    inline constexpr const char* linkRole = "linkRole";
    inline constexpr const char* makeRoom = "makeRoom";
    inline constexpr const char* tonalFocus = "tonalFocus";    // in presets
    inline constexpr const char* learnedVoice = "learnedVoice"; // in presets; sessions of v0.3 load it switched off
    inline constexpr const char* surgicalBass = "surgicalBass"; // in presets
    inline constexpr const char* algorithm = "algorithm";       // session only; sessions of v0.4 and older load v0.4
    inline constexpr const char* deepRange = "deepRange";       // in presets
    inline constexpr const char* midAirHz = "midAirHz";         // in presets; user presets of v0.4 and older load 5 kHz
} // namespace id

/** Surround Link: how the channels of a layout with more than two share their analysis. */
enum class SurroundLink { All = 0, Pairs, Each };
/** Instances that talk: a group (0 = none, 1..8 = A..H) and a role in it. Leads are made room for, Supports make room
    for the Leads and are made room for by the Backgrounds, Backgrounds make room for both. */
enum class LinkRole { Lead = 0, Support, Background };
inline constexpr int kLinkGroups = 8;

/** Parameters of the six user bands: "band1On", "band1Hz", "band1Sens", "band1Depth", "band1Width", "band1Attack",
    "band1Release", ... band is 0-based. */
enum class BandParameter { On, Hz, Sens, Depth, Width, Attack, Release };
juce::String bandId (int band, BandParameter what);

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
    [[nodiscard]] LimiterMode limiter() const noexcept;
    [[nodiscard]] bool bypassed() const noexcept;
    [[nodiscard]] bool useSong() const noexcept;
    [[nodiscard]] double matchAmount() const noexcept;
    [[nodiscard]] double matchRange() const noexcept;
    [[nodiscard]] SurroundLink surroundLink() const noexcept;
    [[nodiscard]] int linkGroup() const noexcept;           // 0: off
    [[nodiscard]] LinkRole linkRole() const noexcept;
    [[nodiscard]] double makeRoom() const noexcept;         // 0..1

private:
    std::atomic<float>* p (const char* pid) const;
    juce::AudioProcessorValueTreeState& state;
    std::atomic<float>* depth, * sensitivity, * detail, * selectivity, * attack, * release, * maxCut, * lowHz, * highHz, * tilt,
        * detection, * deEss, * midAir, * highAir, * density, * excitation, * ceiling, * dynamicEnhance, * budget, * character,
        * transientProtection, * sibilanceProtection, * amount, * mode, * qualityP, * stereoMode, * link, * scMode, * scAmount,
        * scHp, * scLp, * mix, * output, * gainMatch, * monitor, * drive, * bypass, * maxCutTilt, * audible, * timbre, * restore,
        * restoreAuto, * restoreHz, * adaptiveLink, * msDepth, * msAir, * listenBand, * limiterP, * limiterCeiling, * useSongP,
        * matchAmountP, * matchRangeP, * surroundLinkP, * linkGroupP, * linkRoleP, * makeRoomP, * tonalFocusP, * learnedVoiceP,
        * surgicalBassP, * algorithmP, * deepRangeP, * midAirHzP;
    std::atomic<float>* bands[kNumBands][7];
};
} // namespace spectrair::params

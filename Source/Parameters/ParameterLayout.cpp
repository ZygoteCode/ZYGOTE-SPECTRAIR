#include "Parameters/ParameterLayout.h"

namespace spectrair::params
{
namespace
{
using Range = juce::NormalisableRange<float>;

juce::String percent (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
juce::String db1 (float v, int) { return juce::String (v, 1) + " dB"; }
juce::String ms (float v, int) { return v < 10.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms"; }
juce::String hz (float v, int) { return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; }
juce::String dbOct (float v, int) { return juce::String (v, 1) + " dB/oct"; }

std::unique_ptr<juce::AudioParameterFloat> pct (const char* pid, const char* name, float def, const char* group)
{
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid, 1 }, name, Range (0.0f, 1.0f, 0.001f), def,
                                                        juce::AudioParameterFloatAttributes().withLabel (group).withStringFromValueFunction (percent));
}

juce::String signedDb (float v, int) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }
juce::String octaves (float v, int) { return juce::String (v, 2) + " oct"; }
juce::String times (float v, int) { return "x " + juce::String (v, 2); }
/** Mid/Side balance: -1 Mid only, 0 both, +1 Side only. */
juce::String midSide (float v, int)
{
    if (std::abs (v) < 0.005f) return "both";
    if (v <= -0.995f) return "Mid only";
    if (v >= 0.995f) return "Side only";
    return (v < 0.0f ? "M +" : "S +") + juce::String (juce::roundToInt (std::abs (v) * 100.0f)) + " %";
}
constexpr const char* kBandSuffix[] = { "On", "Hz", "Sens", "Depth", "Width", "Attack", "Release" };

Range skewed (float lo, float hi, float centre)
{
    Range r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}
} // namespace

juce::String bandId (int band, BandParameter what) { return "band" + juce::String (band + 1) + kBandSuffix[(int) what]; }

juce::StringArray modeNames() { return { "Spectral Control", "Spectral Enhance", "Hybrid Intelligence", "Vocal Integrity", "Instrument", "Mix Bus", "Creative Spectral" }; }
juce::StringArray qualityNames() { return { "Eco", "Low Latency", "Balanced", "High Quality", "Ultra", "Zero Latency" }; }

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    using F = juce::AudioParameterFloat;
    using A = juce::AudioParameterFloatAttributes;
    // Resonance
    l.add (pct (id::depth, "Depth", 0.5f, "Resonance"));
    l.add (pct (id::sensitivity, "Sensitivity", 0.5f, "Resonance"));
    l.add (pct (id::detail, "Detail", 0.5f, "Resonance"));
    l.add (pct (id::selectivity, "Selectivity", 0.5f, "Resonance"));
    l.add (std::make_unique<F> (juce::ParameterID { id::attack, 1 }, "Attack", skewed (0.5f, 100.0f, 10.0f), 8.0f, A().withStringFromValueFunction (ms)));
    l.add (std::make_unique<F> (juce::ParameterID { id::release, 1 }, "Release", skewed (10.0f, 1000.0f, 150.0f), 120.0f, A().withStringFromValueFunction (ms)));
    l.add (std::make_unique<F> (juce::ParameterID { id::maxCut, 1 }, "Max Cut", Range (0.0f, 24.0f, 0.1f), 12.0f, A().withStringFromValueFunction (db1)));
    l.add (std::make_unique<F> (juce::ParameterID { id::lowHz, 1 }, "Low Limit", skewed (20.0f, 8000.0f, 300.0f), 80.0f, A().withStringFromValueFunction (hz)));
    l.add (std::make_unique<F> (juce::ParameterID { id::highHz, 1 }, "High Limit", skewed (200.0f, 20000.0f, 4000.0f), 18000.0f, A().withStringFromValueFunction (hz)));
    l.add (std::make_unique<F> (juce::ParameterID { id::tilt, 1 }, "Tilt", Range (-6.0f, 6.0f, 0.1f), 0.0f, A().withStringFromValueFunction (dbOct)));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::detection, 1 }, "Detection", juce::StringArray { "Soft", "Hard" }, 0));
    l.add (pct (id::deEss, "De-Ess", 0.0f, "Resonance"));
    // Air & presence
    l.add (pct (id::midAir, "Mid Air", 0.0f, "Air"));
    l.add (pct (id::highAir, "High Air", 0.0f, "Air"));
    l.add (pct (id::density, "Harmonic Density", 0.0f, "Air"));
    l.add (pct (id::excitation, "Excitation", 0.5f, "Air"));
    l.add (std::make_unique<F> (juce::ParameterID { id::ceiling, 1 }, "Enhancement Ceiling", Range (0.0f, 12.0f, 0.1f), 6.0f, A().withStringFromValueFunction (db1)));
    l.add (pct (id::dynamicEnhance, "Dynamic Enhancement", 0.7f, "Air"));
    // Intelligence
    l.add (pct (id::budget, "Spectral Budget", 0.6f, "Intelligence"));
    l.add (pct (id::character, "Character Preservation", 0.5f, "Intelligence"));
    l.add (pct (id::transientProtection, "Transient Protection", 0.5f, "Intelligence"));
    l.add (pct (id::sibilanceProtection, "Sibilance Protection", 0.6f, "Intelligence"));
    l.add (pct (id::amount, "Processing Amount", 1.0f, "Intelligence"));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::mode, 1 }, "Mode", modeNames(), 2));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::quality, 1 }, "Quality", qualityNames(), 2));
    // Stereo
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::stereoMode, 1 }, "Stereo Mode", juce::StringArray { "Left/Right", "Mid/Side" }, 0));
    l.add (pct (id::link, "Stereo Link", 1.0f, "Stereo"));
    // Sidechain
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::scMode, 1 }, "Sidechain", juce::StringArray { "Off", "Key", "Unmask" }, 0));
    l.add (pct (id::scAmount, "Sidechain Amount", 0.5f, "Sidechain"));
    l.add (std::make_unique<F> (juce::ParameterID { id::scHp, 1 }, "Sidechain HP", skewed (20.0f, 2000.0f, 200.0f), 20.0f, A().withStringFromValueFunction (hz)));
    l.add (std::make_unique<F> (juce::ParameterID { id::scLp, 1 }, "Sidechain LP", skewed (1000.0f, 20000.0f, 6000.0f), 20000.0f, A().withStringFromValueFunction (hz)));
    // Output
    l.add (pct (id::mix, "Mix", 1.0f, "Output"));
    l.add (std::make_unique<F> (juce::ParameterID { id::output, 1 }, "Output", Range (-24.0f, 24.0f, 0.1f), 0.0f, A().withStringFromValueFunction (db1)));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::gainMatch, 1 }, "Gain Match", false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::monitor, 1 }, "Monitor", juce::StringArray { "Output", "Delta", "Reduction Only", "Enhancement Only" }, 0));
    l.add (std::make_unique<F> (juce::ParameterID { id::drive, 1 }, "Detector Drive", Range (-24.0f, 24.0f, 0.1f), 0.0f, A().withStringFromValueFunction (db1)));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::bypass, 1 }, "Bypass", false));
    // Added in v0.2 (version hint 2; hosts keep the order of the v0.1 parameters).
    auto pct2 = [&l] (const char* pid, const char* name, float def) {
        l.add (std::make_unique<F> (juce::ParameterID { pid, 2 }, name, Range (0.0f, 1.0f, 0.001f), def, A().withStringFromValueFunction (percent)));
    };
    l.add (std::make_unique<F> (juce::ParameterID { id::maxCutTilt, 2 }, "Max Cut Tilt", Range (-6.0f, 6.0f, 0.1f), 0.0f, A().withStringFromValueFunction (dbOct)));
    pct2 (id::audible, "Audible Only", 1.0f);
    pct2 (id::timbre, "Timbre", 0.25f);
    pct2 (id::restore, "Restore", 0.0f);
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::restoreAuto, 2 }, "Restore Auto", true));
    l.add (std::make_unique<F> (juce::ParameterID { id::restoreHz, 2 }, "Restore From", skewed (4000.0f, 19500.0f, 11000.0f), 12000.0f, A().withStringFromValueFunction (hz)));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::adaptiveLink, 2 }, "Adaptive Link", true));
    l.add (std::make_unique<F> (juce::ParameterID { id::msDepth, 2 }, "M/S Depth", Range (-1.0f, 1.0f, 0.01f), 0.0f, A().withStringFromValueFunction (midSide)));
    l.add (std::make_unique<F> (juce::ParameterID { id::msAir, 2 }, "M/S Air", Range (-1.0f, 1.0f, 0.01f), 0.0f, A().withStringFromValueFunction (midSide)));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::listenBand, 2 }, "Listen Band", juce::StringArray { "Off", "1", "2", "3", "4", "5", "6" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::limiter, 2 }, "Output Protection", juce::StringArray { "Off", "Soft Clip", "True Peak" }, 0));
    l.add (std::make_unique<F> (juce::ParameterID { id::limiterCeiling, 2 }, "Protection Ceiling", Range (-12.0f, 0.0f, 0.1f), -1.0f, A().withStringFromValueFunction (db1)));
    // v0.3: the song profile and the match with a reference.
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::useSong, 3 }, "Use Song Profile", true));
    l.add (std::make_unique<F> (juce::ParameterID { id::matchAmount, 3 }, "Match Amount", Range (0.0f, 1.0f, 0.001f), 0.5f, A().withStringFromValueFunction (percent)));
    l.add (std::make_unique<F> (juce::ParameterID { id::matchRange, 3 }, "Match Range", Range (1.0f, 12.0f, 0.1f), 6.0f, A().withStringFromValueFunction (db1)));
    // v0.4: surround layouts and instances that talk.
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::surroundLink, 4 }, "Surround Link",
                                                         juce::StringArray { "All Channels", "Mirrored Pairs", "Each Channel" }, 1));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::linkGroup, 4 }, "Link Group",
                                                         juce::StringArray { "Off", "A", "B", "C", "D", "E", "F", "G", "H" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::linkRole, 4 }, "Link Role",
                                                         juce::StringArray { "Lead", "Support", "Background" }, 2));
    l.add (std::make_unique<F> (juce::ParameterID { id::makeRoom, 4 }, "Make Room", Range (0.0f, 1.0f, 0.001f), 0.5f, A().withStringFromValueFunction (percent)));
    l.add (std::make_unique<F> (juce::ParameterID { id::tonalFocus, 4 }, "Tonal Focus", Range (0.0f, 1.0f, 0.001f), 0.0f, A().withStringFromValueFunction (percent)));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::learnedVoice, 4 }, "Learned Voice Detector", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::surgicalBass, 4 }, "Surgical Bass", false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::algorithm, 5 }, "Algorithm",
                                                         juce::StringArray { "v0.4", "v0.5", "v0.6" }, 2)); // sessions store the index
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::deepRange, 5 }, "Deep Range", false));
    Range focus (3000.0f, 10000.0f, 10.0f);
    focus.setSkewForCentre (5500.0f);
    l.add (std::make_unique<F> (juce::ParameterID { id::midAirHz, 5 }, "Mid Air Focus", focus, 7000.0f, A().withStringFromValueFunction (hz)));
    const float centres[kNumBands] = { 120.0f, 350.0f, 1000.0f, 2500.0f, 5000.0f, 10000.0f };
    for (int b = 0; b < kNumBands; ++b)
    {
        const auto name = "Band " + juce::String (b + 1) + " ";
        auto add = [&] (BandParameter what, const char* label, Range range, float def, juce::String (*text) (float, int)) {
            l.add (std::make_unique<F> (juce::ParameterID { bandId (b, what), 2 }, name + label, range, def, A().withStringFromValueFunction (text)));
        };
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { bandId (b, BandParameter::On), 2 }, name + "On", false));
        add (BandParameter::Hz, "Frequency", skewed (20.0f, 20000.0f, 1000.0f), centres[b], hz);
        add (BandParameter::Sens, "Sensitivity", Range (-12.0f, 12.0f, 0.1f), 0.0f, signedDb);
        add (BandParameter::Depth, "Depth", Range (0.0f, 2.0f, 0.01f), 1.0f, percent);
        add (BandParameter::Width, "Width", skewed (0.1f, 4.0f, 1.0f), 1.0f, octaves);
        add (BandParameter::Attack, "Attack", skewed (0.25f, 4.0f, 1.0f), 1.0f, times);
        add (BandParameter::Release, "Release", skewed (0.25f, 4.0f, 1.0f), 1.0f, times);
    }
    return l;
}

bool isExcludedFromPresets (const juce::String& pid)
{
    return pid == id::bypass || pid == id::monitor || pid == id::quality || pid == id::gainMatch || pid == id::listenBand
           || pid == id::limiter || pid == id::limiterCeiling || pid == id::useSong || pid == id::matchAmount || pid == id::matchRange
           || pid == id::surroundLink || pid == id::linkGroup || pid == id::linkRole || pid == id::makeRoom || pid == id::algorithm;
}

ParameterReader::ParameterReader (juce::AudioProcessorValueTreeState& s) : state (s)
{
    depth = p (id::depth); sensitivity = p (id::sensitivity); detail = p (id::detail); selectivity = p (id::selectivity);
    attack = p (id::attack); release = p (id::release); maxCut = p (id::maxCut); lowHz = p (id::lowHz); highHz = p (id::highHz);
    tilt = p (id::tilt); detection = p (id::detection); deEss = p (id::deEss);
    midAir = p (id::midAir); highAir = p (id::highAir); density = p (id::density); excitation = p (id::excitation);
    ceiling = p (id::ceiling); dynamicEnhance = p (id::dynamicEnhance);
    budget = p (id::budget); character = p (id::character); transientProtection = p (id::transientProtection);
    sibilanceProtection = p (id::sibilanceProtection); amount = p (id::amount); mode = p (id::mode); qualityP = p (id::quality);
    stereoMode = p (id::stereoMode); link = p (id::link);
    scMode = p (id::scMode); scAmount = p (id::scAmount); scHp = p (id::scHp); scLp = p (id::scLp);
    mix = p (id::mix); output = p (id::output); gainMatch = p (id::gainMatch); monitor = p (id::monitor); drive = p (id::drive);
    bypass = p (id::bypass);
    maxCutTilt = p (id::maxCutTilt); audible = p (id::audible); timbre = p (id::timbre); restore = p (id::restore);
    restoreAuto = p (id::restoreAuto); restoreHz = p (id::restoreHz); adaptiveLink = p (id::adaptiveLink); msDepth = p (id::msDepth);
    msAir = p (id::msAir); listenBand = p (id::listenBand); limiterP = p (id::limiter); limiterCeiling = p (id::limiterCeiling);
    useSongP = p (id::useSong); matchAmountP = p (id::matchAmount); matchRangeP = p (id::matchRange);
    surroundLinkP = p (id::surroundLink); linkGroupP = p (id::linkGroup); linkRoleP = p (id::linkRole); makeRoomP = p (id::makeRoom);
    tonalFocusP = p (id::tonalFocus); learnedVoiceP = p (id::learnedVoice); surgicalBassP = p (id::surgicalBass);
    algorithmP = p (id::algorithm); deepRangeP = p (id::deepRange); midAirHzP = p (id::midAirHz);
    for (int b = 0; b < kNumBands; ++b)
        for (int i = 0; i < 7; ++i)
        {
            bands[b][i] = state.getRawParameterValue (bandId (b, (BandParameter) i));
            jassert (bands[b][i] != nullptr);
        }
}

std::atomic<float>* ParameterReader::p (const char* pid) const
{
    auto* v = state.getRawParameterValue (pid);
    jassert (v != nullptr);
    return v;
}

void ParameterReader::read (EngineSettings& s) const noexcept
{
    auto v = [] (const std::atomic<float>* a) { return (double) a->load (std::memory_order_relaxed); };
    auto i = [] (const std::atomic<float>* a) { return juce::roundToInt (a->load (std::memory_order_relaxed)); };
    s.depth = v (depth); s.sensitivity = v (sensitivity); s.detail = v (detail); s.selectivity = v (selectivity);
    s.attackMs = v (attack); s.releaseMs = v (release); s.maxCutDb = v (maxCut); s.lowHz = v (lowHz); s.highHz = v (highHz);
    s.tiltDbPerOct = v (tilt); s.detection = (DetectionMode) i (detection); s.deEss = v (deEss);
    s.midAir = v (midAir); s.highAir = v (highAir); s.harmonicDensity = v (density); s.excitation = v (excitation);
    s.enhanceCeilingDb = v (ceiling); s.dynamicEnhance = v (dynamicEnhance);
    s.spectralBudget = v (budget); s.characterPreservation = v (character); s.transientProtection = v (transientProtection);
    s.sibilanceProtection = v (sibilanceProtection); s.amount = v (amount); s.mode = (ProcessingMode) i (mode);
    s.quality = (QualityMode) i (qualityP);
    s.stereo = (StereoMode) i (stereoMode); s.link = v (link);
    s.sidechain = (SidechainMode) i (scMode); s.sidechainAmount = v (scAmount); s.sidechainHpHz = v (scHp); s.sidechainLpHz = v (scLp);
    s.mix = v (mix); s.outputDb = v (output); s.gainMatch = v (gainMatch) > 0.5; s.monitor = (MonitorMode) i (monitor);
    s.inputDriveDb = v (drive);
    s.maxCutTiltDbPerOct = v (maxCutTilt); s.audibleOnly = v (audible); s.timbre = v (timbre);
    s.tonalFocus = v (tonalFocusP);
    s.learnedGate = v (learnedVoiceP) > 0.5;
    s.surgicalBass = v (surgicalBassP) > 0.5;
    s.algorithm = 4 + std::clamp ((int) std::lround (v (algorithmP)), 0, 2);
    s.deepRange = v (deepRangeP) > 0.5;
    s.midAirHz = v (midAirHzP);
    s.restore = v (restore); s.restoreAuto = v (restoreAuto) > 0.5; s.restoreHz = v (restoreHz);
    s.adaptiveLink = v (adaptiveLink) > 0.5; s.msDepth = v (msDepth); s.msAir = v (msAir); s.listenBand = i (listenBand);
    s.limiter = (LimiterMode) i (limiterP); s.limiterCeilingDb = v (limiterCeiling);
    for (int b = 0; b < kNumBands; ++b)
    {
        auto& band = s.bands[(std::size_t) b];
        band = { v (bands[b][0]) > 0.5, v (bands[b][1]), v (bands[b][2]), v (bands[b][3]), v (bands[b][4]), v (bands[b][5]), v (bands[b][6]) };
    }
}

LimiterMode ParameterReader::limiter() const noexcept { return (LimiterMode) juce::roundToInt (limiterP->load (std::memory_order_relaxed)); }

QualityMode ParameterReader::quality() const noexcept { return (QualityMode) juce::roundToInt (qualityP->load (std::memory_order_relaxed)); }
bool ParameterReader::bypassed() const noexcept { return bypass->load (std::memory_order_relaxed) > 0.5f; }
bool ParameterReader::useSong() const noexcept { return useSongP->load (std::memory_order_relaxed) > 0.5f; }
double ParameterReader::matchAmount() const noexcept { return matchAmountP->load (std::memory_order_relaxed); }
double ParameterReader::matchRange() const noexcept { return matchRangeP->load (std::memory_order_relaxed); }
SurroundLink ParameterReader::surroundLink() const noexcept { return (SurroundLink) std::clamp ((int) std::lround (surroundLinkP->load (std::memory_order_relaxed)), 0, 2); }
int ParameterReader::linkGroup() const noexcept { return std::clamp ((int) std::lround (linkGroupP->load (std::memory_order_relaxed)), 0, kLinkGroups); }
LinkRole ParameterReader::linkRole() const noexcept { return (LinkRole) std::clamp ((int) std::lround (linkRoleP->load (std::memory_order_relaxed)), 0, 2); }
double ParameterReader::makeRoom() const noexcept { return makeRoomP->load (std::memory_order_relaxed); }
} // namespace spectrair::params

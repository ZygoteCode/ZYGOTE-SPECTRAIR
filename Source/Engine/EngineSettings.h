#pragma once

#include <array>

namespace spectrair
{
enum class ProcessingMode : int { SpectralControl = 0, SpectralEnhance, Hybrid, VocalIntegrity, Instrument, MixBus, Creative };
/** ZeroLatency: filters driven by the analysis instead of the spectral path (ZRCS/DynamicBank.h). */
enum class QualityMode : int { Eco = 0, LowLatency, Balanced, HighQuality, Ultra, ZeroLatency };
inline constexpr int kNumQualityModes = 6;
enum class StereoMode : int { LeftRight = 0, MidSide };
enum class MonitorMode : int { Output = 0, Delta, ReductionOnly, EnhancementOnly };
enum class SidechainMode : int { Off = 0, Key, Unmask };
enum class DetectionMode : int { Soft = 0, Hard };
enum class LimiterMode : int { Off = 0, SoftClip, TruePeak };

/** One user band: a bell over frequency that changes how the detector and the cut behave around it. */
struct BandSettings
{
    bool on = false;
    double hz = 1000.0;
    double sensDb = 0.0;       // -12..12 dB off the threshold (positive: more sensitive)
    double depth = 1.0;        // 0..2 x the cut
    double widthOct = 1.0;     // 0.1..4 octaves at half height (focus)
    double attack = 1.0;       // 0.25..4 x the global attack
    double release = 1.0;      // 0.25..4 x the global release
    bool operator== (const BandSettings&) const = default;
};
inline constexpr int kNumBands = 6;
using BandArray = std::array<BandSettings, (std::size_t) kNumBands>;

/** Every user-facing control of the engine, in physical units. The plugin maps its parameters here;
    the offline renderer sets them by name. Defaults = a neutral, gentle Hybrid setting. */
struct EngineSettings
{
    // --- Resonance (ZRCS) ---
    double depth = 0.5;            // 0..1: fraction of the excess above threshold that is removed
    double sensitivity = 0.5;      // 0..1: threshold on the peak excess, 9 dB (0) .. 1.5 dB (1)
    double detail = 0.5;           // 0..1: width of what counts as one resonance, broad (0) .. narrow (1)
    double selectivity = 0.5;      // 0..1: weight of persistent (stationary) over instantaneous excess
    double attackMs = 8.0;         // reduction attack at 1 kHz (faster above, slower below)
    double releaseMs = 120.0;      // reduction release at 1 kHz
    double maxCutDb = 12.0;        // ceiling of the reduction at 1 kHz
    double maxCutTiltDbPerOct = 0.0; // tilt of that ceiling (positive: deeper cuts allowed above 1 kHz)
    BandArray bands {};            // user bands
    int listenBand = 0;            // 1..6: hear only what is removed inside that band, 0: off
    double lowHz = 80.0;           // processing range
    double highHz = 18000.0;
    double tiltDbPerOct = 0.0;     // detection sensitivity tilt around 1 kHz (positive = more sensitive above)
    double deEss = 0.0;            // 0..1, sibilance-sensitive broadband attenuation of 4-11 kHz on sibilant frames
    DetectionMode detection = DetectionMode::Soft;

    // --- Air & presence (ZHRE / ZAPEI) ---
    double midAir = 0.0;           // 0..1, presence region lift (around 5 kHz)
    double highAir = 0.0;          // 0..1, air shelf (above about 10 kHz)
    double harmonicDensity = 0.0;  // 0..1, band-limited harmonic generation amount
    double excitation = 0.5;       // 0..1, drive of the harmonic generator
    double timbre = 0.25;          // 0..1, odd (0) to even (1) harmonics; 0.25 is the v0.1 shaper
    double restore = 0.0;          // 0..1, content generated above the cutoff of band-limited recordings
    bool restoreAuto = true;       // true: use the detected cutoff; false: restoreHz
    double restoreHz = 12000.0;
    double enhanceCeilingDb = 6.0; // maximum spectral lift at any frequency
    double dynamicEnhance = 0.7;   // 0..1, how strongly the lift follows the level law (quiet detail up, loud peaks less)

    // --- Global intelligence (ZSCI / ZSB) ---
    double audibleOnly = 1.0;             // 0..1: how much inaudible (masked) resonances are left alone
    double tonalFocus = 0.0;              // 0..1 (v0.4): cut only the sustained (tonal) part of each bin, not hits and noise
    bool learnedGate = true;              // v0.4: on voices, the learned detector weighs the cuts of the rules (Engine/ZLD)
    bool surgicalBass = false;            // v0.4: below 250 Hz, cuts by bells that follow the long analysis (narrow, deeper)
    int algorithm = 6;                    // 4: exactly the engine of v0.4 (sessions of v0.4 and older), 5: of v0.5, 6: v0.6 (Restore)
    bool deepRange = false;               // v0.5: above 50 % Depth removes the whole excess of what passes the threshold
    double midAirHz = 7000.0;             // v0.5 (algorithm 5): centre of Mid Air; 5000 = presence, as in v0.4
    double spectralBudget = 0.6;          // 0..1, allowed total transformation (1 = unlimited)
    double characterPreservation = 0.5;   // 0..1
    double transientProtection = 0.5;     // 0..1
    double sibilanceProtection = 0.6;     // 0..1, keeps enhancement and harmonics off sibilant frames
    double amount = 1.0;                  // 0..1, global processing amount
    ProcessingMode mode = ProcessingMode::Hybrid;
    QualityMode quality = QualityMode::Balanced;

    // --- Stereo ---
    StereoMode stereo = StereoMode::LeftRight;
    double link = 1.0;             // 0..1, shared analysis between channels
    bool adaptiveLink = true;      // L/R: link raised towards 1 where the channels are coherent (image kept)
    double msDepth = 0.0;          // Mid/Side only: -1 cuts in the Mid only, 0 both, +1 Side only
    double msAir = 0.0;            // Mid/Side only: same for air and harmonics

    // --- Sidechain ---
    SidechainMode sidechain = SidechainMode::Off;
    double sidechainAmount = 0.5;  // 0..1
    double sidechainHpHz = 20.0;
    double sidechainLpHz = 20000.0;

    // --- Output ---
    double mix = 1.0;              // 0..1 dry/wet
    double outputDb = 0.0;
    bool gainMatch = false;        // level-matched output (A/B at equal loudness)
    MonitorMode monitor = MonitorMode::Output;
    double inputDriveDb = 0.0;     // detector drive (affects analysis only)
    LimiterMode limiter = LimiterMode::Off; // output protection; TruePeak adds latency (needs prepare())
    double limiterCeilingDb = -1.0;         // dBTP (soft clip: dBFS)

    // --- Research switch (not a plugin parameter) ---
    bool coordination = true;      // false: ZSCI rules and ZSB budget off = "two processors in series" (validation test 11.5 C)
    bool fixedConfirmation = true; // research switch: long-term bumps lower the threshold and the protections
    bool formantProtection = true; // research switch: tracked-formant protection (Vocal Integrity, Hybrid)
    bool wideDetection = true;     // research switch: wide-scale (multi-scale) resonance evidence
    bool eventPersistence = true;  // research switch: persistence advances with programme presence (holds in gaps)
    bool noteProfile = true;       // long-term comparison of different notes (body and room resonances)
};
} // namespace spectrair

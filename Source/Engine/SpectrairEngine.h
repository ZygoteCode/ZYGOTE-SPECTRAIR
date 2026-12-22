#pragma once

#include "DSP/Analysis/StftProcessor.h"
#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Fft.h"
#include "DSP/Dynamics/TruePeakLimiter.h"
#include "DSP/Filtering/Biquad.h"
#include "DSP/Metering/Loudness.h"
#include "Engine/Channels.h"
#include "Engine/EngineSettings.h"
#include "Engine/LearnCollector.h"
#include "Engine/SongProfile.h"
#include "Engine/ZAPE/FormantTracker.h"
#include "Engine/ZAPE/MaskingModel.h"
#include "Engine/ZAPE/SpectralAnalyzer.h"
#include "Engine/ZHRE/BandRestorer.h"
#include "Engine/ZHRE/HarmonicExciter.h"
#include "Engine/ZLINK/LinkBoard.h"
#include "Engine/ZLD/LearnedDetector.h"
#include "Engine/ZRM/SpectrumAverage.h"
#include "Engine/ZRM/ToneMatch.h"
#include "Engine/ZRCS/BandCurves.h"
#include "Engine/ZRCS/DynamicBank.h"
#include "Engine/ZTCE/GainSmoother.h"
#include "Engine/ZTCE/TonalMask.h"

#include <array>
#include <atomic>
#include <complex>
#include <vector>

namespace spectrair
{
/** Per-frame state of the engine, for meters, the GUI spectrum display and offline telemetry.
    Written by the audio thread once per STFT frame (plain data; the plugin copies it to the GUI). */
struct FrameTelemetry
{
    float meanReductionDb = 0.0f;   // energy-weighted mean reduction, all channels
    float maxReductionDb = 0.0f;
    float meanEnhanceDb = 0.0f;     // energy-weighted mean spectral lift
    float exciterLevelDb = -120.0f; // generated harmonics relative to the signal
    float transient = 0.0f;
    float sibilance = 0.0f;
    float budgetCost = 0.0f;        // J
    float budgetLimit = 0.0f;       // J_max
    float lambdaReduction = 1.0f;
    float lambdaEnhance = 1.0f;
    float brightnessDb = 0.0f;
};

/** Z-SPECTRA engine: ZAPE analysis -> ZRCE/ZRCS reduction targets, ZHRE/ZAPEI enhancement targets ->
    ZSCI coordination -> ZSB budget -> ZTCE smoothing -> STFT gain application, then the band-limited
    harmonic generator, stereo decoding, latency-compensated dry/wet mix, output and monitoring.
    Mono, stereo and discrete layouts up to 16 channels (9.1.6): with more than two channels, setChannelRoles() groups
    them (one analysis and one cut per group) and leaves the LFE untouched.
    JUCE-independent. prepare() allocates; process() is real-time safe. */
class SpectrairEngine final : private StftProcessor::Client
{
public:
    static constexpr int kMaxChannels = spectrair::kMaxChannels;

    void prepare (double sampleRate, int maxBlockSize, int numChannels, QualityMode quality, LimiterMode limiter = LimiterMode::Off);
    void reset() noexcept;

    /** More than two channels: the group, the processing and the loudness weight of each (see ChannelRole). Call after
        prepare() and before process(); prepare() resets every channel to group 0, processed, weight 1. Groups must be
        numbered from 0 without gaps. Mono and stereo ignore the groups. */
    void setChannelRoles (const ChannelRole* roles, int numChannels) noexcept;
    [[nodiscard]] int channelGroups() const noexcept { return groupCount; }

    /** Settings are copied on the audio thread before each block (quality changes need prepare()). */
    void setSettings (const EngineSettings& s) noexcept;

    /** In-place processing. sidechain may be nullptr (then the sidechain mode has no effect). */
    void process (float* const* io, int numChannels, int numSamples, const float* const* sidechain = nullptr, int sidechainChannels = 0) noexcept;

    [[nodiscard]] int latencySamples() const noexcept { return latency; }
    [[nodiscard]] QualityMode preparedQuality() const noexcept { return quality; }
    [[nodiscard]] LimiterMode preparedLimiter() const noexcept { return limiterMode; }
    [[nodiscard]] int fftSize() const noexcept { return stft.fftSize(); }
    [[nodiscard]] int hopSize() const noexcept { return stft.hopSize(); }
    [[nodiscard]] const FrameTelemetry& telemetry() const noexcept { return tel; }
    [[nodiscard]] long long framesProcessed() const noexcept { return frameCount; }

    /** Display curves of the last frame (numBins values each): linked input level (dB), applied
        reduction and lift (dB, channel 0). Read by the plugin on the audio thread to fill its GUI FIFO. */
    [[nodiscard]] const float* displayInputDb() const noexcept { return analyzerLinked.levelDb(); }
    [[nodiscard]] const float* displayReductionDb() const noexcept { return appliedReduction[0].data(); }
    [[nodiscard]] const float* displayEnhanceDb() const noexcept { return appliedEnhance[0].data(); }
    [[nodiscard]] int numBins() const noexcept { return stft.numBins(); }
    /** Diagnostics (research tools, tests): the linked analysis and the target reduction of channel 0. */
    [[nodiscard]] const SpectralAnalyzer& linkedAnalysis() const noexcept { return analyzerLinked; }
    /** The long low-band analyser (below about 500-2500 Hz, by quality). */
    [[nodiscard]] const SpectralAnalyzer& lowBandAnalysis() const noexcept { return analyzerLow; }
    [[nodiscard]] const float* targetReductionDb() const noexcept { return targetReduction[0].data(); }
    [[nodiscard]] const FormantTracker& formantTracker() const noexcept { return formants; }
    [[nodiscard]] const BandRestorer& bandRestorer() const noexcept { return restorer; }
    [[nodiscard]] double sampleRate() const noexcept { return fs; }

    /** Loudness of the input (delayed like the output) and of the output, after the limiter. */
    [[nodiscard]] const LoudnessMeter& inputLoudness() const noexcept { return meterIn; }
    [[nodiscard]] const LoudnessMeter& outputLoudness() const noexcept { return meterOut; }
    void resetLoudness() noexcept { meterIn.reset(); meterOut.reset(); }
    /** Gain of the output limiter now (1: idle). */
    [[nodiscard]] float limiterGain() const noexcept { return limiterMode == LimiterMode::TruePeak ? limiter.currentGain() : 1.0f; }
    /** LEARN: start on any thread; collect runs on the audio thread; read the suggestion once finished(). */
    [[nodiscard]] LearnCollector& learn() noexcept { return learnCollector; }

    /** Song profile (between two calls of process()). Learning listens to everything from startSong() on and changes
        nothing in the sound; captureSong() copies what is known so far. useSong() hands over a finished profile
        (copied; nullptr or an empty one: the evidence is gathered on the fly again). */
    void startSong() noexcept;
    void stopSong() noexcept;
    [[nodiscard]] bool learningSong() const noexcept { return songLearning; }
    /** Seconds of programme heard while learning (pauses do not count). */
    [[nodiscard]] double songSeconds() const noexcept { return songFrames / analysisRate; }
    void captureSong (SongProfile& out) const noexcept;
    void useSong (const SongProfile* profile) noexcept;
    [[nodiscard]] bool songInUse() const noexcept { return songApplied; }

    /** The match with a reference (between two calls of process()): a curve from designToneMatch(), reached within 2 s,
        at once before anything has been processed since reset(). Applied to what is heard at the output (Output, Delta). */
    void setToneMatch (const ToneMatchCurve& curve) noexcept;

    /** The inputs of the learned detector for the last analysed frame (research: Research/Experiments/v04_learned.py):
        LearnedDetector::kBands x kFeatures values. */
    void learnedFeatures (float* out) const noexcept { learned.features (analyzerLinked, analyzerLow, formants, voiceShare, targetReduction[0].data(), out); }

    /** Instances that talk (between two calls of process()): the combined spectrum of the instances this one makes room
        for, on LinkBoard's grid (dBFS per Hz), or nullptr when none is heard; amount 0..1 (Make Room). It works like the
        sidechain's Unmask rule, on the processed channels. */
    void setLinkKey (const float* levelDb, const float* floorDb, double amount) noexcept;
    /** The spectrum of this instance's input (all processed channels) on LinkBoard's grid, for the board. */
    void linkSpectrum (float* densityDb, float* floorDb) const noexcept;

    /** FFT order and overlap of a quality mode at a sample rate (sizes scale with the rate). */
    static void qualityGeometry (QualityMode q, double sampleRate, int& fftOrder, int& overlap) noexcept;
    /** Latency of a quality mode at a sample rate: STFT plus the harmonic generator's filters. */
    [[nodiscard]] static int latencyFor (QualityMode q, double sampleRate) noexcept;
    /** The long (alias-free) filters of the harmonic generator cost 0.7 ms: not in the fast modes. */
    [[nodiscard]] static bool longExciterFilters (QualityMode q) noexcept { return q != QualityMode::Eco && q != QualityMode::LowLatency && q != QualityMode::ZeroLatency; }

    /** Long low-band analysis: FFT size and the band (Hz) it adds its cuts to: fully below f1, fading out up to f2. */
    [[nodiscard]] int lowBandFftSize() const noexcept { return lowFft.size(); }
    [[nodiscard]] double lowBandF1() const noexcept { return lowF1; }
    [[nodiscard]] double lowBandF2() const noexcept { return lowF2; }

private:
    void processFrame (std::complex<float>* const* synthesis, int numSynthesis,
                       const std::complex<float>* const* analysis, int numAnalysis, int numBins) noexcept override;
    /** ZAPE .. ZSB for the frame whose power spectra are in powerOwn / powerLinked / powerSidechain: fills the
        targets, the air scale, the generator's gain target and the budget. */
    void analyseFrame (const std::complex<float>* const* spectra, int numChannels, int numBins, bool haveSidechain) noexcept;
    /** Eco analyses every other frame; an onset in between is analysed at once. */
    [[nodiscard]] bool analysisDue (int numBins) noexcept;
    void trackFormants (int numChannels, bool keyed, double drive) noexcept;
    void computeBudget (int numChannels, int numBins) noexcept;
    /** ZTCE: smooths the scaled targets into appliedReduction / appliedEnhance; returns true when the second channel
        is a copy of the first. */
    bool smoothTargets (int numChannels, int numBins) noexcept;
    /** One piece of audio (numChannels, run <= the block size) through the main path, in place; `monitored` receives
        the second version when something else than the output is being heard. */
    void mainPath (float* const* piece, int numChannels, int run, const float* sidechain) noexcept;
    void runLowBandAnalysis (int numChannels, bool keyed, double drive, double detail, double persistTau, double melodic) noexcept;
    void applySong (bool use) noexcept;
    /** Zero Latency: the short analysis of this very frame, and what it adds to the targets of the long one. */
    void analyseMoment (int numChannels) noexcept;
    void bridge() noexcept;
    void rememberAudibility (const SpectralAnalyzer& a, const float* weight, std::vector<float>& memory) const noexcept;
    /** Zero Latency with a known song: the filters start where the first note needs them. */
    void primeKnown (int numChannels) noexcept;
    void mapLowKnown() noexcept;
    void blendLowBand (float* reduction) const noexcept;

    double fs = 48000.0;
    int maxChannels = 2, latency = 0, exciterDelay = 0;
    QualityMode quality = QualityMode::Balanced;
    EngineSettings settings {};
    StftProcessor stft;
    SpectralAnalyzer analyzerLinked, analyzerSidechain;
    std::array<SpectralAnalyzer, kMaxChannels> analyzerOwn;
    std::array<GainSmoother, kMaxChannels> smoothReduction, smoothEnhance;
    bool smoothersEqual = true;                      // linked channels: the second one is a copy
    bool targetsEqual = true;                        // the last analysis gave both channels the same targets
    // Adaptive CPU: frames without an analysis keep the targets (Eco), silence rests altogether.
    int analysisStride = 1, sinceAnalysis = 0;
    double analysisRate = 93.75, silencePower = 0.0, silentFor = 0.0;
    std::array<double, 4> onsetBands {};
    std::array<int, 5> onsetEdges {};
    std::array<std::vector<float>, kMaxChannels> targetReduction, targetEnhance, appliedReduction, appliedEnhance, powerOwn;
    std::vector<float> powerLinked, powerSidechain, scratch, linkedReduction, confirmedFixed;
    FormantTracker formants;                         // character preservation in Vocal Integrity / Hybrid
    RealFft formantFft;
    std::vector<float> formantWindow, formantPower;
    std::vector<float> formantMask, formantMaskLow;  // the protection on the main and on the long analysis' bins
    bool formantMode = false;
    double voiceShare = 0.0, aVoice = 0.0;           // how far the source counts as a voice, over the last seconds
    // Song profile: the one in use (if any), and what is being learned.
    SongProfile song;
    SpectrumAverage songSpectrum;                    // the song's long-term spectrum, while it is learned
    std::vector<float> spectrumPower;
    ToneMatchEq toneMatch;
    bool songLoaded = false, songApplied = false, songLearning = false, songKeyed = false;
    double songFrames = 0.0, songHf = 0.0, songVoice = 0.0;
    int maskingEvery = 1, maskingCounter = 0;        // the masking model needs no more than ~200 frames per second
    MaskingModel masking, maskingLow;                // audibility of the detected resonances
    std::vector<float> evidence, evidenceLow;
    // Adaptive link: smoothed cross- and auto-spectra of the two channels (coherence per bin).
    std::vector<float> crossRe, crossIm, autoA, autoB, linkPerBin;
    double aCoherence = 0.0;
    std::vector<HarmonicExciter> exciters;          // one per pair of channels (allocated in prepare)
    int exciterPairs = 0;
    // Surround: the role of each channel, how many link groups there are, the power of the group being analysed.
    std::array<ChannelRole, kMaxChannels> roles {};
    int groupCount = 1, preparedOwn = 2;
    std::vector<float> groupPower;
    // Instances that talk: the combined spectrum of the ones this instance makes room for, and where each bin falls on
    // the board's grid.
    std::array<float, LinkBoard::kPoints> linkLevel {}, linkFloor {};
    double linkAmount = 0.0, linkPeak = -300.0;
    bool linkHeard = false;
    std::vector<float> linkBinPosition;
    // De-Ess: the broadband depth the last analysis asked for, the one applied now (instant attack, 25 ms release), and
    // its shape over the bins (band and Low / High Limit).
    double deEssTarget = 0.0, deEssLevel = 0.0, aDeEssRelease = 0.0, aDeEssRelease5 = 0.0, deEssLowHz = -1.0, deEssHighHz = -1.0;
    // Tonal Focus: the share of each bin that is sustained content (from the linked spectrum), while it is asked for.
    TonalMask tonal;
    bool tonalRunning = false;
    LearnedDetector learned;
    // Surgical bass (v0.4): below 250 Hz the cuts come from bells that follow the long low-band analysis (a bin of 5.9 Hz at
    // 48 kHz instead of 23.4), the main path taking over up to 400 Hz.
    static constexpr double kBellsFullHz = 250.0, kBellsEndHz = 400.0;
    DynamicBank lowBank;
    GainSmoother lowSmoother;                       // the same attack and release as the main cuts
    std::vector<float> lowBellCurve, lowBellZero, lowBellRealised, lowBellWeight, mainLowShare;
    std::vector<float> learnedInput, learnedBand;
    std::vector<float> deEssShape;
    // Zero Latency (and since v0.4 Low Latency): the bells follow the curves; the STFT only analyses. Low Latency delays
    // the audio that goes into the bells by its latency (bellDelay).
    bool zeroLatency = false;
    int bellDelay = 0;
    DelayLine bellInput;
    DynamicBank bank;
    // Its analysis is half a window (21 ms) behind the sound. Two things make up for that whenever a sound begins:
    // what is known about a place stays in the filter between two notes (`known`), and a second, short analysis
    // reports new resonances until the long one has caught up (`bridge`). While a sound goes on, neither does anything.
    SpectralAnalyzer analyzerFast;
    RealFft fastFft;
    std::vector<float> fastWindow, fastPower, fastReduction, fastMask, fastBlend, bridgeWeight;
    std::vector<int> fastToMain, mainToFast;              // nearest main bin of each short one; short bin below each main one
    std::vector<float> mainToFastFraction, mainBlend;     // position between it and the next one; fastBlend on the main bins
    std::vector<float> knownReduction, lowKnown, lowKnownMapped, audibleMemory, audibleMemoryLow;
    // The evidence of the short analysis and the bridge only matter while the long analysis lags behind a new sound: they
    // run for kBridgeFrames frames after a rise of 3 dB in one of six bands of the short spectrum (300 Hz to 16 kHz: below,
    // too few bins to tell a note from the chance of noise). In between, the short analysis only follows the levels
    // (SpectralAnalyzer::track) and the filters hold what is known (v0.4).
    static constexpr int kBridgeFrames = 6, kFastBands = 6;
    std::array<double, kFastBands> fastBands {}, fastBandsBefore {};
    std::array<int, kFastBands + 1> fastBandEdges {};
    int bridgeHold = 0;
    bool fastActive = true;
    std::vector<float> overlay;                      // the larger of the two, on the main bins
    std::array<float, kMaxChannels> overlayShare {};
    bool primePending = false;
    BandCurves curvesFast;
    std::array<Biquad, kMaxChannels> listenFilter;
    double listenHz = 0.0, listenOct = 0.0;
    // Monitoring (Reduction Only, Enhancement Only, band listen) needs a second version of the signal.
    std::vector<std::vector<float>> pieceIn, monitored, pieceDelayed;
    bool split = false;
    int splitMute = 0;                              // samples until that second synthesis is complete
    bool exciterRunning = false;                    // idle while its output gain is zero
    BandRestorer restorer;
    std::vector<std::vector<float>> harmonics, restored; // generated content of the current piece
    DelayLine dryDelay, mainDelay;
    std::array<Biquad, 2> scHp, scLp;
    std::vector<float> scMono;                      // filtered mono sidechain of the current block
    std::vector<std::vector<float>> dryBuffer;
    bool sidechainActive = false;

    BandCurves curves, curvesLow;                    // user bands and tilted Max Cut, main and long analysis
    std::array<KWeighting, kMaxChannels> kWet;       // loudness-based gain match (the dry side: meterIn)
    bool matching = false;
    int matchWarmup = 0;
    LoudnessMeter meterIn, meterOut;
    TruePeakLimiter limiter;
    LimiterMode limiterMode = LimiterMode::Off;
    LearnCollector learnCollector;
    std::array<double, kMaxChannels> airChannel {};  // M/S balance of the generated harmonics (0: the LFE)

    // Frame-level coordination results.
    double lambdaR = 1.0, lambdaE = 1.0, exciterGainTarget = 0.0, exciterGain = 0.0, airScale = 0.0;
    double exciterPower = 0.0, signalPower = 0.0, gainMatchState = 1.0, gainMatchDry = 0.0, gainMatchWet = 0.0;
    double aExciterGain = 0.0, aGainMatch = 0.0, aGainMatchApply = 0.0, aPower = 0.0;
    // Harmonic generator output gain at Harmonic Density 1: on a 3.5 kHz tone with Excitation 0.7 the
    // generated harmonics sit about 14 dB below the signal (E05, Research/Experiments).
    static constexpr double kExciterMakeup = 12.0;
    // What drives the generator is low-passed here (v0.4): above it only harmonics beyond the audible band are made, and
    // near Nyquist (44.1 kHz) their products folded back into it (ANMR -3 dB at 14.1 kHz with Excitation at 100 %).
    static constexpr double kExciterInputLowHz = 10000.0;
    FrameTelemetry tel {};
    long long frameCount = 0;

    // Long low-band analysis (multi-resolution): 8192 samples at 44.1/48 kHz over PAST samples only (no
    // added latency), run every ~512 samples, for the frequencies where the main FFT cannot separate the
    // partials of low notes (a 55 Hz bass is 2.3 bins per harmonic at N = 2048). The larger of its cuts and of the
    // main ones applies below f1; its share fades out up to f2.
    SpectralAnalyzer analyzerLow;
    RealFft lowFft;
    std::array<std::vector<float>, kMaxChannels + 1> lowRing;   // channels, then the keyed sidechain
    std::vector<float> lowWindow, lowFrame, lowPower, lowReduction, lowMapped, lowBlend;
    std::vector<std::complex<float>> lowSpectrum;
    int lowRingPos = 0, lowEvery = 1, lowCounter = 0, lowEndBin = 0;
    double lowF1 = 0.0, lowF2 = 0.0;
};
} // namespace spectrair

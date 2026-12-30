#include "Engine/SpectrairEngine.h"
#include "DSP/Core/Profile.h"
#include "DSP/Core/Denormals.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Core/Windows.h"
#include "Engine/ZHRE/SpectralAir.h"
#include "Engine/ZRCS/ResonanceControl.h"
#include "Engine/ZSB/SpectralBudget.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
namespace
{
/** ZSCI: share of the lift allowed on a bin that the engine reduces by reductionDb. */
inline float coordinationFactor (float reductionDb) noexcept
{
    return (float) (1.0 - smoothstep ((double) reductionDb, 0.2, 1.5));
}
} // namespace

void SpectrairEngine::qualityGeometry (QualityMode q, double sampleRate, int& fftOrder, int& overlap) noexcept
{
    const int rateSteps = std::clamp ((int) std::lround (std::log2 (std::max (sampleRate, 8000.0) / 48000.0)), 0, 2);
    switch (q)
    {
        case QualityMode::Eco:         fftOrder = 10; overlap = 2; break;
        case QualityMode::LowLatency:  fftOrder = 11; overlap = 8; break; // v0.4: the analysis of Zero Latency (filters + 6 ms ahead)
        case QualityMode::Balanced:    fftOrder = 11; overlap = 4; break;
        case QualityMode::HighQuality: fftOrder = 11; overlap = 8; break;
        case QualityMode::Ultra:       fftOrder = 12; overlap = 8; break;
        case QualityMode::ZeroLatency: fftOrder = 11; overlap = 8; break; // the analysis; the audio is not buffered
    }
    fftOrder += rateSteps;
}

int SpectrairEngine::latencyFor (QualityMode q, double sampleRate) noexcept
{
    if (q == QualityMode::ZeroLatency)
        return 0;
    if (q == QualityMode::LowLatency)
    {
        // As in v0.3 (a 256-point STFT and the short harmonic filters), so that sessions keep their delay compensation.
        const int rateSteps = std::clamp ((int) std::lround (std::log2 (std::max (sampleRate, 8000.0) / 48000.0)), 0, 2);
        return (1 << (8 + rateSteps)) - 1 + HarmonicExciter::latencySamples (false);
    }
    int order = 0, overlap = 0;
    qualityGeometry (q, sampleRate, order, overlap);
    return (1 << order) - 1 + HarmonicExciter::latencySamples (longExciterFilters (q));
}

void SpectrairEngine::prepare (double sampleRate, int maxBlockSize, int numChannels, QualityMode q, LimiterMode limiterToUse)
{
    limiterMode = limiterToUse;
    fs = sampleRate;
    maxChannels = std::clamp (numChannels, 1, kMaxChannels);
    quality = q;
    int order = 11, overlap = 4;
    qualityGeometry (q, fs, order, overlap);
    // Zero Latency and Low Latency send the audio through filters that follow the analysis; Low Latency delays the audio
    // by its latency first, so that the analysis is that much ahead of what it cuts.
    zeroLatency = q == QualityMode::ZeroLatency || q == QualityMode::LowLatency;
    bellDelay = q == QualityMode::LowLatency ? latencyFor (q, fs) : 0;
    // Spectral path: twice the channels, so that Enhancement Only can also synthesise the signal without the air.
    // Zero Latency: nothing is synthesised, the channels are analysis inputs next to the sidechain.
    stft.prepare (zeroLatency ? 1 : 2 * maxChannels, order, overlap, zeroLatency ? maxChannels + 1 : 1);
    const int n = stft.numBins();
    analysisStride = (q == QualityMode::Eco || zeroLatency) ? 2 : 1; // Zero Latency: the short analysis runs in between
    analysisRate = fs / (stft.hopSize() * analysisStride);
    const int analysisHop = stft.hopSize() * analysisStride;
    SpectralAnalyzer::Config ac { fs, stft.fftSize(), analysisHop };
    {
        // Long low-band analysis: 8192 at 44.1/48 kHz (scaled with the rate), one frame per ~512 samples.
        const int rateSteps = std::clamp ((int) std::lround (std::log2 (std::max (fs, 8000.0) / 48000.0)), 0, 2);
        lowFft.prepare (13 + rateSteps);
        const int nl = lowFft.size();
        lowEvery = std::max (1, (512 << rateSteps) / analysisHop);
        const double dfMain = fs / stft.fftSize();
        lowF1 = std::clamp (20.0 * dfMain, 500.0, 2500.0);   // ~20 main bins: below that, low notes blur
        lowF2 = 1.8 * lowF1;
        SpectralAnalyzer::Config lc { fs, nl, lowEvery * analysisHop, 1.3 * lowF2, 0.5, 0.375 };
        songSpectrum.prepare (fs, nl, 0.375, lowEvery * analysisHop); // the same frames, all of their bins
        spectrumPower.assign ((std::size_t) nl / 2 + 1, 0.0f);
        analyzerLow.prepare (lc);
        lowWindow.resize ((std::size_t) nl);
        for (int i = 0; i < nl; ++i)
            lowWindow[(std::size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * kPi * i / nl)); // periodic Hann
        lowFrame.assign ((std::size_t) nl, 0.0f);
        lowSpectrum.assign ((std::size_t) nl / 2 + 1, {});
        lowPower.assign ((std::size_t) analyzerLow.numBins(), 0.0f);
        lowReduction.assign ((std::size_t) analyzerLow.numBins(), 0.0f);
        for (auto& r : lowRing)
            r.assign ((std::size_t) nl, 0.0f);
        lowMapped.assign ((std::size_t) n, 0.0f);
        lowBlend.assign ((std::size_t) n, 0.0f);
        lowEndBin = std::min (n - 1, (int) std::ceil (lowF2 / dfMain));
        for (int k = 0; k <= lowEndBin; ++k)
            lowBlend[(std::size_t) k] = (float) (1.0 - smoothstep (k * dfMain, lowF1, lowF2));
        // Formant tracker: its own 43 ms frame, taken from the same ring at the same moments.
        formantFft.prepare (11 + rateSteps);
        const int nf = formantFft.size();
        formantWindow.resize ((std::size_t) nf);
        for (int i = 0; i < nf; ++i)
            formantWindow[(std::size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * kPi * i / nf));
        formantPower.assign ((std::size_t) nf / 2 + 1, 0.0f);
        formants.prepare (fs, nf, lowEvery * analysisHop);
        formantMask.assign ((std::size_t) n, 0.0f);
        // Onset watch for the frames Eco does not analyse: four broad bands.
        const double edges[] = { 40.0, 300.0, 2000.0, 7000.0, 18000.0 };
        for (std::size_t i = 0; i < onsetEdges.size(); ++i)
            onsetEdges[i] = std::clamp ((int) std::lround (edges[i] / dfMain), 1, n - 1);
        if (zeroLatency)
        {
            fastFft.prepare (10 + rateSteps);
            const int nf2 = fastFft.size();
            makeAsymmetricHann (fastWindow, nf2, nf2 / 8);
            // 1024 samples at 44.1/48 kHz, rising over 7/8 and falling over the newest 1/8: its centre of gravity is
            // 6 ms in the past instead of 21 ms. Rising levels smoothed over 5 ms. Its own judgement of what is noise
            // is weak (one frame of noise looks as tonal as a voice in 1024 points: tonality 0.44), so an excess counts
            // where the neighbourhood is clearly tonal (0.45-0.65) or where it stands out by 5 to 8 dB.
            SpectralAnalyzer::Config fc { fs, nf2, stft.hopSize(), 0.0, 0.5, 0.375 };
            fc.riseTauS = 0.005;
            fc.momentary = true;
            fc.clearDb = 8.0;
            fc.tonalLow = 0.45;
            fc.tonalHigh = 0.65;
            analyzerFast.prepare (fc);
            curvesFast.prepare (analyzerFast.numBins(), analyzerFast.binHz());
            for (auto* v : { &fastPower, &fastReduction, &fastMask, &fastBlend, &bridgeWeight })
                v->assign ((std::size_t) analyzerFast.numBins(), 0.0f);
            const int nFast = analyzerFast.numBins();
            for (int b = 0; b <= kFastBands; ++b) // 300 Hz to 16 kHz, log-spaced (at least 6 bins each at 48 kHz)
                fastBandEdges[(std::size_t) b] = std::clamp ((int) std::lround (300.0 * std::pow (16000.0 / 300.0, (double) b / kFastBands) / analyzerFast.binHz()), 1, nFast - 1);
            const double ratio = analyzerFast.binHz() / (fs / stft.fftSize());
            fastToMain.assign ((std::size_t) nFast, 0);
            for (int k = 0; k < nFast; ++k)
            {
                fastBlend[(std::size_t) k] = (float) smoothstep (k * analyzerFast.binHz(), 350.0, 700.0); // lower, partials blur
                fastToMain[(std::size_t) k] = std::min (n - 1, (int) std::lround (k * ratio));
            }
            mainToFast.assign ((std::size_t) n, 0);
            mainToFastFraction.assign ((std::size_t) n, 0.0f);
            mainBlend.assign ((std::size_t) n, 0.0f);
            for (int k = 0; k < n; ++k)
            {
                const double pos = std::min (k / ratio, nFast - 1.0);
                mainToFast[(std::size_t) k] = std::min (nFast - 2, (int) pos);
                mainToFastFraction[(std::size_t) k] = (float) (pos - mainToFast[(std::size_t) k]);
                mainBlend[(std::size_t) k] = (float) smoothstep (k * fs / stft.fftSize(), 350.0, 700.0);
            }
        }
        for (auto* v : { &knownReduction, &lowKnownMapped, &audibleMemory, &overlay })
            v->assign ((std::size_t) n, 0.0f);
        for (auto* v : { &lowKnown, &audibleMemoryLow })
            v->assign ((std::size_t) analyzerLow.numBins(), 0.0f);
        const double fullScale = 0.5 * stft.fftSize() * 2.0 / kPi; // |X| of a full-scale sine, sqrt-Hann
        silencePower = fullScale * fullScale * dbToPower (-120.0);
        maskingEvery = std::max (1, (int) (analysisRate / 200.0));
    }
    analyzerLinked.prepare (ac);
    analyzerSidechain.prepare (ac);
    songLearning = songApplied = false; // the averages belong to the old analysis; a loaded profile fits any
    preparedOwn = std::max (2, maxChannels); // one per channel (stereo, Link below 100 %) or per group (surround)
    deEssShape.assign ((std::size_t) n, 0.0f);
    tonal.prepare (n);
    tonalRunning = false;
    learned.prepare (analyzerLinked, analyzerLow);
    {
        const int nLow = analyzerLow.numBins();
        const double dfLow = analyzerLow.binHz(), dfMain = fs / stft.fftSize();
        lowBank.prepare (nLow, fs, dfLow, lowEvery * analysisHop);
        lowSmoother.prepare (nLow, fs, lowFft.size(), lowEvery * analysisHop);
        for (auto* v : { &lowBellCurve, &lowBellZero, &lowBellRealised, &lowBellWeight })
            v->assign ((std::size_t) nLow, 0.0f);
        for (int j = 0; j < nLow; ++j)
            lowBellWeight[(std::size_t) j] = (float) (1.0 - smoothstep (j * dfLow, kBellsFullHz, kBellsEndHz));
        mainLowShare.assign ((std::size_t) n, 1.0f);
        for (int k = 0; k < n; ++k)
            mainLowShare[(std::size_t) k] = (float) smoothstep (k * dfMain, kBellsFullHz, kBellsEndHz);
    }
    learnedInput.assign ((std::size_t) (LearnedDetector::kBands * LearnedDetector::kFeatures), 0.0f);
    learnedBand.assign ((std::size_t) LearnedDetector::kBands, 0.0f);
    deEssLowHz = deEssHighHz = -1.0;
    aDeEssRelease = onePoleCoefficient (0.015, fs / stft.hopSize());
    aDeEssRelease5 = onePoleCoefficient (0.006, fs / stft.hopSize());
    linkBinPosition.assign ((std::size_t) n, 0.0f);
    for (int k = 0; k < n; ++k)
    {
        const double f = std::max (k * fs / stft.fftSize(), LinkBoard::kLowestHz);
        linkBinPosition[(std::size_t) k] = (float) std::clamp (std::log2 (f / LinkBoard::kLowestHz) / LinkBoard::kStepOct, 0.0, LinkBoard::kPoints - 1.001);
    }
    linkHeard = false;
    roles = {};
    groupCount = 1;
    groupPower.assign ((std::size_t) n, 0.0f);
    for (int c = 0; c < kMaxChannels; ++c)
    {
        if (c < preparedOwn)
            analyzerOwn[(std::size_t) c].prepare (ac);
        smoothReduction[(std::size_t) c].prepare (n, fs, stft.fftSize(), stft.hopSize());
        smoothEnhance[(std::size_t) c].prepare (n, fs, stft.fftSize(), stft.hopSize());
        for (auto* v : { &targetReduction, &targetEnhance, &appliedReduction, &appliedEnhance, &powerOwn })
            (*v)[(std::size_t) c].assign ((std::size_t) n, 0.0f);
    }
    powerLinked.assign ((std::size_t) n, 0.0f);
    powerSidechain.assign ((std::size_t) n, 0.0f);
    formantMaskLow.assign ((std::size_t) analyzerLow.numBins(), 0.0f);
    masking.prepare (analyzerLinked);
    maskingLow.prepare (analyzerLow);
    evidence.assign ((std::size_t) n, 0.0f);
    evidenceLow.assign ((std::size_t) analyzerLow.numBins(), 0.0f);
    for (auto* v : { &crossRe, &crossIm, &autoA, &autoB, &linkPerBin })
        v->assign ((std::size_t) n, 0.0f);
    aCoherence = onePoleCoefficient (0.15, analysisRate);
    aVoice = onePoleCoefficient (2.0, analysisRate);
    scratch.assign ((std::size_t) n, 0.0f);
    linkedReduction.assign ((std::size_t) n, 0.0f);
    confirmedFixed.assign ((std::size_t) n, 0.0f);
    exciterPairs = (maxChannels + 1) / 2;
    exciters.resize ((std::size_t) exciterPairs);
    for (int p = 0; p < exciterPairs; ++p)
        exciters[(std::size_t) p].prepare (fs, longExciterFilters (q));
    exciterDelay = HarmonicExciter::latencySamples (longExciterFilters (q));
    restorer.prepare (fs, stft.fftSize(), analysisHop, maxChannels, longExciterFilters (q), zeroLatency ? 0 : exciterDelay); // same latency
    const int processing = zeroLatency ? bellDelay : stft.latencySamples() + exciterDelay; // the dry path joins before the limiter
    bellInput.prepare (maxChannels, bellDelay + 1);
    bellInput.setDelay (bellDelay);
    dryDelay.prepare (maxChannels, processing + 1);
    dryDelay.setDelay (processing);
    limiter.prepare (fs, maxChannels);
    toneMatch.prepare (fs);
    latency = processing + (limiterMode == LimiterMode::TruePeak ? limiter.latencySamples() : 0);
    curves.prepare (n, analyzerLinked.binHz());
    curvesLow.prepare (analyzerLow.numBins(), analyzerLow.binHz());
    for (auto& k : kWet)
        k.prepare (fs);
    meterIn.prepare (fs);
    meterOut.prepare (fs);
    {
        double ones[kMaxChannels];
        std::fill (std::begin (ones), std::end (ones), 1.0);
        meterIn.setWeights (ones, kMaxChannels);
        meterOut.setWeights (ones, kMaxChannels);
    }
    mainDelay.prepare (maxChannels, exciterDelay + 1);
    mainDelay.setDelay (zeroLatency ? 0 : exciterDelay); // there the harmonics, new frequencies, may come 0.8 ms late
    bank.prepare (n, fs, fs / stft.fftSize(), stft.hopSize());
    listenHz = 0.0;
    scMono.assign ((std::size_t) std::max (1, maxBlockSize), 0.0f);
    for (auto* b : { &dryBuffer, &harmonics, &restored, &pieceIn, &monitored, &pieceDelayed })
        b->assign ((std::size_t) maxChannels, std::vector<float> ((std::size_t) std::max (1, maxBlockSize), 0.0f));
    aExciterGain = onePoleCoefficient (0.010, fs);
    aGainMatch = onePoleCoefficient (1.5, fs);
    aGainMatchApply = onePoleCoefficient (0.05, fs);
    aPower = onePoleCoefficient (0.3, fs);
    for (int c = 0; c < 2; ++c)
    {
        scHp[(std::size_t) c].design (Biquad::Type::HighPass, std::max (10.0, settings.sidechainHpHz), 0.7071, 0.0, fs);
        scLp[(std::size_t) c].design (Biquad::Type::LowPass, std::min (0.45 * fs, settings.sidechainLpHz), 0.7071, 0.0, fs);
    }
    applySong (songLoaded && ! song.keyed);
    reset();
}

void SpectrairEngine::reset() noexcept
{
    stft.reset();
    analyzerLinked.reset();
    analyzerSidechain.reset();
    analyzerLow.reset();
    if (zeroLatency)
        analyzerFast.reset();
    for (auto* v : { &knownReduction, &lowKnown, &lowKnownMapped, &overlay })
        std::fill (v->begin(), v->end(), 0.0f);
    for (auto* v : { &audibleMemory, &audibleMemoryLow }) // audible until heard otherwise
        std::fill (v->begin(), v->end(), 1.0f);
    overlayShare.fill (1.0f);
    airChannel.fill (1.0);
    fastBands.fill (0.0);
    fastBandsBefore.fill (0.0);
    bridgeHold = kBridgeFrames; // a start is a new sound
    fastActive = true;
    for (int c = 0; c < kMaxChannels; ++c)
        if (! roles[(std::size_t) c].processed)
        {
            overlayShare[(std::size_t) c] = 0.0f;
            airChannel[(std::size_t) c] = 0.0;
        }
    primePending = true;
    formants.reset();
    for (auto& r : lowRing)
        std::fill (r.begin(), r.end(), 0.0f);
    std::fill (lowMapped.begin(), lowMapped.end(), 0.0f);
    lowRingPos = 0;
    lowCounter = 0;
    for (auto* v : { &crossRe, &crossIm, &autoA, &autoB })
        std::fill (v->begin(), v->end(), 0.0f);
    for (int c = 0; c < kMaxChannels; ++c)
    {
        if (c < preparedOwn)
            analyzerOwn[(std::size_t) c].reset();
        smoothReduction[(std::size_t) c].reset();
        smoothEnhance[(std::size_t) c].reset();
        std::fill (appliedReduction[(std::size_t) c].begin(), appliedReduction[(std::size_t) c].end(), 0.0f);
        std::fill (appliedEnhance[(std::size_t) c].begin(), appliedEnhance[(std::size_t) c].end(), 0.0f);
    }
    limiter.reset();
    toneMatch.reset();
    for (auto& k : kWet)
        k.reset();
    bank.reset();
    for (auto& f : listenFilter)
        f.reset();
    matching = exciterRunning = split = false;
    splitMute = 0;
    smoothersEqual = targetsEqual = true;
    sinceAnalysis = maskingCounter = 0;
    silentFor = 0.0;
    voiceShare = songApplied ? song.voice : 0.0;
    onsetBands.fill (0.0);
    for (int c = 0; c < kMaxChannels; ++c)
    {
        std::fill (targetReduction[(std::size_t) c].begin(), targetReduction[(std::size_t) c].end(), 0.0f);
        std::fill (targetEnhance[(std::size_t) c].begin(), targetEnhance[(std::size_t) c].end(), 0.0f);
    }
    std::fill (formantMask.begin(), formantMask.end(), 0.0f);
    std::fill (formantMaskLow.begin(), formantMaskLow.end(), 0.0f);
    meterIn.reset();
    meterOut.reset();
    for (int p = 0; p < exciterPairs; ++p)
        exciters[(std::size_t) p].reset();
    restorer.reset();
    dryDelay.reset();
    mainDelay.reset();
    bellInput.reset();
    for (auto& f : scHp) f.reset();
    for (auto& f : scLp) f.reset();
    lambdaR = lambdaE = 1.0;
    deEssTarget = deEssLevel = 0.0;
    tonal.reset();
    tonalRunning = false;
    lowBank.reset();
    lowSmoother.reset();
    exciterGain = exciterGainTarget = 0.0;
    exciterPower = signalPower = 0.0;
    gainMatchState = 1.0;
    gainMatchDry = gainMatchWet = 0.0;
    tel = {};
    frameCount = 0;
}

void SpectrairEngine::startSong() noexcept
{
    for (auto* a : { &analyzerLinked, &analyzerLow, &analyzerOwn[0], &analyzerOwn[1] })
        a->startSong();
    songFrames = songHf = songVoice = 0.0;
    songSpectrum.reset();
    songLearning = true;
    songKeyed = settings.sidechain == SidechainMode::Key;
}

void SpectrairEngine::stopSong() noexcept
{
    songLearning = false;
    for (auto* a : { &analyzerLinked, &analyzerLow, &analyzerOwn[0], &analyzerOwn[1] })
        a->stopSong();
}

void SpectrairEngine::captureSong (SongProfile& out) const noexcept
{
    out = {};
    if (songFrames <= 0.0)
        return;
    analyzerLinked.songEvidence (out.parts[SongProfile::Linked]);
    analyzerLow.songEvidence (out.parts[SongProfile::Low]);
    analyzerOwn[0].songEvidence (out.parts[SongProfile::First]);
    analyzerOwn[1].songEvidence (out.parts[SongProfile::Second]);
    analyzerLinked.songFloor (out.floor);
    out.seconds = songSeconds();
    out.hfLevelDb = songHf / songFrames;
    out.voice = clamp01 (songVoice / songFrames);
    out.cutoffHz = restorer.detectedHz();
    out.stereoMode = (int) settings.stereo;
    out.keyed = songKeyed;
    songSpectrum.result (out.spectrum);
}

void SpectrairEngine::setToneMatch (const ToneMatchCurve& curve) noexcept
{
    toneMatch.setTarget (curve, frameCount == 0 ? 0.0 : 2.0);
}

void SpectrairEngine::useSong (const SongProfile* profile) noexcept
{
    songLoaded = profile != nullptr && ! profile->empty();
    if (songLoaded)
        song = *profile;
    applySong (songLoaded && song.keyed == (sidechainActive && settings.sidechain == SidechainMode::Key));
}

void SpectrairEngine::applySong (bool use) noexcept
{
    songApplied = use;
    const auto part = [&] (int i) { return use ? &song.parts[(std::size_t) i] : nullptr; };
    analyzerLinked.useSong (part (SongProfile::Linked), &song.floor, song.hfLevelDb);
    analyzerLow.useSong (part (SongProfile::Low), &song.floor);
    // The channels on their own, if they were left / right (or mid / side) then too. The groups of a surround layout
    // start from what all the channels together know.
    const bool same = song.stereoMode == (int) settings.stereo && maxChannels <= 2;
    analyzerOwn[0].useSong (part (same ? SongProfile::First : SongProfile::Linked), &song.floor, song.hfLevelDb);
    analyzerOwn[1].useSong (part (same ? SongProfile::Second : SongProfile::Linked), &song.floor, song.hfLevelDb);
    for (int g = 2; g < preparedOwn; ++g)
        analyzerOwn[(std::size_t) g].useSong (part (SongProfile::Linked), &song.floor, song.hfLevelDb);
    restorer.expect (use ? song.cutoffHz : 0.0);
}

void SpectrairEngine::setChannelRoles (const ChannelRole* r, int numChannels) noexcept
{
    roles = {};
    double weights[kMaxChannels];
    std::fill (std::begin (weights), std::end (weights), 1.0);
    int highest = 0;
    for (int c = 0; c < std::min (numChannels, kMaxChannels); ++c)
    {
        roles[(std::size_t) c] = r[c];
        roles[(std::size_t) c].group = std::clamp (r[c].group, 0, preparedOwn - 1);
        weights[c] = r[c].processed ? r[c].loudnessWeight : 0.0;
        if (r[c].processed)
            highest = std::max (highest, roles[(std::size_t) c].group);
    }
    groupCount = highest + 1;
    meterIn.setWeights (weights, kMaxChannels);
    meterOut.setWeights (weights, kMaxChannels);
    for (int c = 0; c < kMaxChannels; ++c)
    {
        overlayShare[(std::size_t) c] = roles[(std::size_t) c].processed ? 1.0f : 0.0f;
        airChannel[(std::size_t) c] = roles[(std::size_t) c].processed ? 1.0 : 0.0;
    }
}

void SpectrairEngine::setLinkKey (const float* levelDb, const float* floorDb, double amount) noexcept
{
    linkHeard = levelDb != nullptr && floorDb != nullptr && amount > 0.0;
    linkAmount = amount;
    if (linkHeard)
    {
        std::copy_n (levelDb, LinkBoard::kPoints, linkLevel.begin());
        std::copy_n (floorDb, LinkBoard::kPoints, linkFloor.begin());
        linkPeak = *std::max_element (linkLevel.begin(), linkLevel.end());
    }
}

void SpectrairEngine::linkSpectrum (float* densityDb, float* floorDb) const noexcept
{
    const int bins = analyzerLinked.numBins();
    const double offset = analyzerLinked.densityOffsetDb();
    for (int j = 0; j < LinkBoard::kPoints; ++j)
    {
        const int k = std::clamp ((int) std::lround (LinkBoard::pointHz (j) / analyzerLinked.binHz()), 1, bins - 1);
        densityDb[j] = (float) analyzerLinked.regionDbFs (k);
        floorDb[j] = (float) (analyzerLinked.floorDb()[k] + offset);
    }
}

void SpectrairEngine::setSettings (const EngineSettings& s) noexcept
{
    const bool stereoChanged = s.stereo != settings.stereo;
    const bool scFiltersChanged = s.sidechainHpHz != settings.sidechainHpHz || s.sidechainLpHz != settings.sidechainLpHz;
    settings = s;
    // Mode strategies (docs/architecture/z_spectra_architecture.md §5).
    switch (settings.mode)
    {
        case ProcessingMode::SpectralControl: settings.midAir = settings.highAir = settings.harmonicDensity = 0.0; break;
        case ProcessingMode::SpectralEnhance: settings.depth = 0.0; break;
        case ProcessingMode::MixBus:          settings.maxCutDb = std::min (settings.maxCutDb, 6.0); settings.maxCutTiltDbPerOct = std::min (settings.maxCutTiltDbPerOct, 0.0); settings.enhanceCeilingDb = std::min (settings.enhanceCeilingDb, 3.0); break;
        case ProcessingMode::VocalIntegrity:  settings.characterPreservation = std::max (settings.characterPreservation, 0.6); break;
        case ProcessingMode::Instrument:
        case ProcessingMode::Hybrid:
        case ProcessingMode::Creative:        break;
    }
    if (stereoChanged && songApplied)
        applySong (true); // the channels' own profiles belong to one stereo mode
    if (settings.lowHz != deEssLowHz || settings.highHz != deEssHighHz)
    {
        deEssLowHz = settings.lowHz;
        deEssHighHz = settings.highHz;
        const double df = fs / std::max (1, stft.fftSize());
        for (std::size_t k = 0; k < deEssShape.size(); ++k)
        {
            const double f = std::max ((double) k * df, 1.0);
            deEssShape[k] = (float) (ResonanceControl::deEssBand (f) * smoothstep (f, settings.lowHz / 1.41, settings.lowHz)
                                     * (1.0 - smoothstep (f, settings.highHz, settings.highHz * 1.41)));
        }
    }
    const bool curvesChanged = curves.update (settings);
    curvesLow.update (settings);
    if (zeroLatency)
        curvesFast.update (settings);
    // In Zero Latency the filters need one hop to arrive at a new gain: half of it counts as attack.
    const double attack = zeroLatency ? std::max (0.5, settings.attackMs - 500.0 * stft.hopSize() / fs) : settings.attackMs;
    lowSmoother.setTimes (attack, settings.releaseMs);
    for (int c = 0; c < kMaxChannels; ++c)
    {
        smoothReduction[(std::size_t) c].setTimes (attack, settings.releaseMs, curves.attackScale(), curves.releaseScale(), curvesChanged);
        smoothEnhance[(std::size_t) c].setTimes (40.0, 250.0);
    }
    for (int p = 0; p < exciterPairs; ++p)
        exciters[(std::size_t) p].setParameters (settings.excitation, 3000.0, settings.timbre, 0.0, false, kExciterInputLowHz);
    restorer.setParameters (settings.mode == ProcessingMode::SpectralControl ? 0.0 : settings.restore * clamp01 (settings.amount),
                            settings.restoreAuto, settings.restoreHz, settings.algorithm);
    if (scFiltersChanged)
        for (int c = 0; c < 2; ++c)
        {
            scHp[(std::size_t) c].design (Biquad::Type::HighPass, std::max (10.0, settings.sidechainHpHz), 0.7071, 0.0, fs);
            scLp[(std::size_t) c].design (Biquad::Type::LowPass, std::min (0.45 * fs, settings.sidechainLpHz), 0.7071, 0.0, fs);
        }
}

void SpectrairEngine::processFrame (std::complex<float>* const* synthesis, int numSynthesis,
                                    const std::complex<float>* const* analysis, int numAnalysis, int numBins) noexcept
{
    ++frameCount;
    const EngineSettings& s = settings;
    const double drive = dbToPower (s.inputDriveDb);
    // The signal: the synthesised channels (the second half of them repeats the first in Enhancement Only), or in
    // Zero Latency the first analysis inputs. The sidechain is the last analysis input.
    const std::complex<float>* spectra[kMaxChannels] {};
    const int numChannels = zeroLatency ? numAnalysis - (sidechainActive ? 1 : 0) : (split ? numSynthesis / 2 : numSynthesis);
    for (int c = 0; c < numChannels; ++c)
        spectra[c] = zeroLatency ? analysis[c] : synthesis[c];
    const std::complex<float>* side = sidechainActive && numAnalysis > 0 ? analysis[numAnalysis - 1] : nullptr;

    // --- ZAPE: power spectra (detector drive applies to the analysis only) ---
    std::fill (powerLinked.begin(), powerLinked.end(), 0.0f);
    for (int c = 0; c < numChannels; ++c)
    {
        const bool linked = roles[(std::size_t) c].processed; // the LFE takes no part in the analysis
        for (int k = 0; k < numBins; ++k)
        {
            const float p = (float) (std::norm (spectra[c][k]) * drive);
            powerOwn[(std::size_t) c][(std::size_t) k] = p;
            if (linked)
                powerLinked[(std::size_t) k] = std::max (powerLinked[(std::size_t) k], p);
        }
    }
    const bool haveSidechain = side != nullptr;
    if (haveSidechain)
        for (int k = 0; k < numBins; ++k)
            powerSidechain[(std::size_t) k] = (float) (std::norm (side[k]) * drive);

    // Silence for a second, and every gain back at 0 dB: nothing to analyse and nothing to apply. In Zero Latency the
    // filters may hold the cuts that wait for the next note: they stay as they are, and the analysis rests all the same.
    double total = 0.0;
    for (int k = 1; k < numBins; ++k)
        total += powerLinked[(std::size_t) k];
    silentFor = total < silencePower ? silentFor + stft.hopSize() / fs : 0.0;
    bool idle = true;
    for (int c = 0; c < std::max (2, numChannels); ++c)
        idle = idle && smoothReduction[(std::size_t) c].isIdle() && smoothEnhance[(std::size_t) c].isIdle();
    if (silentFor > 1.0 && (idle || zeroLatency))
    {
        exciterGainTarget = 0.0;
        exciterRunning = exciterGain > 1.0e-6;
        if (idle)
        {
            for (int c = 0; c < numChannels; ++c)
                for (auto* v : { &targetReduction, &targetEnhance, &appliedReduction, &appliedEnhance })
                    std::fill ((*v)[(std::size_t) c].begin(), (*v)[(std::size_t) c].end(), 0.0f);
            tel = {};
        }
        sinceAnalysis = analysisStride; // the first frame with sound is analysed
        return;
    }

    // Tonal Focus: the masks follow every frame while the control is up (they start again from nothing when it comes up).
    if (s.tonalFocus > 0.0)
    {
        if (! tonalRunning)
            tonal.reset();
        tonal.update (powerLinked.data());
    }
    tonalRunning = s.tonalFocus > 0.0;
    if (zeroLatency)
        analyseMoment (numChannels);
    if (analysisDue (numBins))
        analyseFrame (spectra, numChannels, numBins, haveSidechain);
    if (zeroLatency)
        bridge();

    // The generator rests while nothing of it would be heard. Decided here, at the frame, so that the result does
    // not depend on the host's block size.
    const bool exciterNeeded = exciterGainTarget > 0.0 || exciterGain > 1.0e-6;
    if (exciterNeeded && ! exciterRunning)
        for (int p = 0; p < exciterPairs; ++p)
            exciters[(std::size_t) p].reset(); // their filters still hold audio from before the pause
    exciterRunning = exciterNeeded;

    // --- ZTCE + application ---
    SPECTRAIR_SCOPE ("smoothing and application");
    const bool copied = smoothTargets (numChannels, numBins);
    double sumP = 0.0, sumR = 0.0, sumE = 0.0, maxR = 0.0;
    for (int c = 0; c < numChannels; ++c)
    {
        float* r = appliedReduction[(std::size_t) c].data();
        const float* e = appliedEnhance[(std::size_t) c].data();
        if (zeroLatency)
        {
            if (c == 1 && copied)
            {
                bank.copyUpdate (1);
                std::copy (appliedReduction[0].begin(), appliedReduction[0].end(), r);
            }
            else
            {
                bank.setAirV5 (settings.algorithm >= 5, settings.midAirHz);
                bank.update (c, r, e, r);
            }
        }
        else
        {
            simd::kernels().applyGain (reinterpret_cast<float*> (synthesis[c]), e, r, numBins);
            if (split) // the second version, for monitoring
            {
                std::complex<float>* X = synthesis[numChannels + c];
                const float* listen = curves.listenWeight();
                if (s.listenBand > 0) // what is removed inside the chosen band
                    for (int k = 0; k < numBins; ++k)
                        X[k] *= listen[k] * (1.0f - fastExp2 (-0.16609640f * r[k]));
                else if (s.monitor == MonitorMode::ReductionOnly) // what is removed
                    for (int k = 0; k < numBins; ++k)
                        X[k] *= 1.0f - fastExp2 (-0.16609640f * r[k]);
                else // Enhancement Only: the signal without the air, to be subtracted from the first version
                {
                    std::fill (scratch.begin(), scratch.end(), 0.0f);
                    simd::kernels().applyGain (reinterpret_cast<float*> (X), scratch.data(), r, numBins);
                }
            }
        }
        const float* own = powerOwn[(std::size_t) c].data();
        float highest = 0.0f;
        for (int k = 0; k < numBins; ++k)
        {
            const double p = own[k];
            sumP += p; sumR += p * r[k]; sumE += p * e[k];
            highest = std::max (highest, r[k]);
        }
        maxR = std::max (maxR, (double) highest);
    }
    tel.meanReductionDb = (float) (sumR / std::max (sumP, 1.0e-20));
    tel.meanEnhanceDb = (float) (sumE / std::max (sumP, 1.0e-20));
    tel.maxReductionDb = (float) maxR;
    tel.transient = (float) analyzerLinked.transient();
    tel.sibilance = (float) analyzerLinked.sibilance();
    tel.brightnessDb = (float) analyzerLinked.brightnessDb();
    tel.lambdaReduction = (float) lambdaR;
    tel.lambdaEnhance = (float) lambdaE;
    tel.exciterLevelDb = (float) (10.0 * std::log10 (std::max (exciterGain * exciterGain * kExciterMakeup * kExciterMakeup * exciterPower, 1.0e-24)
                                                     / std::max (signalPower, 1.0e-24)));
}

bool SpectrairEngine::smoothTargets (int numChannels, int numBins) noexcept
{
    const bool copySecond = numChannels == 2 && targetsEqual && smoothersEqual;
    // A sibilant at once; gone about 25 ms after it (v0.5: 10 ms, so that the next vowel is not ducked).
    deEssLevel = std::max (deEssTarget, (settings.algorithm >= 5 ? aDeEssRelease5 : aDeEssRelease) * deEssLevel);
    if (deEssLevel < 1.0e-4)
        deEssLevel = 0.0;
    for (int c = 0; c < numChannels; ++c)
    {
        float* r = appliedReduction[(std::size_t) c].data();
        float* e = appliedEnhance[(std::size_t) c].data();
        if (c == 1 && copySecond)
        {
            smoothReduction[1].copyState (smoothReduction[0]);
            smoothEnhance[1].copyState (smoothEnhance[0]);
            std::copy (appliedReduction[0].begin(), appliedReduction[0].end(), r);
            std::copy (appliedEnhance[0].begin(), appliedEnhance[0].end(), e);
            continue;
        }
        // The targets stay as they are: a frame without an analysis uses them again.
        const float* tr = targetReduction[(std::size_t) c].data();
        const float* te = targetEnhance[(std::size_t) c].data();
        if (zeroLatency)
            for (int k = 0; k < numBins; ++k)
                r[k] = std::max (tr[k], overlayShare[(std::size_t) c] * overlay[(std::size_t) k]) * (float) lambdaR;
        else
            for (int k = 0; k < numBins; ++k)
                r[k] = tr[k] * (float) lambdaR;
        for (int k = 0; k < numBins; ++k)
            e[k] = te[k] * (float) lambdaE;
        const float* rSmooth = smoothReduction[(std::size_t) c].process (r, 400.0);
        const float* eSmooth = smoothEnhance[(std::size_t) c].process (e, 200.0);
        std::copy (rSmooth, rSmooth + numBins, r);
        if (tonalRunning)
        {
            // Only the sustained part of each bin is cut: g_eff = 1 - m (1 - g), m = 1 - focus (1 - tonal share).
            const float focus = (float) clamp01 (settings.tonalFocus);
            const float* m = tonal.weights();
            for (int k = 0; k < numBins; ++k)
                if (r[k] > 0.0f)
                {
                    const float share = 1.0f - focus * (1.0f - m[k]);
                    const float g = fastExp2 (-0.16609640f * r[k]); // 10^(-r/20)
                    r[k] = -6.0205999f * std::log2 (std::max (1.0e-6f, 1.0f - share * (1.0f - g)));
                }
        }
        if (deEssLevel > 0.0)
        {
            const float d = (float) (deEssLevel * lambdaR) * overlayShare[(std::size_t) c];
            const float* maxCut = curves.maxCutDb();
            for (int k = 0; k < numBins; ++k)
                r[k] = std::min (maxCut[k], r[k] + d * deEssShape[(std::size_t) k]);
        }
        // v0.5: on a sibilant frame the air drops at once (after the smoothing, which would carry the lift of the vowel
        // before into the sibilant); the next vowel gets it back as soon. The v0.5 air sits where sibilants are.
        const float sibilantDuck = settings.algorithm >= 5
            ? (float) (1.0 - clamp01 (settings.sibilanceProtection) * smoothstep (analyzerLinked.sibilantShare(), 0.3, 0.55))
            : 1.0f;
        for (int k = 0; k < numBins; ++k) // the smoother keeps its own state
            e[k] = sibilantDuck * ((settings.coordination && eSmooth[k] > 0.0f) ? eSmooth[k] * coordinationFactor (r[k]) : eSmooth[k]);
    }
    if (! copySecond)
        smoothersEqual = numChannels == 2 && targetsEqual && smoothReduction[0].distance (smoothReduction[1]) < 1.0e-4f
                         && smoothEnhance[0].distance (smoothEnhance[1]) < 1.0e-4f;
    return copySecond;
}

bool SpectrairEngine::analysisDue (int numBins) noexcept
{
    // Band powers of this frame against those of the last analysed one: a rise of 6 dB in any band is an onset.
    std::array<double, 4> now {};
    bool onset = false;
    if (analysisStride > 1)
        for (std::size_t b = 0; b < now.size(); ++b)
        {
            for (int k = onsetEdges[b]; k < std::min (numBins, onsetEdges[b + 1]); ++k)
                now[b] += powerLinked[(std::size_t) k];
            onset = onset || (now[b] > 4.0 * onsetBands[b] && now[b] > 100.0 * silencePower);
        }
    if (++sinceAnalysis < analysisStride && ! onset)
        return false;
    sinceAnalysis = 0;
    onsetBands = now;
    return true;
}

void SpectrairEngine::analyseFrame (const std::complex<float>* const* spectra, int numChannels, int numBins, bool haveSidechain) noexcept
{
    const EngineSettings& s = settings;
    const double drive = dbToPower (s.inputDriveDb);
    const double link = clamp01 (s.link);
    const double detail = clamp01 (s.detail);
    const double persistTau = 0.15 + 1.05 * clamp01 (s.selectivity);
    const bool keyed = s.sidechain == SidechainMode::Key && haveSidechain;
    if (const bool fits = songLoaded && song.keyed == keyed; fits != songApplied)
        applySong (fits); // a profile of the signal says nothing about a key, and the other way round
    // How far the source counts as a voice: always in Vocal Integrity, by the recent confidence of the formant
    // tracker in Hybrid, never in the other modes.
    const double voiceNow = s.mode == ProcessingMode::VocalIntegrity ? 1.0 : (formantMode ? clamp01 (formants.confidence()) : 0.0);
    voiceShare = s.mode == ProcessingMode::Hybrid ? voiceNow + aVoice * (voiceShare - voiceNow) : voiceNow;
    // The note profile finds the resonances of instruments and rooms. The average formants of a voice look the same,
    // so it withdraws there; and a note that a tune keeps coming back to looks a little like one, so it joins only
    // when Selectivity asks for resonances that stay (from 50 %, fully at 75 %).
    const double melodic = s.noteProfile ? (1.0 - voiceShare) * smoothstep (s.selectivity, 0.5, 0.75) : 0.0;
    analyzerLinked.setNoiseEvidence (s.algorithm >= 5);
    analyzerLinked.analyse (keyed ? powerSidechain.data() : powerLinked.data(), detail, persistTau, s.eventPersistence, melodic, voiceShare);
    // Stereo: Link below 100 % gives each channel its own analysis. More channels: one analysis per group (mirrored
    // pairs of speakers by default, ChannelRole), on the larger power of its members; Link does not apply.
    const bool surround = numChannels > 2;
    const bool perChannel = ! surround && link < 0.999 && numChannels > 1 && ! keyed;
    if (perChannel || (songLearning && numChannels == 2 && ! keyed)) // a profile knows the channels too, whatever Link is
        for (int c = 0; c < numChannels; ++c)
        {
            analyzerOwn[(std::size_t) c].setNoiseEvidence (s.algorithm >= 5);
            analyzerOwn[(std::size_t) c].analyse (powerOwn[(std::size_t) c].data(), detail, persistTau, s.eventPersistence, melodic, voiceShare);
        }
    const bool grouped = surround && groupCount > 1 && ! keyed;
    if (grouped)
    {
        SPECTRAIR_SCOPE ("analysis (groups)");
        for (int g = 0; g < groupCount; ++g)
        {
            std::fill (groupPower.begin(), groupPower.end(), 0.0f);
            for (int c = 0; c < numChannels; ++c)
                if (roles[(std::size_t) c].processed && roles[(std::size_t) c].group == g)
                    for (int k = 0; k < numBins; ++k)
                        groupPower[(std::size_t) k] = std::max (groupPower[(std::size_t) k], powerOwn[(std::size_t) c][(std::size_t) k]);
            analyzerOwn[(std::size_t) g].setNoiseEvidence (s.algorithm >= 5);
            analyzerOwn[(std::size_t) g].analyse (groupPower.data(), detail, persistTau, s.eventPersistence, melodic, voiceShare);
        }
    }
    const bool unmask = s.sidechain == SidechainMode::Unmask && haveSidechain;
    if (unmask)
        analyzerSidechain.analyse (powerSidechain.data(), detail, persistTau, s.eventPersistence, melodic, voiceShare);
    {
        SPECTRAIR_SCOPE ("restore: detector");
        restorer.analyse (powerLinked.data()); // always: the detected cutoff is shown even when Restore is off
    }
    // Formant tracking (character preservation) for voices, Vocal Integrity and Hybrid modes, and the long
    // analysis of the low band: about every 512 samples.
    formantMode = s.formantProtection && (s.mode == ProcessingMode::VocalIntegrity || s.mode == ProcessingMode::Hybrid);
    if (++lowCounter >= lowEvery)
    {
        lowCounter = 0;
        if (formantMode || songLearning)
            trackFormants (numChannels, keyed, drive);
        SPECTRAIR_SCOPE ("low band (all)");
        runLowBandAnalysis (numChannels, keyed, drive, detail, persistTau, melodic);
    }
    FormantProtection protection { nullptr, 0.0, voiceShare };
    if (formantMode)
        protection = { formantMask.data(), formants.confidence(), voiceShare };

    if (songLearning && analyzerLinked.programmeDb() > -70.0)
    {
        songFrames += 1.0;
        songHf += analyzerLinked.hfReferenceDbFs();
        songVoice += formants.confidence();
    }

    // --- ZRCE / ZRCS: reduction targets (the low band from the long analysis) ---
    const float* audible = nullptr;
    const bool judge = s.audibleOnly > 0.0 && s.depth > 0.0;
    if (judge || learnCollector.running())
    {
        SPECTRAIR_SCOPE ("evidence");
        ResonanceControl::computeEvidence (analyzerLinked, s, evidence.data());
    }
    learnCollector.collect (analyzerLinked, evidence.data(), s.lowHz, s.highHz);
    if (judge)
    {
        SPECTRAIR_SCOPE ("masking");
        if (++maskingCounter >= maskingEvery)
        {
            maskingCounter = 0;
            masking.analyse (analyzerLinked, evidence.data());
        }
        audible = masking.weight();
        if (zeroLatency)
            rememberAudibility (analyzerLinked, audible, audibleMemory);
    }
    const FrameState heard = FrameState::of (zeroLatency ? analyzerFast : analyzerLinked);
    deEssTarget = s.depth > 0.0 ? ResonanceControl::deEssDb (s, heard) : 0.0;
    const FrameState now = heard.withoutSibilance();
    {
        SPECTRAIR_SCOPE ("targets");
        ResonanceControl::Known known;
        if (zeroLatency)
            known = { knownReduction.data(), audibleMemory.data() };
        ResonanceControl::computeTargets (analyzerLinked, s, curves, linkedReduction.data(), now, protection, audible, confirmedFixed.data(), known);
        blendLowBand (linkedReduction.data());
        if (s.learnedGate && LearnedDetector::available() && voiceShare > 0.0)
        {
            // On voices, the learned detector's probability p of an added resonance weighs the cuts of the rules:
            // 0.85 (0.5 + p), as far as the source is a voice (it learned from voices only). On six singers and four
            // readers never used for training or tuning this gives less change of the clean voice in every group and more
            // catch in three of four (Research/Reports/VALIDATION_v0.4.md).
            learned.features (analyzerLinked, analyzerLow, formants, voiceShare, linkedReduction.data(), learnedInput.data());
            learned.predict (learnedInput.data(), learnedBand.data());
            const float v = (float) clamp01 (voiceShare);
            for (int b = 0; b < LearnedDetector::kBands; ++b)
            {
                const float factor = 1.0f + v * (0.85f * (0.5f + learnedBand[(std::size_t) b]) - 1.0f);
                for (int k = learned.first (b); k < learned.last (b); ++k)
                    linkedReduction[(std::size_t) k] *= factor;
            }
        }
        if (zeroLatency)
            for (int k = 0; k <= lowEndBin; ++k)
                knownReduction[(std::size_t) k] = (s.surgicalBass ? mainLowShare[(std::size_t) k] : 1.0f)
                                                  * std::max (knownReduction[(std::size_t) k], lowBlend[(std::size_t) k] * lowKnownMapped[(std::size_t) k]);
    }
    // Adaptive link (L/R): where the two channels carry the same signal (coherence near 1) independent
    // cuts would move the stereo image, so the link rises towards 1 there; where they differ, the user's
    // Link applies. link(k) = 1 - (1 - Link) (1 - coherence(k)), coherence from 150 ms smoothed spectra.
    const bool adaptive = perChannel && s.adaptiveLink && s.stereo == StereoMode::LeftRight;
    if (adaptive)
    {
        const float a = (float) aCoherence;
        for (int k = 0; k < numBins; ++k)
        {
            const std::complex<float> x0 = spectra[0][k], x1 = spectra[1][k];
            const std::complex<float> c = x0 * std::conj (x1);
            crossRe[(std::size_t) k] = c.real() + a * (crossRe[(std::size_t) k] - c.real());
            crossIm[(std::size_t) k] = c.imag() + a * (crossIm[(std::size_t) k] - c.imag());
            autoA[(std::size_t) k] = std::norm (x0) + a * (autoA[(std::size_t) k] - std::norm (x0));
            autoB[(std::size_t) k] = std::norm (x1) + a * (autoB[(std::size_t) k] - std::norm (x1));
            const float num = crossRe[(std::size_t) k] * crossRe[(std::size_t) k] + crossIm[(std::size_t) k] * crossIm[(std::size_t) k];
            const float den = autoA[(std::size_t) k] * autoB[(std::size_t) k] + 1.0e-30f;
            const float coherence = std::min (1.0f, num / den);
            linkPerBin[(std::size_t) k] = (float) (1.0 - (1.0 - link) * (1.0 - coherence));
        }
    }
    if (grouped)
        for (int g = 0; g < groupCount; ++g)
        {
            SPECTRAIR_SCOPE ("targets (groups)");
            ResonanceControl::computeTargets (analyzerOwn[(std::size_t) g], s, curves, scratch.data(), now, protection, audible);
            blendLowBand (scratch.data());
            for (int c = 0; c < numChannels; ++c)
                if (roles[(std::size_t) c].processed && roles[(std::size_t) c].group == g)
                    std::copy (scratch.begin(), scratch.end(), targetReduction[(std::size_t) c].begin());
        }
    for (int c = 0; c < numChannels; ++c)
    {
        float* r = targetReduction[(std::size_t) c].data();
        if (! roles[(std::size_t) c].processed)
        {
            std::fill (r, r + numBins, 0.0f);
            continue;
        }
        if (grouped)
            continue;
        if (perChannel)
        {
            SPECTRAIR_SCOPE ("targets (own)");
            ResonanceControl::computeTargets (analyzerOwn[(std::size_t) c], s, curves, scratch.data(), now, protection, audible);
            blendLowBand (scratch.data());
            for (int k = 0; k < numBins; ++k)
            {
                const float lk = adaptive ? linkPerBin[(std::size_t) k] : (float) link;
                r[k] = lk * linkedReduction[(std::size_t) k] + (1.0f - lk) * scratch[(std::size_t) k];
            }
        }
        else
            std::copy (linkedReduction.begin(), linkedReduction.end(), r);
    }
    // Sidechain "unmask": reduce the main signal where the sidechain is present and competing.
    if (unmask)
    {
        const float* lsc = analyzerSidechain.levelDb();
        const float* fsc = analyzerSidechain.floorDb();
        const float* lm = analyzerLinked.levelDb();
        const double amt = 9.0 * clamp01 (s.sidechainAmount) * clamp01 (s.amount);
        for (int k = 0; k < numBins; ++k)
        {
            const double presence = smoothstep (lsc[k] - fsc[k], 6.0, 18.0);
            const double competition = smoothstep (lm[k] - lsc[k], -9.0, 3.0);
            const float extra = (float) (amt * presence * competition);
            for (int c = 0; c < numChannels; ++c)
                if (roles[(std::size_t) c].processed)
                    targetReduction[(std::size_t) c][(std::size_t) k] = std::min (curves.maxCutDb()[k], targetReduction[(std::size_t) c][(std::size_t) k] + extra);
        }
    }

    // Instances that talk: the instances of the group that rank above this one take the place of a sidechain (Unmask).
    if (linkHeard)
    {
        const double amt = 9.0 * clamp01 (linkAmount) * clamp01 (s.amount);
        constexpr int last = LinkBoard::kPoints - 1;
        for (int k = 0; k < numBins; ++k)
        {
            const float pos = linkBinPosition[(std::size_t) k];
            const int j = std::min ((int) pos, last - 1);
            const float t = pos - (float) j;
            const double key = linkLevel[(std::size_t) j] + t * (linkLevel[(std::size_t) j + 1] - linkLevel[(std::size_t) j]);
            const double keyFloor = linkFloor[(std::size_t) j] + t * (linkFloor[(std::size_t) j + 1] - linkFloor[(std::size_t) j]);
            // Present above its own background (as for the sidechain), and part of what makes it up: a region more than
            // 20 to 40 dB below its strongest one (leakage, the far skirts of a voice) does not ask for room.
            const double presence = smoothstep (key - keyFloor, 6.0, 18.0) * smoothstep (key - linkPeak, -40.0, -20.0);
            const double competition = smoothstep (analyzerLinked.regionDbFs (k) - key, -9.0, 3.0);
            const float extra = (float) (amt * presence * competition);
            if (extra <= 0.0f)
                continue;
            for (int c = 0; c < numChannels; ++c)
                if (roles[(std::size_t) c].processed)
                    targetReduction[(std::size_t) c][(std::size_t) k] = std::min (curves.maxCutDb()[k], targetReduction[(std::size_t) c][(std::size_t) k] + extra);
        }
    }

    // --- ZHRE / ZAPEI: enhancement targets; ZSCI: no lift where the engine reduces ---
    // Typical soft-detection cuts are 0.5-1.5 dB (median 0.5, 90th percentile 1.4 dB measured on the
    // validation material), so a cut of 1.5 dB already forbids any lift on its bin. The rule is applied
    // to the targets (so that the budget sees what will be applied) and again to the smoothed gains
    // below (so that the frequency and time smoothing of the lift cannot refill a cut).
    // A confirmed resonance is not lifted either while its cut rests (between two notes, or while the peak falls
    // between two partials): on a voice with a resonance at 6 kHz the air gave back 1.4 of 1.5 dB in those moments.
    // Depth decides how far this goes: without resonance control the air is free.
    airScale = SpectralAir::adaptiveScale (analyzerLinked, s);
    {
    SPECTRAIR_SCOPE ("air targets");
    SpectralAir::computeTargets (analyzerLinked, s, airScale, scratch.data());
    for (int c = 0; c < numChannels; ++c)
    {
        float* e = targetEnhance[(std::size_t) c].data();
        if (! roles[(std::size_t) c].processed)
        {
            std::fill (e, e + numBins, 0.0f);
            continue;
        }
        const float* r = targetReduction[(std::size_t) c].data();
        const float hold = s.coordination ? (float) smoothstep (s.depth * s.amount, 0.0, 0.5) : 0.0f;
        for (int k = 0; k < numBins; ++k)
            e[k] = scratch[(std::size_t) k] * (s.coordination ? coordinationFactor (r[k]) * (1.0f - hold * confirmedFixed[(std::size_t) k]) : 1.0f);
    }
    }

    // Mid/Side balance: -1 works on the Mid only, +1 on the Side only.
    for (int c = 0; c < kMaxChannels; ++c)
    {
        const bool processed = roles[(std::size_t) c].processed;
        airChannel[(std::size_t) c] = processed ? 1.0 : 0.0;
        overlayShare[(std::size_t) c] = processed ? 1.0f : 0.0f;
    }
    if (s.stereo == StereoMode::MidSide && numChannels == 2)
    {
        const double depthShare[2] = { std::min (1.0, 1.0 - s.msDepth), std::min (1.0, 1.0 + s.msDepth) };
        overlayShare = { (float) depthShare[0], (float) depthShare[1] };
        airChannel = { std::min (1.0, 1.0 - s.msAir), std::min (1.0, 1.0 + s.msAir) };
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < numBins; ++k)
            {
                targetReduction[(std::size_t) c][(std::size_t) k] *= (float) depthShare[c];
                targetEnhance[(std::size_t) c][(std::size_t) k] *= (float) airChannel[(std::size_t) c];
            }
    }

    // Exciter amount (ZAPEI + ZSCI): never re-create what the suppression removes in its target band.
    double suppressedTarget = 0.0;
    {
        const double df = fs / stft.fftSize();
        const int k0 = std::clamp ((int) (5000.0 / df), 0, numBins - 1), k1 = std::clamp ((int) (16000.0 / df), 0, numBins - 1);
        for (int k = k0; k <= k1; ++k)
            suppressedTarget += targetReduction[0][(std::size_t) k];
        suppressedTarget /= std::max (1, k1 - k0 + 1);
    }
    const double noiseGuard = smoothstep (analyzerLinked.hfLevelDb() - (-90.0), 0.0, 20.0);
    exciterGainTarget = clamp01 (s.harmonicDensity) * clamp01 (s.amount) * SpectralAir::adaptiveScale (analyzerLinked, s, false) * noiseGuard
                        * (s.coordination ? (1.0 - smoothstep (suppressedTarget, 0.5, 4.0)) : 1.0);

    // --- ZSB: budget (sets lambdaR, lambdaE) ---
    {
        SPECTRAIR_SCOPE ("budget");
        computeBudget (numChannels, numBins);
    }

    // Linked channels have one target: the second smoother then only takes over the state of the first.
    targetsEqual = numChannels == 2 && ! perChannel && (s.stereo != StereoMode::MidSide || (s.msDepth == 0.0 && s.msAir == 0.0));
}

void SpectrairEngine::trackFormants (int numChannels, bool keyed, double drive) noexcept
{
    SPECTRAIR_SCOPE ("formants");
    // The newest samples of the ring, i.e. the end of the current main frame.
    const int nf = formantFft.size(), nl = (int) lowRing[0].size();
    std::fill (formantPower.begin(), formantPower.end(), 0.0f);
    for (int c = 0; c < (keyed ? 1 : numChannels); ++c)
    {
        if (! keyed && ! roles[(std::size_t) c].processed)
            continue;
        const auto& ring = lowRing[keyed ? (std::size_t) kMaxChannels : (std::size_t) c];
        int at = lowRingPos - nf;
        if (at < 0) at += nl;
        for (int i = 0; i < nf; ++i)
        {
            lowFrame[(std::size_t) i] = ring[(std::size_t) at] * formantWindow[(std::size_t) i];
            if (++at == nl) at = 0;
        }
        formantFft.forward (lowFrame.data(), lowSpectrum.data());
        for (int k = 0; k <= nf / 2; ++k)
            formantPower[(std::size_t) k] = std::max (formantPower[(std::size_t) k], (float) (std::norm (lowSpectrum[(std::size_t) k]) * drive));
    }
    formants.analyse (formantPower.data());
    const double dfMain = fs / stft.fftSize(), dfLow = analyzerLow.binHz();
    for (int k = 0; k < (int) formantMask.size(); ++k)
        formantMask[(std::size_t) k] = formants.protectionAt (k * dfMain);
    for (int k = 0; k < analyzerLow.numBins(); ++k)
        formantMaskLow[(std::size_t) k] = formants.protectionAt (k * dfLow);
}

void SpectrairEngine::runLowBandAnalysis (int numChannels, bool keyed, double drive, double detail, double persistTau, double melodic) noexcept
{
    const int nl = lowFft.size();
    const int nLow = analyzerLow.numBins();
    std::fill (lowPower.begin(), lowPower.end(), 0.0f);
    // While a song is learned, its long-term spectrum is measured on the same frames: the channels' powers, summed.
    const bool measure = songLearning;
    if (measure)
        std::fill (spectrumPower.begin(), spectrumPower.end(), 0.0f);
    auto transform = [&] (const std::vector<float>& ring) {
        // The ring holds the last nl samples up to this frame's newest; lowRingPos is the oldest.
        for (int i = 0; i < nl; ++i)
        {
            int idx = lowRingPos + i;
            if (idx >= nl) idx -= nl;
            lowFrame[(std::size_t) i] = ring[(std::size_t) idx] * lowWindow[(std::size_t) i];
        }
        SPECTRAIR_SCOPE ("low band: FFT");
        lowFft.forward (lowFrame.data(), lowSpectrum.data());
    };
    auto accumulate = [&] (const std::vector<float>& ring, bool spectrumToo) {
        transform (ring);
        for (int k = 0; k < nLow; ++k)
            lowPower[(std::size_t) k] = std::max (lowPower[(std::size_t) k], (float) (std::norm (lowSpectrum[(std::size_t) k]) * drive));
        if (spectrumToo)
            for (std::size_t k = 0; k < spectrumPower.size(); ++k)
                spectrumPower[k] += std::norm (lowSpectrum[k]);
    };
    if (keyed)
    {
        accumulate (lowRing[kMaxChannels], false);
        if (measure)
            for (int c = 0; c < numChannels; ++c)
            {
                if (! roles[(std::size_t) c].processed)
                    continue;
                transform (lowRing[(std::size_t) c]);
                for (std::size_t k = 0; k < spectrumPower.size(); ++k)
                    spectrumPower[k] += std::norm (lowSpectrum[k]);
            }
    }
    else
        for (int c = 0; c < numChannels; ++c)
            if (roles[(std::size_t) c].processed)
                accumulate (lowRing[(std::size_t) c], measure);
    if (measure)
        songSpectrum.add (spectrumPower.data());
    analyzerLow.analyse (lowPower.data(), detail, persistTau, settings.eventPersistence, melodic, voiceShare);
    FormantProtection protection { nullptr, 0.0, voiceShare };
    if (formantMode)
        protection = { formantMaskLow.data(), formants.confidence(), voiceShare };
    const float* audible = nullptr;
    if (settings.audibleOnly > 0.0 && settings.depth > 0.0)
    {
        ResonanceControl::computeEvidence (analyzerLow, settings, evidenceLow.data());
        maskingLow.analyse (analyzerLow, evidenceLow.data());
        audible = maskingLow.weight();
        if (zeroLatency)
            rememberAudibility (analyzerLow, audible, audibleMemoryLow);
    }
    ResonanceControl::Known known;
    if (zeroLatency)
        known = { lowKnown.data(), audibleMemoryLow.data() };
    ResonanceControl::computeTargets (analyzerLow, settings, curvesLow, lowReduction.data(), FrameState::of (zeroLatency ? analyzerFast : analyzerLinked).withoutSibilance(),
                                      protection, audible, nullptr, known);

    // Project onto the main bins: the cut of the long bins each main bin covers, weighted by their power,
    // so that the main bin gets the cut of the partial that carries its energy (the main synthesis cannot
    // apply anything narrower than about three of its bins anyway; a plain maximum over-cuts noise).
    const double dfMain = fs / stft.fftSize(), dfLow = analyzerLow.binHz();
    for (int k = 0; k <= lowEndBin; ++k)
    {
        const double f = k * dfMain;
        const int j0 = std::clamp ((int) std::floor ((f - 0.5 * dfMain) / dfLow), 0, nLow - 1);
        const int j1 = std::clamp ((int) std::ceil ((f + 0.5 * dfMain) / dfLow), 0, nLow - 1);
        double sw = 0.0, swr = 0.0;
        for (int j = j0; j <= j1; ++j)
        {
            const double w = lowPower[(std::size_t) j];
            sw += w;
            swr += w * lowReduction[(std::size_t) j];
        }
        lowMapped[(std::size_t) k] = (float) (sw > 1.0e-30 ? swr / sw : 0.0);
    }
    if (zeroLatency)
        mapLowKnown();
    // Surgical bass: the bells take the long analysis' cut below 400 Hz (all of it below 250 Hz); in Zero and Low Latency
    // what is known waits in them between the notes, as in the main filters.
    const float ready = (float) (1.0 - clamp01 (settings.transientProtection) * clamp01 (settings.transientProtection));
    for (int j = 0; j < nLow; ++j)
    {
        const float waiting = zeroLatency ? ready * lowKnown[(std::size_t) j] : 0.0f;
        lowBellCurve[(std::size_t) j] = lowBellWeight[(std::size_t) j] * std::max (lowReduction[(std::size_t) j], waiting) * (float) lambdaR;
    }
    if (! settings.surgicalBass)
    {
        std::fill (lowBellCurve.begin(), lowBellCurve.end(), 0.0f); // the bells let go (and rest once idle)
        lowSmoother.reset();
    }
    const float* smoothed = settings.surgicalBass ? lowSmoother.process (lowBellCurve.data(), 400.0) : lowBellCurve.data();
    lowBank.update (0, smoothed, lowBellZero.data(), lowBellRealised.data());
    for (int c = 1; c < numChannels; ++c)
        if (roles[(std::size_t) c].processed)
            lowBank.copyUpdate (c);
}

void SpectrairEngine::mapLowKnown() noexcept
{
    const double dfMain = fs / stft.fftSize(), dfLow = analyzerLow.binHz();
    const int nLow = analyzerLow.numBins();
    for (int k = 0; k <= lowEndBin; ++k)
    {
        const double f = k * dfMain;
        const int j0 = std::clamp ((int) std::floor ((f - 0.5 * dfMain) / dfLow), 0, nLow - 1);
        const int j1 = std::clamp ((int) std::ceil ((f + 0.5 * dfMain) / dfLow), 0, nLow - 1);
        double sum = 0.0; // no power to weight with in a pause
        for (int j = j0; j <= j1; ++j)
            sum += lowKnown[(std::size_t) j];
        lowKnownMapped[(std::size_t) k] = (float) (sum / (j1 - j0 + 1));
    }
}

void SpectrairEngine::rememberAudibility (const SpectralAnalyzer& a, const float* weight, std::vector<float>& memory) const noexcept
{
    // Average over about a second of programme. The current value says nothing about the next note: in a pause nothing
    // is audible.
    const float step = (float) (1.0 - onePoleCoefficient (1.0, analysisRate / (&a == &analyzerLow ? lowEvery : 1)));
    const float* presence = a.presence();
    for (int k = 0; k < a.numBins(); ++k)
        memory[(std::size_t) k] += step * presence[k] * (weight[k] - memory[(std::size_t) k]);
}

void SpectrairEngine::primeKnown (int numChannels) noexcept
{
    // What the song knows, with nothing heard yet: the cuts that wait in the pauses (bridge()), set at once.
    const EngineSettings& s = settings;
    const FormantProtection protection { nullptr, 0.0, voiceShare };
    ResonanceControl::computeTargets (analyzerLinked, s, curves, linkedReduction.data(), FrameState {}, protection, nullptr, nullptr,
                                      { knownReduction.data(), audibleMemory.data() });
    ResonanceControl::computeTargets (analyzerLow, s, curvesLow, lowReduction.data(), FrameState {}, protection, nullptr, nullptr,
                                      { lowKnown.data(), audibleMemoryLow.data() });
    mapLowKnown();
    const float ready = (float) (1.0 - clamp01 (s.transientProtection) * clamp01 (s.transientProtection));
    for (int k = 0; k < stft.numBins(); ++k)
    {
        if (k <= lowEndBin)
            knownReduction[(std::size_t) k] = (s.surgicalBass ? mainLowShare[(std::size_t) k] : 1.0f)
                                              * std::max (knownReduction[(std::size_t) k], lowBlend[(std::size_t) k] * lowKnownMapped[(std::size_t) k]);
        overlay[(std::size_t) k] = ready * knownReduction[(std::size_t) k];
    }
    for (int c = 0; c < numChannels; ++c)
    {
        if (! roles[(std::size_t) c].processed)
            continue;
        auto& r = appliedReduction[(std::size_t) c];
        smoothReduction[(std::size_t) c].prime (overlay.data());
        std::copy_n (smoothReduction[(std::size_t) c].current(), r.size(), r.begin());
        bank.setAirV5 (settings.algorithm >= 5, settings.midAirHz);
        bank.update (c, r.data(), appliedEnhance[(std::size_t) c].data(), r.data(), true);
    }
    smoothersEqual = true;
}

void SpectrairEngine::analyseMoment (int numChannels) noexcept
{
    SPECTRAIR_SCOPE ("short analysis");
    const int n = fastFft.size(), size = (int) lowRing[0].size(), bins = analyzerFast.numBins();
    const bool keyed = sidechainActive && settings.sidechain == SidechainMode::Key;
    const double drive = dbToPower (settings.inputDriveDb);
    std::fill (fastPower.begin(), fastPower.end(), 0.0f);
    for (int c = 0; c < (keyed ? 1 : numChannels); ++c)
    {
        if (! keyed && ! roles[(std::size_t) c].processed)
            continue;
        const auto& ring = lowRing[keyed ? (std::size_t) kMaxChannels : (std::size_t) c];
        int at = lowRingPos - n;
        if (at < 0) at += size;
        for (int i = 0; i < n; ++i)
        {
            lowFrame[(std::size_t) i] = ring[(std::size_t) at] * fastWindow[(std::size_t) i];
            if (++at == size) at = 0;
        }
        fastFft.forward (lowFrame.data(), lowSpectrum.data());
        for (int k = 0; k < bins; ++k)
            fastPower[(std::size_t) k] = std::max (fastPower[(std::size_t) k], (float) (std::norm (lowSpectrum[(std::size_t) k]) * drive));
    }
    // A rise of 3 dB in any band against the larger of the two frames before (and above silence) is a new sound.
    bool rise = false;
    for (int b = 0; b < kFastBands; ++b)
    {
        double e = 0.0;
        for (int k = fastBandEdges[(std::size_t) b]; k < fastBandEdges[(std::size_t) b + 1]; ++k)
            e += fastPower[(std::size_t) k];
        const double before = std::max (fastBands[(std::size_t) b], fastBandsBefore[(std::size_t) b]);
        rise = rise || (e > 2.0 * before && e > 1.0e-3 * silencePower);
        fastBandsBefore[(std::size_t) b] = fastBands[(std::size_t) b];
        fastBands[(std::size_t) b] = e;
    }
    if (rise)
        bridgeHold = kBridgeFrames;
    fastActive = bridgeHold > 0;
    if (! fastActive)
    {
        analyzerFast.track (fastPower.data());
        return;
    }
    --bridgeHold;
    analyzerFast.analyse (fastPower.data(), clamp01 (settings.detail), 1.0);
}

void SpectrairEngine::bridge() noexcept
{
    SPECTRAIR_SCOPE ("bridge");
    const EngineSettings& s = settings;
    if (! fastActive)
    {
        // Nothing new to bridge: only what is known about each place waits in the filters between the notes.
        const float* slowPresence = analyzerLinked.presence();
        const float ready = (float) (1.0 - clamp01 (s.transientProtection) * clamp01 (s.transientProtection));
        for (int k = 0; k < stft.numBins(); ++k)
            overlay[(std::size_t) k] = (1.0f - slowPresence[k]) * ready * knownReduction[(std::size_t) k];
        return;
    }
    const int bins = analyzerFast.numBins(), numBins = stft.numBins();
    // How far the long analysis is behind: how much higher the short one finds the level of a region, or of a partial,
    // than the long one still reports (1 dB: not at all, 4 dB: entirely). A partial is compared with the largest of the
    // three nearest long bins; noise reads about 2 dB higher in the wider short bins, which is taken off.
    const float* slowPresence = analyzerLinked.presence();
    const float* slowLevel = analyzerLinked.levelDb();
    float any = 0.0f;
    for (int k = 0; k < bins; ++k)
    {
        const int j = fastToMain[(std::size_t) k];
        double rise = analyzerFast.regionDbFs (k) - analyzerLinked.regionDbFs (j);
        if (j > 0 && j < numBins - 1)
        {
            const double slow = std::max ({ slowLevel[j - 1], slowLevel[j], slowLevel[j + 1] }) - analyzerLinked.fullScaleDb();
            rise = std::max (rise, analyzerFast.levelDb()[k] - analyzerFast.fullScaleDb() - slow - 2.0);
        }
        const float w = (float) smoothstep (rise, 1.0, 4.0);
        bridgeWeight[(std::size_t) k] = w * analyzerFast.presence()[k];
        // The short analysis' own cuts are needed only where it sees a peak of its own (rarely in noise).
        if (analyzerFast.instantExcessDb()[k] > 0.5f)
            any = std::max (any, bridgeWeight[(std::size_t) k] * fastBlend[(std::size_t) k]);
    }
    if (any > 0.01f && s.depth > 0.0) // fastReduction keeps its last values otherwise, unused
    {
        analyzerFast.borrowMemory (analyzerLinked);
        FormantProtection protection { nullptr, 0.0, voiceShare };
        if (formantMode)
        {
            for (int k = 0; k < bins; ++k)
                fastMask[(std::size_t) k] = formantMask[(std::size_t) fastToMain[(std::size_t) k]];
            protection = { fastMask.data(), formants.confidence(), voiceShare };
        }
        ResonanceControl::computeTargets (analyzerFast, s, curvesFast, fastReduction.data(), FrameState::of (analyzerFast).withoutSibilance(), protection);
    }
    // Protected attacks: at 100 % nothing waits for them in the filter.
    const float ready = (float) (1.0 - clamp01 (s.transientProtection) * clamp01 (s.transientProtection));
    const bool fast = any > 0.01f;
    for (int k = 0; k < numBins; ++k)
    {
        const std::size_t i = (std::size_t) mainToFast[(std::size_t) k];
        const float t = mainToFastFraction[(std::size_t) k];
        const float behind = bridgeWeight[i] + t * (bridgeWeight[i + 1] - bridgeWeight[i]);
        const float own = fast ? mainBlend[(std::size_t) k] * (fastReduction[i] + t * (fastReduction[i + 1] - fastReduction[i])) : 0.0f;
        overlay[(std::size_t) k] = std::max (behind * own, std::max (behind, 1.0f - slowPresence[k]) * ready * knownReduction[(std::size_t) k]);
    }
}

void SpectrairEngine::blendLowBand (float* reduction) const noexcept
{
    // The long window lags the main frame by about 1.5 main frames; the main analysis' presence of NOW
    // gates its cut, so that a cut does not linger after a bass note has stopped.
    // The larger of the two cuts: the long analysis sees what the main one blurs together (bass notes), the main one
    // what the long window smears (the partials of a voice, which move and are far enough apart). Replacing the main
    // targets instead lost a third of the cuts around 700 Hz on sung voices.
    // Below 400 Hz the bells of the long analysis do part of it (all of it below 250 Hz): see runLowBandAnalysis().
    const float* presenceNow = analyzerLinked.presence();
    if (settings.surgicalBass)
        for (int k = 0; k <= lowEndBin; ++k)
            reduction[k] = mainLowShare[(std::size_t) k] * std::max (reduction[k], lowBlend[(std::size_t) k] * lowMapped[(std::size_t) k] * presenceNow[k]);
    else
        for (int k = 0; k <= lowEndBin; ++k)
            reduction[k] = std::max (reduction[k], lowBlend[(std::size_t) k] * lowMapped[(std::size_t) k] * presenceNow[k]);
}

void SpectrairEngine::mainPath (float* const* piece, int numChannels, int run, const float* sidechain) noexcept
{
    const EngineSettings& s = settings;
    const bool listening = s.listenBand > 0;
    // The main path always carries the processed signal: monitoring must not change what the generator and the
    // budget react to. What is monitored is a second version of it.
    const bool splitNow = listening || s.monitor == MonitorMode::ReductionOnly || s.monitor == MonitorMode::EnhancementOnly;
    if (splitNow && ! split && ! zeroLatency)
    {
        stft.clearChannels (numChannels, 2 * numChannels);
        splitMute = 2 * stft.fftSize();
    }
    split = splitNow;
    float* second[kMaxChannels] {};
    for (int c = 0; c < numChannels; ++c)
        second[c] = monitored[(std::size_t) c].data();
    if (! zeroLatency)
    {
        float* io[2 * kMaxChannels] {};
        for (int c = 0; c < numChannels; ++c)
        {
            io[c] = piece[c];
            if (split)
            {
                std::copy (piece[c], piece[c] + run, second[c]);
                io[numChannels + c] = second[c];
            }
        }
        const float* side[1] = { sidechain };
        stft.process (io, split ? 2 * numChannels : numChannels, run, *this, sidechain != nullptr ? side : nullptr, sidechain != nullptr ? 1 : 0);
        lowBank.process (piece, piece, nullptr, numChannels, run); // surgical bass
        return;
    }
    // Zero Latency: the frame that ends with this piece sets where the gains go from this piece on.
    const float* inputs[kMaxChannels + 1] {};
    for (int c = 0; c < numChannels; ++c)
    {
        std::copy (piece[c], piece[c] + run, pieceIn[(std::size_t) c].begin());
        inputs[c] = pieceIn[(std::size_t) c].data();
    }
    if (sidechain != nullptr)
        inputs[numChannels] = sidechain;
    float* none[1] = { nullptr };
    stft.process (none, 0, run, *this, inputs, numChannels + (sidechain != nullptr ? 1 : 0));
    if (bellDelay > 0) // Low Latency: the filters work on the input of bellDelay samples ago
    {
        for (int i = 0; i < run; ++i)
        {
            for (int c = 0; c < numChannels; ++c)
                pieceDelayed[(std::size_t) c][(std::size_t) i] = bellInput.process (c, pieceIn[(std::size_t) c][(std::size_t) i]);
            bellInput.advance();
        }
        for (int c = 0; c < numChannels; ++c)
            inputs[c] = pieceDelayed[(std::size_t) c].data();
    }
    bank.process (inputs, piece, second, numChannels, run); // second: with the cuts, without the air
    lowBank.process (piece, piece, nullptr, numChannels, run); // surgical bass
    if (listening)
    {
        const auto& b = s.bands[(std::size_t) std::clamp (s.listenBand - 1, 0, kNumBands - 1)];
        if (b.hz != listenHz || b.widthOct != listenOct)
        {
            listenHz = b.hz;
            listenOct = b.widthOct;
            for (auto& f : listenFilter)
                f.design (Biquad::Type::BandPass, b.hz, 0.5 / std::sinh (0.34657359 * std::clamp (b.widthOct, 0.1, 4.0)), 0.0, fs);
        }
        for (int c = 0; c < numChannels; ++c)
            for (int i = 0; i < run; ++i)
                second[c][i] = (float) listenFilter[(std::size_t) c].process (inputs[c][i] - second[c][i]);
    }
    else if (s.monitor == MonitorMode::ReductionOnly)
        for (int c = 0; c < numChannels; ++c)
            for (int i = 0; i < run; ++i)
                second[c][i] = inputs[c][i] - second[c][i];
}

void SpectrairEngine::computeBudget (int numChannels, int numBins) noexcept
{
    const EngineSettings& s = settings;
    const double df = fs / stft.fftSize();
    const int kHf0 = std::clamp ((int) (2000.0 / df), 1, numBins - 1), kHf1 = std::clamp ((int) (16000.0 / df), 1, numBins - 1);
    const float* p = powerLinked.data();
    const float* r = targetReduction[0].data();
    const float* e = targetEnhance[0].data();
    const double trans = analyzerLinked.transient();

    // Aggregates of the target curves (one pass); every measure is then linear in the scales, so the
    // bisection below costs O(1) per step. D_bright uses the first-order (energy-weighted dB) change of
    // the 2-16 kHz share, |mean_HF(gain) - mean_all(gain)|, which matches the exact value within a few
    // tenths of a dB for the gains involved.
    double sp = 0, sr = 0, se = 0, hfP = 0, hfR = 0, hfE = 0, sTrans = 0, nTrans = 0, sSt = 0;
    for (int k = 1; k < numBins; ++k)
    {
        const double pk = p[k];
        sp += pk; sr += pk * r[k]; se += pk * e[k];
        if (k >= kHf0 && k <= kHf1) { hfP += pk; hfR += pk * r[k]; hfE += pk * e[k]; }
        const double f = k * df;
        if (f > 1000.0 && f < 8000.0) { sTrans += r[k]; nTrans += 1; }
        if (numChannels > 1) sSt += std::abs (targetReduction[0][(std::size_t) k] - targetReduction[1][(std::size_t) k]);
    }
    sp = std::max (sp, 1.0e-20);
    hfP = std::max (hfP, 1.0e-20);
    const double resMean = sr / sp;
    const double brightE = hfE / hfP - se / sp, brightR = hfR / hfP - sr / sp;
    const double harmUnit = exciterGainTarget * kExciterMakeup * std::sqrt (exciterPower / std::max (signalPower, 1.0e-24));
    const double transMean = trans * sTrans / std::max (1.0, nTrans);
    const double stereoMean = (numChannels > 1) ? sSt / numBins : 0.0;
    auto measure = [&] (double lr, double le) {
        return SpectralBudget::cost (SpectralBudget::normalise (lr * resMean, std::abs (le * brightE - lr * brightR), le * harmUnit,
                                                                lr * transMean, lr * stereoMean));
    };

    double modeScale = 1.0;
    if (s.mode == ProcessingMode::MixBus) modeScale = 0.5;
    const double jMax = (s.mode == ProcessingMode::Creative || ! s.coordination) ? 1.0e9 : SpectralBudget::maxCost (s.spectralBudget, modeScale);
    double targetE = 1.0, targetR = 1.0;
    const double j = measure (1.0, 1.0);
    if (j > jMax)
    {
        // Scale the enhancement first (bisection), then the reduction.
        double lo = 0.0, hi = 1.0;
        if (measure (1.0, 0.0) <= jMax)
        {
            for (int i = 0; i < 12; ++i) { const double mid = 0.5 * (lo + hi); (measure (1.0, mid) > jMax ? hi : lo) = mid; }
            targetE = lo;
        }
        else
        {
            targetE = 0.0;
            for (int i = 0; i < 12; ++i) { const double mid = 0.5 * (lo + hi); (measure (mid, 0.0) > jMax ? hi : lo) = mid; }
            targetR = lo;
        }
    }
    // Smooth the scales: fast when tightening (about 2 frames), slow when relaxing (about 0.4 s).
    const double frameRate = analysisRate;
    const double aFast = onePoleCoefficient (2.0 / frameRate, frameRate), aSlow = onePoleCoefficient (0.4, frameRate);
    lambdaE = targetE + ((targetE < lambdaE) ? aFast : aSlow) * (lambdaE - targetE);
    lambdaR = targetR + ((targetR < lambdaR) ? aFast : aSlow) * (lambdaR - targetR);
    tel.budgetCost = (float) j;
    tel.budgetLimit = (float) std::min (jMax, 1.0e6);
}

void SpectrairEngine::process (float* const* io, int numChannels, int numSamples, const float* const* sidechain, int sidechainChannels) noexcept
{
    ScopedFlushDenormals noDenormals;
    numChannels = std::clamp (numChannels, 1, maxChannels);
    const EngineSettings& s = settings;
    if (primePending) // here rather than in reset(): the settings of this block are the ones that count
    {
        primePending = false;
        if (zeroLatency && songApplied && s.depth > 0.0 && s.amount > 0.0)
            primeKnown (numChannels);
    }
    const bool ms = s.stereo == StereoMode::MidSide && numChannels == 2;

    int offset = 0;
    while (offset < numSamples)
    {
        const int len = std::min (numSamples - offset, (int) dryBuffer[0].size());
        float* ch[kMaxChannels] {};
        for (int c = 0; c < numChannels; ++c)
            ch[c] = io[c] + offset;

        // Keep the dry input (for the mix and for delta), encode M/S.
        for (int c = 0; c < numChannels; ++c)
            std::copy (ch[c], ch[c] + len, dryBuffer[(std::size_t) c].begin());
        if (ms)
            for (int i = 0; i < len; ++i)
            {
                const float l = ch[0][i], r = ch[1][i];
                ch[0][i] = 0.5f * (l + r);
                ch[1][i] = 0.5f * (l - r);
            }

        // Sidechain: band-limited mono sum, framed on the main STFT clock (analysis only).
        sidechainActive = sidechain != nullptr && sidechainChannels > 0 && s.sidechain != SidechainMode::Off;
        if (sidechainActive)
        {
            const int scCh = std::min (sidechainChannels, 2);
            for (int i = 0; i < len; ++i)
            {
                double acc = 0.0;
                for (int c = 0; c < scCh; ++c)
                    acc += scLp[(std::size_t) c].process (scHp[(std::size_t) c].process (sidechain[c][offset + i]));
                scMono[(std::size_t) i] = (float) (acc / scCh);
            }
        }

        // Run the STFT in pieces that end right before each frame and give the frame its own sample, so
        // that frame-rate decisions (exciter amount) apply from exactly the frame's sample whatever the
        // host block size is (block-size invariance, tested).
        for (int done = 0; done < len;)
        {
            const int until = stft.samplesUntilNextFrame();
            const int run = std::min (len - done, (until > 1) ? until - 1 : 1);
            float* sub[kMaxChannels] {};
            for (int c = 0; c < numChannels; ++c)
                sub[c] = ch[c] + done;
            const float* scSub[1] = { scMono.data() + done };
            {
                // Feed the long low-band analysis with the samples the STFT is about to see.
                const int nl = (int) lowRing[0].size();
                const bool keyedNow = sidechainActive && s.sidechain == SidechainMode::Key;
                int pos = lowRingPos;
                for (int i = 0; i < run; ++i)
                {
                    for (int c = 0; c < numChannels; ++c)
                        lowRing[(std::size_t) c][(std::size_t) pos] = sub[c][i];
                    if (keyedNow)
                        lowRing[kMaxChannels][(std::size_t) pos] = scSub[0][i];
                    if (++pos == nl) pos = 0;
                }
                lowRingPos = pos;
            }
            mainPath (sub, numChannels, run, sidechainActive ? scSub[0] : nullptr);

            // Harmonic generator on the processed signal (parallel, harmonics only), main path delayed to match.
            SPECTRAIR_SCOPE ("samples: harmonics");
            const bool restoring = restorer.active() && s.listenBand == 0;
            {
                const float* in[kMaxChannels] {};
                float* harmonicsOut[kMaxChannels] {};
                float* restoredOut[kMaxChannels] {};
                for (int c = 0; c < numChannels; ++c)
                {
                    in[c] = ch[c] + done;
                    harmonicsOut[c] = harmonics[(std::size_t) c].data();
                    restoredOut[c] = restored[(std::size_t) c].data();
                }
                if (exciterRunning)
                    for (int first = 0; first < numChannels; first += 2)
                        exciters[(std::size_t) (first / 2)].process (in + first, harmonicsOut + first, std::min (2, numChannels - first), run);
                if (restoring)
                    restorer.process (in, restoredOut, numChannels, run);
            }
            const bool generatedHeard = s.monitor != MonitorMode::ReductionOnly && s.listenBand == 0;
            const bool enhancementOnly = s.monitor == MonitorMode::EnhancementOnly && s.listenBand == 0;
            auto heard = [&] (int c, int i, float processed) { // what goes to the output of the main path
                if (! split) return processed;
                if (splitMute > 0) return 0.0f;
                const float other = monitored[(std::size_t) c][(std::size_t) i];
                return enhancementOnly ? processed - other : other;
            };
            for (int i = 0; i < run; ++i)
            {
                exciterGain = exciterGainTarget + aExciterGain * (exciterGain - exciterGainTarget);
                const float g = (float) (exciterGain * kExciterMakeup);
                for (int c = 0; c < numChannels; ++c)
                {
                    const float h = exciterRunning ? harmonics[(std::size_t) c][(std::size_t) i] : 0.0f;
                    const float x = ch[c][done + i];
                    const float dly = mainDelay.process (c, heard (c, i, x));
                    exciterPower = (double) h * h + aPower * (exciterPower - (double) h * h);
                    signalPower = (double) x * x + aPower * (signalPower - (double) x * x);
                    const float generated = (float) airChannel[(std::size_t) c] * (g * h + (restoring ? restored[(std::size_t) c][(std::size_t) i] : 0.0f));
                    ch[c][done + i] = generatedHeard ? dly + generated : dly;
                }
                mainDelay.advance();
                splitMute = std::max (0, splitMute - 1);
            }
            done += run;
        }
        if (ms)
            for (int i = 0; i < len; ++i)
            {
                const float m = ch[0][i], sd = ch[1][i];
                ch[0][i] = m + sd;
                ch[1][i] = m - sd;
            }
        // The match with a reference: a fixed tonal correction of what is heard.
        if ((s.monitor == MonitorMode::Output || s.monitor == MonitorMode::Delta) && s.listenBand == 0)
            toneMatch.process (ch, numChannels, len);

        // Dry path (latency compensated), mix, gain match, output, monitoring.
        SPECTRAIR_SCOPE ("samples: output stage");
        const double outGain = dbToGain (s.outputDb);
        const double mix = clamp01 (s.mix);
        const double ceilingGain = dbToGain (std::min (0.0, s.limiterCeilingDb));
        const bool output = s.monitor == MonitorMode::Output && s.listenBand == 0;
        const bool match = s.gainMatch && output;
        if (match && ! matching)
        {
            for (auto& k : kWet)
                k.reset();
            gainMatchDry = gainMatchWet = 0.0;
            matchWarmup = (int) (0.1 * fs); // the weighting filters settle before anything is averaged
        }
        matching = match;
        for (int i = 0; i < len; ++i)
        {
            float dryS[kMaxChannels] {}, frame[kMaxChannels] {};
            for (int c = 0; c < numChannels; ++c)
                dryS[c] = dryDelay.process (c, dryBuffer[(std::size_t) c][(std::size_t) i]);
            dryDelay.advance();
            const double eDry = meterIn.process (dryS, numChannels); // K-weighted energy of the dry side
            double matchTarget = 1.0;
            if (match)
            {
                // Gain match on K-weighted energy (BS.1770), i.e. at equal loudness; held below -70 LUFS.
                double eWet = 0.0;
                for (int c = 0; c < numChannels; ++c)
                {
                    const auto& role = roles[(std::size_t) c];
                    const double kw = kWet[(std::size_t) c].process (role.processed ? ch[c][i] : dryS[c]);
                    eWet += (role.processed ? role.loudnessWeight : 0.0) * (kw * kw);
                }
                if (matchWarmup > 0)
                    --matchWarmup;
                else if (eDry > 0.0 || gainMatchDry > 0.0)
                {
                    gainMatchDry = eDry + aGainMatch * (gainMatchDry - eDry);
                    gainMatchWet = eWet + aGainMatch * (gainMatchWet - eWet);
                }
                matchTarget = gainMatchDry > 1.2e-7 ? std::clamp (std::sqrt (gainMatchDry / (gainMatchWet + 1.0e-12)), 0.25, 4.0) : gainMatchState;
            }
            gainMatchState = matchTarget + aGainMatchApply * (gainMatchState - matchTarget);
            for (int c = 0; c < numChannels; ++c)
            {
                const float wet = roles[(std::size_t) c].processed ? ch[c][i] : dryS[c]; // the LFE passes untouched
                float y = wet;
                if (output)
                    y = (float) (mix * gainMatchState * wet + (1.0 - mix) * dryS[c]);
                else if (s.monitor == MonitorMode::Delta && s.listenBand == 0)
                    y = wet - dryS[c];
                frame[c] = (float) (outGain * y);
            }
            if (limiterMode == LimiterMode::TruePeak) // keeps its latency whatever is monitored
                limiter.process (frame, numChannels, output ? ceilingGain : 1.0e9);
            else if (s.limiter == LimiterMode::SoftClip && output)
                for (int c = 0; c < numChannels; ++c)
                    frame[c] = TruePeakLimiter::softClip (frame[c], ceilingGain);
            meterOut.process (frame, numChannels);
            for (int c = 0; c < numChannels; ++c)
                ch[c][i] = frame[c];
        }
        offset += len;
    }
}
} // namespace spectrair

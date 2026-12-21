#include "Engine/SpectrairEngine.h"
#include "DSP/Core/Denormals.h"
#include "DSP/Core/MathUtils.h"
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
        case QualityMode::LowLatency:  fftOrder = 8;  overlap = 4; break;
        case QualityMode::Balanced:    fftOrder = 11; overlap = 4; break;
        case QualityMode::HighQuality: fftOrder = 11; overlap = 8; break;
        case QualityMode::Ultra:       fftOrder = 12; overlap = 8; break;
    }
    fftOrder += rateSteps;
}

int SpectrairEngine::latencyFor (QualityMode q, double sampleRate) noexcept
{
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
    stft.prepare (maxChannels, order, overlap, 1);
    const int n = stft.numBins();
    SpectralAnalyzer::Config ac { fs, stft.fftSize(), stft.hopSize() };
    {
        // Long low-band analysis: 8192 at 44.1/48 kHz (scaled with the rate), one frame per ~512 samples.
        const int rateSteps = std::clamp ((int) std::lround (std::log2 (std::max (fs, 8000.0) / 48000.0)), 0, 2);
        lowFft.prepare (13 + rateSteps);
        const int nl = lowFft.size();
        lowEvery = std::max (1, (512 << rateSteps) / stft.hopSize());
        const double dfMain = fs / stft.fftSize();
        lowF1 = std::clamp (20.0 * dfMain, 500.0, 2500.0);   // ~20 main bins: below that, low notes blur
        lowF2 = 1.8 * lowF1;
        SpectralAnalyzer::Config lc { fs, nl, lowEvery * stft.hopSize(), 1.3 * lowF2, 0.5 };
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
    }
    analyzerLinked.prepare (ac);
    analyzerSidechain.prepare (ac);
    for (int c = 0; c < kMaxChannels; ++c)
    {
        analyzerOwn[(std::size_t) c].prepare (ac);
        smoothReduction[(std::size_t) c].prepare (n, fs, stft.fftSize(), stft.hopSize());
        smoothEnhance[(std::size_t) c].prepare (n, fs, stft.fftSize(), stft.hopSize());
        for (auto* v : { &targetReduction, &targetEnhance, &appliedReduction, &appliedEnhance, &powerOwn })
            (*v)[(std::size_t) c].assign ((std::size_t) n, 0.0f);
    }
    powerLinked.assign ((std::size_t) n, 0.0f);
    powerSidechain.assign ((std::size_t) n, 0.0f);
    formants.prepare (fs, stft.fftSize(), stft.hopSize());
    formantMaskLow.assign ((std::size_t) analyzerLow.numBins(), 0.0f);
    masking.prepare (analyzerLinked);
    maskingLow.prepare (analyzerLow);
    evidence.assign ((std::size_t) n, 0.0f);
    evidenceLow.assign ((std::size_t) analyzerLow.numBins(), 0.0f);
    for (auto* v : { &crossRe, &crossIm, &autoA, &autoB, &linkPerBin })
        v->assign ((std::size_t) n, 0.0f);
    aCoherence = onePoleCoefficient (0.15, fs / stft.hopSize());
    scratch.assign ((std::size_t) n, 0.0f);
    linkedReduction.assign ((std::size_t) n, 0.0f);
    exciter.prepare (fs, maxChannels, longExciterFilters (q));
    exciterDelay = HarmonicExciter::latencySamples (longExciterFilters (q));
    restorer.prepare (fs, stft.fftSize(), stft.hopSize(), maxChannels, longExciterFilters (q)); // same latency
    const int processing = stft.latencySamples() + exciterDelay; // the dry path joins before the limiter
    dryDelay.prepare (maxChannels, processing + 1);
    dryDelay.setDelay (processing);
    limiter.prepare (fs, maxChannels);
    latency = processing + (limiterMode == LimiterMode::TruePeak ? limiter.latencySamples() : 0);
    curves.prepare (n, analyzerLinked.binHz());
    curvesLow.prepare (analyzerLow.numBins(), analyzerLow.binHz());
    for (int c = 0; c < 2; ++c)
    {
        kDry[(std::size_t) c].prepare (fs);
        kWet[(std::size_t) c].prepare (fs);
    }
    meterIn.prepare (fs);
    meterOut.prepare (fs);
    mainDelay.prepare (maxChannels, exciterDelay + 1);
    mainDelay.setDelay (exciterDelay);
    scMono.assign ((std::size_t) std::max (1, maxBlockSize), 0.0f);
    dryBuffer.assign ((std::size_t) maxChannels, std::vector<float> ((std::size_t) std::max (1, maxBlockSize), 0.0f));
    aExciterGain = onePoleCoefficient (0.010, fs);
    aGainMatch = onePoleCoefficient (1.5, fs);
    aGainMatchApply = onePoleCoefficient (0.05, fs);
    aPower = onePoleCoefficient (0.3, fs);
    for (int c = 0; c < 2; ++c)
    {
        scHp[(std::size_t) c].design (Biquad::Type::HighPass, std::max (10.0, settings.sidechainHpHz), 0.7071, 0.0, fs);
        scLp[(std::size_t) c].design (Biquad::Type::LowPass, std::min (0.45 * fs, settings.sidechainLpHz), 0.7071, 0.0, fs);
    }
    reset();
}

void SpectrairEngine::reset() noexcept
{
    stft.reset();
    analyzerLinked.reset();
    analyzerSidechain.reset();
    analyzerLow.reset();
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
        analyzerOwn[(std::size_t) c].reset();
        smoothReduction[(std::size_t) c].reset();
        smoothEnhance[(std::size_t) c].reset();
        std::fill (appliedReduction[(std::size_t) c].begin(), appliedReduction[(std::size_t) c].end(), 0.0f);
        std::fill (appliedEnhance[(std::size_t) c].begin(), appliedEnhance[(std::size_t) c].end(), 0.0f);
    }
    limiter.reset();
    for (int c = 0; c < 2; ++c)
    {
        kDry[(std::size_t) c].reset();
        kWet[(std::size_t) c].reset();
    }
    meterIn.reset();
    meterOut.reset();
    exciter.reset();
    restorer.reset();
    dryDelay.reset();
    mainDelay.reset();
    for (auto& f : scHp) f.reset();
    for (auto& f : scLp) f.reset();
    lambdaR = lambdaE = 1.0;
    exciterGain = exciterGainTarget = 0.0;
    exciterPower = signalPower = 0.0;
    gainMatchState = 1.0;
    gainMatchDry = gainMatchWet = 0.0;
    tel = {};
    frameCount = 0;
}

void SpectrairEngine::setSettings (const EngineSettings& s) noexcept
{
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
    const bool curvesChanged = curves.update (settings);
    curvesLow.update (settings);
    for (int c = 0; c < kMaxChannels; ++c)
    {
        smoothReduction[(std::size_t) c].setTimes (settings.attackMs, settings.releaseMs, curves.attackScale(), curves.releaseScale(), curvesChanged);
        smoothEnhance[(std::size_t) c].setTimes (40.0, 250.0);
    }
    exciter.setParameters (settings.excitation, 3000.0, settings.timbre);
    restorer.setParameters (settings.mode == ProcessingMode::SpectralControl ? 0.0 : settings.restore * clamp01 (settings.amount),
                            settings.restoreAuto, settings.restoreHz);
    if (scFiltersChanged)
        for (int c = 0; c < 2; ++c)
        {
            scHp[(std::size_t) c].design (Biquad::Type::HighPass, std::max (10.0, settings.sidechainHpHz), 0.7071, 0.0, fs);
            scLp[(std::size_t) c].design (Biquad::Type::LowPass, std::min (0.45 * fs, settings.sidechainLpHz), 0.7071, 0.0, fs);
        }
}

void SpectrairEngine::processFrame (std::complex<float>* const* spectra, int numChannels,
                                    const std::complex<float>* const* analysis, int numAnalysis, int numBins) noexcept
{
    ++frameCount;
    const EngineSettings& s = settings;
    const double drive = dbToPower (s.inputDriveDb);
    const double link = clamp01 (s.link);
    const double detail = clamp01 (s.detail);
    const double persistTau = 0.15 + 1.05 * clamp01 (s.selectivity);

    // --- ZAPE: power spectra (detector drive applies to the analysis only) ---
    std::fill (powerLinked.begin(), powerLinked.end(), 0.0f);
    for (int c = 0; c < numChannels; ++c)
        for (int k = 0; k < numBins; ++k)
        {
            const float p = (float) (std::norm (spectra[c][k]) * drive);
            powerOwn[(std::size_t) c][(std::size_t) k] = p;
            powerLinked[(std::size_t) k] = std::max (powerLinked[(std::size_t) k], p);
        }
    const bool haveSidechain = sidechainActive && numAnalysis > 0;
    if (haveSidechain)
        for (int k = 0; k < numBins; ++k)
            powerSidechain[(std::size_t) k] = (float) (std::norm (analysis[0][k]) * drive);
    const bool keyed = s.sidechain == SidechainMode::Key && haveSidechain;
    analyzerLinked.analyse (keyed ? powerSidechain.data() : powerLinked.data(), detail, persistTau, s.eventPersistence);
    const bool perChannel = link < 0.999 && numChannels > 1 && ! keyed;
    if (perChannel)
        for (int c = 0; c < numChannels; ++c)
            analyzerOwn[(std::size_t) c].analyse (powerOwn[(std::size_t) c].data(), detail, persistTau, s.eventPersistence);
    const bool unmask = s.sidechain == SidechainMode::Unmask && haveSidechain;
    if (unmask)
        analyzerSidechain.analyse (powerSidechain.data(), detail, persistTau, s.eventPersistence);
    restorer.analyse (powerLinked.data()); // always: the detected cutoff is shown even when Restore is off
    // Formant tracking (character preservation) for voices: Vocal Integrity and Hybrid modes.
    const bool formantMode = s.formantProtection && (s.mode == ProcessingMode::VocalIntegrity || s.mode == ProcessingMode::Hybrid);
    FormantProtection protection {};
    if (formantMode)
    {
        const float* tonal = analyzerLinked.tonality();
        const float* pres = analyzerLinked.presence();
        const double dfMain = fs / stft.fftSize();
        const int v0 = std::max (1, (int) (100.0 / dfMain)), v1 = std::min (numBins - 1, (int) (2000.0 / dfMain));
        double voiced = 0.0;
        for (int k = v0; k <= v1; ++k)
            voiced += (double) tonal[k] * pres[k];
        formants.analyse (keyed ? powerSidechain.data() : powerLinked.data(), voiced / std::max (1, v1 - v0 + 1));
        protection = { formants.mask(), formants.confidence() };
    }
    if (++lowCounter >= lowEvery)
    {
        lowCounter = 0;
        runLowBandAnalysis (numChannels, keyed, drive, detail, persistTau);
    }

    // --- ZRCE / ZRCS: reduction targets (the low band from the long analysis) ---
    const float* audible = nullptr;
    const bool judge = s.audibleOnly > 0.0 && s.depth > 0.0;
    if (judge || learnCollector.running())
        ResonanceControl::computeEvidence (analyzerLinked, s, evidence.data());
    learnCollector.collect (analyzerLinked, evidence.data(), s.lowHz, s.highHz);
    if (judge)
    {
        masking.analyse (analyzerLinked, evidence.data());
        audible = masking.weight();
    }
    ResonanceControl::computeTargets (analyzerLinked, s, curves, linkedReduction.data(), nullptr, protection, audible);
    blendLowBand (linkedReduction.data());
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
    for (int c = 0; c < numChannels; ++c)
    {
        float* r = targetReduction[(std::size_t) c].data();
        if (perChannel)
        {
            ResonanceControl::computeTargets (analyzerOwn[(std::size_t) c], s, curves, scratch.data(), nullptr, protection, audible);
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
                targetReduction[(std::size_t) c][(std::size_t) k] = std::min (curves.maxCutDb()[k], targetReduction[(std::size_t) c][(std::size_t) k] + extra);
        }
    }

    // --- ZHRE / ZAPEI: enhancement targets; ZSCI: no lift where the engine reduces ---
    // Typical soft-detection cuts are 0.5-1.5 dB (median 0.5, 90th percentile 1.4 dB measured on the
    // validation material), so a cut of 1.5 dB already forbids any lift on its bin. The rule is applied
    // to the targets (so that the budget sees what will be applied) and again to the smoothed gains
    // below (so that the frequency and time smoothing of the lift cannot refill a cut).
    airScale = SpectralAir::adaptiveScale (analyzerLinked, s);
    SpectralAir::computeTargets (analyzerLinked, s, airScale, scratch.data());
    for (int c = 0; c < numChannels; ++c)
    {
        float* e = targetEnhance[(std::size_t) c].data();
        const float* r = targetReduction[(std::size_t) c].data();
        for (int k = 0; k < numBins; ++k)
            e[k] = scratch[(std::size_t) k] * (s.coordination ? coordinationFactor (r[k]) : 1.0f);
    }

    // Mid/Side balance: -1 works on the Mid only, +1 on the Side only.
    airChannel = { 1.0, 1.0 };
    if (s.stereo == StereoMode::MidSide && numChannels == 2)
    {
        const double depthShare[2] = { std::min (1.0, 1.0 - s.msDepth), std::min (1.0, 1.0 + s.msDepth) };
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
    exciterGainTarget = clamp01 (s.harmonicDensity) * clamp01 (s.amount) * airScale * noiseGuard
                        * (s.coordination ? (1.0 - smoothstep (suppressedTarget, 0.5, 4.0)) : 1.0);

    // --- ZSB: budget (sets lambdaR, lambdaE) ---
    computeBudget (numChannels, numBins);

    // --- ZTCE + application ---
    double sumP = 0.0, sumR = 0.0, sumE = 0.0, maxR = 0.0;
    for (int c = 0; c < numChannels; ++c)
    {
        float* tr = targetReduction[(std::size_t) c].data();
        float* te = targetEnhance[(std::size_t) c].data();
        for (int k = 0; k < numBins; ++k)
        {
            tr[k] *= (float) lambdaR;
            te[k] *= (float) lambdaE;
        }
        const float* r = smoothReduction[(std::size_t) c].process (tr, 400.0);
        const float* eSmooth = smoothEnhance[(std::size_t) c].process (te, 200.0);
        std::copy (r, r + numBins, appliedReduction[(std::size_t) c].begin());
        float* e = appliedEnhance[(std::size_t) c].data(); // the smoother keeps its own state
        for (int k = 0; k < numBins; ++k)
            e[k] = s.coordination ? eSmooth[k] * coordinationFactor (r[k]) : eSmooth[k];
        std::complex<float>* X = spectra[c];
        const float* listen = curves.listenWeight();
        for (int k = 0; k < numBins; ++k)
        {
            if (s.listenBand > 0) // hear only what is removed inside the chosen band
                X[k] *= listen[k] * (1.0f - fastExp2 (-0.16609640f * r[k]));
            else switch (s.monitor)
            {
                case MonitorMode::ReductionOnly:   X[k] *= (float) (1.0 - dbToGain (-r[k])); break;
                case MonitorMode::EnhancementOnly: X[k] *= (float) (dbToGain (-r[k]) * (dbToGain (e[k]) - 1.0)); break;
                case MonitorMode::Output:
                case MonitorMode::Delta:           X[k] *= fastExp2 (0.16609640f * (e[k] - r[k])); break; // 10^(dB/20)
            }
            const double p = powerOwn[(std::size_t) c][(std::size_t) k];
            sumP += p; sumR += p * r[k]; sumE += p * e[k];
            maxR = std::max (maxR, (double) r[k]);
        }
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

void SpectrairEngine::runLowBandAnalysis (int numChannels, bool keyed, double drive, double detail, double persistTau) noexcept
{
    const int nl = lowFft.size();
    const int nLow = analyzerLow.numBins();
    std::fill (lowPower.begin(), lowPower.end(), 0.0f);
    auto accumulate = [&] (const std::vector<float>& ring) {
        // The ring holds the last nl samples up to this frame's newest; lowRingPos is the oldest.
        for (int i = 0; i < nl; ++i)
        {
            int idx = lowRingPos + i;
            if (idx >= nl) idx -= nl;
            lowFrame[(std::size_t) i] = ring[(std::size_t) idx] * lowWindow[(std::size_t) i];
        }
        lowFft.forward (lowFrame.data(), lowSpectrum.data());
        for (int k = 0; k < nLow; ++k)
            lowPower[(std::size_t) k] = std::max (lowPower[(std::size_t) k], (float) (std::norm (lowSpectrum[(std::size_t) k]) * drive));
    };
    if (keyed)
        accumulate (lowRing[kMaxChannels]);
    else
        for (int c = 0; c < numChannels; ++c)
            accumulate (lowRing[(std::size_t) c]);
    analyzerLow.analyse (lowPower.data(), detail, persistTau, settings.eventPersistence);
    const bool formantMode = settings.formantProtection && (settings.mode == ProcessingMode::VocalIntegrity || settings.mode == ProcessingMode::Hybrid);
    FormantProtection protection {};
    if (formantMode)
    {
        for (int k = 0; k < nLow; ++k)
            formantMaskLow[(std::size_t) k] = formants.protectionAt (k * analyzerLow.binHz());
        protection = { formantMaskLow.data(), formants.confidence() };
    }
    const float* audible = nullptr;
    if (settings.audibleOnly > 0.0 && settings.depth > 0.0)
    {
        ResonanceControl::computeEvidence (analyzerLow, settings, evidenceLow.data());
        maskingLow.analyse (analyzerLow, evidenceLow.data());
        audible = maskingLow.weight();
    }
    ResonanceControl::computeTargets (analyzerLow, settings, curvesLow, lowReduction.data(), &analyzerLinked, protection, audible);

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
}

void SpectrairEngine::blendLowBand (float* reduction) const noexcept
{
    // The long window lags the main frame by about 1.5 main frames; the main analysis' presence of NOW
    // gates its cut, so that a cut does not linger after a bass note has stopped.
    const float* presenceNow = analyzerLinked.presence();
    for (int k = 0; k <= lowEndBin; ++k)
    {
        const float w = lowBlend[(std::size_t) k];
        reduction[k] = w * lowMapped[(std::size_t) k] * presenceNow[k] + (1.0f - w) * reduction[k];
    }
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
    const double frameRate = fs / stft.hopSize();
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
            stft.process (sub, numChannels, run, *this, sidechainActive ? scSub : nullptr, sidechainActive ? 1 : 0);

            // Harmonic generator on the processed signal (parallel, harmonics only), main path delayed to match.
            for (int i = done; i < done + run; ++i)
            {
                exciterGain = exciterGainTarget + aExciterGain * (exciterGain - exciterGainTarget);
                float restored[kMaxChannels] {};
                if (restorer.active() && s.listenBand == 0)
                {
                    float in[kMaxChannels] {};
                    for (int c = 0; c < numChannels; ++c)
                        in[c] = ch[c][i];
                    restorer.process (in, restored, numChannels);
                }
                for (int c = 0; c < numChannels; ++c)
                {
                    const float x = ch[c][i];
                    const float h = exciter.process (c, x);
                    const float dly = mainDelay.process (c, x);
                    exciterPower = (double) h * h + aPower * (exciterPower - (double) h * h);
                    signalPower = (double) dly * dly + aPower * (signalPower - (double) dly * dly);
                    const float hScaled = (float) airChannel[(std::size_t) c] * ((float) (exciterGain * kExciterMakeup) * h + restored[c]);
                    ch[c][i] = (s.monitor == MonitorMode::ReductionOnly || s.listenBand > 0) ? dly : dly + hScaled;
                }
                mainDelay.advance();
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

        // Dry path (latency compensated), mix, gain match, output, monitoring.
        const double outGain = dbToGain (s.outputDb);
        const double mix = clamp01 (s.mix);
        const double ceilingGain = dbToGain (std::min (0.0, s.limiterCeilingDb));
        for (int i = 0; i < len; ++i)
        {
            double eDry = 0.0, eWet = 0.0;
            float dryS[kMaxChannels] {}, frame[kMaxChannels] {};
            for (int c = 0; c < numChannels; ++c)
            {
                dryS[c] = dryDelay.process (c, dryBuffer[(std::size_t) c][(std::size_t) i]);
                const double kd = kDry[(std::size_t) c].process (dryS[c]), kw = kWet[(std::size_t) c].process (ch[c][i]);
                eDry += kd * kd;
                eWet += kw * kw;
            }
            dryDelay.advance();
            meterIn.process (dryS, numChannels);
            // Gain match on K-weighted energy (BS.1770), i.e. at equal loudness; held below -70 LUFS.
            if (eDry > 0.0 || gainMatchDry > 0.0)
            {
                gainMatchDry = eDry + aGainMatch * (gainMatchDry - eDry);
                gainMatchWet = eWet + aGainMatch * (gainMatchWet - eWet);
            }
            const bool output = s.monitor == MonitorMode::Output && s.listenBand == 0;
            double matchTarget = 1.0;
            if (s.gainMatch && output)
                matchTarget = gainMatchDry > 1.2e-7 ? std::clamp (std::sqrt (gainMatchDry / (gainMatchWet + 1.0e-12)), 0.25, 4.0) : gainMatchState;
            gainMatchState = matchTarget + aGainMatchApply * (gainMatchState - matchTarget);
            for (int c = 0; c < numChannels; ++c)
            {
                const float wet = ch[c][i];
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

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

void SpectrairEngine::prepare (double sampleRate, int maxBlockSize, int numChannels, QualityMode q)
{
    fs = sampleRate;
    maxChannels = std::clamp (numChannels, 1, kMaxChannels);
    quality = q;
    int order = 11, overlap = 4;
    qualityGeometry (q, fs, order, overlap);
    stft.prepare (maxChannels, order, overlap, 1);
    const int n = stft.numBins();
    SpectralAnalyzer::Config ac { fs, stft.fftSize(), stft.hopSize() };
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
    scratch.assign ((std::size_t) n, 0.0f);
    linkedReduction.assign ((std::size_t) n, 0.0f);
    exciter.prepare (fs, maxChannels);
    exciterDelay = HarmonicExciter::latencySamples();
    latency = stft.latencySamples() + exciterDelay;
    dryDelay.prepare (maxChannels, latency + 1);
    dryDelay.setDelay (latency);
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
    for (int c = 0; c < kMaxChannels; ++c)
    {
        analyzerOwn[(std::size_t) c].reset();
        smoothReduction[(std::size_t) c].reset();
        smoothEnhance[(std::size_t) c].reset();
        std::fill (appliedReduction[(std::size_t) c].begin(), appliedReduction[(std::size_t) c].end(), 0.0f);
        std::fill (appliedEnhance[(std::size_t) c].begin(), appliedEnhance[(std::size_t) c].end(), 0.0f);
    }
    exciter.reset();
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
        case ProcessingMode::MixBus:          settings.maxCutDb = std::min (settings.maxCutDb, 6.0); settings.enhanceCeilingDb = std::min (settings.enhanceCeilingDb, 3.0); break;
        case ProcessingMode::VocalIntegrity:  settings.characterPreservation = std::max (settings.characterPreservation, 0.6); break;
        case ProcessingMode::Instrument:
        case ProcessingMode::Hybrid:
        case ProcessingMode::Creative:        break;
    }
    for (int c = 0; c < kMaxChannels; ++c)
    {
        smoothReduction[(std::size_t) c].setTimes (settings.attackMs, settings.releaseMs);
        smoothEnhance[(std::size_t) c].setTimes (40.0, 250.0);
    }
    exciter.setParameters (settings.excitation, 3000.0);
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
    analyzerLinked.analyse (keyed ? powerSidechain.data() : powerLinked.data(), detail, persistTau);
    const bool perChannel = link < 0.999 && numChannels > 1 && ! keyed;
    if (perChannel)
        for (int c = 0; c < numChannels; ++c)
            analyzerOwn[(std::size_t) c].analyse (powerOwn[(std::size_t) c].data(), detail, persistTau);
    const bool unmask = s.sidechain == SidechainMode::Unmask && haveSidechain;
    if (unmask)
        analyzerSidechain.analyse (powerSidechain.data(), detail, persistTau);

    // --- ZRCE / ZRCS: reduction targets ---
    ResonanceControl::computeTargets (analyzerLinked, s, linkedReduction.data());
    for (int c = 0; c < numChannels; ++c)
    {
        float* r = targetReduction[(std::size_t) c].data();
        if (perChannel)
        {
            ResonanceControl::computeTargets (analyzerOwn[(std::size_t) c], s, scratch.data());
            for (int k = 0; k < numBins; ++k)
                r[k] = (float) (link * linkedReduction[(std::size_t) k] + (1.0 - link) * scratch[(std::size_t) k]);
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
                targetReduction[(std::size_t) c][(std::size_t) k] = std::min ((float) s.maxCutDb, targetReduction[(std::size_t) c][(std::size_t) k] + extra);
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
        for (int k = 0; k < numBins; ++k)
        {
            switch (s.monitor)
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
            stft.process (sub, numChannels, run, *this, sidechainActive ? scSub : nullptr, sidechainActive ? 1 : 0);

            // Harmonic generator on the processed signal (parallel, harmonics only), main path delayed to match.
            for (int i = done; i < done + run; ++i)
            {
                exciterGain = exciterGainTarget + aExciterGain * (exciterGain - exciterGainTarget);
                for (int c = 0; c < numChannels; ++c)
                {
                    const float x = ch[c][i];
                    const float h = exciter.process (c, x);
                    const float dly = mainDelay.process (c, x);
                    exciterPower = (double) h * h + aPower * (exciterPower - (double) h * h);
                    signalPower = (double) dly * dly + aPower * (signalPower - (double) dly * dly);
                    const float hScaled = (float) (exciterGain * kExciterMakeup) * h;
                    ch[c][i] = (s.monitor == MonitorMode::ReductionOnly) ? dly : dly + hScaled;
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
        for (int i = 0; i < len; ++i)
        {
            double eDry = 0.0, eWet = 0.0;
            float dryS[kMaxChannels] {};
            for (int c = 0; c < numChannels; ++c)
            {
                dryS[c] = dryDelay.process (c, dryBuffer[(std::size_t) c][(std::size_t) i]);
                eDry += (double) dryS[c] * dryS[c];
                eWet += (double) ch[c][i] * ch[c][i];
            }
            dryDelay.advance();
            gainMatchDry = eDry + aGainMatch * (gainMatchDry - eDry);
            gainMatchWet = eWet + aGainMatch * (gainMatchWet - eWet);
            const double matchTarget = (s.gainMatch && s.monitor == MonitorMode::Output)
                                           ? std::clamp (std::sqrt ((gainMatchDry + 1.0e-12) / (gainMatchWet + 1.0e-12)), 0.25, 4.0)
                                           : 1.0;
            gainMatchState = matchTarget + aGainMatchApply * (gainMatchState - matchTarget);
            for (int c = 0; c < numChannels; ++c)
            {
                const float wet = ch[c][i];
                float y;
                switch (s.monitor)
                {
                    case MonitorMode::Delta:           y = wet - dryS[c]; break;
                    case MonitorMode::ReductionOnly:
                    case MonitorMode::EnhancementOnly: y = wet; break;
                    case MonitorMode::Output:
                    default:                           y = (float) (mix * gainMatchState * wet + (1.0 - mix) * dryS[c]); break;
                }
                ch[c][i] = (float) (outGain * y);
            }
        }
        offset += len;
    }
}
} // namespace spectrair

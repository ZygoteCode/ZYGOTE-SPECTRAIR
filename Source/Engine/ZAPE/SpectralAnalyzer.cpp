#include "Engine/ZAPE/SpectralAnalyzer.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Core/Profile.h"
#include "DSP/Psychoacoustics/ErbScale.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
namespace
{
constexpr double kLevelTauS = 0.040;
constexpr double kNeighbourErb = 1.5;
constexpr int kMinNeighbours = 2;
// Soft peak quality q = S(prominence; 1, 3 dB) * S(L - localMax; -24, -12 dB): continuous decisions, so
// that tiny level changes cannot switch peaks in and out (that made the reduction jump by up to 1 dB
// between input levels and is a source of frame-to-frame flicker). Weaker peaks are valley noise or
// window side lobes, not partials.
constexpr double kFloorRiseDbPerS = 1.0;
constexpr double kMemoryS = 2.5; // of the long-term evidence, in seconds of programme
constexpr double kMemoryVoiceS = 10.0; // the same for voices: 2.5 s of singing hold only three to five vowels, whose
                                       // average still looks like a set of resonances
constexpr double kSilenceDb = -110.0;  // below a full-scale sine: nothing plays here, not even background
constexpr double kFloorFirstDb = -160.0, kFloorStepDb = 2.0;
constexpr float kUnknown = -1000.0f;
} // namespace

void SpectralAnalyzer::prepare (const Config& c)
{
    cfg = c;
    bins = c.fftSize / 2 + 1;
    df = c.sampleRate / c.fftSize;
    if (c.maxHz > 0.0)
        bins = std::min (bins, (int) std::ceil (c.maxHz / df) + 2);
    frameRate = c.sampleRate / c.hop;
    simdKernels = &simd::kernels();
    aLevelRise = onePoleCoefficient (c.riseTauS, frameRate);
    aLevelFall = onePoleCoefficient (kLevelTauS, frameRate);
    aFloorRise = kFloorRiseDbPerS / frameRate;
    erbNum.resize ((std::size_t) bins);
    log2Freq.resize ((std::size_t) bins);
    for (int k = 0; k < bins; ++k)
    {
        erbNum[(std::size_t) k] = (float) erb::numberFromHz (k * df);
        log2Freq[(std::size_t) k] = (float) std::log2 (std::max (k * df, 1.0) / 1000.0);
    }
    for (auto* v : { &power, &level, &excessInst, &excessPers, &tonal, &floor, &scratch, &presenceValue, &regionDb })
        v->assign ((std::size_t) bins, 0.0f);
    // A full-scale sine gives |X|^2 = (N/2 * mean(w))^2 (sqrt-Hann: mean 2/pi; Hann: 1/2).
    fullScale = 20.0 * std::log10 (0.5 * c.fftSize * c.windowMean);
    peaks.assign ((std::size_t) bins, 0);
    peakLevel.assign ((std::size_t) bins, 0.0f);
    peakErb.assign ((std::size_t) bins, 0.0f);
    peakWeight.assign ((std::size_t) bins, 0.0f);
    peakQuality.assign ((std::size_t) bins, 0.0f);
    // Tonality window: +-0.5 ERB (a 1-ERB neighbourhood), at least +-4 bins for a stable flatness estimate.
    tonalHalf.assign ((std::size_t) bins, 4);
    for (int k = 0; k < bins; ++k)
        tonalHalf[(std::size_t) k] = std::max (4, (int) std::lround (0.5 * erb::bandwidthHz (k * df) / df));
    prefixLog.assign ((std::size_t) bins + 1, 0.0);
    prefixLin.assign ((std::size_t) bins + 1, 0.0);

    // ERB bands (one per ERB number) for flux.
    bandOf.assign ((std::size_t) bins, 0);
    numBands = (int) std::ceil (erbNum.back()) + 1;
    for (int k = 0; k < bins; ++k)
        bandOf[(std::size_t) k] = std::min (numBands - 1, (int) erbNum[(std::size_t) k]);
    bandDb.assign ((std::size_t) numBands, -120.0f);
    prevBandDb.assign ((std::size_t) numBands, -120.0f);

    auto binOf = [this] (double hz) { return std::clamp ((int) std::lround (hz / df), 1, bins - 1); };
    kLow = binOf (40.0);
    kHigh = binOf (std::min (20000.0, 0.47 * c.sampleRate));
    kHfLo = binOf (2000.0);
    kHfHi = binOf (std::min (16000.0, 0.47 * c.sampleRate));
    kSibLo = binOf (4000.0);
    kSibHi = binOf (std::min (11000.0, 0.47 * c.sampleRate));
    kRefLo = binOf (150.0);
    kRefHi = binOf (2000.0);

    // Overlapping frames say nearly the same: about 45 comparisons per second are enough for the long-term evidence.
    bumpEvery = std::max (1, (int) (frameRate / 45.0));
    bumpRate = frameRate / bumpEvery;
    gridZ0 = std::max (1.0, (double) erbNum[1]);
    gridSize = std::max (1, (int) std::floor (((double) erbNum[(std::size_t) bins - 1] - gridZ0) / FrameEnvelope::kStepErb) + 1);
    envelope.prepare (gridSize, gridZ0, bins);
    for (auto* e : { &recent, &songSame, &songAny })
        e->prepare (gridSize, bumpRate, bins);
    for (auto* v : { &gridNarrow, &gridWide, &knownNarrow, &knownWide, &knownNarrowAny, &knownWideAny, &knownNoteNarrow, &knownNoteWide, &knownVoice })
        v->assign ((std::size_t) gridSize, 0.0f);
    for (auto* v : { &peakPresence, &excessWide, &excessWidePers, &excessStatic, &excessStaticPers, &voicePeaks })
        v->assign ((std::size_t) bins, 0.0f);
    knownFloor.assign ((std::size_t) bins, kUnknown);
    gridBin.assign ((std::size_t) gridSize, 0);
    for (int g = 0; g < gridSize; ++g)
        gridBin[(std::size_t) g] = std::clamp ((int) std::lround (erb::hzFromNumber (gridZ0 + g * FrameEnvelope::kStepErb) / df), 0, bins - 1);
    floorHistogram.assign ((std::size_t) gridSize * (std::size_t) kFloorSteps, 0);
    // Noise evidence: the bins of each grid point (0.25 ERB wide, at least one bin), 1-12 kHz for the frame's noisiness.
    noiseCellFirst.assign ((std::size_t) gridSize, 0);
    noiseCellLast.assign ((std::size_t) gridSize, 0);
    for (int g = 0; g < gridSize; ++g)
    {
        const double z = gridZ0 + g * FrameEnvelope::kStepErb, half = 0.5 * FrameEnvelope::kStepErb;
        const int first = std::clamp ((int) std::ceil (erb::hzFromNumber (z - half) / df), 1, bins - 1);
        const int last = std::clamp ((int) std::floor (erb::hzFromNumber (z + half) / df), 1, bins - 1);
        noiseCellFirst[(std::size_t) g] = last >= first ? first : gridBin[(std::size_t) g];
        noiseCellLast[(std::size_t) g] = last >= first ? last : gridBin[(std::size_t) g];
    }
    noiseK0 = std::clamp ((int) (1000.0 / df), 1, bins - 1);
    noiseK1 = std::clamp ((int) (std::min (12000.0, 0.45 * c.sampleRate) / df), noiseK0, bins - 1);
    noiseDecay = std::exp (-2.0 / (60.0 * frameRate)); // a minute of noisy frames (updated every other frame)
    noiseSum.assign ((std::size_t) gridSize, 0.0);
    noiseWeight.assign ((std::size_t) gridSize, 0.0);
    noiseCellDb.assign ((std::size_t) gridSize, -200.0f);
    noiseCellPresence.assign ((std::size_t) gridSize, 0.0f);
    noiseCellBump.assign ((std::size_t) gridSize, 0.0f);
    noiseCellTrust.assign ((std::size_t) gridSize, 0.0f);
    noiseCellOfBin.assign ((std::size_t) bins, 0);
    noiseBinWeight.assign ((std::size_t) bins, 0.0f);
    for (int k = 0; k < bins; ++k)
    {
        noiseCellOfBin[(std::size_t) k] = std::clamp ((int) std::lround (((double) erbNum[(std::size_t) k] - gridZ0) / FrameEnvelope::kStepErb), 0, gridSize - 1);
        // Below about a kilohertz breaths carry formants of their own and fricatives little energy: no say there.
        noiseBinWeight[(std::size_t) k] = (float) smoothstep (k * df, 800.0, 1500.0);
    }
    noiseBumpBins.assign ((std::size_t) bins, 0.0f);
    noiseTrustBins.assign ((std::size_t) bins, 0.0f);
    // Noise of density D (relative to a full-scale sine, per Hz) gives |X|^2 = N mean(w^2) fs / 4 D per bin.
    densityDb = -10.0 * std::log10 (c.fftSize * c.windowPower * c.sampleRate / 4.0);
    totalScale = 10.0 * std::log10 (0.25 * c.windowPower * c.fftSize * (double) c.fftSize); // sum of |X|^2 of that sine
    learningSong = songKnown = false;
    reset();
}

void SpectralAnalyzer::reset() noexcept
{
    std::fill (noiseSum.begin(), noiseSum.end(), 0.0);
    std::fill (noiseWeight.begin(), noiseWeight.end(), 0.0);
    std::fill (noiseBumpBins.begin(), noiseBumpBins.end(), 0.0f);
    std::fill (noiseTrustBins.begin(), noiseTrustBins.end(), 0.0f);
    noiseParity = 0;
    std::fill (power.begin(), power.end(), 0.0f);
    std::fill (level.begin(), level.end(), -120.0f);
    std::fill (excessInst.begin(), excessInst.end(), 0.0f);
    std::fill (excessPers.begin(), excessPers.end(), 0.0f);
    for (auto* v : { &excessWide, &excessWidePers, &excessStatic, &excessStaticPers })
        std::fill (v->begin(), v->end(), 0.0f);
    recent.reset();
    std::fill (tonal.begin(), tonal.end(), 0.0f);
    std::fill (floor.begin(), floor.end(), -120.0f);
    std::fill (bandDb.begin(), bandDb.end(), -120.0f);
    std::fill (prevBandDb.begin(), prevBandDb.end(), -120.0f);
    numPeaks = 0;
    bumpCounter = 0;
    fluxMean = 0.0;
    transientValue = sibilanceValue = sibShareValue = sibFlatValue = 0.0;
    hfLevel = hfRef = -120.0;
    brightness = 0.0;
    programme = -200.0;
    framesSeen = 0.0;
    if (songKnown)
    {
        // The first note meets what the song knows: a fixed resonance has persisted already, background is known.
        toBins (knownNarrow, excessPers);
        applySong();
        excessStaticPers = excessStatic;
        excessWidePers = excessWide;
        for (int k = 0; k < bins; ++k)
            if (knownFloor[(std::size_t) k] > kUnknown)
                floor[(std::size_t) k] = knownFloor[(std::size_t) k];
        if (knownHfLevel > -199.0)
            hfRef = knownHfLevel;
        framesSeen = 2.0;
        appliedMelodic = -1.0f;
    }
}

void SpectralAnalyzer::findPeaks() noexcept
{
    SPECTRAIR_SCOPE ("analyse: peaks");
    numPeaks = 0;
    const float* L = level.data();
    for (int k = std::max (2, kLow); k < kHigh - 1; ++k)
    {
        if (! (L[k] > L[k - 1] && L[k] >= L[k + 1]))
            continue;
        // Prominence over the lowest point within +-max(3 bins, 0.25 ERB) on each side.
        const int reach = std::max (3, (int) std::lround (0.25 * erb::bandwidthHz (k * df) / df));
        float minL = L[k], minR = L[k];
        for (int j = k - 1; j >= std::max (0, k - reach); --j)
        {
            if (L[j] > L[k]) break;
            minL = std::min (minL, L[j]);
        }
        for (int j = k + 1; j <= std::min (bins - 1, k + reach); ++j)
        {
            if (L[j] > L[k]) break;
            minR = std::min (minR, L[j]);
        }
        const double quality0 = smoothstep (L[k] - std::max (minL, minR), 1.0, 3.0);
        if (quality0 <= 0.0)
            continue;
        // Only peaks within 18 dB of the local maximum (+-0.5 ERB) count, as candidates and as
        // neighbours: decaying noise in the valleys between partials (found after sibilant bursts)
        // otherwise drags the neighbour line down and makes real partials look like resonances.
        const int span = std::max (3, (int) std::lround (0.5 * erb::bandwidthHz (k * df) / df));
        const int first = std::max (0, k - span), last = std::min (bins - 1, k + span);
        const float localMax = simdKernels->highest (L + first, last - first + 1);
        const double quality = quality0 * smoothstep (L[k] - localMax, -24.0, -12.0);
        if (quality <= 0.0)
            continue;
        // Parabolic interpolation of the peak level and position (ERB number).
        const double a = L[k - 1], b = L[k], c = L[k + 1];
        const double den = a - 2.0 * b + c;
        const double shift = (den < -1.0e-9) ? std::clamp (0.5 * (a - c) / den, -0.5, 0.5) : 0.0;
        peaks[(std::size_t) numPeaks] = k;
        peakLevel[(std::size_t) numPeaks] = (float) (b - 0.25 * (a - c) * shift);
        peakErb[(std::size_t) numPeaks] = (float) erb::numberFromHz ((k + shift) * df);
        peakQuality[(std::size_t) numPeaks] = (float) quality;
        ++numPeaks;
    }
}

void SpectralAnalyzer::computeExcess (double detail) noexcept
{
    SPECTRAIR_SCOPE ("analyse: excess");
    std::fill (excessInst.begin(), excessInst.end(), 0.0f);
    for (int j = 0; j < numPeaks; ++j)
        peakWeight[(std::size_t) j] = tonal[(std::size_t) peaks[(std::size_t) j]];
    if (numPeaks < kMinNeighbours + 1)
        return;
    // Detail: narrow (0.12 ERB) to broad (0.5 ERB) spreading of each peak's excess.
    const double sigma = 0.5 - 0.38 * clamp01 (detail);
    // Neighbour weights: a peak is judged against neighbours of the same kind - partials against
    // partials, noise against noise - so that a partial next to a noise region (the top of a harmonic
    // series, decaying noise after a sibilant) is not judged against noise peaks, while a resonance in
    // noise is still judged against the surrounding noise. peakWeight holds each peak's tonality.
    int lo = 0, hi = 0, spreadLo = 0, spreadHi = 0;
    for (int i = 0; i < numPeaks; ++i)
    {
        const double e0 = peakErb[(std::size_t) i];
        while (lo < numPeaks && peakErb[(std::size_t) lo] < e0 - kNeighbourErb) ++lo;
        while (hi < numPeaks && peakErb[(std::size_t) hi] <= e0 + kNeighbourErb) ++hi;
        // The line needs a neighbour BELOW the peak: extrapolating it downwards from the higher partials alone made
        // the fundamental of a 55 Hz bass look 9 dB too strong (one of those partials was lifted by a resonance),
        // and its cut leaked onto the next harmonic. Upwards it may be extrapolated: above a singer's formant the
        // spectrum falls so steeply that nothing comparable is left there, and asking for neighbours on both
        // sides hid the resonances of that region.
        // A neighbour describes the envelope only if its level is comparable (within 18-30 dB): decaying noise
        // 50 dB below the last partials of a series must not drag the line down (diagnosed with analyser
        // telemetry: 27 dB of false excess at 15.8 kHz). Weight of neighbour j:
        //   w = quality (1 - S(|tonality difference|; 0.25, 0.5)) (1 - S(|level difference|; 18, 30 dB))
        auto fit = [&] (int from, int to, double& height) {
            const simd::NeighbourSums n = simdKernels->neighbours (peakLevel.data(), peakErb.data(), peakWeight.data(), peakQuality.data(), from, to,
                                                                   peakLevel[(std::size_t) i], (float) e0, peakWeight[(std::size_t) i]);
            const double self = peakQuality[(std::size_t) i]; // the peak itself is in the range, at the origin
            const double s0 = n.s0 - self, s1 = n.s1, s2 = n.s2, t0 = n.t0, t1 = n.t1;
            if (s0 < 1.5 || n.below < 0.5) // about two neighbours, at least one of them below
                return false;
            const double det = s0 * s2 - s1 * s1;
            height = -((std::abs (det) > 1.0e-9 * std::max (1.0, s0 * s2)) ? (t0 * s2 - s1 * t1) / det : t0 / s0);
            return true;
        };
        double height = 0.0; // of the peak above the line
        // Widely spaced partials (high voices: 3 to 5 ERB apart around 700 Hz): the three nearest on each side.
        if (! fit (lo, hi, height) && ! fit (std::max (0, i - 3), std::min (numPeaks, i + 4), height))
            continue;
        const double excess = height * peakQuality[(std::size_t) i];
        if (excess <= 0.0)
            continue;
        // Spread over the peak's surroundings, cut at 3 sigma (the peaks come in ascending order).
        while (spreadLo < bins && erbNum[(std::size_t) spreadLo] <= e0 - 3.0 * sigma) ++spreadLo;
        while (spreadHi < bins && erbNum[(std::size_t) spreadHi] < e0 + 3.0 * sigma) ++spreadHi;
        simdKernels->spread (erbNum.data(), excessInst.data(), spreadLo, spreadHi, (float) e0, (float) (1.0 / sigma), (float) excess);
    }
}

void SpectralAnalyzer::toBins (const std::vector<float>& grid, std::vector<float>& out) const noexcept
{
    for (int k = 0; k < bins; ++k)
    {
        const double pos = ((double) erbNum[(std::size_t) k] - gridZ0) / FrameEnvelope::kStepErb;
        if (pos < 0.0 || pos > gridSize - 1)
        {
            out[(std::size_t) k] = 0.0f;
            continue;
        }
        const int i0 = (int) pos;
        const int i1 = std::min (gridSize - 1, i0 + 1);
        const double t = pos - i0;
        out[(std::size_t) k] = (float) ((1.0 - t) * grid[(std::size_t) i0] + t * grid[(std::size_t) i1]);
    }
}

void SpectralAnalyzer::updateLongTerm() noexcept
{
    SPECTRAIR_SCOPE ("analyse: long-term evidence");
    if (songKnown && std::abs (melodicWeight - appliedMelodic) > 1.0e-3f)
        applySong();
    if (++bumpCounter < bumpEvery)
        return; // the evidence of the last update stays
    bumpCounter = 0;
    if (songKnown && ! learningSong)
        return;
    for (int i = 0; i < numPeaks; ++i)
        peakPresence[(std::size_t) i] = presenceValue[(std::size_t) peaks[(std::size_t) i]];
    const PeakList list { peakLevel.data(), peakErb.data(), peakQuality.data(), peakWeight.data(), peakPresence.data(), numPeaks };
    if (envelope.build (list))
    {
        if (! songKnown)
            recent.update (envelope, list, memoryS, melodicWeight, melodicWeight > 0.0f);
        if (learningSong)
        {
            songSame.update (envelope, list, 0.0, 0.0, true);
            songSame.updateVoicePeaks();
            songAny.update (envelope, list, 0.0, 1.0, false);
        }
    }
    if (learningSong)
        for (int g = 0; g < gridSize; ++g)
        {
            const std::size_t k = (std::size_t) gridBin[(std::size_t) g];
            if (regionDb[k] - fullScale <= kSilenceDb)
                continue;
            const int step = std::clamp ((int) ((level[k] + densityDb - kFloorFirstDb) / kFloorStepDb), 0, kFloorSteps - 1);
            ++floorHistogram[(std::size_t) g * (std::size_t) kFloorSteps + (std::size_t) step];
        }
    if (songKnown)
        return;
    // The stronger of the two kinds of evidence.
    for (int g = 0; g < gridSize; ++g)
    {
        gridNarrow[(std::size_t) g] = std::max (recent.narrow()[(std::size_t) g], melodicWeight * recent.noteNarrow()[(std::size_t) g]);
        gridWide[(std::size_t) g] = std::max (recent.wide()[(std::size_t) g], melodicWeight * recent.noteWide()[(std::size_t) g]);
    }
    toBins (gridNarrow, excessStatic);
    toBins (gridWide, excessWide);
}

void SpectralAnalyzer::updateMemory (double persistenceTauS, bool eventGated) noexcept
{
    updateLongTerm();
    // Persistence: one-pole average of the raw excess. A resonance in noise keeps its excess at the
    // same frequency; the random peaks of noise move from frame to frame and average out. The average
    // advances in proportion to presence and holds while the bin carries no programme: a ring excited by
    // every drum hit accumulates evidence across hits instead of decaying in the gaps between them.
    const float aP = (float) onePoleCoefficient (std::max (0.02, persistenceTauS), frameRate);
    const float aW = songKnown ? 0.0f : (float) onePoleCoefficient (0.2, frameRate);
    for (int k = 0; k < bins; ++k)
    {
        const float act = eventGated ? presenceValue[(std::size_t) k] : 1.0f;
        const float x = excessInst[(std::size_t) k];
        const float a = 1.0f - (1.0f - aP) * act;
        excessPers[(std::size_t) k] = x + a * (excessPers[(std::size_t) k] - x);
        const float w = excessWide[(std::size_t) k]; // already long-term measures: light smoothing only
        excessWidePers[(std::size_t) k] = w + aW * (excessWidePers[(std::size_t) k] - w);
        const float st = excessStatic[(std::size_t) k];
        excessStaticPers[(std::size_t) k] = st + aW * (excessStaticPers[(std::size_t) k] - st);
    }
}

void SpectralAnalyzer::applySong() noexcept
{
    // Rings (tones among noise) and the note profile count as far as they are asked for, as in the evidence that
    // follows the programme.
    const float m = appliedMelodic = melodicWeight;
    auto mix = [m] (const std::vector<float>& same, const std::vector<float>& any, const std::vector<float>& notes, std::vector<float>& out) {
        for (std::size_t g = 0; g < out.size(); ++g)
            out[g] = std::max ((1.0f - m) * same[g] + m * any[g], m * notes[g]);
    };
    mix (knownNarrow, knownNarrowAny, knownNoteNarrow, gridNarrow);
    mix (knownWide, knownWideAny, knownNoteWide, gridWide);
    toBins (gridNarrow, excessStatic);
    toBins (gridWide, excessWide);
}

void SpectralAnalyzer::startSong() noexcept
{
    songSame.reset();
    songAny.reset();
    std::fill (floorHistogram.begin(), floorHistogram.end(), 0);
    learningSong = true;
}

void SpectralAnalyzer::songEvidence (SongProfile::Evidence& out) const noexcept
{
    const double last = gridZ0 + (gridSize - 1) * FrameEnvelope::kStepErb;
    auto copy = [&] (const std::vector<float>& from, SongProfile::Curve& to) {
        for (int i = 0; i < SongProfile::kPoints; ++i)
        {
            const double z = SongProfile::erbOf (i);
            if (z < gridZ0 - 1.0e-6 || z > last + 1.0e-6)
            {
                to[(std::size_t) i] = 0.0f; // this analysis does not see it
                continue;
            }
            const double pos = std::max (0.0, (z - gridZ0) / FrameEnvelope::kStepErb);
            const int i0 = std::min ((int) pos, gridSize - 1), i1 = std::min (gridSize - 1, i0 + 1);
            const double t = pos - i0;
            to[(std::size_t) i] = (float) ((1.0 - t) * from[(std::size_t) i0] + t * from[(std::size_t) i1]);
        }
    };
    copy (songSame.narrow(), out.narrow);
    copy (songSame.wide(), out.wide);
    copy (songAny.narrow(), out.narrowAny);
    copy (songAny.wide(), out.wideAny);
    copy (songSame.noteNarrow(), out.noteNarrow);
    copy (songSame.noteWide(), out.noteWide);
    copy (songSame.voicePeaks(), out.voice);
}

void SpectralAnalyzer::songFloor (SongProfile::Curve& out) const noexcept
{
    for (int i = 0; i < SongProfile::kPoints; ++i)
    {
        const int g = std::clamp ((int) std::lround ((SongProfile::erbOf (i) - gridZ0) / FrameEnvelope::kStepErb), 0, gridSize - 1);
        const int* h = floorHistogram.data() + (std::size_t) g * (std::size_t) kFloorSteps;
        long long total = 0, sum = 0;
        for (int s = 0; s < kFloorSteps; ++s)
            total += h[s];
        out[(std::size_t) i] = -200.0f; // never heard
        for (int s = 0; s < kFloorSteps && total > 0; ++s)
            if ((sum += h[s]) * 20 >= total)
            {
                out[(std::size_t) i] = (float) (kFloorFirstDb + kFloorStepDb * (s + 0.5));
                break;
            }
    }
}

void SpectralAnalyzer::useSong (const SongProfile::Evidence* e, const SongProfile::Curve* floorDb, double hfLevelDb) noexcept
{
    songKnown = e != nullptr;
    appliedMelodic = -1.0f;
    if (e == nullptr)
        return; // the evidence gathered on the fly goes on from where it was
    for (int g = 0; g < gridSize; ++g)
    {
        const double z = gridZ0 + g * FrameEnvelope::kStepErb;
        knownNarrow[(std::size_t) g] = SongProfile::at (e->narrow, z);
        knownWide[(std::size_t) g] = SongProfile::at (e->wide, z);
        knownNarrowAny[(std::size_t) g] = SongProfile::at (e->narrowAny, z);
        knownWideAny[(std::size_t) g] = SongProfile::at (e->wideAny, z);
        knownNoteNarrow[(std::size_t) g] = SongProfile::at (e->noteNarrow, z);
        knownNoteWide[(std::size_t) g] = SongProfile::at (e->noteWide, z);
        knownVoice[(std::size_t) g] = SongProfile::at (e->voice, z);
    }
    toBins (knownVoice, voicePeaks);
    for (int k = 0; k < bins; ++k)
    {
        const float d = floorDb != nullptr ? SongProfile::at (*floorDb, erbNum[(std::size_t) k]) : -200.0f;
        knownFloor[(std::size_t) k] = d > -190.0f ? (float) (d - densityDb) : kUnknown;
    }
    knownHfLevel = hfLevelDb > -199.0 ? hfLevelDb + totalScale : -200.0;
}

void SpectralAnalyzer::borrowMemory (const SpectralAnalyzer& from) noexcept
{
    const double ratio = df / from.df;
    songKnown = from.songKnown;
    for (int k = 0; k < bins; ++k)
    {
        const std::size_t j = (std::size_t) std::min (from.bins - 1, (int) std::lround (k * ratio)), i = (std::size_t) k;
        excessPers[i] = from.excessPers[j];
        excessStaticPers[i] = from.excessStaticPers[j];
        excessWidePers[i] = from.excessWidePers[j];
        voicePeaks[i] = from.voicePeaks[j];
    }
}

void SpectralAnalyzer::analyse (const float* framePower, double detail, double persistenceTauS, bool eventGated, double melodic, double voice) noexcept
{
    melodicWeight = (float) clamp01 (melodic);
    memoryS = kMemoryS + clamp01 (voice) * (kMemoryVoiceS - kMemoryS);
    SPECTRAIR_SCOPE ("analyse (all)");
    track (framePower);
    findPeaks();
    computeExcess (detail);
    if (! cfg.momentary)
        updateMemory (persistenceTauS, eventGated);
    if (noiseOn && ! cfg.momentary)
        updateNoiseEvidence (framePower);
    // The instantaneous evidence is trusted only where the neighbourhood is tonal: the random peaks of
    // noise (fricatives, cymbals, hiss) are not resonances (found with the UI test signal: sibilant
    // bursts produced up to 8 dB of reduction at random high frequencies). Measured (N = 2048, 48 kHz,
    // +-0.5 ERB box): white and pink noise mean 0.10, 95th percentile 0.13-0.19; a +12 dB Q15
    // resonance in pink noise 0.27; a harmonic tone 0.97-0.99 -> weight S(tonal; 0.16, 0.30).
    for (int k = 0; k < bins; ++k)
    {
        const float x = excessInst[(std::size_t) k];
        double trust = smoothstep (tonal[(std::size_t) k], cfg.tonalLow, cfg.tonalHigh);
        if (cfg.clearDb > 0.0)
            trust = std::max (trust, smoothstep (x, 0.625 * cfg.clearDb, cfg.clearDb));
        excessInst[(std::size_t) k] = (float) (x * trust);
    }
}

void SpectralAnalyzer::updateNoiseEvidence (const float* framePower) noexcept
{
    // A long-term statistic: every other frame is enough (overlapping frames say nearly the same).
    noiseParity ^= 1;
    if (noiseParity == 0)
        return;
    // How noise-like the programme of this frame is (1-12 kHz): breaths and fricatives put most of their power in bins
    // whose neighbourhood is not tonal; a sung or spoken vowel does not.
    double pAll = 0.0, pNoise = 0.0;
    for (int k = noiseK0; k <= noiseK1; ++k)
    {
        const double p = (double) std::max (framePower[k], 0.0f) * presenceValue[(std::size_t) k];
        pAll += p;
        pNoise += p * (1.0 - tonal[(std::size_t) k]);
    }
    const double w = pAll > 1.0e-20 ? smoothstep (pNoise / pAll, 0.55, 0.8) : 0.0;
    if (w <= 0.0)
        return;
    for (int g = 0; g < gridSize; ++g)
    {
        double p = 0.0, pr = 0.0;
        const int a = noiseCellFirst[(std::size_t) g], b = noiseCellLast[(std::size_t) g];
        for (int k = a; k <= b; ++k)
        {
            p += std::max (framePower[k], 1.0e-20f);
            pr += presenceValue[(std::size_t) k];
        }
        noiseCellDb[(std::size_t) g] = fastPowerToDb ((float) (p / (b - a + 1)));
        noiseCellPresence[(std::size_t) g] = (float) (pr / (b - a + 1));
    }
    // Height above the mean of both sides, 1-3 ERB away (4-12 grid points), where the noise reached this frequency.
    constexpr int inner = 4, outer = 12;
    for (int g = outer; g < gridSize - outer; ++g)
    {
        double left = 0.0, right = 0.0;
        for (int d = inner; d <= outer; ++d)
        {
            left += noiseCellDb[(std::size_t) (g - d)];
            right += noiseCellDb[(std::size_t) (g + d)];
        }
        const double bump = noiseCellDb[(std::size_t) g] - 0.5 * (left + right) / (outer - inner + 1);
        const double wg = w * noiseCellPresence[(std::size_t) g];
        noiseSum[(std::size_t) g] = noiseDecay * noiseSum[(std::size_t) g] + wg * bump;
        noiseWeight[(std::size_t) g] = noiseDecay * noiseWeight[(std::size_t) g] + wg;
    }
    const double full = 0.5 * frameRate; // a second of noisy frames at this frequency (every other frame counts)
    for (int g = 0; g < gridSize; ++g)
    {
        const double weight = noiseWeight[(std::size_t) g];
        noiseCellBump[(std::size_t) g] = weight > 1.0e-9 ? (float) (noiseSum[(std::size_t) g] / weight) : 0.0f;
        noiseCellTrust[(std::size_t) g] = (float) clamp01 (weight / full);
    }
    for (int k = 0; k < bins; ++k)
    {
        const auto g = (std::size_t) noiseCellOfBin[(std::size_t) k];
        noiseBumpBins[(std::size_t) k] = noiseCellBump[g];
        noiseTrustBins[(std::size_t) k] = noiseCellTrust[g] * noiseBinWeight[(std::size_t) k];
    }
}

void SpectralAnalyzer::track (const float* framePower) noexcept
{
    framesSeen += 1.0;
    // Band levels of the unsmoothed spectrum (for flux), and time-smoothed level per bin.
    std::fill (bandDb.begin(), bandDb.end(), 0.0f);
    for (int k = 0; k < bins; ++k)
        bandDb[(std::size_t) bandOf[(std::size_t) k]] += std::max (framePower[k], 1.0e-20f);
    simdKernels->level (framePower, power.data(), level.data(), (float) aLevelRise, (float) aLevelFall, bins);

    // Onset strength: positive flux of ERB-band levels, relative to its running mean.
    double flux = 0.0;
    for (int b = 0; b < numBands; ++b)
    {
        const float db = (float) powerToDb (bandDb[(std::size_t) b]);
        if (db > -100.0f)
            flux += std::max (0.0f, db - prevBandDb[(std::size_t) b]);
        prevBandDb[(std::size_t) b] = db;
        bandDb[(std::size_t) b] = db;
    }
    flux /= std::max (1, numBands);
    fluxMean = flux + 0.97 * (fluxMean - flux);
    transientValue = smoothstep (flux - fluxMean, 0.8, 3.0);

    // Tonality per 1-ERB neighbourhood: 1 - flatness, flatness = geometric / arithmetic mean of the
    // smoothed power over a rectangular window (prefix sums of log and linear power: O(1) per bin).
    prefixLog[0] = prefixLin[0] = 0.0;
    for (int k = 0; k < bins; ++k)
    {
        prefixLog[(std::size_t) k + 1] = prefixLog[(std::size_t) k] + level[(std::size_t) k]; // dB
        prefixLin[(std::size_t) k + 1] = prefixLin[(std::size_t) k] + std::max (power[(std::size_t) k], 1.0e-20f);
    }
    for (int k = 0; k < bins; ++k)
    {
        const int h = tonalHalf[(std::size_t) k];
        const int lo = std::max (0, k - h), hi = std::min (bins - 1, k + h);
        const double count = hi - lo + 1;
        const double meanLog = (prefixLog[(std::size_t) hi + 1] - prefixLog[(std::size_t) lo]) / count;
        const double meanLin = (prefixLin[(std::size_t) hi + 1] - prefixLin[(std::size_t) lo]) / count;
        const double flatness = fastExp2 (0.33219281f * (float) meanLog) / std::max (meanLin, 1.0e-20);
        tonal[(std::size_t) k] = (float) clamp01 (1.0 - flatness);
        regionDb[(std::size_t) k] = fastPowerToDb ((float) meanLin); // level of the 1-ERB neighbourhood
    }

    // Noise floor per bin: follows minima immediately, rises slowly. Digital silence is no background: a floor that
    // fell to -200 dB in a pause needed minutes to climb back, and all that time hiss passed for programme.
    const float silence = (float) (fullScale + kSilenceDb);
    for (int k = 0; k < bins; ++k)
    {
        float& f = floor[(std::size_t) k];
        if (regionDb[(std::size_t) k] <= silence)
            f = std::max (f, silence); // nothing plays: hold, but never below what counts as sound
        else
            f = (level[(std::size_t) k] < f || framesSeen < 2.0) ? level[(std::size_t) k] : f + (float) aFloorRise;
    }

    // Presence: programme rather than background. Tonal bins only need to be above an absolute level
    // (-110 .. -90 dBFS sine-equivalent per bin); noise-like bins must also stand above their own slow minimum,
    // so steady background hiss is never processed, while a stationary partial (whose minimum equals
    // its level) still is.
    for (int k = 0; k < bins; ++k)
    {
        // Absolute gate on the neighbourhood level, not on the bin: the deep valleys between partials
        // must not switch the gate (that made the reduction depend on the input level).
        const double abs = smoothstep (regionDb[(std::size_t) k] - fullScale, -110.0, -90.0);
        const double t = tonal[(std::size_t) k];
        const double aboveFloor = smoothstep (level[(std::size_t) k] - floor[(std::size_t) k], 3.0, 9.0);
        presenceValue[(std::size_t) k] = (float) (abs * (t + (1.0 - t) * aboveFloor));
    }

    // Frame descriptors: HF band level and reference, brightness (HF vs body), sibilance.
    double pHf = 0, pSib = 0, pRef = 0, logSib = 0;
    for (int k = kHfLo; k <= kHfHi; ++k) pHf += power[(std::size_t) k];
    for (int k = kRefLo; k <= kRefHi; ++k) pRef += power[(std::size_t) k];
    for (int k = kSibLo; k <= kSibHi; ++k)
    {
        const double p = std::max (framePower[k], 1.0e-20f);
        pSib += p;
        logSib += std::log (p);
    }
    const int nSib = kSibHi - kSibLo + 1;
    hfLevel = powerToDb (pHf);
    const double aRef = (hfLevel > hfRef) ? onePoleCoefficient (3.0, frameRate) : onePoleCoefficient (1.0, frameRate);
    hfRef = (framesSeen < 2.0) ? hfLevel : hfLevel + aRef * (hfRef - hfLevel);
    brightness = powerToDb (pHf) - powerToDb (pRef);
    double pAll = 0;
    for (int k = kLow; k <= kHigh; ++k) pAll += std::max (framePower[k], 1.0e-20f);
    programme = powerToDb (pAll) - totalScale;
    const double share = pSib / std::max (pAll, 1.0e-20);
    const double flat = std::exp (logSib / nSib) / std::max (pSib / nSib, 1.0e-20);
    sibilanceValue = smoothstep (share, 0.25, 0.6) * smoothstep (flat, 0.15, 0.4);
    sibShareValue = share;
    sibFlatValue = flat;
}
} // namespace spectrair

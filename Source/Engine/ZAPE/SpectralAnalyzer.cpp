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
constexpr double kBumpTauS = 2.5; // memory of the long-term bump detector, in seconds of programme
constexpr double kBumpTauVoiceS = 10.0; // the same for voices: 2.5 s of singing hold only three to five vowels, whose
                                        // average still looks like a set of resonances
constexpr double kNoteMemoryS = 2.0, kNoteTrustS = 0.15; // note profile: seconds of partials at one frequency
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
    aLevel = onePoleCoefficient (kLevelTauS, frameRate);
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

    gridZ0 = std::max (1.0, (double) erbNum[1]);
    gridSize = std::max (1, (int) std::floor (((double) erbNum[(std::size_t) bins - 1] - gridZ0) / kGridStepErb) + 1);
    for (auto* v : { &gridEnv, &gridWeight, &gridNear, &gridTonal })
        v->assign ((std::size_t) gridSize, 0.0f);
    narrowScale.inner = 4;  narrowScale.outer = 12; // 1-3 ERB: fixed resonances of any width up to ~2 ERB
    wideScale.inner = 8;    wideScale.outer = 24;   // 2-6 ERB: wide resonances (opt-in through Detail)
    for (auto* b : { &narrowScale, &wideScale })
        for (auto* v : { &b->both, &b->left, &b->right, &b->seen, &b->coverage, &b->bump })
            v->assign ((std::size_t) gridSize, 0.0f);
    // Overlapping frames say nearly the same: about 45 comparisons per second are enough for a 2.5 s memory.
    bumpEvery = std::max (1, (int) (frameRate / 45.0));
    bumpRate = frameRate / bumpEvery;
    bumpMemory = (float) (kBumpTauS * bumpRate);
    for (auto* v : { &notePower, &noteLevel, &noteSeen, &noteNarrow, &noteWide })
        v->assign ((std::size_t) gridSize, 0.0f);
    noteOffsets.assign ((std::size_t) bins, 0.0f);
    noteMemory = (float) (kNoteMemoryS * frameRate / bumpEvery);
    noteTrust = (float) (kNoteTrustS * frameRate / bumpEvery);
    for (auto* v : { &gS0, &gS1, &gS2, &gT0, &gT1, &gKind })
        v->assign ((std::size_t) gridSize + 1, 0.0);
    excessWide.assign ((std::size_t) bins, 0.0f);
    excessWidePers.assign ((std::size_t) bins, 0.0f);
    excessStatic.assign ((std::size_t) bins, 0.0f);
    excessStaticPers.assign ((std::size_t) bins, 0.0f);
    envPeaks.assign ((std::size_t) bins, 0);
    reset();
}

void SpectralAnalyzer::reset() noexcept
{
    std::fill (power.begin(), power.end(), 0.0f);
    std::fill (level.begin(), level.end(), -120.0f);
    std::fill (excessInst.begin(), excessInst.end(), 0.0f);
    std::fill (excessPers.begin(), excessPers.end(), 0.0f);
    std::fill (excessWide.begin(), excessWide.end(), 0.0f);
    std::fill (excessWidePers.begin(), excessWidePers.end(), 0.0f);
    std::fill (excessStatic.begin(), excessStatic.end(), 0.0f);
    std::fill (excessStaticPers.begin(), excessStaticPers.end(), 0.0f);
    for (auto* b : { &narrowScale, &wideScale })
        for (auto* v : { &b->both, &b->left, &b->right, &b->seen, &b->coverage, &b->bump })
            std::fill (v->begin(), v->end(), 0.0f);
    std::fill (tonal.begin(), tonal.end(), 0.0f);
    std::fill (floor.begin(), floor.end(), -120.0f);
    std::fill (bandDb.begin(), bandDb.end(), -120.0f);
    std::fill (prevBandDb.begin(), prevBandDb.end(), -120.0f);
    for (auto* v : { &notePower, &noteLevel, &noteSeen, &noteNarrow, &noteWide })
        std::fill (v->begin(), v->end(), 0.0f);
    numPeaks = 0;
    bumpCounter = 0;
    fluxMean = 0.0;
    transientValue = sibilanceValue = 0.0;
    hfLevel = hfRef = -120.0;
    brightness = 0.0;
    framesSeen = 0.0;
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
    if (numPeaks < kMinNeighbours + 1)
        return;
    // Detail: narrow (0.12 ERB) to broad (0.5 ERB) spreading of each peak's excess.
    const double sigma = 0.5 - 0.38 * clamp01 (detail);
    // Neighbour weights: a peak is judged against neighbours of the same kind - partials against
    // partials, noise against noise - so that a partial next to a noise region (the top of a harmonic
    // series, decaying noise after a sibilant) is not judged against noise peaks, while a resonance in
    // noise is still judged against the surrounding noise. peakWeight holds each peak's tonality.
    for (int j = 0; j < numPeaks; ++j)
        peakWeight[(std::size_t) j] = tonal[(std::size_t) peaks[(std::size_t) j]];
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

void SpectralAnalyzer::computeWideExcess() noexcept
{
    SPECTRAIR_SCOPE ("analyse: long-term bumps");
    if (++bumpCounter < bumpEvery)
        return; // the evidence of the last update stays
    bumpCounter = 0;
    // Envelope of the reliable peaks, linear in dB between neighbouring peaks along the ERB axis. Only peaks
    // that carry programme and lie within 30 dB of the strongest peak within +-3 ERB describe it: the noise
    // floor between the sparse partials of a flute or a high voice must not turn every partial into a "bump"
    // (the same level-similarity rule as the neighbour line of the instantaneous excess).
    int nP = 0, w0 = 0, w1 = 0;
    for (int i = 0; i < numPeaks; ++i)
    {
        const double zi = peakErb[(std::size_t) i];
        while (w0 < numPeaks && peakErb[(std::size_t) w0] < zi - 3.0) ++w0;
        while (w1 < numPeaks && peakErb[(std::size_t) w1] <= zi + 3.0) ++w1;
        float strongest = peakLevel[(std::size_t) i];
        for (int j = w0; j < w1; ++j)
            strongest = std::max (strongest, peakLevel[(std::size_t) j]);
        if (peakQuality[(std::size_t) i] >= 0.5f && peakLevel[(std::size_t) i] > strongest - 30.0f
            && presenceValue[(std::size_t) peaks[(std::size_t) i]] >= 0.5f)
            envPeaks[(std::size_t) nP++] = i;
    }
    if (nP >= 3)
    {
        frameEnvelope (nP);
        gS0[0] = gS1[0] = gS2[0] = gT0[0] = gT1[0] = gKind[0] = 0.0;
        for (int g = 0; g < gridSize; ++g)
        {
            const double w = gridWeight[(std::size_t) g], x = g, y = gridEnv[(std::size_t) g];
            gKind[(std::size_t) g + 1] = gKind[(std::size_t) g] + w * gridTonal[(std::size_t) g];
            gS0[(std::size_t) g + 1] = gS0[(std::size_t) g] + w;
            gS1[(std::size_t) g + 1] = gS1[(std::size_t) g] + w * x;
            gS2[(std::size_t) g + 1] = gS2[(std::size_t) g] + w * x * x;
            gT0[(std::size_t) g + 1] = gT0[(std::size_t) g] + w * y;
            gT1[(std::size_t) g + 1] = gT1[(std::size_t) g] + w * x * y;
        }
        updateBumps (narrowScale);
        updateBumps (wideScale);
        if (melodicWeight > 0.0f)
        {
            updateNotes();
            noteBumps (narrowScale.inner, narrowScale.outer, noteNarrow);
            noteBumps (wideScale.inner, wideScale.outer, noteWide);
        }
    }
    auto toBins = [this] (const std::vector<float>& frames, const std::vector<float>& notes, std::vector<float>& out) {
        for (int g = 0; g < gridSize; ++g) // the stronger of the two kinds of evidence
            gridEnv[(std::size_t) g] = std::max (frames[(std::size_t) g], melodicWeight * notes[(std::size_t) g]);
        const auto& grid = gridEnv;
        for (int k = 0; k < bins; ++k)
        {
            const double pos = ((double) erbNum[(std::size_t) k] - gridZ0) / kGridStepErb;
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
    };
    toBins (narrowScale.bump, noteNarrow, excessStatic);
    toBins (wideScale.bump, noteWide, excessWide);
}

void SpectralAnalyzer::updateNotes() noexcept
{
    // Tonal, reliable peaks that carry programme.
    int n = 0;
    double mean = 0.0;
    for (int i = 0; i < numPeaks; ++i)
    {
        const std::size_t k = (std::size_t) peaks[(std::size_t) i];
        if (peakQuality[(std::size_t) i] < 0.5f || presenceValue[k] < 0.5f || tonal[k] < 0.6f)
            continue;
        envPeaks[(std::size_t) n++] = i;
        mean += peakLevel[(std::size_t) i];
    }
    if (n < 3)
        return;
    auto gridOf = [this] (int i) { return ((double) peakErb[(std::size_t) i] - gridZ0) / kGridStepErb; };
    // The frame's offset from the profile, where the profile is known already.
    int known = 0;
    for (int j = 0; j < n; ++j)
    {
        const int g = std::clamp ((int) std::lround (gridOf (envPeaks[(std::size_t) j])), 0, gridSize - 1);
        if (noteSeen[(std::size_t) g] > 0.2f * noteTrust)
            noteOffsets[(std::size_t) known++] = peakLevel[(std::size_t) envPeaks[(std::size_t) j]] - noteLevel[(std::size_t) g];
    }
    double offset = mean / n; // the first frames, and notes that share nothing with the profile so far
    if (known >= 3)
    {
        const auto middle = noteOffsets.begin() + known / 2;
        std::nth_element (noteOffsets.begin(), middle, noteOffsets.begin() + known);
        offset = *middle;
    }
    for (int j = 0; j < n; ++j)
    {
        const int i = envPeaks[(std::size_t) j];
        const double at = gridOf (i);
        for (int g = std::max (0, (int) std::ceil (at - 2.0)), last = std::min (gridSize - 1, (int) std::floor (at + 2.0)); g <= last; ++g)
        {
            const float w = (float) (1.0 - smoothstep (std::abs (g - at) * kGridStepErb, 0.15, 0.5));
            if (w <= 0.0f)
                continue;
            float& seen = noteSeen[(std::size_t) g];
            seen = std::min (seen + w, noteMemory);
            // Averaged as power: the attack of a note counts, its long decay hardly does.
            float& average = notePower[(std::size_t) g];
            average += w / std::max (seen, w) * (fastExp2 (0.33219281f * (float) (peakLevel[(std::size_t) i] - offset)) - average);
            noteLevel[(std::size_t) g] = fastPowerToDb (average);
        }
    }
}

void SpectralAnalyzer::noteBumps (int inner, int outer, std::vector<float>& bump) noexcept
{
    // Height above the line through the profile on both sides, `inner` to `outer` grid steps away; shape: above the
    // average of BOTH sides by comparable amounts (a slope or an edge is not).
    gS0[0] = gS1[0] = gS2[0] = gT0[0] = gT1[0] = 0.0;
    for (int g = 0; g < gridSize; ++g)
    {
        const double w = smoothstep (noteSeen[(std::size_t) g], 0.3 * noteTrust, noteTrust), x = g, y = noteLevel[(std::size_t) g];
        gS0[(std::size_t) g + 1] = gS0[(std::size_t) g] + w;
        gS1[(std::size_t) g + 1] = gS1[(std::size_t) g] + w * x;
        gS2[(std::size_t) g + 1] = gS2[(std::size_t) g] + w * x * x;
        gT0[(std::size_t) g + 1] = gT0[(std::size_t) g] + w * y;
        gT1[(std::size_t) g + 1] = gT1[(std::size_t) g] + w * x * y;
    }
    for (int g = 0; g < gridSize; ++g)
    {
        float& out = bump[(std::size_t) g];
        out = 0.0f;
        const double trust = smoothstep (noteSeen[(std::size_t) g], 0.3 * noteTrust, noteTrust);
        const int l0 = std::max (0, g - outer), l1 = std::max (0, g - inner + 1), r0 = std::min (gridSize, g + inner), r1 = std::min (gridSize, g + outer + 1);
        auto sum = [&] (const std::vector<double>& v, int a, int b) { return v[(std::size_t) b] - v[(std::size_t) a]; };
        const double sl = sum (gS0, l0, l1), sr = sum (gS0, r0, r1);
        if (trust <= 0.0 || sl < 2.0 || sr < 2.0)
            continue;
        const double s0 = sl + sr, s1 = sum (gS1, l0, l1) + sum (gS1, r0, r1), s2 = sum (gS2, l0, l1) + sum (gS2, r0, r1);
        const double t0 = sum (gT0, l0, l1) + sum (gT0, r0, r1), t1 = sum (gT1, l0, l1) + sum (gT1, r0, r1);
        const double det = s0 * s2 - s1 * s1;
        if (det <= 1.0e-9 * std::max (1.0, s0 * s2))
            continue;
        const double slope = (s0 * t1 - s1 * t0) / det, here = noteLevel[(std::size_t) g];
        const double height = here - ((t0 - slope * s1) / s0 + slope * g);
        const double left = here - sum (gT0, l0, l1) / sl, right = here - sum (gT0, r0, r1) / sr;
        const double hi = std::max (left, right), lo = std::min (left, right);
        if (height <= 0.0 || hi <= 1.0e-3)
            continue;
        // As in updateBumps: 12-24 dB above everything around is a component of its own, not a resonance.
        out = (float) (height * smoothstep (lo / hi, 0.1, 0.4) * trust * (1.0 - smoothstep (hi, 12.0, 24.0)));
    }
}

void SpectralAnalyzer::frameEnvelope (int nP) noexcept
{
    int p = 0;
    for (int g = 0; g < gridSize; ++g)
    {
        const double z = gridZ0 + g * kGridStepErb;
        while (p + 1 < nP && peakErb[(std::size_t) envPeaks[(std::size_t) p + 1]] <= z)
            ++p;
        const int a = envPeaks[(std::size_t) p];
        const double za = peakErb[(std::size_t) a];
        double env, dist;
        int nearest = a;
        if (z <= peakErb[(std::size_t) envPeaks[0]])
        {
            nearest = envPeaks[0];
            env = peakLevel[(std::size_t) envPeaks[0]];
            dist = peakErb[(std::size_t) envPeaks[0]] - z;
        }
        else if (p + 1 >= nP)
        {
            env = peakLevel[(std::size_t) a];
            dist = z - za;
        }
        else
        {
            const int b = envPeaks[(std::size_t) p + 1];
            const double zb = peakErb[(std::size_t) b];
            const double t = (z - za) / std::max (1.0e-6, zb - za);
            env = peakLevel[(std::size_t) a] + t * (peakLevel[(std::size_t) b] - peakLevel[(std::size_t) a]);
            dist = std::min (z - za, zb - z);
            nearest = z - za <= zb - z ? a : b;
        }
        gridTonal[(std::size_t) g] = tonal[(std::size_t) peaks[(std::size_t) nearest]];
        gridEnv[(std::size_t) g] = (float) env;
        // Grid points far from any peak only interpolate: they count less in the baseline fit.
        gridWeight[(std::size_t) g] = (dist <= 1.0) ? 1.0f : (dist <= 2.0 ? 0.25f : 0.0f);
        // The centre of a comparison is only as good as the peak that measures it: between two partials the
        // envelope is a guess, and counting those moments hid resonances from voices whose partials are far apart.
        gridNear[(std::size_t) g] = (float) (1.0 - smoothstep (dist, 0.15, 0.5));
    }
}

void SpectralAnalyzer::updateBumps (BumpScale& scale) noexcept
{
    for (int g = 0; g < gridSize; ++g)
    {
        const std::size_t i = (std::size_t) g;
        const float centre = gridNear[i];
        if (centre <= 0.0f)
            continue; // no programme here in this frame: everything holds
        const int l0 = std::max (0, g - scale.outer), l1 = std::max (0, g - scale.inner + 1);
        const int r0 = std::min (gridSize, g + scale.inner), r1 = std::min (gridSize, g + scale.outer + 1);
        const double sl = gS0[(std::size_t) l1] - gS0[(std::size_t) l0], sr = gS0[(std::size_t) r1] - gS0[(std::size_t) r0];
        // Height: distance above the line fitted through both sides (centre excluded), and above the trend
        // extrapolated from each side on its own. All of this frame: the surroundings must be there at the
        // same time as the centre. Averaging the envelope first and comparing afterwards mixed moments - after
        // a few noise bursts the fundamental of a voice was compared with the noise that had filled the region
        // below it, and cut by up to 2 dB.
        auto fitLine = [&] (int a0, int a1, int b0, int b1, double& deviation) {
            auto sum = [&] (const std::vector<double>& v) {
                return (v[(std::size_t) a1] - v[(std::size_t) a0]) + (v[(std::size_t) b1] - v[(std::size_t) b0]);
            };
            const double s0 = sum (gS0), s1 = sum (gS1), s2 = sum (gS2), t0 = sum (gT0), t1 = sum (gT1);
            const double det = s0 * s2 - s1 * s1;
            if (s0 <= 0.0 || det <= 1.0e-9 * std::max (1.0, s0 * s2))
                return false;
            const double slope = (s0 * t1 - s1 * t0) / det;
            deviation = gridEnv[i] - ((t0 - slope * s1) / s0 + slope * g);
            return true;
        };
        double both = 0.0, left = 0.0, right = 0.0, joint = 0.0;
        if (sl >= 2.0 && sr >= 2.0 && fitLine (l0, l1, r0, r1, both) && fitLine (l0, l1, l0, l0, left) && fitLine (r0, r1, r0, r0, right))
            // Surroundings 12-24 dB away do not describe the envelope at the centre: a peak that tall is a
            // component of its own (a note, a fundamental, the body of a drum), not a resonance of what
            // surrounds it.
            joint = 1.0 - smoothstep (std::max (std::abs (left), std::abs (right)), 12.0, 24.0);
        if (joint > 0.0 && melodicWeight < 1.0f)
        {
            // Partials are compared with partials and noise with noise, as in computeExcess: the tone of a snare
            // stands above its own wires with every hit, and was cut by 1.8 dB. A ring is that, too - a tone that
            // noise surrounds - so the rule withdraws when Selectivity asks for resonances that stay.
            const double around = (gKind[(std::size_t) l1] - gKind[(std::size_t) l0] + gKind[(std::size_t) r1] - gKind[(std::size_t) r0]) / (sl + sr);
            joint *= std::max ((double) melodicWeight, 1.0 - smoothstep (std::abs (gridTonal[i] - around), 0.25, 0.5));
        }
        // Signed deviations averaged over the frames that allow the comparison: a plain mean at first, then a
        // memory of 2.5 s of programme. Moving peaks (formants, melodies) average out, fixed bumps stay.
        // Taking the positive part per frame instead cut recurring formant regions by up to 2.8 dB.
        const float w = centre * (float) joint;
        if (w > 0.0f)
        {
            float& seen = scale.seen[i];
            seen = std::min (seen + w, bumpMemory);
            const float a = w / std::max (seen, w);
            scale.both[i] += a * ((float) both - scale.both[i]);
            scale.left[i] += a * ((float) left - scale.left[i]);
            scale.right[i] += a * ((float) right - scale.right[i]);
        }
        scale.coverage[i] += centre / (float) (kBumpTauS * bumpRate) * ((float) joint - scale.coverage[i]);
        // Shape: a resonance stands above the trend of BOTH sides by comparable amounts; the knee before a
        // steep roll-off does not, because the flat side's own trend runs through it (without this rule such a
        // knee read as a 4.9 dB bump at 13.2 kHz on a synthetic voice).
        const float hi = std::max (scale.left[i], scale.right[i]), lo = std::min (scale.left[i], scale.right[i]);
        const double symmetry = hi > 1.0e-3f ? lo / hi : 0.0;
        // Trust: a quarter of a second of comparable programme, and not less than about a fifth of the time in
        // which the centre sounds (a noise burst now and then must not decide about a steady partial).
        const double trust = smoothstep (scale.seen[i], 0.1 * bumpRate, 0.4 * bumpRate);
        scale.bump[i] = (float) (std::max (0.0f, scale.both[i]) * smoothstep (symmetry, 0.1, 0.4) * trust
                                 * smoothstep (scale.coverage[i], 0.1, 0.3));
    }
}

void SpectralAnalyzer::analyse (const float* framePower, double detail, double persistenceTauS, bool eventGated, double melodic, double voice) noexcept
{
    melodicWeight = (float) clamp01 (melodic);
    bumpMemory = (float) ((kBumpTauS + clamp01 (voice) * (kBumpTauVoiceS - kBumpTauS)) * bumpRate);
    SPECTRAIR_SCOPE ("analyse (all)");
    framesSeen += 1.0;
    // Band levels of the unsmoothed spectrum (for flux), and time-smoothed level per bin.
    std::fill (bandDb.begin(), bandDb.end(), 0.0f);
    for (int k = 0; k < bins; ++k)
        bandDb[(std::size_t) bandOf[(std::size_t) k]] += std::max (framePower[k], 1.0e-20f);
    simdKernels->level (framePower, power.data(), level.data(), (float) aLevel, bins);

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

    // Noise floor per bin: follows minima immediately, rises slowly.
    for (int k = 0; k < bins; ++k)
    {
        float& f = floor[(std::size_t) k];
        f = (level[(std::size_t) k] < f || framesSeen < 2.0) ? level[(std::size_t) k] : f + (float) aFloorRise;
    }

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

    findPeaks();
    computeExcess (detail);
    computeWideExcess();

    // Persistence: one-pole average of the raw excess. A resonance in noise keeps its excess at the
    // same frequency; the random peaks of noise move from frame to frame and average out. The average
    // advances in proportion to presence and holds while the bin carries no programme: a ring excited by
    // every drum hit accumulates evidence across hits instead of decaying in the gaps between them.
    const float aP = (float) onePoleCoefficient (std::max (0.02, persistenceTauS), frameRate);
    const float aW = (float) onePoleCoefficient (0.2, frameRate);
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
    // The instantaneous evidence is trusted only where the neighbourhood is tonal: the random peaks of
    // noise (fricatives, cymbals, hiss) are not resonances (found with the UI test signal: sibilant
    // bursts produced up to 8 dB of reduction at random high frequencies). Measured (N = 2048, 48 kHz,
    // +-0.5 ERB box): white and pink noise mean 0.10, 95th percentile 0.13-0.19; a +12 dB Q15
    // resonance in pink noise 0.27; a harmonic tone 0.97-0.99 -> weight S(tonal; 0.16, 0.30).
    for (int k = 0; k < bins; ++k)
        excessInst[(std::size_t) k] *= (float) smoothstep (tonal[(std::size_t) k], 0.16, 0.30);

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
    const double share = pSib / std::max (pAll, 1.0e-20);
    const double flat = std::exp (logSib / nSib) / std::max (pSib / nSib, 1.0e-20);
    sibilanceValue = smoothstep (share, 0.25, 0.6) * smoothstep (flat, 0.15, 0.4);
}
} // namespace spectrair

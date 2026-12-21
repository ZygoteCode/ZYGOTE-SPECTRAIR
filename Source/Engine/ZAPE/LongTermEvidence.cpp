#include "Engine/ZAPE/LongTermEvidence.h"
#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace spectrair
{
namespace
{
constexpr double kCoverageTauS = 2.5; // over which the share of comparable frames is averaged
constexpr double kNoteMemoryS = 2.0, kNoteTrustS = 0.15; // note profile: seconds of partials at one frequency

double span (const std::vector<double>& prefix, int a, int b) noexcept { return prefix[(std::size_t) b] - prefix[(std::size_t) a]; }
} // namespace

//==================================================================================================
void FrameEnvelope::prepare (int gridPoints, double firstErb, int maxPeaks)
{
    n = gridPoints;
    z0 = firstErb;
    for (auto* v : { &level, &weight, &centre, &tonality })
        v->assign ((std::size_t) n, 0.0f);
    for (auto* v : { &s0, &s1, &s2, &t0, &t1, &kind })
        v->assign ((std::size_t) n + 1, 0.0);
    reliable.assign ((std::size_t) maxPeaks, 0);
}

bool FrameEnvelope::build (const PeakList& peaks) noexcept
{
    // Only peaks that carry programme and lie within 30 dB of the strongest peak within +-3 ERB describe the
    // envelope: the noise floor between the sparse partials of a flute or a high voice must not turn every partial
    // into a "bump" (the same level-similarity rule as the neighbour line of the instantaneous excess).
    int nP = 0, w0 = 0, w1 = 0;
    for (int i = 0; i < peaks.count; ++i)
    {
        const double zi = peaks.erb[i];
        while (w0 < peaks.count && peaks.erb[w0] < zi - 3.0) ++w0;
        while (w1 < peaks.count && peaks.erb[w1] <= zi + 3.0) ++w1;
        float strongest = peaks.level[i];
        for (int j = w0; j < w1; ++j)
            strongest = std::max (strongest, peaks.level[j]);
        if (peaks.quality[i] >= 0.5f && peaks.level[i] > strongest - 30.0f && peaks.presence[i] >= 0.5f)
            reliable[(std::size_t) nP++] = i;
    }
    if (nP < 3)
        return false;

    int p = 0;
    for (int g = 0; g < n; ++g)
    {
        const double z = z0 + g * kStepErb;
        while (p + 1 < nP && peaks.erb[reliable[(std::size_t) p + 1]] <= z)
            ++p;
        const int a = reliable[(std::size_t) p], first = reliable[0];
        const double za = peaks.erb[a];
        double env, dist;
        int nearest = a;
        if (z <= peaks.erb[first])
        {
            nearest = first;
            env = peaks.level[first];
            dist = peaks.erb[first] - z;
        }
        else if (p + 1 >= nP)
        {
            env = peaks.level[a];
            dist = z - za;
        }
        else
        {
            const int b = reliable[(std::size_t) p + 1];
            const double zb = peaks.erb[b];
            const double t = (z - za) / std::max (1.0e-6, zb - za);
            env = peaks.level[a] + t * (peaks.level[b] - peaks.level[a]);
            dist = std::min (z - za, zb - z);
            nearest = z - za <= zb - z ? a : b;
        }
        const std::size_t i = (std::size_t) g;
        level[i] = (float) env;
        tonality[i] = peaks.tonality[nearest];
        // Grid points far from any peak only interpolate: they count less in the baseline fit.
        weight[i] = (dist <= 1.0) ? 1.0f : (dist <= 2.0 ? 0.25f : 0.0f);
        // The centre of a comparison is only as good as the peak that measures it: between two partials the
        // envelope is a guess, and counting those moments hid resonances from voices whose partials are far apart.
        centre[i] = (float) (1.0 - smoothstep (dist, 0.15, 0.5));
        const double w = weight[i], x = g, y = level[i];
        s0[i + 1] = s0[i] + w;
        s1[i + 1] = s1[i] + w * x;
        s2[i + 1] = s2[i] + w * x * x;
        t0[i + 1] = t0[i] + w * y;
        t1[i + 1] = t1[i] + w * x * y;
        kind[i + 1] = kind[i] + w * tonality[i];
    }
    return true;
}

//==================================================================================================
void LongTermEvidence::prepare (int gridPoints, double updatesPerSecond, int maxPeaks)
{
    n = gridPoints;
    rate = updatesPerSecond; // overlapping frames say nearly the same: about 45 comparisons per second are enough
    narrowScale.inner = 4;  narrowScale.outer = 12; // 1-3 ERB: fixed resonances of any width up to ~2 ERB
    wideScale.inner = 8;    wideScale.outer = 24;   // 2-6 ERB: wide resonances (opt-in through Detail)
    for (auto* b : { &narrowScale, &wideScale })
        for (auto* v : { &b->both, &b->left, &b->right, &b->seen, &b->heard, &b->coverage, &b->bump })
            v->assign ((std::size_t) n, 0.0f);
    for (auto* v : { &notePower, &noteLevel, &noteSeen, &notesNarrow, &notesWide, &peaksOfVoice })
        v->assign ((std::size_t) n, 0.0f);
    for (auto* v : { &s0, &s1, &s2, &t0, &t1 })
        v->assign ((std::size_t) n + 1, 0.0);
    offsets.assign ((std::size_t) maxPeaks, 0.0f);
    tonalPeaks.assign ((std::size_t) maxPeaks, 0);
}

void LongTermEvidence::reset() noexcept
{
    for (auto* b : { &narrowScale, &wideScale })
        for (auto* v : { &b->both, &b->left, &b->right, &b->seen, &b->heard, &b->coverage, &b->bump })
            std::fill (v->begin(), v->end(), 0.0f);
    for (auto* v : { &notePower, &noteLevel, &noteSeen, &notesNarrow, &notesWide, &peaksOfVoice })
        std::fill (v->begin(), v->end(), 0.0f);
}

void LongTermEvidence::update (const FrameEnvelope& e, const PeakList& peaks, double memoryS, double unlike, bool notes) noexcept
{
    updateScale (narrowScale, e, memoryS, unlike);
    updateScale (wideScale, e, memoryS, unlike);
    if (notes)
    {
        updateNotes (e, peaks, memoryS > 0.0 ? kNoteMemoryS : 0.0);
        noteBumps (narrowScale.inner, narrowScale.outer, notesNarrow);
        noteBumps (wideScale.inner, wideScale.outer, notesWide);
    }
}

void LongTermEvidence::updateScale (Scale& scale, const FrameEnvelope& e, double memoryS, double unlike) noexcept
{
    const float memory = memoryS > 0.0 ? (float) (memoryS * rate) : std::numeric_limits<float>::max();
    for (int g = 0; g < n; ++g)
    {
        const std::size_t i = (std::size_t) g;
        const float centre = e.centre[i];
        if (centre <= 0.0f)
            continue; // no programme here in this frame: everything holds
        const int l0 = std::max (0, g - scale.outer), l1 = std::max (0, g - scale.inner + 1);
        const int r0 = std::min (n, g + scale.inner), r1 = std::min (n, g + scale.outer + 1);
        const double sl = span (e.s0, l0, l1), sr = span (e.s0, r0, r1);
        // Height: distance above the line fitted through both sides (centre excluded), and above the trend
        // extrapolated from each side on its own. All of this frame: the surroundings must be there at the
        // same time as the centre. Averaging the envelope first and comparing afterwards mixed moments - after
        // a few noise bursts the fundamental of a voice was compared with the noise that had filled the region
        // below it, and cut by up to 2 dB.
        auto fitLine = [&] (int a0, int a1, int b0, int b1, double& deviation) {
            auto sum = [&] (const std::vector<double>& v) { return span (v, a0, a1) + span (v, b0, b1); };
            const double w = sum (e.s0), x = sum (e.s1), xx = sum (e.s2), y = sum (e.t0), xy = sum (e.t1);
            const double det = w * xx - x * x;
            if (w <= 0.0 || det <= 1.0e-9 * std::max (1.0, w * xx))
                return false;
            const double slope = (w * xy - x * y) / det;
            deviation = e.level[i] - ((y - slope * x) / w + slope * g);
            return true;
        };
        double both = 0.0, left = 0.0, right = 0.0, joint = 0.0;
        if (sl >= 2.0 && sr >= 2.0 && fitLine (l0, l1, r0, r1, both) && fitLine (l0, l1, l0, l0, left) && fitLine (r0, r1, r0, r0, right))
            // Surroundings 12-24 dB away do not describe the envelope at the centre: a peak that tall is a
            // component of its own (a note, a fundamental, the body of a drum), not a resonance of what
            // surrounds it.
            joint = 1.0 - smoothstep (std::max (std::abs (left), std::abs (right)), 12.0, 24.0);
        if (joint > 0.0 && unlike < 1.0)
        {
            // Partials are compared with partials and noise with noise, as in the instantaneous excess: the tone of
            // a snare stands above its own wires with every hit, and was cut by 1.8 dB. A ring is that, too - a tone
            // that noise surrounds - so the rule withdraws when Selectivity asks for resonances that stay.
            const double around = (span (e.kind, l0, l1) + span (e.kind, r0, r1)) / (sl + sr);
            joint *= std::max (unlike, 1.0 - smoothstep (std::abs (e.tonality[i] - around), 0.25, 0.5));
        }
        // Signed deviations averaged over the frames that allow the comparison: a plain mean at first, then a
        // memory of seconds. Moving peaks (formants, melodies) average out, fixed bumps stay. Taking the positive
        // part per frame instead cut recurring formant regions by up to 2.8 dB.
        const float w = centre * (float) joint;
        if (w > 0.0f)
        {
            float& seen = scale.seen[i];
            seen = std::min (seen + w, memory);
            const float a = w / std::max (seen, w);
            scale.both[i] += a * ((float) both - scale.both[i]);
            scale.left[i] += a * ((float) left - scale.left[i]);
            scale.right[i] += a * ((float) right - scale.right[i]);
        }
        // Share of the frames with a partial here that allow the comparison: over seconds, or over the whole song.
        float& heard = scale.heard[i];
        heard = memoryS > 0.0 ? (float) (kCoverageTauS * rate) : heard + centre;
        scale.coverage[i] += centre / heard * ((float) joint - scale.coverage[i]);
        // Shape: a resonance stands above the trend of BOTH sides by comparable amounts; the knee before a
        // steep roll-off does not, because the flat side's own trend runs through it (without this rule such a
        // knee read as a 4.9 dB bump at 13.2 kHz on a synthetic voice).
        const float hi = std::max (scale.left[i], scale.right[i]), lo = std::min (scale.left[i], scale.right[i]);
        const double symmetry = hi > 1.0e-3f ? lo / hi : 0.0;
        // Trust: a quarter of a second of comparable programme, and not less than about a fifth of the time in
        // which the centre sounds (a noise burst now and then must not decide about a steady partial).
        const double trust = smoothstep (scale.seen[i], 0.1 * rate, 0.4 * rate);
        scale.bump[i] = (float) (std::max (0.0f, scale.both[i]) * smoothstep (symmetry, 0.1, 0.4) * trust
                                 * smoothstep (scale.coverage[i], 0.1, 0.3));
    }
}

void LongTermEvidence::updateNotes (const FrameEnvelope& e, const PeakList& peaks, double memoryS) noexcept
{
    // The note profile: average level of the partials at every frequency, over different notes at different times.
    // A resonance of the body of an instrument (or of the room) that lifts one note after another has no neighbours
    // to be compared with inside a frame - below a fundamental there is nothing - but stands out in the profile.
    // Each frame's partials enter relative to the frame's own offset from the profile (the median over its
    // partials), so that loud and quiet notes count alike and one lifted partial does not hide itself.
    const float memory = memoryS > 0.0 ? (float) (memoryS * rate) : std::numeric_limits<float>::max(), trust = (float) (kNoteTrustS * rate);
    int count = 0;
    double mean = 0.0;
    for (int i = 0; i < peaks.count; ++i)
    {
        if (peaks.quality[i] < 0.5f || peaks.presence[i] < 0.5f || peaks.tonality[i] < 0.6f)
            continue;
        tonalPeaks[(std::size_t) count++] = i;
        mean += peaks.level[i];
    }
    if (count < 3)
        return;
    auto gridOf = [&] (int i) { return ((double) peaks.erb[i] - e.firstErb()) / FrameEnvelope::kStepErb; };
    // The frame's offset from the profile, where the profile is known already.
    int known = 0;
    for (int j = 0; j < count; ++j)
    {
        const int g = std::clamp ((int) std::lround (gridOf (tonalPeaks[(std::size_t) j])), 0, n - 1);
        if (noteSeen[(std::size_t) g] > 0.2f * trust)
            offsets[(std::size_t) known++] = peaks.level[tonalPeaks[(std::size_t) j]] - noteLevel[(std::size_t) g];
    }
    double offset = mean / count; // the first frames, and notes that share nothing with the profile so far
    if (known >= 3)
    {
        const auto middle = offsets.begin() + known / 2;
        std::nth_element (offsets.begin(), middle, offsets.begin() + known);
        offset = *middle;
    }
    for (int j = 0; j < count; ++j)
    {
        const int i = tonalPeaks[(std::size_t) j];
        const double at = gridOf (i);
        for (int g = std::max (0, (int) std::ceil (at - 2.0)), last = std::min (n - 1, (int) std::floor (at + 2.0)); g <= last; ++g)
        {
            const float w = (float) (1.0 - smoothstep (std::abs (g - at) * FrameEnvelope::kStepErb, 0.15, 0.5));
            if (w <= 0.0f)
                continue;
            float& seen = noteSeen[(std::size_t) g];
            seen = std::min (seen + w, memory);
            // Averaged as power: the attack of a note counts, its long decay hardly does.
            float& average = notePower[(std::size_t) g];
            average += w / std::max (seen, w) * (fastExp2 (0.33219281f * (float) (peaks.level[i] - offset)) - average);
            noteLevel[(std::size_t) g] = fastPowerToDb (average);
        }
    }
}

void LongTermEvidence::updateVoicePeaks() noexcept
{
    constexpr int inner = 3, outer = 6;
    auto trust = [this] (int g) { return clamp01 (noteSeen[(std::size_t) g] / rate); }; // a second of partials here
    for (int g = 0; g < n; ++g)
    {
        double w = 0.0, x = 0.0, xx = 0.0, y = 0.0, xy = 0.0;
        int below = 0, above = 0;
        for (int d = inner; d <= outer; ++d)
            for (int k : { g - d, g + d })
            {
                if (k < 0 || k >= n || trust (k) <= 0.0)
                    continue;
                const double t = trust (k), p = k - g, l = noteLevel[(std::size_t) k];
                w += t; x += t * p; xx += t * p * p; y += t * l; xy += t * p * l;
                ++(k < g ? below : above);
            }
        const double det = w * xx - x * x;
        peaksOfVoice[(std::size_t) g] = below >= 2 && above >= 2 && det > 1.0e-9
                                    ? (float) (trust (g) * std::max (0.0, noteLevel[(std::size_t) g] - (y * xx - x * xy) / det)) : 0.0f;
    }
}

void LongTermEvidence::noteBumps (int inner, int outer, std::vector<float>& bump) noexcept
{
    // Height above the line through the profile on both sides, `inner` to `outer` grid steps away; shape: above the
    // average of BOTH sides by comparable amounts (a slope or an edge is not).
    const double known = kNoteTrustS * rate;
    for (int g = 0; g < n; ++g)
    {
        const std::size_t i = (std::size_t) g;
        const double w = smoothstep (noteSeen[i], 0.3 * known, known), x = g, y = noteLevel[i];
        s0[i + 1] = s0[i] + w;
        s1[i + 1] = s1[i] + w * x;
        s2[i + 1] = s2[i] + w * x * x;
        t0[i + 1] = t0[i] + w * y;
        t1[i + 1] = t1[i] + w * x * y;
    }
    for (int g = 0; g < n; ++g)
    {
        float& out = bump[(std::size_t) g];
        out = 0.0f;
        const double trust = smoothstep (noteSeen[(std::size_t) g], 0.3 * known, known);
        const int l0 = std::max (0, g - outer), l1 = std::max (0, g - inner + 1), r0 = std::min (n, g + inner), r1 = std::min (n, g + outer + 1);
        const double sl = span (s0, l0, l1), sr = span (s0, r0, r1);
        if (trust <= 0.0 || sl < 2.0 || sr < 2.0)
            continue;
        const double w = sl + sr, x = span (s1, l0, l1) + span (s1, r0, r1), xx = span (s2, l0, l1) + span (s2, r0, r1);
        const double y = span (t0, l0, l1) + span (t0, r0, r1), xy = span (t1, l0, l1) + span (t1, r0, r1);
        const double det = w * xx - x * x;
        if (det <= 1.0e-9 * std::max (1.0, w * xx))
            continue;
        const double slope = (w * xy - x * y) / det, here = noteLevel[(std::size_t) g];
        const double height = here - ((y - slope * x) / w + slope * g);
        const double left = here - span (t0, l0, l1) / sl, right = here - span (t0, r0, r1) / sr;
        const double hi = std::max (left, right), lo = std::min (left, right);
        if (height <= 0.0 || hi <= 1.0e-3)
            continue;
        // As in updateScale: 12-24 dB above everything around is a component of its own, not a resonance.
        out = (float) (height * smoothstep (lo / hi, 0.1, 0.4) * trust * (1.0 - smoothstep (hi, 12.0, 24.0)));
    }
}
} // namespace spectrair

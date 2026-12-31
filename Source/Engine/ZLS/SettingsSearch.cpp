#include "Engine/ZLS/SettingsSearch.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Filtering/Biquad.h"
#include "DSP/Psychoacoustics/ErbScale.h"
#include "Engine/SpectrairEngine.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <thread>

namespace spectrair
{
namespace
{
constexpr int kValues = 6;
struct Range { double lo, hi; bool log; };
// Musical ranges: an optimiser left free goes to the extremes of a metric. A low Sensitivity with a high Depth lets the bands
// work and leaves the rest alone.
constexpr Range kRanges[kValues] = { { 0.15, 1.0, false }, { 0.05, 0.9, false }, { 0.15, 0.85, false },
                                      { 0.25, 0.85, false }, { 60.0, 400.0, true }, { 0.2, 0.8, false } };
constexpr double kProbeDb = 8.0, kProbeQ = 10.0;
constexpr double kFlutter = 0.3;

/** What each strength allows and asks for. */
struct Strength
{
    double collateralDb, worstDb;       // mean cut and largest cut over one ERB where nothing sticks out
    double price;                       // what a dB taken from the source costs against a dB of resonance left in
};
// The price decides from which belief a bump is cut at all, p > price / (1 + price): 0.6, 0.4 and 0.3.
constexpr Strength kStrengths[3] = { { 0.08, 0.5, 1.5 }, { 0.15, 0.9, 0.667 }, { 0.35, 1.8, 0.43 } };
constexpr double kSmallestBumpDb = 2.5;
// Frames whose energy sits between 4 and 11 kHz occur in all of 64 voices, in none of 24 guitars and in one song in nine (a
// cymbal alone); a mix rarely has four voiced sounds of clearly different shape, a voice has them within seconds.
constexpr int kSibilantFrames = 6, kVoicedSounds = 4;
// Loud consonants (4-11 kHz) against the body of loud vowels: -9.5 dB in the median of 42 untreated studio readers, and below
// this in three of four (Research/Experiments/v06_material.py, "fit" and "dev").
constexpr double kUsualSibilantDb = -6.5;
// A recording that ends above this (many MP3 files stop between 18 and 19 kHz) is whole for nearly every listener.
constexpr double kHeardHz = 17000.0;
constexpr int kMostCorrections = 4, kMostShields = 2;
constexpr int kExact = 3;                  // finalists of the wide search that are run again

double halton (int index, int base) noexcept
{
    double f = 1.0, r = 0.0;
    for (int i = index; i > 0; i /= base)
    {
        f /= base;
        r += f * (i % base);
    }
    return r;
}

double& field (SettingsSearch::Values& v, int i) noexcept
{
    double* all[kValues] = { &v.depth, &v.sensitivity, &v.selectivity, &v.detail, &v.releaseMs, &v.character };
    return *all[i];
}

SettingsSearch::Values fromUnit (const double* u) noexcept
{
    SettingsSearch::Values v;
    for (int i = 0; i < kValues; ++i)
    {
        const Range& r = kRanges[i];
        const double t = clamp01 (u[i]);
        field (v, i) = r.log ? r.lo * std::pow (r.hi / r.lo, t) : r.lo + t * (r.hi - r.lo);
    }
    return v;
}

void toUnit (SettingsSearch::Values v, double* u) noexcept
{
    for (int i = 0; i < kValues; ++i)
    {
        const Range& r = kRanges[i];
        const double x = std::clamp (field (v, i), r.lo, r.hi);
        u[i] = r.log ? std::log (x / r.lo) / std::log (r.hi / r.lo) : (x - r.lo) / (r.hi - r.lo);
    }
}

/** Weight of a user band at a frequency (BandCurves.h). */
double bandWeight (const BandSettings& b, double hz) noexcept
{
    const double x = std::log2 (std::max (hz, 1.0) / b.hz) / (std::max (b.widthOct, 0.05) / 2.355);
    return std::abs (x) > 4.0 ? 0.0 : std::exp (-0.5 * x * x);
}
} // namespace

EngineSettings SettingsSearch::apply (const EngineSettings& base, const Proposal& p) noexcept
{
    EngineSettings s = base;
    s.depth = p.values.depth;
    s.sensitivity = p.values.sensitivity;
    s.selectivity = p.values.selectivity;
    s.detail = p.values.detail;
    s.releaseMs = p.values.releaseMs;
    s.characterPreservation = p.values.character;
    s.bands = p.bands;
    return s;
}

double SettingsSearch::progress() const noexcept { return std::min (1.0, (double) done.load() / std::max (1, total.load())); }

void SettingsSearch::prepare (const float* const* audio, int numChannels, int numSamples, double sampleRate, const EngineSettings& settings,
                              const std::array<bool, (std::size_t) kNumBands>& freeBands)
{
    fs = sampleRate;
    channels = std::clamp (numChannels, 1, 2);
    base = settings;
    base.midAir = base.highAir = base.harmonicDensity = base.restore = base.deEss = 0.0; // only the cuts at resonances are measured
    base.gainMatch = false;
    base.monitor = MonitorMode::Output;
    base.listenBand = 0;
    free = freeBands;
    freeCount = 0;
    for (std::size_t b = 0; b < free.size(); ++b)
        if (free[b])
        {
            base.bands[b].on = false;
            ++freeCount;
        }
    picks = {};
    now = {};
    done = 0;
    total = 1;

    SoundEvidence ear;
    ear.prepare (fs);
    ear.add (audio, channels, numSamples);
    evidence = ear.result();
    tone = ear.tone();
    rest = {};

    // The settings are tried on the eight seconds in which the sound changes most (all of a shorter capture).
    int from = 0, length = numSamples;
    const int wanted = (int) (kTrialSeconds * fs);
    if (const auto& frames = ear.frames(); numSamples > wanted && frames.size() > 2)
    {
        // Frames are kept only while something plays; pauses are left out of a capture, so they lie evenly over it.
        const double step = (double) numSamples / (double) frames.size();
        std::vector<double> change (frames.size() + 1, 0.0);
        for (std::size_t i = 0; i < frames.size(); ++i)
        {
            double d = 0.0;
            if (i > 0)
                for (std::size_t g = 0; g < (std::size_t) SoundEvidence::kPoints; ++g)
                    d += std::min (6.0, (double) std::abs (frames[i].envelope[g] - frames[i - 1].envelope[g]));
            change[i + 1] = change[i] + d;
        }
        const std::size_t span = std::min (frames.size(), (std::size_t) (wanted / step));
        std::size_t best = 0;
        for (std::size_t i = 0; i + span < change.size(); ++i)
            if (change[i + span] - change[i] > change[best + span] - change[best])
                best = i;
        length = wanted;
        from = std::clamp ((int) (best * step), 0, numSamples - wanted);
    }
    clean.assign ((std::size_t) channels, {});
    for (int c = 0; c < channels; ++c)
        clean[(std::size_t) c].assign (audio[c] + from, audio[c] + from + length);

    {
        SpectrairEngine e;
        e.prepare (fs, 512, channels, base.quality);
        bins = e.numBins();
        binHz = fs / e.fftSize();
    }
    belief.assign ((std::size_t) bins, 0.0f);
    height.assign ((std::size_t) bins, 0.0f);
    erbWeight.assign ((std::size_t) bins, 0.0f);
    for (int k = 1; k < bins; ++k)
    {
        const double f = k * binHz;
        if (f < 120.0 || f > 14000.0)
            continue; // the harm counts up to there; nothing is believed to stick out beyond the places the ear judges
        belief[(std::size_t) k] = (float) evidence.probabilityAt (f);
        height[(std::size_t) k] = (float) std::max (0.0, evidence.heightAt (f));
        erbWeight[(std::size_t) k] = (float) (binHz / erb::bandwidthHz (f));
    }

    // Four probes, one in each quarter (in octaves) of 400 Hz - 8 kHz, where a bump is least likely within a sixth of an octave.
    probeHz.clear();
    for (int q = 0; q < 4; ++q)
    {
        const double lo = 400.0 * std::pow (20.0, q / 4.0), hi = 400.0 * std::pow (20.0, (q + 1) / 4.0);
        double best = std::sqrt (lo * hi), least = 1.0e9;
        for (double hz = lo * std::exp2 (1.0 / 12.0); hz < hi / std::exp2 (1.0 / 12.0); hz *= std::exp2 (1.0 / 24.0))
        {
            double most = 0.0;
            for (double f = hz / std::exp2 (1.0 / 6.0); f <= hz * std::exp2 (1.0 / 6.0); f *= std::exp2 (1.0 / 24.0))
                most = std::max (most, evidence.probabilityAt (f) + 0.02 * std::max (0.0, evidence.heightAt (f)));
            if (most < least - 1.0e-3)
            {
                least = most;
                best = hz;
            }
        }
        probeHz.push_back (best);
    }
    nearProbe.assign ((std::size_t) bins, false);
    for (int k = 1; k < bins; ++k)
        for (double hz : probeHz)
            nearProbe[(std::size_t) k] = nearProbe[(std::size_t) k] || std::abs (std::log2 (k * binHz / hz)) < 0.25;
    probed = clean;
    for (auto& channel : probed)
        for (double hz : probeHz)
        {
            Biquad b;
            b.design (Biquad::Type::Peak, hz, kProbeQ, kProbeDb, fs);
            for (auto& x : channel)
                x = (float) b.process (x);
        }
}

std::vector<BandSettings> SettingsSearch::correctionsFor (int kind) const
{
    const Strength& s = kStrengths[kind];
    std::vector<BandSettings> out;
    for (const auto& f : evidence.findings) // the most certain and highest first
    {
        if ((int) out.size() >= std::min (kMostCorrections, freeCount))
            break;
        // The cut that costs least on average (docs/mathematics/neural_design.md, 6): the height of the bump, less the more it is
        // in doubt, nothing at all below a belief of price / (1 + price).
        const double q = f.probability * (1.0 + 1.0 / s.price) - 1.0;
        if (q <= 0.0 || f.heightDb < kSmallestBumpDb)
            continue;
        const double usual = 3.5 * 3.5, v = f.doubtDb * f.doubtDb, spread = 0.5513289 * std::sqrt (usual * v / (usual + v)); // sqrt (3) / pi
        const double share = std::clamp ((f.heightDb + spread * std::log (q)) / f.heightDb, 0.0, 1.0);
        if (share < 0.25)
            continue;
        // Bands closer than a third of an octave would work on the same bump.
        if (std::any_of (out.begin(), out.end(), [&] (const BandSettings& b) { return std::abs (std::log2 (b.hz / f.hz)) < 1.0 / 3.0; }))
            continue;
        BandSettings b;
        b.on = true;
        b.hz = f.hz;
        b.widthOct = std::clamp (1.3 * f.widthOct, 0.4, 0.9);
        b.sensDb = 4.0 + 8.0 * share;
        b.depth = 1.0 + share;
        out.push_back (b);
    }
    return out;
}

SettingsSearch::Proposal SettingsSearch::compose (const Values& v, const std::vector<BandSettings>& corrections, const std::vector<BandSettings>& shields) const
{
    Proposal p;
    p.values = v;
    p.bands = base.bands;
    std::vector<std::pair<BandSettings, bool>> all;
    for (const auto& b : corrections) all.push_back ({ b, true });
    for (const auto& b : shields) all.push_back ({ b, false });
    std::sort (all.begin(), all.end(), [] (const auto& a, const auto& b) { return a.first.hz < b.first.hz; });
    std::size_t next = 0;
    for (std::size_t i = 0; i < p.bands.size() && next < all.size(); ++i)
        if (free[i])
        {
            p.bands[i] = all[next].first;
            p.set[i] = true;
            ++(all[next].second ? p.corrections : p.shields);
            ++next;
        }
    return p;
}

SettingsSearch::Trial SettingsSearch::evaluate (const Proposal& candidate, bool both) const
{
    Trial t;
    t.p = candidate;
    t.withProbes = ! both;
    t.p.valid = false;
    t.cut.assign ((std::size_t) bins, 0.0f);
    const EngineSettings s = apply (base, candidate);
    const int samples = clean.empty() ? 0 : (int) clean[0].size();
    if (samples == 0)
        return t;
    // Measured from a quarter of the passage on (at most 2 s): the long-term evidence needs that much.
    const int from = std::min ((int) (2.0 * fs), samples / 4);
    std::vector<double> probeClean (probeHz.size(), 0.0), probeProbed (probeHz.size(), 0.0);
    std::vector<double> cutSum ((std::size_t) bins, 0.0), energySum ((std::size_t) bins, 1.0e-30);
    double flutter = 0.0, flutterCount = 0.0;
    int framesClean = 0, framesProbed = 0, framesJudged = 0;
    std::vector<int> probeBin;
    for (double hz : probeHz)
        probeBin.push_back (std::clamp ((int) std::lround (hz / binHz), 2, bins - 3));
    for (int pass = both ? 0 : 1; pass < 2; ++pass)
    {
        const bool judged = pass == (both ? 0 : 1);
        SpectrairEngine e;
        const int hop = [&] { int order = 11, overlap = 4; SpectrairEngine::qualityGeometry (s.quality, fs, order, overlap); return (1 << order) / overlap; }();
        e.prepare (fs, hop, channels, s.quality);
        e.setSettings (s);
        auto audio = pass == 0 ? clean : probed;
        const int k0 = std::max (1, (int) (100.0 / binHz)), k1 = std::min (bins - 1, (int) (16000.0 / binHz));
        std::vector<float> previous ((std::size_t) bins, 0.0f);
        std::vector<float*> ptr ((std::size_t) channels);
        long long last = 0;
        for (int start = 0; start < samples; start += hop)
        {
            const int n = std::min (hop, samples - start);
            for (int c = 0; c < channels; ++c)
                ptr[(std::size_t) c] = audio[(std::size_t) c].data() + start;
            e.process (ptr.data(), channels, n);
            if (e.framesProcessed() == last)
                continue;
            last = e.framesProcessed();
            const float* cut = e.displayReductionDb();
            if (start + n < from)
            {
                std::copy (cut, cut + bins, previous.begin());
                continue;
            }
            ++(pass == 0 ? framesClean : framesProbed);
            if (judged)
            {
                const float* level = e.displayInputDb();
                const float* presence = e.linkedAnalysis().presence();
                for (int k = k0; k <= k1; ++k)
                {
                    const std::size_t i = (std::size_t) k;
                    const double energy = presence[k] * std::exp (0.23025851 * level[k]);
                    cutSum[i] += energy * cut[k];
                    energySum[i] += energy;
                    if (cut[k] > 0.5f || previous[i] > 0.5f)
                    {
                        flutter += std::abs (cut[k] - previous[i]);
                        flutterCount += 1.0;
                    }
                }
                t.cutoffHz = e.bandRestorer().detectedHz();
                ++framesJudged;
            }
            auto& sums = pass == 0 ? probeClean : probeProbed;
            for (std::size_t i = 0; i < probeBin.size(); ++i)
                sums[i] += std::max ({ cut[probeBin[i] - 1], cut[probeBin[i]], cut[probeBin[i] + 1] });
            std::copy (cut, cut + bins, previous.begin());
        }
    }
    if (framesJudged == 0 || framesProbed == 0)
        return t;
    for (std::size_t k = 0; k < t.cut.size(); ++k)
        t.cut[k] = (float) (cutSum[k] / energySum[k]);
    double caught = 0.0;
    for (std::size_t i = 0; i < probeHz.size(); ++i)
        caught += std::clamp ((probeProbed[i] / framesProbed - (both ? probeClean[i] / std::max (1, framesClean) : 0.0)) / kProbeDb, 0.0, 1.0);
    t.p.caught = caught / (double) probeHz.size();
    t.p.flutter = flutterCount > 0.0 ? flutter / flutterCount : 0.0;
    t.p.valid = true;
    judge (t, {});
    return t;
}

void SettingsSearch::judge (Trial& t, const std::vector<BandSettings>& shields) const
{
    // Shields multiply the cut (BandCurves.h): their effect is known without running the engine again.
    double found = 0.0, taken = 0.0, harm = 0.0, weight = 0.0, worst = 0.0, worstHz = 0.0;
    std::vector<double> prefix ((std::size_t) bins + 1, 0.0), prefixWeight ((std::size_t) bins + 1, 0.0);
    for (int k = 0; k < bins; ++k)
    {
        const std::size_t i = (std::size_t) k;
        double c = t.cut[i];
        for (const auto& b : shields)
            c *= 1.0 + bandWeight (b, k * binHz) * (b.depth - 1.0);
        const double w = t.withProbes && nearProbe[i] ? 0.0 : (double) erbWeight[i], p = belief[i], h = height[i];
        if (p > SoundEvidence::kShown)
        {
            found += w * p * h;
            taken += w * p * std::min (c, h);
        }
        // Beyond the height of the bump the cut goes into the source, whatever is believed.
        const double into = (1.0 - p) * c + p * std::max (0.0, c - h);
        harm += w * into;
        weight += w;
        prefix[i + 1] = prefix[i] + w * into;
        prefixWeight[i + 1] = prefixWeight[i] + w;
    }
    for (int a = 0, b = 0; a < bins; ++a) // over one ERB
    {
        while (b < bins && prefixWeight[(std::size_t) b] - prefixWeight[(std::size_t) a] < 1.0) ++b;
        const double w = prefixWeight[(std::size_t) b] - prefixWeight[(std::size_t) a];
        if (w < 0.9)
            continue;
        if (const double m = (prefix[(std::size_t) b] - prefix[(std::size_t) a]) / w; m > worst)
        {
            worst = m;
            worstHz = 0.5 * (a + b) * binHz;
        }
    }
    t.p.removed = found > 0.0 ? taken / found : 0.0;
    t.p.collateral = weight > 0.0 ? harm / weight : 0.0;
    t.p.worst = worst;
    t.p.worstHz = worstHz;
}

std::vector<BandSettings> SettingsSearch::shieldsFor (const Trial& t, int kind, int most) const
{
    std::vector<BandSettings> out;
    Trial trial = t;
    for (int i = 0; i < most; ++i)
    {
        judge (trial, out);
        const double limit = kStrengths[kind].worstDb;
        if (trial.p.worst <= limit || trial.p.worstHz <= 0.0)
            break;
        BandSettings b;
        b.on = true;
        b.hz = trial.p.worstHz;
        b.widthOct = 0.7;
        b.depth = std::clamp (0.8 * limit / trial.p.worst, 0.0, 0.7);
        // Not on top of a bump that is being corrected.
        if (std::any_of (t.p.bands.begin(), t.p.bands.end(), [&] (const BandSettings& c) { return c.on && c.depth > 1.0 && std::abs (std::log2 (c.hz / b.hz)) < 0.5; }))
            break;
        out.push_back (b);
    }
    return out;
}

void SettingsSearch::predictOthers (const Trial& own)
{
    auto rounded = [] (double v) { return std::round (std::clamp (v, 0.0, 1.0) * 20.0) / 20.0; };
    rest = {};
    rest.brightnessDb = tone.brightnessDb;
    // De-Ess: only as much as the loud consonants of this voice exceed what is usual (kUsualSibilantDb). The amount is read
    // from what the control does (ResonanceControl::deEssDb, held-out voices: 50 % takes 2.5 dB off the sibilants, 100 % 4 dB).
    if (tone.sibilants >= kSibilantFrames && tone.sibilantDb > -90.0 && evidence.voicedSounds >= kVoicedSounds)
    {
        const double over = rest.sibilantOverDb = tone.sibilantDb - kUsualSibilantDb;
        rest.deEss = rounded (over <= 0.5 ? 0.0 : over <= 2.5 ? over / 5.0 : std::min (0.8, 0.5 + (over - 2.5) / 3.0));
    }
    // Air: dark programme only (2-16 kHz more than 18 dB below 150 Hz-2 kHz), and only if its highs are programme.
    const double dark = clamp01 ((-18.0 - tone.brightnessDb) / 12.0);
    rest.hiss = dark > 0.0 && tone.airOverPausesDb < std::min (9.0, 0.5 * tone.bodyOverPausesDb); // the highs do not follow the sound
    const bool ends = own.cutoffHz > 0.0 && own.cutoffHz < kHeardHz;
    if (dark > 0.0 && ! rest.hiss && ! ends)
    {
        rest.midAir = rounded (0.4 * dark);
        rest.highAir = rounded (0.5 * dark);
    }
    rest.cutoffHz = own.cutoffHz;
    if (ends)
        rest.restore = 0.8;
}

double SettingsSearch::score (const Proposal& p, int kind) const
{
    if (! p.valid)
        return -1.0e9;
    const Strength& s = kStrengths[kind];
    const double gain = evidence.findings.empty() ? p.caught : 0.75 * p.removed + 0.25 * p.caught;
    // Beyond a limit nothing makes up for it; within it the gentler of two equals wins.
    const double beyond = std::max (0.0, p.collateral / s.collateralDb - 1.0) + std::max (0.0, p.worst / s.worstDb - 1.0) + std::max (0.0, p.flutter / kFlutter - 1.0);
    return gain - 0.05 * p.collateral / s.collateralDb - 2.0 * beyond;
}

std::vector<SettingsSearch::Trial> SettingsSearch::evaluateAll (const std::vector<Proposal>& list, bool both, int threads, const std::atomic<bool>& cancel)
{
    std::vector<Trial> out (list.size());
    std::atomic<int> next { 0 };
    auto worker = [&] {
        for (int i; (i = next++) < (int) list.size();)
        {
            if (cancel.load())
                return;
            out[(std::size_t) i] = evaluate (list[(std::size_t) i], both);
            ++done;
        }
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < std::max (1, threads); ++t)
        pool.emplace_back (worker);
    worker();
    for (auto& t : pool)
        t.join();
    return out;
}

void SettingsSearch::predict()
{
    Proposal mine;
    mine.values = { base.depth, base.sensitivity, base.selectivity, base.detail, base.releaseMs, base.characterPreservation };
    mine.bands = base.bands;
    const Trial own = evaluate (mine, true);
    now = own.p;
    predictOthers (own);
}

bool SettingsSearch::run (int threads, const std::atomic<bool>& cancel)
{
    done = 0;
    // The strengths may trust different bumps: the settings are tried once for every different set of corrections.
    std::array<std::vector<BandSettings>, 3> corrections;
    std::array<int, 3> group {};
    int groups = 0;
    for (int kind = 0; kind < 3; ++kind)
    {
        corrections[(std::size_t) kind] = correctionsFor (kind);
        group[(std::size_t) kind] = groups;
        for (int other = 0; other < kind; ++other)
            if (corrections[(std::size_t) other].size() == corrections[(std::size_t) kind].size())
            {
                group[(std::size_t) kind] = group[(std::size_t) other];
                break;
            }
        if (group[(std::size_t) kind] == groups)
            ++groups;
    }
    const int perGroup = std::max (kRandom / groups, 20);
    total = 1 + groups * perGroup + 3 * kLocal;

    predict();
    ++done;
    if (cancel.load())
        return false;
    constexpr int primes[kValues] = { 2, 3, 5, 7, 11, 13 };
    std::array<std::vector<Trial>, 3> tried;
    for (int g = 0; g < groups; ++g)
    {
        const int kind = (int) (std::find (group.begin(), group.end(), g) - group.begin());
        std::vector<Proposal> list;
        for (int i = 1; i <= perGroup; ++i)
        {
            double u[kValues];
            for (int d = 0; d < kValues; ++d)
                u[d] = halton (i, primes[d]);
            list.push_back (compose (fromUnit (u), corrections[(std::size_t) kind], {}));
        }
        tried[(std::size_t) g] = evaluateAll (list, false, threads, cancel);
        if (cancel.load())
            return false;
    }
    for (int kind = 0; kind < 3; ++kind)
    {
        const auto& own = corrections[(std::size_t) kind];
        const int spare = std::min (kMostShields, freeCount - (int) own.size());
        // The three best of the wide search, with the shields each would need, run again exactly: the probes raise the total
        // that the spectral budget sees, so the wide search shows the cuts a little too small.
        std::vector<std::pair<double, const Trial*>> ranked;
        for (const auto& t : tried[(std::size_t) group[(std::size_t) kind]])
        {
            if (! t.p.valid)
                continue;
            Trial trial = t;
            judge (trial, shieldsFor (t, kind, spare));
            ranked.push_back ({ score (trial.p, kind), &t });
        }
        if (ranked.empty())
            continue;
        std::stable_sort (ranked.begin(), ranked.end(), [] (const auto& x, const auto& y) { return x.first > y.first; });
        std::vector<Proposal> list;
        for (std::size_t i = 0; i < std::min<std::size_t> (kExact, ranked.size()); ++i)
            list.push_back (compose (ranked[i].second->p.values, own, {}));
        const auto exact = evaluateAll (list, true, threads, cancel);
        if (cancel.load())
            return false;
        double best = -1.0e18;
        Values centre;
        std::vector<BandSettings> shields;
        for (const auto& t : exact)
        {
            Trial trial = t;
            auto guard = shieldsFor (t, kind, spare);
            judge (trial, guard);
            if (const double value = score (trial.p, kind); value > best)
            {
                best = value;
                centre = t.p.values;
                shields = std::move (guard);
            }
        }
        // Around the best, with the bands of this strength in the engine: itself, itself with less depth, and a few more within
        // about a tenth of each range.
        list = { compose (centre, own, shields) };
        double middle[kValues];
        toUnit (centre, middle);
        for (int i = 1; i < kLocal - kExact; ++i)
        {
            double u[kValues];
            for (int d = 0; d < kValues; ++d)
                u[d] = middle[d] + 0.2 * (halton (100 + 10 * kind + i, primes[d]) - 0.5);
            if (i == 1)
            {
                std::copy (middle, middle + kValues, u);
                u[0] *= 0.7;
            }
            list.push_back (compose (fromUnit (u), own, shields));
        }
        const auto close = evaluateAll (list, true, threads, cancel);
        if (cancel.load())
            return false;
        for (const auto& t : close)
            if (score (t.p, kind) > score (picks[(std::size_t) kind], kind))
                picks[(std::size_t) kind] = t.p;
    }
    // A strength that gains nothing over the gentler one is not offered.
    auto gain = [&] (const Proposal& p) { return evidence.findings.empty() ? p.caught : 0.75 * p.removed + 0.25 * p.caught; };
    if (picks[Firm].valid && picks[Natural].valid && gain (picks[Firm]) < gain (picks[Natural]) + 0.02)
        picks[Firm] = {};
    done = total.load();
    return true;
}
} // namespace spectrair

#include "Engine/ZLS/SettingsSearch.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Filtering/Biquad.h"
#include "DSP/Psychoacoustics/ErbScale.h"
#include "Engine/SpectrairEngine.h"

#include <algorithm>
#include <cmath>
#include <thread>

namespace spectrair
{
namespace
{
constexpr int kValues = 6;
struct Range { double lo, hi; bool log; };
// Musical ranges: an optimiser left free goes to the extremes of a metric (docs/research, Learn).
constexpr Range kRanges[kValues] = { { 0.15, 1.0, false }, { 0.2, 0.9, false }, { 0.15, 0.85, false },
                                      { 0.25, 0.85, false }, { 60.0, 400.0, true }, { 0.2, 0.8, false } };
constexpr double kProbeDb = 8.0, kProbeQ = 10.0;
constexpr double kLimits[3] = { 0.1, 0.25, 0.6 }; // collateral cut allowed for light, natural, firm (dB)
constexpr double kFlutter = 0.3;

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
} // namespace

EngineSettings SettingsSearch::apply (const EngineSettings& base, const Values& v) noexcept
{
    EngineSettings s = base;
    s.depth = v.depth;
    s.sensitivity = v.sensitivity;
    s.selectivity = v.selectivity;
    s.detail = v.detail;
    s.releaseMs = v.releaseMs;
    s.characterPreservation = v.character;
    return s;
}

void SettingsSearch::prepare (const float* const* audio, int numChannels, int numSamples, double sampleRate, const EngineSettings& settings)
{
    fs = sampleRate;
    channels = std::clamp (numChannels, 1, 2);
    base = settings;
    base.midAir = base.highAir = base.harmonicDensity = base.restore = 0.0; // only the cuts are measured
    base.gainMatch = false;
    base.monitor = MonitorMode::Output;
    base.listenBand = 0;
    clean.assign ((std::size_t) channels, {});
    for (int c = 0; c < channels; ++c)
        clean[(std::size_t) c].assign (audio[c], audio[c] + numSamples);
    picks = {};
    now = {};
    done = 0;

    // What resonates in the capture: its song profile (fixed bumps; for voices, the peaks of the average partials).
    SpectrairEngine e;
    e.prepare (fs, 512, channels, base.quality);
    e.setSettings (base);
    e.startSong();
    {
        auto copy = clean;
        std::vector<float*> p ((std::size_t) channels);
        for (int start = 0; start < numSamples; start += 512)
        {
            for (int c = 0; c < channels; ++c)
                p[(std::size_t) c] = copy[(std::size_t) c].data() + start;
            e.process (p.data(), channels, std::min (512, numSamples - start));
        }
    }
    SongProfile profile;
    e.captureSong (profile);
    const int bins = e.numBins();
    const double df = fs / e.fftSize();
    const auto& part = profile.parts[SongProfile::Linked];
    resonance.assign ((std::size_t) bins, 0.0f);
    for (int k = 1; k < bins; ++k)
    {
        const double z = erb::numberFromHz (k * df);
        const double fixed = std::max (SongProfile::at (part.narrow, z), SongProfile::at (part.wide, z));
        const double voice = SongProfile::at (part.voice, z);
        resonance[(std::size_t) k] = (float) ((1.0 - profile.voice) * fixed + profile.voice * voice * smoothstep (voice, 3.0, 5.0));
    }

    // Four probes, one in each quarter (in octaves) of 400 Hz - 8 kHz, where the least resonates within a sixth of an octave.
    probeHz.clear();
    for (int q = 0; q < 4; ++q)
    {
        const double lo = 400.0 * std::pow (20.0, q / 4.0), hi = 400.0 * std::pow (20.0, (q + 1) / 4.0);
        double best = lo, bestScore = 1.0e9;
        for (double hz = lo * std::exp2 (1.0 / 12.0); hz < hi / std::exp2 (1.0 / 12.0); hz *= std::exp2 (1.0 / 24.0))
        {
            double score = 0.0;
            for (int k = (int) (hz / std::exp2 (1.0 / 6.0) / df); k <= (int) (hz * std::exp2 (1.0 / 6.0) / df) && k < bins; ++k)
                score = std::max (score, (double) resonance[(std::size_t) std::max (1, k)]);
            if (score < bestScore - 0.1)
            {
                bestScore = score;
                best = hz;
            }
        }
        probeHz.push_back (best);
    }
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

SettingsSearch::Proposal SettingsSearch::evaluate (const Values& v) const
{
    Proposal p;
    p.values = v;
    const EngineSettings s = apply (base, v);
    const int samples = clean.empty() ? 0 : (int) clean[0].size();
    if (samples == 0)
        return p;
    // Measured from a quarter of the capture on (at most 2 s): the long-term evidence needs that much.
    const int from = std::min ((int) (2.0 * fs), samples / 4);
    std::vector<double> probeClean (probeHz.size(), 0.0), probeProbed (probeHz.size(), 0.0);
    double eCut = 0.0, eAll = 0.0, judged = 0.0, judgedWeight = 0.0, flutter = 0.0, flutterCount = 0.0;
    int framesClean = 0, framesProbed = 0;
    for (int pass = 0; pass < 2; ++pass)
    {
        SpectrairEngine e;
        const int hop = [&] { int order = 11, overlap = 4; SpectrairEngine::qualityGeometry (s.quality, fs, order, overlap); return (1 << order) / overlap; }();
        e.prepare (fs, hop, channels, s.quality);
        e.setSettings (s);
        auto audio = pass == 0 ? clean : probed;
        const int bins = e.numBins();
        const double df = fs / e.fftSize();
        const int k0 = std::max (1, (int) (std::max (100.0, s.lowHz) / df)), k1 = std::min (bins - 1, (int) (std::min (16000.0, s.highHz) / df));
        std::vector<int> probeBin;
        for (double hz : probeHz)
            probeBin.push_back ((int) std::lround (hz / df));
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
            const float* level = e.displayInputDb();
            const float* presence = e.linkedAnalysis().presence();
            if (pass == 0)
            {
                for (int k = k0; k <= k1; ++k)
                {
                    const double c = cut[k], j = resonance[(std::size_t) k], w = presence[k];
                    if (j < 1.5)
                    {
                        const double energy = w * std::exp (0.23025851 * level[k]); // 10^(L/10)
                        eCut += energy * c;
                        eAll += energy;
                    }
                    else if (j >= 3.0)
                    {
                        judged += w * std::min (c, j) / j;
                        judgedWeight += w;
                    }
                    if (c > 0.5 || previous[(std::size_t) k] > 0.5)
                    {
                        flutter += std::abs (c - previous[(std::size_t) k]);
                        flutterCount += 1.0;
                    }
                }
                ++framesClean;
            }
            else
                ++framesProbed;
            auto& sums = pass == 0 ? probeClean : probeProbed;
            for (std::size_t i = 0; i < probeBin.size(); ++i)
            {
                const int k = std::clamp (probeBin[i], 2, bins - 3);
                sums[i] += std::max ({ cut[k - 1], cut[k], cut[k + 1] });
            }
            std::copy (cut, cut + bins, previous.begin());
        }
    }
    if (framesClean == 0 || framesProbed == 0)
        return p;
    double caught = 0.0;
    for (std::size_t i = 0; i < probeHz.size(); ++i)
        caught += std::clamp ((probeProbed[i] / framesProbed - probeClean[i] / framesClean) / kProbeDb, 0.0, 1.0);
    caught /= (double) probeHz.size();
    p.removed = judgedWeight > 0.0 ? 0.5 * (caught + judged / judgedWeight) : caught;
    p.collateral = eAll > 0.0 ? eCut / eAll : 0.0;
    p.flutter = flutterCount > 0.0 ? flutter / flutterCount : 0.0;
    p.valid = true;
    return p;
}

void SettingsSearch::pick (const std::vector<Proposal>& all)
{
    picks = {};
    auto best = [&] (auto&& allowed, auto&& better) {
        const Proposal* found = nullptr;
        for (const auto& p : all)
            if (p.valid && p.flutter <= kFlutter && allowed (p) && (found == nullptr || better (p, *found)))
                found = &p;
        return found;
    };
    auto moreRemoved = [] (const Proposal& a, const Proposal& b) { return a.removed > b.removed || (a.removed == b.removed && a.collateral < b.collateral); };
    // Natural: the most removed within a collateral cut of 0.25 dB.
    const Proposal* natural = best ([] (const Proposal& p) { return p.collateral <= kLimits[Natural]; }, moreRemoved);
    if (natural == nullptr) // nothing is that gentle on this audio: the gentlest there is
        natural = best ([] (const Proposal&) { return true; }, [] (const Proposal& a, const Proposal& b) { return a.collateral < b.collateral; });
    if (natural == nullptr)
        return;
    picks[Natural] = *natural;
    // Light: the gentlest that still removes at least 60 % of that, and not the same one.
    const double enough = 0.6 * natural->removed;
    if (const auto* light = best ([&] (const Proposal& p) { return &p != natural && p.removed >= enough && p.collateral <= std::max (kLimits[Light], natural->collateral); },
                                  [] (const Proposal& a, const Proposal& b) { return a.collateral < b.collateral || (a.collateral == b.collateral && a.values.depth < b.values.depth); }))
        picks[Light] = *light;
    // Firm: the most removed within 0.6 dB, only when it removes clearly more than Natural.
    if (const auto* firm = best ([&] (const Proposal& p) { return p.collateral <= kLimits[Firm] && p.removed >= natural->removed + 0.02; }, moreRemoved))
        picks[Firm] = *firm;
}

bool SettingsSearch::run (int threads, const std::atomic<bool>& cancel)
{
    done = 0;
    std::vector<Values> candidates;
    {
        Values mine { base.depth, base.sensitivity, base.selectivity, base.detail, base.releaseMs, base.characterPreservation };
        candidates.push_back (mine);
    }
    constexpr int primes[kValues] = { 2, 3, 5, 7, 11, 13 };
    for (int i = 1; i <= kRandom; ++i)
    {
        double u[kValues];
        for (int d = 0; d < kValues; ++d)
            u[d] = halton (i, primes[d]);
        candidates.push_back (fromUnit (u));
    }
    std::vector<Proposal> results;
    auto evaluateAll = [&] (const std::vector<Values>& list) {
        std::vector<Proposal> out (list.size());
        std::atomic<int> next { 0 };
        auto worker = [&] {
            for (int i; (i = next++) < (int) list.size();)
            {
                if (cancel.load())
                    return;
                out[(std::size_t) i] = evaluate (list[(std::size_t) i]);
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
    };
    results = evaluateAll (candidates);
    if (cancel.load())
        return false;
    now = results[0];
    pick (results);
    // Around each pick, eight more within about a tenth of each range.
    std::vector<Values> local;
    for (int kind = 0; kind < 3; ++kind)
    {
        if (! picks[(std::size_t) kind].valid)
            continue;
        double centre[kValues];
        toUnit (picks[(std::size_t) kind].values, centre);
        for (int i = 1; i <= kLocal; ++i)
        {
            double u[kValues];
            for (int d = 0; d < kValues; ++d)
                u[d] = centre[d] + 0.2 * (halton (100 + 10 * kind + i, primes[d]) - 0.5);
            local.push_back (fromUnit (u));
        }
    }
    const auto more = evaluateAll (local);
    if (cancel.load())
        return false;
    results.insert (results.end(), more.begin(), more.end());
    pick (results);
    done = kRandom + 3 * kLocal + 1;
    return true;
}
} // namespace spectrair

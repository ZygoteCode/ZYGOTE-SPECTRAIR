#include "Engine/ZLS/SoundEvidence.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Psychoacoustics/ErbScale.h"
#include "Engine/ZLS/SoundEvidenceWeights.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>

namespace spectrair
{
namespace
{
constexpr int kPoints = SoundEvidence::kPoints, kPlaces = SoundEvidence::kPlaces;
constexpr double kLowestUsedHz = 120.0, kHighestUsedHz = 14000.0; // points that take part in the mean level and in the prediction
constexpr double kSameSoundDb = 8.0;     // RMS distance of two shapes up to which they are one sound
constexpr double kNoiseFlatness = 0.5;   // of 200 Hz pieces of the voice band: 0.56 noise, near 0 partials
constexpr double kLargestVoteDb = 15.0;
constexpr double kPrior = 0.06, kUsualDb = 7.0, kUsualSpreadDb = 3.5; // a bump, before anything is heard
constexpr double kOwnDb = 6.0, kOwnSpreadDb = 2.5;                    // a steady one that is the source's own (kNatural of the recordings)
constexpr double kDisagree = 2.7;        // (a - b)^2 / (va + vb): one in ten if they agreed
constexpr double kUsualSounds = 4.0;     // sounds that the usual spread between sounds counts for

const std::array<double, (std::size_t) kPoints>& pointHz() noexcept
{
    static const auto table = [] {
        std::array<double, (std::size_t) kPoints> t {};
        for (int i = 0; i < kPoints; ++i)
            t[(std::size_t) i] = erb::hzFromNumber (SoundEvidence::kFirstErb + SoundEvidence::kStepErb * i);
        return t;
    }();
    return table;
}
bool used (int i) noexcept { const double hz = pointHz()[(std::size_t) i]; return hz > kLowestUsedHz && hz < kHighestUsedHz; }
/** Shape of a bump of Q 8 in dB: half its height half an ERB away. */
double bumpShape (double erbAway) noexcept { return 1.0 / (1.0 + 4.0 * erbAway * erbAway); }
/** What a bump of 1 dB at each place adds to the EXPECTED level of each point: its skirts reach beyond the blind spot. */
const std::vector<std::array<float, (std::size_t) kPoints>>& leakage()
{
    static const auto table = [] {
        std::vector<std::array<float, (std::size_t) kPoints>> t ((std::size_t) kPlaces);
        for (int j = 0; j < kPlaces; ++j)
        {
            std::array<double, (std::size_t) kPoints> shape {};
            double mean = 0.0;
            int count = 0;
            for (int i = 0; i < kPoints; ++i)
            {
                shape[(std::size_t) i] = bumpShape (i * SoundEvidence::kStepErb - j * SoundEvidence::kPlaceErb);
                if (used (i)) { mean += shape[(std::size_t) i]; ++count; }
            }
            mean /= std::max (1, count);
            for (int g = 0; g < kPoints; ++g)
            {
                double y = mean; // the mean level is taken off the partials too
                for (int i = 0; i < kPoints; ++i)
                    y += soundevidence::kExpected[g][i] * (shape[(std::size_t) i] - mean);
                t[(std::size_t) j][(std::size_t) g] = (float) y;
            }
        }
        return t;
    }();
    return table;
}
const std::array<double, (std::size_t) kPlaces>& placeHz() noexcept
{
    static const auto table = [] {
        std::array<double, (std::size_t) kPlaces> t {};
        for (int i = 0; i < kPlaces; ++i)
            t[(std::size_t) i] = erb::hzFromNumber (SoundEvidence::kFirstErb + SoundEvidence::kPlaceErb * i);
        return t;
    }();
    return table;
}
// Places are judged only where the prediction sees both sides: near the ends of the scale the background of a recording, or
// where its highs stop, passed for a bump (at 12.7 kHz in six of fourteen readers and in a synthetic voice).
constexpr double kLowestPlaceHz = 150.0, kHighestPlaceHz = 11000.0;
bool usedPlace (int i) noexcept { const double hz = placeHz()[(std::size_t) i]; return hz > kLowestPlaceHz && hz < kHighestPlaceHz; }
double normal (double x, double mean, double variance) noexcept { return std::exp (-0.5 * (x - mean) * (x - mean) / variance) / std::sqrt (kTwoPi * variance); }
double at (const SoundEvidence::Places& c, double hz) noexcept
{
    const double pos = std::clamp ((erb::numberFromHz (hz) - SoundEvidence::kFirstErb) / SoundEvidence::kPlaceErb, 0.0, kPlaces - 1.001);
    const int i = (int) pos;
    return c[(std::size_t) i] + (pos - i) * (c[(std::size_t) i + 1] - c[(std::size_t) i]);
}
} // namespace

double SoundEvidence::hzOf (int place) noexcept { return placeHz()[(std::size_t) std::clamp (place, 0, kPlaces - 1)]; }
double SoundEvidence::Result::probabilityAt (double hz) const noexcept { return at (probability, hz); }
double SoundEvidence::Result::heightAt (double hz) const noexcept { return at (height, hz); }

void SoundEvidence::prepare (double sampleRate)
{
    fs = sampleRate;
    const int order = 11 + std::clamp ((int) std::lround (std::log2 (std::max (fs, 8000.0) / 48000.0)), 0, 2);
    fft.prepare (order);
    size = 1 << order;
    hop = size / 4;
    hzPerBin = fs / size;
    window.resize ((std::size_t) size);
    for (int i = 0; i < size; ++i)
        window[(std::size_t) i] = (float) (0.5 - 0.5 * std::cos (kTwoPi * i / size));
    scaled.assign ((std::size_t) size, 0.0f);
    spectrum.assign ((std::size_t) size / 2 + 1, {});
    power.assign ((std::size_t) size / 2 + 1, 0.0);
    level.assign (power.size(), -200.0);
    erbOfBin.resize (power.size());
    for (std::size_t k = 0; k < erbOfBin.size(); ++k)
        erbOfBin[k] = erb::numberFromHz ((double) k * hzPerBin);
    reset();
}

void SoundEvidence::reset() noexcept
{
    for (auto& r : ring)
        r.assign ((std::size_t) size, 0.0f);
    filled = 0;
    heard.clear();
}

void SoundEvidence::add (const float* const* audio, int numChannels, int n)
{
    const int channels = std::clamp (numChannels, 1, 2);
    for (int done = 0; done < n;)
    {
        const int take = std::min (n - done, size - filled);
        for (int c = 0; c < 2; ++c)
            std::copy_n (audio[std::min (c, channels - 1)] + done, take, ring[(std::size_t) c].begin() + filled);
        filled += take;
        done += take;
        if (filled < size)
            return;
        analyse();
        for (auto& r : ring)
            std::copy (r.begin() + hop, r.end(), r.begin());
        filled = size - hop;
    }
}

void SoundEvidence::analyse()
{
    // The stronger of the two channels at every frequency, as in the engine's linked analysis.
    std::fill (power.begin(), power.end(), 1.0e-14);
    for (const auto& r : ring)
    {
        for (int i = 0; i < size; ++i)
            scaled[(std::size_t) i] = r[(std::size_t) i] * window[(std::size_t) i];
        fft.forward (scaled.data(), spectrum.data());
        for (std::size_t k = 0; k < power.size(); ++k)
            power[k] = std::max (power[k], (double) std::norm (spectrum[k]) + 1.0e-14);
    }
    const double total = std::accumulate (power.begin() + 2, power.end(), 0.0);
    const double fullScale = 0.25 * size * size * 0.25; // |X|^2 of a full-scale sine, Hann
    Frame frame;
    frame.levelDb = (float) powerToDb (total / fullScale);
    if (frame.levelDb < -80.0f)
        return; // a pause
    constexpr double regions[Frame::kRegions][2] = { { 100.0, 4000.0 }, { 4000.0, 11000.0 }, { 150.0, 2000.0 }, { 2000.0, 16000.0 }, { 8000.0, 16000.0 } };
    for (std::size_t r = 0; r < (std::size_t) Frame::kRegions; ++r)
    {
        const auto k0 = (std::ptrdiff_t) std::ceil (regions[r][0] / hzPerBin), k1 = std::min ((std::ptrdiff_t) power.size(), (std::ptrdiff_t) std::ceil (regions[r][1] / hzPerBin));
        frame.regionDb[r] = (float) powerToDb (std::accumulate (power.begin() + k0, power.begin() + std::max (k0, k1), 0.0) / fullScale);
    }
    for (std::size_t k = 0; k < power.size(); ++k)
        level[k] = 10.0 * std::log10 (power[k]);

    // Peaks up to 16 kHz that stand out, and lie within 30 dB of the strongest one within 3 ERB.
    peakErb.clear();
    peakLevel.clear();
    const int last = std::min ((int) power.size() - 3, (int) (16000.0 / hzPerBin));
    for (int k = 4; k < last; ++k)
    {
        const double l = level[(std::size_t) k];
        if (l > level[(std::size_t) k - 1] && l >= level[(std::size_t) k + 1] && l > std::min (level[(std::size_t) k - 2], level[(std::size_t) k + 2]) + 1.5)
        {
            peakErb.push_back (erbOfBin[(std::size_t) k]);
            peakLevel.push_back (l);
        }
    }
    if (peakErb.size() < 8)
        return;
    std::size_t kept = 0, from = 0, to = 0;
    std::vector<double>& z = peakErb;
    const std::vector<double> allErb = peakErb, allLevel = peakLevel;
    for (std::size_t i = 0; i < allErb.size(); ++i)
    {
        while (allErb[from] < allErb[i] - 3.0) ++from;
        while (to < allErb.size() && allErb[to] <= allErb[i] + 3.0) ++to;
        const double strongest = *std::max_element (allLevel.begin() + (std::ptrdiff_t) from, allLevel.begin() + (std::ptrdiff_t) to);
        if (allLevel[i] > strongest - 30.0)
        {
            z[kept] = allErb[i];
            peakLevel[kept++] = allLevel[i];
        }
    }
    z.resize (kept);
    peakLevel.resize (kept);
    if (kept < 2)
        return;

    // The envelope through them on the grid.
    double mean = 0.0;
    int count = 0;
    std::size_t p = 0;
    for (int g = 0; g < kPoints; ++g)
    {
        const double x = kFirstErb + kStepErb * g;
        while (p + 1 < kept && z[p + 1] < x) ++p;
        double v = peakLevel[p];
        if (x > z[0] && p + 1 < kept)
            v += (x - z[p]) / std::max (1.0e-9, z[p + 1] - z[p]) * (peakLevel[p + 1] - peakLevel[p]);
        frame.envelope[(std::size_t) g] = (float) v;
        if (used (g)) { mean += v; ++count; }
    }
    mean /= std::max (1, count);
    for (auto& v : frame.envelope)
        v -= (float) mean;
    std::array<double, (std::size_t) kPoints> expected {};
    for (int g = 0; g < kPoints; ++g)
    {
        const float* w = soundevidence::kExpected[g];
        double y = w[kPoints];
        for (int i = 0; i < kPoints; ++i)
            y += w[i] * frame.envelope[(std::size_t) i];
        expected[(std::size_t) g] = y;
    }
    // Every partial votes for the bumps it may belong to: least squares of its excess on what a bump of Q 8 leaves there (its
    // shape, less what its skirts add to the expected level). A place without a partial closer than 0.4 ERB is not judged in
    // this frame.
    const auto& leak = leakage();
    std::array<bool, (std::size_t) kPlaces> close {};
    for (std::size_t i = 0; i < kept; ++i)
    {
        const double pos = std::clamp ((z[i] - kFirstErb) / kStepErb, 0.0, kPoints - 1.001);
        const int g = (int) pos;
        const double e = expected[(std::size_t) g] + (pos - g) * (expected[(std::size_t) g + 1] - expected[(std::size_t) g]);
        const double excess = std::clamp (peakLevel[i] - mean - e, -kLargestVoteDb, kLargestVoteDb);
        const double place = (z[i] - kFirstErb) / kPlaceErb;
        for (int j = std::max (0, (int) std::ceil (place - 4.0)); j <= std::min (kPlaces - 1, (int) std::floor (place + 4.0)); ++j)
        {
            const double d = (j - place) * kPlaceErb;
            const auto& l = leak[(std::size_t) j];
            const double shape = std::max (0.0, bumpShape (d) - (l[(std::size_t) g] + (pos - g) * (l[(std::size_t) g + 1] - l[(std::size_t) g])));
            frame.excess[(std::size_t) j] += (float) (shape * excess);
            frame.weight[(std::size_t) j] += (float) (shape * shape);
            close[(std::size_t) j] = close[(std::size_t) j] || std::abs (d) <= 0.4;
        }
    }
    for (std::size_t j = 0; j < (std::size_t) kPlaces; ++j)
        if (! close[j])
            frame.excess[j] = frame.weight[j] = 0.0f;

    // Partials or noise: flatness of pieces of about 200 Hz between 100 Hz and 4 kHz, the strong ones first.
    const int piece = std::max (3, (int) std::lround (211.0 / hzPerBin));
    double sum = 0.0, weight = 0.0;
    for (int k = (int) (100.0 / hzPerBin); k + piece <= (int) (4000.0 / hzPerBin); k += piece)
    {
        double logs = 0.0, plain = 0.0;
        for (int i = k; i < k + piece; ++i)
        {
            logs += std::log (power[(std::size_t) i]);
            plain += power[(std::size_t) i];
        }
        plain /= piece;
        const double w = std::sqrt (plain);
        sum += w * std::exp (logs / piece) / plain;
        weight += w;
    }
    frame.flatness = (float) (sum / std::max (1.0e-30, weight));
    heard.push_back (frame);
}

SoundEvidence::Tone SoundEvidence::tone() const
{
    Tone t;
    if (heard.size() < 20)
        return t;
    std::vector<float> sibilants, bodies, airs, all;
    double brightness = 0.0, air = 0.0, whole = 0.0;
    for (const auto& f : heard)
    {
        const double body = f.regionDb[Frame::Body], high = f.regionDb[Frame::Sibilant];
        if (dbToPower (high) > 0.55 * dbToPower (f.levelDb))
            sibilants.push_back ((float) high);
        else if (f.flatness < (float) kNoiseFlatness)
            bodies.push_back ((float) body);
        brightness += f.regionDb[Frame::Bright] - f.regionDb[Frame::Warm];
        air += dbToPower (f.regionDb[Frame::Air]);
        airs.push_back (f.regionDb[Frame::Air]);
        whole += dbToPower (body);
        all.push_back ((float) body);
    }
    auto loudHalf = [] (std::vector<float>& v) {
        std::sort (v.begin(), v.end(), std::greater<>());
        const std::size_t n = std::max<std::size_t> (1, v.size() / 2);
        double sum = 0.0;
        for (std::size_t i = 0; i < n; ++i)
            sum += dbToPower (v[i]);
        return powerToDb (sum / (double) n);
    };
    t.sibilants = (int) sibilants.size();
    if (sibilants.size() >= 6 && bodies.size() >= 20)
        t.sibilantDb = loudHalf (sibilants) - loudHalf (bodies);
    t.brightnessDb = brightness / (double) heard.size();
    std::sort (airs.begin(), airs.end());
    std::sort (all.begin(), all.end());
    t.airOverPausesDb = powerToDb (air / (double) heard.size()) - airs[airs.size() / 10];
    t.bodyOverPausesDb = powerToDb (whole / (double) heard.size()) - all[all.size() / 10];
    return t;
}

SoundEvidence::Result SoundEvidence::result() const
{
    using namespace soundevidence;
    Result r;
    if (heard.empty())
        return r;
    // Frames within 35 dB of the loud ones.
    std::vector<float> levels (heard.size());
    std::transform (heard.begin(), heard.end(), levels.begin(), [] (const Frame& f) { return f.levelDb; });
    const auto loud = levels.begin() + (std::ptrdiff_t) (0.95 * (double) (levels.size() - 1));
    std::nth_element (levels.begin(), loud, levels.end());
    const float gate = *loud - 35.0f;

    // Sounds: the shape smoothed over 1.5 ERB, 200 Hz to 9 kHz, against the mean shape of every sound so far.
    struct Sound
    {
        std::array<float, kPoints> shape {};
        std::array<std::array<double, kPlaces>, 2> votes {}, weights {}; // voiced, noise-like
        int count = 0;
    };
    std::vector<Sound> sounds;
    int g0 = 0, g1 = kPoints;
    while (pointHz()[(std::size_t) g0] <= 200.0) ++g0;
    while (pointHz()[(std::size_t) g1 - 1] >= 9000.0) --g1;
    float kernel[9];
    double total = 0.0;
    for (int i = -4; i <= 4; ++i)
        total += kernel[i + 4] = (float) std::exp (-0.5 * (i * kStepErb / 0.75) * (i * kStepErb / 0.75));
    for (auto& k : kernel)
        k /= (float) total;
    for (const auto& f : heard)
    {
        if (f.levelDb < gate)
            continue;
        ++r.frames;
        std::array<float, kPoints> shape {};
        float mean = 0.0f;
        for (int g = g0; g < g1; ++g)
        {
            for (int i = -4; i <= 4; ++i)
                shape[(std::size_t) g] += kernel[i + 4] * f.envelope[(std::size_t) std::clamp (g + i, 0, kPoints - 1)];
            mean += shape[(std::size_t) g];
        }
        mean /= (float) (g1 - g0);
        for (int g = g0; g < g1; ++g)
            shape[(std::size_t) g] -= mean;
        Sound* nearest = nullptr;
        double best = kSameSoundDb * kSameSoundDb * (g1 - g0);
        for (auto& s : sounds)
        {
            double d = 0.0;
            for (int g = g0; g < g1 && d < best; ++g)
                d += (double) (s.shape[(std::size_t) g] - shape[(std::size_t) g]) * (s.shape[(std::size_t) g] - shape[(std::size_t) g]);
            if (d < best)
            {
                best = d;
                nearest = &s;
            }
        }
        if (nearest == nullptr)
        {
            sounds.emplace_back();
            nearest = &sounds.back();
            nearest->shape = shape;
        }
        ++nearest->count;
        const float a = 1.0f / (float) std::min (nearest->count, 40);
        const std::size_t kind = f.flatness > (float) kNoiseFlatness ? 1 : 0;
        for (std::size_t i = 0; i < (std::size_t) kPoints; ++i)
            nearest->shape[i] += a * (shape[i] - nearest->shape[i]);
        for (std::size_t i = 0; i < (std::size_t) kPlaces; ++i)
        {
            nearest->votes[kind][i] += f.excess[i];
            nearest->weights[kind][i] += f.weight[i];
        }
    }
    r.seconds = r.frames * hop / fs;
    for (const auto& s : sounds)
    {
        // A sound counts once it has been heard for a few frames where it is strongest.
        const double voiced = *std::max_element (s.weights[0].begin(), s.weights[0].end()), noisy = *std::max_element (s.weights[1].begin(), s.weights[1].end());
        r.voicedSounds += voiced >= 3.0 && voiced >= noisy ? 1 : 0;
        r.noisySounds += noisy >= 3.0 && noisy > voiced ? 1 : 0;
    }

    std::array<double, 2> few {};
    for (int g = 0; g < kPlaces; ++g)
    {
        const std::size_t i = (std::size_t) g;
        double height[2], variance[2], number[2];
        for (std::size_t kind = 0; kind < 2; ++kind)
        {
            double w = 0.0, sum = 0.0, square = 0.0;
            for (const auto& s : sounds)
            {
                const double n = s.weights[kind][i];
                if (n < 3.0)
                    continue;
                const double vote = s.votes[kind][i] / n, a = n / (n + 6.0);
                w += a;
                sum += a * vote;
                square += a * vote * vote;
            }
            number[kind] = w;
            const double mean = w > 0.0 ? sum / w : 0.0, spread = w > 0.0 ? std::max (0.0, square / w - mean * mean) : 0.0;
            // With few sounds their own spread says little: the usual one counts for a few more.
            const double between = (w * spread + kUsualSounds * kSpread[kind][g]) / (w + kUsualSounds);
            height[kind] = mean - kMean[kind][g];
            variance[kind] = kPerson[kind][g] + between / std::max (w, 0.05);
        }
        const bool agree = (height[0] - height[1]) * (height[0] - height[1]) / (variance[0] + variance[1]) <= kDisagree;
        double y, v;
        if (agree)
        {
            v = 1.0 / (1.0 / variance[0] + 1.0 / variance[1]);
            y = v * (height[0] / variance[0] + height[1] / variance[1]);
        }
        else
        {
            const std::size_t lower = height[0] < height[1] ? 0 : 1;
            y = height[lower];
            v = variance[lower];
        }
        const double usual = kUsualSpreadDb * kUsualSpreadDb;
        // Three explanations: nothing there; a bump that was added; a steady bump of the source's own, as many recordings have
        // one between 6.5 and 12 kHz. Higher than usual is not less likely to be a bump.
        const double seen = std::min (y, kUsualDb + 1.0), own = kNatural[0][g];
        const double bump = kPrior * normal (seen, kUsualDb, usual + v), nothing = (1.0 - kPrior - own) * normal (seen, 0.0, v) + 1.0e-12;
        const double natural = own * normal (std::max (y, 0.0), kOwnDb, kOwnSpreadDb * kOwnSpreadDb + v);
        r.probability[i] = usedPlace (g) ? (float) (bump / (bump + nothing + natural)) : 0.0f;
        r.height[i] = (float) ((usual * y + v * kUsualDb) / (usual + v));
        r.doubt[i] = (float) std::sqrt (v);
        few = { number[0], number[1] };
        // Places: the tops of the belief, refined by a parabola through the evidence.
        if (g < 2)
            continue;
        const std::size_t c = i - 1;
        if (r.probability[c] < (float) kShown || r.probability[c] < r.probability[c - 1] || r.probability[c] <= r.probability[i])
            continue;
        Finding f;
        const double a = r.height[c - 1], b = r.height[c], d = r.height[i], bend = a - 2.0 * b + d;
        const double shift = bend < -1.0e-6 ? std::clamp (0.5 * (a - d) / bend, -0.5, 0.5) : 0.0;
        f.hz = erb::hzFromNumber (kFirstErb + kPlaceErb * ((double) c + shift));
        f.heightDb = b;
        f.doubtDb = r.doubt[c];
        f.probability = r.probability[c];
        f.fewVoiced = few[0] < 6.0;
        f.fewNoisy = few[1] < 3.0;
        r.findings.push_back (f);
    }
    // Width: to half the height on both sides, at least a quarter of an octave.
    for (auto& f : r.findings)
    {
        double lo = f.hz, hi = f.hz;
        while (lo > 0.6 * f.hz && r.heightAt (lo) * r.probabilityAt (lo) > 0.5 * f.heightDb * f.probability) lo *= 0.98;
        while (hi < 1.7 * f.hz && r.heightAt (hi) * r.probabilityAt (hi) > 0.5 * f.heightDb * f.probability) hi *= 1.02;
        f.widthOct = std::clamp (std::log2 (hi / lo), 0.25, 1.2);
    }
    std::stable_sort (r.findings.begin(), r.findings.end(), [] (const Finding& a, const Finding& b) {
        return a.probability * a.heightDb > b.probability * b.heightDb;
    });
    return r;
}
} // namespace spectrair

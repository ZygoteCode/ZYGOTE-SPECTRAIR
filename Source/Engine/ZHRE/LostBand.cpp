#include "Engine/ZHRE/LostBand.h"
#include "DSP/Core/MathUtils.h"
#include "Engine/ZHRE/LostBandWeights.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace spectrair
{
namespace
{
constexpr double kTopHz = 20000.0, kLowestHz = 200.0;
constexpr double kLowestDb = -80.0, kHighestDb = 12.0; // of a band above the cutoff, relative to the octave below it
/** 0..1: the energy of this moment sits just below the cutoff (1) or far below it (0). */
double highSounding (const double* feature) noexcept
{
    double low = 1.0e-9;
    for (int i = 4; i < LostBand::kFeatures; ++i)
        low += dbToPower (feature[i]);
    return 1.0 / (1.0 + std::exp (10.0 * std::log10 (low) / 3.0));
}
} // namespace

//==================================================================================================
void LostBand::designBand (BandFilter& filter, double lowHz, double highHz, double sampleRate) noexcept
{
    // Third-order Butterworth prototype, poles exp(+-j 2 pi / 3) and -1, moved to a band (s -> (s^2 + w0^2) / (B s)) and to
    // z with the bilinear transform; the edges are prewarped, so the response is 3 dB down exactly there. With an odd
    // order two neighbouring bands are in quadrature at the edge they share: their sum is flat there.
    const double lo = std::tan (kPi * std::clamp (lowHz / sampleRate, 1.0e-5, 0.49)), hi = std::tan (kPi * std::clamp (highHz / sampleRate, 2.0e-5, 0.4999));
    const double width = hi - lo, centre = lo * hi;
    auto section = [&] (double a, double c) { // B s / (s^2 + a s + c)
        const double d = 1.0 + a + c;
        Biquad::Coefficients r;
        r.b0 = width / d; r.b1 = 0.0; r.b2 = -width / d;
        r.a1 = (2.0 * c - 2.0) / d; r.a2 = (1.0 - a + c) / d;
        return r;
    };
    filter[0].c = section (width, centre);
    const std::complex<double> pole = std::polar (1.0, 2.0 * kPi / 3.0) * width;
    const std::complex<double> root = std::sqrt (pole * pole - 4.0 * centre);
    const std::complex<double> first = 0.5 * (pole + root), second = 0.5 * (pole - root);
    filter[1].c = section (-2.0 * first.real(), std::norm (first));
    filter[2].c = section (-2.0 * second.real(), std::norm (second));
}

double LostBand::powerOfWhite (const BandFilter& filter, double sampleRate, double highPassHz) noexcept
{
    // Share of the power of white noise that passes the band (and the high-pass at the cutoff).
    constexpr int points = 512;
    double sum = 0.0;
    for (int i = 0; i < points; ++i)
    {
        const double f = (i + 0.5) * 0.5 * sampleRate / points, w = kTwoPi * f / sampleRate;
        const std::complex<double> z = std::polar (1.0, -w);
        std::complex<double> h = 1.0;
        for (const auto& s : filter)
            h *= (s.c.b0 + s.c.b1 * z + s.c.b2 * z * z) / (1.0 + s.c.a1 * z + s.c.a2 * z * z);
        sum += std::norm (h) / (1.0 + std::pow (highPassHz / f, 12.0)); // sixth-order high-pass
    }
    return sum / points;
}

void LostBand::prepare (double sampleRate, int maxChannels, int generatorDelay)
{
    fs = sampleRate;
    tickSize = 64 << std::clamp ((int) std::lround (std::log2 (std::max (fs, 8000.0) / 48000.0)), 0, 2); // about 1.3 ms
    delay = std::clamp (generatorDelay, 0, kDelay - 1);
    pairs = std::clamp ((maxChannels + 1) / 2, 1, (kMaxChannels + 1) / 2);
    state.assign ((std::size_t) pairs, Pair {});
    const double tickRate = fs / tickSize;
    aFast = onePoleCoefficient (0.005, fs);
    aPower = onePoleCoefficient (0.020, tickRate);
    aLevel = onePoleCoefficient (0.003, tickRate);
    aSpread = onePoleCoefficient (3.0, tickRate);
    aFlat = onePoleCoefficient (0.080, tickRate);
    cutoff = 0.0;
    bands = 0;
    reset();
}

void LostBand::reset() noexcept
{
    for (auto& p : state)
        p = Pair {};
    for (auto& r : ring) r.fill (0.0);
    now.fill (0.0);
    for (auto* a : { &wanted, &breathGain, &breathStep })
        a->fill (0.0);
    slopeRule.fill (-12.0);
    ceiling.fill (kHighestDb);
    longBand.fill (0.0);
    longSource = 0.0;
    ringAt = tickPosition = delayAt = 0;
    flat = flatTarget = 0.5;
    loudest = spreadWeight = spreadMean = spreadSquare = amountNow = 0.0;
    known = false;
    random = 0x9e3779b9u;
    heard = 0;
    last = {};
}

void LostBand::setCutoff (double hz) noexcept
{
    if (hz == cutoff)
        return;
    cutoff = hz;
    bands = 0;
    reset();
    if (hz <= 0.0)
        return;
    const double top = std::min (kTopHz, 0.45 * fs);
    edges[0] = hz;
    for (int j = 1; j <= kMaxBands; ++j) // a last band narrower than a sixth of an octave joins the one below
    {
        const double e = hz * std::exp2 (j / 3.0);
        const bool end = e > top / std::exp2 (1.0 / 6.0) || j == kMaxBands;
        edges[(std::size_t) j] = end ? top : e;
        bands = j;
        if (end)
            break;
    }
    if (edges[(std::size_t) bands] < 1.03 * hz) // nothing to restore below Nyquist
    {
        bands = 0;
        return;
    }
    designBand (sourceFilter, 0.5 * hz, 0.97 * hz, fs);
    double high = 0.97 * hz;
    for (int i = 0; i < 4; ++i)
    {
        const double low = 0.97 * hz * std::exp2 (-0.5 * (i + 1));
        designBand (featureFilter[(std::size_t) i], low, high, fs);
        high = low;
    }
    const double step = std::pow (kLowestHz / high, 1.0 / 3.0);
    for (int i = 4; i < kFeatures; ++i)
    {
        designBand (featureFilter[(std::size_t) i], high * step, high, fs);
        high *= step;
    }
    // The breath starts at the cutoff: a sixth-order high-pass there, then the bands (the first one opens a little lower, so
    // that the two slopes do not add up to a hole).
    for (int i = 0; i < kSections; ++i)
    {
        Biquad f;
        constexpr double q[kSections] { 0.5176380902, 0.7071067812, 1.9318516526 };
        f.design (Biquad::Type::HighPass, hz, q[i], 0.0, fs);
        breathHighPass[(std::size_t) i].c = f.coefficients();
    }
    for (int j = 0; j < bands; ++j)
    {
        const double lo = edges[(std::size_t) j] * (j == 0 ? 0.9 : 1.0), hi = edges[(std::size_t) j + 1];
        designBand (bandFilter[(std::size_t) j], lo, hi, fs);
        whiteShare[(std::size_t) j] = powerOfWhite (bandFilter[(std::size_t) j], fs, hz);
        distance[(std::size_t) j] = std::log2 (std::sqrt (edges[(std::size_t) j] * hi) / hz);
    }
}

void LostBand::setSpectrum (const double* slopeRuleDb, const double* ceilingDb, double flatness) noexcept
{
    for (int j = 0; j < bands; ++j)
    {
        slopeRule[(std::size_t) j] = std::clamp (slopeRuleDb[j], kLowestDb, kHighestDb);
        ceiling[(std::size_t) j] = std::clamp (ceilingDb[j], kLowestDb, kHighestDb);
    }
    flatTarget = clamp01 (flatness);
}

void LostBand::fittedLevels (double cutoffHz, const double* feature, int numBands, double* levelDb) noexcept
{
    using namespace lostband;
    // The lines of the two nearest cutoffs of the fit, blended over log frequency.
    const double pos = std::clamp (std::log2 (cutoffHz / kCutoffHz[0]) / std::log2 (kCutoffHz[1] / kCutoffHz[0]), 0.0, kCutoffs - 1.0);
    const int a = std::min ((int) pos, kCutoffs - 2);
    const double t = pos - a;
    std::fill (levelDb, levelDb + numBands, 0.0);
    for (int side = 0; side < 2; ++side)
    {
        const int cut = a + side;
        // A line says nothing outside what it was fitted on (a pure tone, a cymbal alone): its inputs stay in that range.
        double x[kFeatures];
        for (int i = 0; i < kFeatures; ++i)
            x[i] = std::clamp (feature[i], (double) kLowestInput[cut][i], (double) kHighestInput[cut][i]);
        const double g = highSounding (x);
        for (int j = 0; j < numBands; ++j)
        {
            const int band = std::min (j, kBandsOf[cut] - 1);
            const float* w = kWeights[cut][band];
            double y = w[0] + g * w[kFeatures + 1];
            for (int i = 0; i < kFeatures; ++i)
                y += (w[1 + i] + g * w[kFeatures + 2 + i]) * x[i];
            levelDb[j] += (side == 0 ? 1.0 - t : t) * std::min (y, (double) kCeiling[cut][band]);
        }
    }
}

//==================================================================================================
void LostBand::listen (const float* const* in, float* const* toGenerator, int numChannels, int n) noexcept
{
    n = std::min (n, kPiece);
    if (bands == 0)
    {
        for (int c = 0; c < numChannels; ++c)
            std::fill (toGenerator[c], toGenerator[c] + n, 0.0f);
        return;
    }
    // One stream of white noise for every channel: what the channels have in common below the cutoff they have above it too.
    float white[kPiece];
    for (int i = 0; i < n; ++i)
    {
        random ^= random << 13; random ^= random >> 17; random ^= random << 5;
        white[i] = (float) ((double) random * (2.0 * 1.7320508075688772 / 4294967295.0) - 1.7320508075688772); // variance 1
    }
    const Lanes a (aFast), b (1.0 - aFast), tiny (1.0e-12), reference (kReference), most (1.0e4);
    for (int first = 0; first < numChannels; first += 2)
    {
        Pair& p = state[(std::size_t) (first / 2)];
        const float* x0 = in[first];
        const float* x1 = first + 1 < numChannels ? in[first + 1] : nullptr;
        float* g0 = toGenerator[first];
        float* g1 = first + 1 < numChannels ? toGenerator[first + 1] : nullptr;
        std::array<Lanes, kFeatures + 1> sum {};
        for (int i = 0; i < n; ++i)
        {
            const Lanes x ((double) x0[i], x1 != nullptr ? (double) x1[i] : 0.0);
            const Lanes s = run (sourceFilter, p.source, x);
            const Lanes power = s * s;
            sum[kFeatures] = sum[kFeatures] + power;
            for (std::size_t f = 0; f < (std::size_t) kFeatures; ++f)
            {
                const Lanes y = run (featureFilter[f], p.feature[f], x);
                sum[f] = sum[f] + y * y;
            }
            p.fast = b * power + a * p.fast;
            const Lanes level = squareRoot (p.fast + tiny);
            const std::size_t at = (std::size_t) ((delayAt + i) & (kDelay - 1)), then = (std::size_t) ((delayAt + i - delay) & (kDelay - 1));
            p.delayedSource[at] = s;
            p.delayedEnvelope[at] = squareRoot (p.fast);
            p.noise[(std::size_t) i] = p.delayedSource[then] * Lanes ((double) white[i]);
            p.envelope[(std::size_t) i] = p.delayedEnvelope[then];
            // The generator hears every channel at the same level: its harmonics grow with the square of the input.
            float right = 0.0f;
            (x * lowest (reference / level, most)).store (g0[i], g1 != nullptr ? g1[i] : right);
        }
        for (std::size_t f = 0; f <= (std::size_t) kFeatures; ++f)
        {
            double left = 0.0, right = 0.0;
            sum[f].get (left, right);
            now[f] += left + right;
        }
    }
    delayAt = (delayAt + n) & (kDelay - 1);
}

void LostBand::sing (const float* const* generated, float* const* out, int numChannels, int n, double amount) noexcept
{
    n = std::min (n, kPiece);
    if (bands == 0)
    {
        for (int c = 0; c < numChannels; ++c)
            std::fill (out[c], out[c] + n, 0.0f);
        return;
    }
    std::array<double, kPiece> scale;
    for (int i = 0; i < n; ++i)
        scale[(std::size_t) i] = amountNow = amount + aFast * (amountNow - amount);
    for (int first = 0; first < numChannels; first += 2)
    {
        Pair& p = state[(std::size_t) (first / 2)];
        const float* h0 = generated[first];
        const float* h1 = first + 1 < numChannels ? generated[first + 1] : nullptr;
        float* y0 = out[first];
        float* y1 = first + 1 < numChannels ? out[first + 1] : nullptr;
        for (int i = 0; i < n; ++i)
        {
            const Lanes breath = run (breathHighPass, p.breathHp, p.noise[(std::size_t) i]);
            const Lanes h ((double) h0[i], h1 != nullptr ? (double) h1[i] : 0.0);
            Lanes fromBreath, fromHarmonics;
            for (std::size_t j = 0; j < (std::size_t) bands; ++j)
            {
                const double ramp = breathGain[j] + breathStep[j] * (tickPosition + i);
                fromBreath = fromBreath + Lanes (ramp) * run (bandFilter[j], p.breath[j], breath);
                const Lanes y = run (bandFilter[j], p.harmonic[j], h);
                p.tickPower[j] = p.tickPower[j] + y * y;
                fromHarmonics = fromHarmonics + (p.gain[j] + p.gainStep[j] * Lanes ((double) (tickPosition + i))) * y;
            }
            float right = 0.0f;
            (Lanes (scale[(std::size_t) i]) * (fromBreath + p.envelope[(std::size_t) i] * fromHarmonics)).store (y0[i], y1 != nullptr ? y1[i] : right);
        }
    }
    tickPosition += n;
    heard += n;
    if (tickPosition >= tickSize)
    {
        tickPosition = 0;
        tick();
    }
}

void LostBand::tick() noexcept
{
    ring[(std::size_t) ringAt] = now;
    now.fill (0.0);
    ringAt = (ringAt + 1) % kWindow;
    judge();

    // Gains towards the end of the next tick.
    std::array<double, kMaxBands> harmonicShare {}, target {};
    const double tonal = 1.0 - smoothstep (flat, 0.30, 0.50); // noise is continued by the breath alone
    for (std::size_t j = 0; j < (std::size_t) bands; ++j)
    {
        target[j] = last.sourceDb > -140.0 ? dbToPower (wanted[j]) : 0.0;
        harmonicShare[j] = tonal * std::exp (-0.6 * distance[j]);
    }
    const Lanes a (aPower), b ((1.0 - aPower) / tickSize), perSample (1.0 / tickSize);
    std::array<double, kMaxBands> given {}; // share of each band that the harmonics really give, over the channels
    double channels = 0.0;
    for (int q = 0; q < pairs; ++q)
    {
        Pair& p = state[(std::size_t) q];
        Lanes needed, there (1.0e-9);
        for (std::size_t j = 0; j < (std::size_t) bands; ++j)
        {
            p.gain[j] = p.gain[j] + p.gainStep[j] * Lanes ((double) tickSize);
            p.power[j] = a * p.power[j] + b * p.tickPower[j];
            p.tickPower[j] = Lanes();
            needed = needed + Lanes (harmonicShare[j] * target[j]);
            there = there + p.power[j];
        }
        // Where the generator makes hardly anything (it covers one octave, thinly at its ends) breath fills in: a band is
        // raised at most 12 dB above the average.
        const Lanes most = Lanes (15.8) * needed / there;
        double weightA = 0.0, weightB = 0.0;
        p.fast.get (weightA, weightB);
        for (std::size_t j = 0; j < (std::size_t) bands; ++j)
        {
            const Lanes square = lowest (Lanes (harmonicShare[j] * target[j]) / (p.power[j] + Lanes (1.0e-9)), most);
            p.gainStep[j] = (squareRoot (square) - p.gain[j]) * perSample;
            double gotA = 0.0, gotB = 0.0;
            (square * p.power[j]).get (gotA, gotB);
            given[j] += weightA * gotA + weightB * gotB;
        }
        channels += weightA + weightB;
    }
    for (std::size_t j = 0; j < (std::size_t) bands; ++j)
    {
        const double harmonics = channels > 1.0e-14 ? std::min (target[j], given[j] / channels) : 0.0;
        breathGain[j] += breathStep[j] * tickSize;
        breathStep[j] = (std::sqrt ((target[j] - harmonics) / whiteShare[j]) - breathGain[j]) / tickSize;
    }
}

void LostBand::judge() noexcept
{
    // Levels below the cutoff over the last 13 ms: at least one period of any voice above 75 Hz.
    std::array<double, kFeatures + 1> p {};
    for (const auto& r : ring)
        for (std::size_t f = 0; f < p.size(); ++f)
            p[f] += r[f];
    const double source = p[kFeatures] / (kWindow * tickSize);
    last.sourceDb = powerToDb (source);
    last.sample = heard;
    if (source < 1.0e-14) // digital silence: everything holds
        return;
    for (std::size_t f = 0; f < (std::size_t) kFeatures; ++f)
        last.feature[f] = std::clamp (powerToDb (p[f] / (kWindow * tickSize)) - last.sourceDb, -60.0, 60.0);

    // How steady the local slope just below the cutoff is, over 3 s of programme (not of its pauses).
    const double decay = std::exp2 (-tickSize / fs / 1.5);
    loudest = std::max (source, loudest * decay);
    const bool programme = source > 1.0e-4 * loudest;
    if (programme)
    {
        const double d = last.feature[0] - last.feature[1];
        spreadWeight = 1.0 + aSpread * spreadWeight;
        spreadMean += (d - spreadMean) / spreadWeight;
        spreadSquare += (d * d - spreadSquare) / spreadWeight;
    }
    last.spread = std::sqrt (std::max (0.0, spreadSquare - spreadMean * spreadMean));
    flat = flatTarget + aFlat * (flat - flatTarget);
    last.flatness = flat;
    // A steady slope can be continued, but not over two octaves: below 7.5 kHz the fitted lines take over.
    const double heardSoFar = 1.0 - std::pow (aSpread, spreadWeight);
    last.steady = smoothstep (cutoff, 4500.0, 7500.0) * smoothstep (heardSoFar, 0.05, 0.3) / (1.0 + std::exp (last.spread - 4.0));

    std::array<double, kMaxBands> lines {};
    fittedLevels (cutoff, last.feature.data(), bands, lines.data());
    if (programme)
        longSource = source + aSpread * longSource;
    for (std::size_t j = 0; j < (std::size_t) bands; ++j)
    {
        last.slope[j] = slopeRule[j];
        const double estimate = std::clamp (lines[j] + last.steady * (slopeRule[j] - lines[j]), kLowestDb, kHighestDb);
        // The ceiling holds the average of the estimates over seconds, not the single moment.
        if (programme)
            longBand[j] = source * dbToPower (estimate) + aSpread * longBand[j];
        last.held[j] = longSource > 0.0 ? std::min (0.0, ceiling[j] - powerToDb (longBand[j] / longSource)) : 0.0;
        last.level[j] = std::max (kLowestDb, estimate + last.held[j]);
        wanted[j] = known ? last.level[j] + aLevel * (wanted[j] - last.level[j]) : last.level[j];
    }
    known = true;
}
} // namespace spectrair

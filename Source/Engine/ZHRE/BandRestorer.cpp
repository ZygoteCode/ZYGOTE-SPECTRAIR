#include "Engine/ZHRE/BandRestorer.h"
#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
void BandRestorer::prepare (double sampleRate, int fftSize, int hop, int maxChannels, bool longFilters)
{
    fs = sampleRate;
    df = fs / fftSize;
    frameRate = fs / hop;
    bands = std::max (8, (int) std::floor ((0.48 * fs - kLowestHz) / kBandHz));
    ltas.assign ((std::size_t) bands, 0.0);
    levelDb.assign ((std::size_t) bands, -200.0);
    firstBin.assign ((std::size_t) bands, 0);
    lastBin.assign ((std::size_t) bands, 0);
    for (int b = 0; b < bands; ++b)
    {
        firstBin[(std::size_t) b] = std::min (fftSize / 2, (int) std::ceil ((kLowestHz + b * kBandHz) / df));
        lastBin[(std::size_t) b] = std::max (firstBin[(std::size_t) b], std::min (fftSize / 2, (int) std::ceil ((kLowestHz + (b + 1) * kBandHz) / df) - 1));
    }
    aLtas = onePoleCoefficient (3.0, frameRate);
    aFast = onePoleCoefficient (0.005, fs);
    aGain = onePoleCoefficient (0.005, fs);
    pairs = std::clamp ((maxChannels + 1) / 2, 1, (kMaxChannels + 1) / 2);
    generators.resize ((std::size_t) pairs);
    for (int p = 0; p < pairs; ++p)
        generators[(std::size_t) p].prepare (fs, longFilters);
    sourceHp.assign ((std::size_t) maxChannels, Biquad {});
    cutoff = 0.0;
    reset();
}

void BandRestorer::reset() noexcept
{
    std::fill (ltas.begin(), ltas.end(), 0.0);
    detected = candidate = ratio = heldFor = missingFor = loudness = 0.0;
    sourcePower = generatedPower = gain = 0.0;
    for (int p = 0; p < pairs; ++p)
        generators[(std::size_t) p].reset();
    for (auto& f : sourceHp)
        f.reset();
    if (expected > 0.0)
    {
        detected = candidate = expected;
        heldFor = 1.5;
    }
    selectCutoff (automatic ? detected : manual);
}

void BandRestorer::selectCutoff (double hz) noexcept
{
    if (hz > 0.0 && std::abs (hz - cutoff) > 1.0)
    {
        for (int p = 0; p < pairs; ++p)
            generators[(std::size_t) p].setParameters (0.5, 0.5 * hz, 1.0, hz, true);
        for (auto& f : sourceHp)
            f.design (Biquad::Type::HighPass, 0.5 * hz, 0.7071, 0.0, fs);
    }
    cutoff = hz;
}

void BandRestorer::setParameters (double newAmount, bool newAutomatic, double manualHz) noexcept
{
    amount = clamp01 (newAmount);
    automatic = newAutomatic;
    manual = std::clamp (manualHz, 2.0 * kLowestHz, kHighestCutoffHz);
    if (! automatic && std::abs (manual - cutoff) > 1.0)
        selectCutoff (manual);
}

void BandRestorer::analyse (const float* power) noexcept
{
    // Long-term spectrum of the programme: frames 30 dB below the recent loudness do not count.
    double total = 0.0;
    for (int b = 0; b < bands; ++b)
    {
        double p = 0.0;
        for (int k = firstBin[(std::size_t) b]; k <= lastBin[(std::size_t) b]; ++k)
            p += power[k];
        levelDb[(std::size_t) b] = p; // power for now
        total += p;
    }
    loudness = std::max (total, loudness * dbToPower (-6.0 / frameRate));
    if (total < 1.0e-12 || total < loudness * 1.0e-3)
        return;
    for (int b = 0; b < bands; ++b)
    {
        double& l = ltas[(std::size_t) b];
        l = levelDb[(std::size_t) b] + aLtas * (l - levelDb[(std::size_t) b]);
        levelDb[(std::size_t) b] = powerToDb (l);
    }

    // The lowest band edge whose three bands below stand 25 dB above everything beyond it.
    double above = -300.0, found = 0.0;
    for (int b = bands - 1; b >= 5; --b)
    {
        // Edge between band b - 1 and b + 1: band b is the transition of the encoder's filter.
        const double edge = kLowestHz + b * kBandHz;
        const double below = (levelDb[(std::size_t) b - 1] + levelDb[(std::size_t) b - 2] + levelDb[(std::size_t) b - 3]) / 3.0;
        if (b + 1 < bands)
            above = std::max (above, levelDb[(std::size_t) b + 1]);
        if (b + 4 < bands && edge <= kHighestCutoffHz && edge >= 2.0 * kLowestHz && below - above >= kDropDb)
            found = edge;
        else if (found > 0.0)
            break;
    }
    const double dt = 1.0 / frameRate;
    if (found > 0.0 && std::abs (found - candidate) <= 2.0 * kBandHz)
    {
        heldFor += dt;
        missingFor = 0.0;
    }
    else if (found > 0.0)
    {
        candidate = found;
        heldFor = 0.0;
    }
    else
        missingFor += dt;
    if (heldFor >= 1.5 && std::abs (detected - candidate) > 2.0 * kBandHz)
        detected = candidate;
    if (missingFor >= 3.0)
        detected = candidate = heldFor = 0.0;

    if (automatic && detected != cutoff)
        selectCutoff (detected);
    if (cutoff <= 0.0)
        return;

    // Slope of the octave below the cutoff, continued above it with 6 dB/octave of safety.
    double s0 = 0, s1 = 0, s2 = 0, t0 = 0, t1 = 0, source = 0.0;
    for (int b = 0; b < bands; ++b)
    {
        const double f = kLowestHz + (b + 0.5) * kBandHz;
        if (f < 0.5 * cutoff || f > cutoff - 2.0 * kBandHz)
            continue;
        const double x = std::log2 (f / cutoff), y = levelDb[(std::size_t) b];
        s0 += 1; s1 += x; s2 += x * x; t0 += y; t1 += x * y;
        source += ltas[(std::size_t) b];
    }
    const double det = s0 * s2 - s1 * s1;
    if (s0 < 3 || det <= 1.0e-9 || source <= 0.0)
        return;
    const double slope = std::clamp ((s0 * t1 - s1 * t0) / det, -36.0, 0.0);
    const double level = t0 / s0 - slope * s1 / s0; // at the cutoff
    double target = 0.0;
    const double top = std::min ({ 2.0 * cutoff, 20000.0, 0.45 * fs });
    for (double f = cutoff + 0.5 * kBandHz; f < top; f += kBandHz)
        target += dbToPower (level + (slope - 6.0) * std::log2 (f / cutoff));
    ratio = target / source;
}

void BandRestorer::process (const float* const* in, float* const* out, int numChannels, int n) noexcept
{
    constexpr int kPiece = 64;
    float level[kPiece];
    for (int start = 0; start < n; start += kPiece)
    {
        const int m = std::min (kPiece, n - start);
        for (int i = 0; i < m; ++i)
        {
            double ps = 0.0;
            for (int c = 0; c < numChannels; ++c)
            {
                const double s = sourceHp[(std::size_t) c].process (in[c][start + i]);
                ps += s * s;
            }
            sourcePower = ps + aFast * (sourcePower - ps);
            sourceHistory[(std::size_t) i] = sourcePower;
            // The generator always sees its source band at the same level: second harmonics grow with the
            // square of the input, so without this a quiet recording would get almost nothing.
            level[i] = (float) std::min (1.0e4, 0.2 / std::sqrt (sourcePower + 1.0e-12));
        }
        float* piece[kMaxChannels] {};
        for (int c = 0; c < numChannels; ++c)
        {
            piece[c] = out[c] + start;
            for (int i = 0; i < m; ++i)
                piece[c][i] = level[i] * in[c][start + i];
        }
        for (int first = 0; first < numChannels; first += 2)
            generators[(std::size_t) (first / 2)].process (piece + first, piece + first, std::min (2, numChannels - first), m);
        for (int i = 0; i < m; ++i)
        {
            double pg = 0.0;
            for (int c = 0; c < numChannels; ++c)
                pg += (double) out[c][start + i] * out[c][start + i];
            generatedPower = pg + aFast * (generatedPower - pg);
            const double target = cutoff > 0.0 ? amount * std::min (10.0, std::sqrt (ratio * sourceHistory[(std::size_t) i] / (generatedPower + 1.0e-9))) : 0.0;
            gain = target + aGain * (gain - target);
            for (int c = 0; c < numChannels; ++c)
                out[c][start + i] *= (float) gain;
        }
    }
}
} // namespace spectrair

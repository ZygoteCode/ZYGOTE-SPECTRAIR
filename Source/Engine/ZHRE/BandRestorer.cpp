#include "Engine/ZHRE/BandRestorer.h"
#include "DSP/Core/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
void BandRestorer::prepare (double sampleRate, int fftSize, int hop, int maxChannels, bool longFilters, int breathDelay)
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
    lost.prepare (fs, maxChannels, breathDelay);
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
    lost.reset();
    startFrames = 0;
    if (expected > 0.0)
    {
        detected = candidate = expected;
        heldFor = 1.5;
    }
    selectCutoff (automatic ? detected : manual);
}

void BandRestorer::tuneGenerators (double hz) noexcept
{
    for (int p = 0; p < pairs; ++p)
        generators[(std::size_t) p].setParameters (0.5, 0.5 * hz, 1.0, hz, true);
}

void BandRestorer::selectCutoff (double hz) noexcept
{
    if (hz > 0.0 && std::abs (hz - cutoff) > 1.0)
    {
        if (! rebuilt) // the v0.6 generation fades out first (processRebuilt)
            tuneGenerators (hz);
        for (auto& f : sourceHp)
            f.design (Biquad::Type::HighPass, 0.5 * hz, 0.7071, 0.0, fs);
    }
    cutoff = hz;
}

void BandRestorer::setParameters (double newAmount, bool newAutomatic, double manualHz, int algorithm) noexcept
{
    if (const bool wanted = algorithm >= 6; wanted != rebuilt)
    {
        rebuilt = wanted; // the generators start again for the other way of using them
        lost.setCutoff (0.0);
        for (int p = 0; p < pairs; ++p)
            generators[(std::size_t) p].reset();
        sourcePower = generatedPower = gain = 0.0;
        const double hz = cutoff;
        cutoff = 0.0;
        selectCutoff (hz);
    }
    amount = clamp01 (newAmount);
    if (rebuilt && amount <= 0.0 && lost.isSilent() && lost.cutoffHz() > 0.0)
        lost.setCutoff (0.0); // at rest: it starts afresh when it is asked for again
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
    // Playback that starts in the middle of a sound puts a step into the first frames, whose spectrum reaches far above the
    // end of the band and stays in the average for seconds: they do not count (v0.6).
    if (rebuilt && total > 1.0e-12 && loudness < total * 1.0e-6)
        startFrames = 5;
    loudness = std::max (total, loudness * dbToPower (-6.0 / frameRate));
    if (total < 1.0e-12 || total < loudness * 1.0e-3)
        return;
    if (startFrames > 0)
    {
        --startFrames;
        return;
    }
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
        // v0.6: from 3.25 kHz (telephones), and the lower the edge the deeper the drop has to be, because voices fall steeply
        // there on their own (up to 28 dB at 3.25 kHz, 24 dB at 4 kHz among 169 recordings; a telephone falls by 45 and more).
        const double needed = rebuilt ? kDropDb + (kTelephoneDropDb - kDropDb) * clamp01 ((4250.0 - edge) / 1000.0) : kDropDb;
        if (b + 4 < bands && edge <= kHighestCutoffHz && (rebuilt || edge >= 2.0 * kLowestHz) && below - above >= needed)
            found = edge;
        else if (found > 0.0)
            break;
    }
    if (rebuilt && found > 0.0)
    {
        // A resampler leaves images above the end of the band, a gentle filter a slope: what is generated starts where the
        // level has left the three bands below it by 10 dB, at most 1.25 kHz lower. Without this a file made at 16 kHz kept a
        // hole of almost 1 kHz. Below 7 kHz it goes down by one band at most, below 6 kHz by none, but for the one that a
        // telephone needs (sampled at 8 kHz, it is found at 4.25 kHz): above the singer's formant a voice falls as steeply as a
        // filter, and what is still there was buried under the new sound (v0.6.0, some singers cut at 4 kHz: 9 to 29 dB too
        // loud at 3.3 to 3.9 kHz).
        int b = (int) std::lround ((found - kLowestHz) / kBandHz);
        const int most = found >= kSteepVoicesHz ? 5 : found >= 6000.0 || (found > 4000.0 && found < 4500.0) ? 1 : 0;
        for (int step = 0; step < most && b > 5; ++step, --b)
            if (levelDb[(std::size_t) b - 1] > (levelDb[(std::size_t) b - 2] + levelDb[(std::size_t) b - 3] + levelDb[(std::size_t) b - 4]) / 3.0 - 10.0)
                break;
        found = kLowestHz + b * kBandHz;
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
    if (rebuilt)
        judgeSpectrum (power, slope, level, source);
}

void BandRestorer::judgeSpectrum (const float* power, double slope, double levelAtCutoff, double source) noexcept
{
    if (lost.numBands() == 0)
        return;
    // The same slope, band by band: the level of 250 Hz at the middle of each band, times its width.
    double rule[LostBand::kMaxBands] {}, ceiling[LostBand::kMaxBands] {};
    // What the recording has right below the cutoff. From 7 kHz up a little further away: there the last bands may be the slope of
    // a resampler, and voices do not fall that steeply on their own.
    const double from = cutoff * (cutoff < kSteepVoicesHz ? 0.87 : 0.80), to = cutoff * (cutoff < kSteepVoicesHz ? 0.97 : 0.87);
    double edge = 0.0;
    int count = 0;
    for (int b = 0; b < bands; ++b)
        if (const double f = kLowestHz + (b + 0.5) * kBandHz; f >= from && f <= to)
        {
            edge += ltas[(std::size_t) b];
            ++count;
        }
    const double most = count > 0 ? powerToDb (edge / count) + LostBand::kMostJumpDb : 300.0;
    for (int j = 0; j < lost.numBands(); ++j)
    {
        const double lo = lost.lowEdge (j), hi = lost.highEdge (j), width = powerToDb ((hi - lo) / kBandHz) - powerToDb (source);
        rule[j] = levelAtCutoff + (slope - 6.0) * std::log2 (std::sqrt (lo * hi) / cutoff) + width;
        ceiling[j] = most + width;
    }
    // Tone or noise just below the cutoff: flatness of the two halves of the octave, so that its slope does not count.
    auto flatness = [&] (double lo, double hi) {
        const int k0 = std::max (1, (int) std::ceil (lo / df)), k1 = std::max (k0 + 1, (int) (hi / df));
        double logs = 0.0, sum = 0.0;
        for (int k = k0; k < k1; ++k)
        {
            logs += fastLog2 (power[k] + 1.0e-20f);
            sum += power[k];
        }
        return std::exp2 (logs / (k1 - k0)) / (sum / (k1 - k0) + 1.0e-20);
    };
    lost.setSpectrum (rule, ceiling, std::sqrt (flatness (0.5 * cutoff, 0.7 * cutoff) * flatness (0.7 * cutoff, 0.97 * cutoff)));
}

void BandRestorer::processRebuilt (const float* const* in, float* const* out, int numChannels, int n) noexcept
{
    for (int start = 0; start < n;)
    {
        const bool other = std::abs (lost.cutoffHz() - cutoff) > 1.0;
        if (other && lost.isSilent())
        {
            lost.setCutoff (cutoff);
            if (cutoff > 0.0)
                tuneGenerators (cutoff);
            for (int p = 0; p < pairs; ++p)
                generators[(std::size_t) p].reset();
        }
        const int m = std::min ({ 64, n - start, lost.samplesUntilTick() });
        const float* heard[kMaxChannels] {};
        float* piece[kMaxChannels] {};
        for (int c = 0; c < numChannels; ++c)
        {
            heard[c] = in[c] + start;
            piece[c] = out[c] + start;
        }
        lost.listen (heard, piece, numChannels, m);
        if (lost.numBands() > 0)
            for (int first = 0; first < numChannels; first += 2)
                generators[(std::size_t) (first / 2)].process (piece + first, piece + first, std::min (2, numChannels - first), m);
        lost.sing (piece, piece, numChannels, m, std::abs (lost.cutoffHz() - cutoff) > 1.0 ? 0.0 : amount);
        start += m;
    }
}

void BandRestorer::process (const float* const* in, float* const* out, int numChannels, int n) noexcept
{
    if (rebuilt)
    {
        processRebuilt (in, out, numChannels, n);
        return;
    }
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

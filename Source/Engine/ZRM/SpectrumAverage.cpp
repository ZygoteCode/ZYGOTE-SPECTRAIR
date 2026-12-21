#include "Engine/ZRM/SpectrumAverage.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Metering/Loudness.h"

namespace spectrair
{
void SpectrumAverage::prepare (double sampleRate, int fftSize, double windowPower, int hop)
{
    bins = fftSize / 2 + 1;
    frameSeconds = hop / sampleRate;
    const double df = sampleRate / fftSize;
    // Noise of density D (relative to a full-scale sine, per Hz) gives |X|^2 = N mean(w^2) fs / 4 D per bin; a
    // full-scale sine gives the sum N^2 mean(w^2) / 4 over the bins.
    densityDb = -10.0 * std::log10 (fftSize * windowPower * sampleRate / 4.0);
    fullScale = 0.25 * fftSize * (double) fftSize * windowPower;
    bandFirst.assign ((std::size_t) LongTermSpectrum::kBands, 1);
    bandLast.assign ((std::size_t) LongTermSpectrum::kBands, 0);
    for (int b = 0; b < LongTermSpectrum::kBands; ++b)
    {
        const double hz = LongTermSpectrum::hzOf (b), lo = hz * std::exp2 (-1.0 / 12.0), hi = hz * std::exp2 (1.0 / 12.0);
        if (hi > 0.5 * sampleRate * 0.98)
            continue; // above what this rate can hold
        int first = std::max (1, (int) std::lround (lo / df)), last = std::min (bins - 1, (int) std::lround (hi / df));
        if (last < first + 1)
        {
            first = std::max (1, std::min ((int) (hz / df), bins - 2)); // the two bins around the centre
            last = first + 1;
        }
        bandFirst[(std::size_t) b] = first;
        bandLast[(std::size_t) b] = last;
    }
    KWeighting k;
    k.prepare (sampleRate);
    kWeight.resize ((std::size_t) bins);
    for (int i = 0; i < bins; ++i)
        kWeight[(std::size_t) i] = (float) k.powerAt (std::max (i * df, 1.0), sampleRate);
    sums.assign ((std::size_t) kSteps * LongTermSpectrum::kBands, 0.0);
    energy.assign ((std::size_t) kSteps, 0.0);
    count.assign ((std::size_t) kSteps, 0);
    reset();
}

void SpectrumAverage::reset() noexcept
{
    std::fill (sums.begin(), sums.end(), 0.0);
    std::fill (energy.begin(), energy.end(), 0.0);
    std::fill (count.begin(), count.end(), 0);
    total = 0;
}

void SpectrumAverage::add (const float* power) noexcept
{
    double loud = 0.0;
    for (int i = 1; i < bins; ++i)
        loud += kWeight[(std::size_t) i] * power[i];
    loud /= fullScale;
    const double db = 10.0 * std::log10 (loud + 1.0e-30);
    if (db < -100.0)
        return; // far below any gate
    const int step = std::clamp ((int) std::floor (db + 100.0), 0, kSteps - 1);
    double* row = sums.data() + (std::size_t) step * LongTermSpectrum::kBands;
    for (int b = 0; b < LongTermSpectrum::kBands; ++b)
    {
        const int first = bandFirst[(std::size_t) b], last = bandLast[(std::size_t) b];
        if (last < first)
            continue;
        double sum = 0.0;
        for (int i = first; i <= last; ++i)
            sum += power[i];
        row[b] += sum / (last - first + 1);
    }
    energy[(std::size_t) step] += loud;
    ++count[(std::size_t) step];
    ++total;
}

void SpectrumAverage::result (LongTermSpectrum& out) const noexcept
{
    out.db.fill (LongTermSpectrum::kNothing);
    out.pauseDb.fill (LongTermSpectrum::kNothing);
    out.seconds = out.pauseSeconds = 0.0;
    // Absolute gate at -70 dB, then 30 dB below the mean (of power) of what passed it. 10 dB, as for loudness, let an
    // equaliser change which quiet frames count (breaths and consonants, rich in highs), and with them the spectrum:
    // a shelf of +4 dB read as +7 dB.
    constexpr int absolute = 30;
    double e = 0.0, n = 0.0;
    for (int s = absolute; s < kSteps; ++s)
    {
        e += energy[(std::size_t) s];
        n += count[(std::size_t) s];
    }
    if (n <= 0.0)
        return;
    // The step that holds the relative threshold counts in part, as if its frames were spread evenly over it: a change
    // of a fraction of a dB then changes the result a little, instead of moving a whole step of frames across the gate.
    const double threshold = std::max ((double) absolute, 10.0 * std::log10 (e / n) - 30.0 + 100.0); // in steps
    const int relative = (int) std::floor (threshold);
    const double above = relative + 1.0 - threshold; // share of that step above the threshold
    double frames = 0.0, pauseFrames = 0.0;
    std::array<double, LongTermSpectrum::kBands> mean {}, pause {};
    for (int s = 0; s < kSteps; ++s)
    {
        const double w = s > relative ? 1.0 : s == relative ? above : 0.0;
        frames += w * count[(std::size_t) s];
        pauseFrames += (1.0 - w) * count[(std::size_t) s];
        const double* row = sums.data() + (std::size_t) s * LongTermSpectrum::kBands;
        for (int b = 0; b < LongTermSpectrum::kBands; ++b)
        {
            mean[(std::size_t) b] += w * row[b];
            pause[(std::size_t) b] += (1.0 - w) * row[b];
        }
    }
    if (frames <= 0.0)
        return;
    auto toDb = [&] (const std::array<double, LongTermSpectrum::kBands>& sum, double weight, std::array<float, LongTermSpectrum::kBands>& to) {
        for (int b = 0; b < LongTermSpectrum::kBands; ++b)
            if (bandLast[(std::size_t) b] >= bandFirst[(std::size_t) b] && sum[(std::size_t) b] > 0.0)
                to[(std::size_t) b] = (float) std::max ((double) LongTermSpectrum::kNothing, 10.0 * std::log10 (sum[(std::size_t) b] / weight) + densityDb);
    };
    toDb (mean, frames, out.db);
    out.seconds = frames * frameSeconds;
    if (pauseFrames >= 1.0) // what the gate left out (digital silence never got here)
    {
        toDb (pause, pauseFrames, out.pauseDb);
        out.pauseSeconds = pauseFrames * frameSeconds;
    }
}

void ReferenceAnalyzer::prepare (double sampleRate, int numChannels)
{
    const int rateSteps = std::clamp ((int) std::lround (std::log2 (std::max (sampleRate, 8000.0) / 48000.0)), 0, 2);
    fft.prepare (13 + rateSteps);
    size = fft.size();
    hop = size / 2;
    channels = std::max (1, numChannels);
    ring.assign ((std::size_t) channels, std::vector<float> ((std::size_t) size, 0.0f));
    window.resize ((std::size_t) size);
    for (int i = 0; i < size; ++i)
        window[(std::size_t) i] = (float) (0.5 - 0.5 * std::cos (kTwoPi * i / size)); // periodic Hann: mean of w^2 0.375
    frame.assign ((std::size_t) size, 0.0f);
    power.assign ((std::size_t) size / 2 + 1, 0.0f);
    spectrum.assign ((std::size_t) size / 2 + 1, {});
    average.prepare (sampleRate, size, 0.375, hop);
    sinceFrame = position = seen = 0;
}

void ReferenceAnalyzer::add (const float* const* in, int numSamples) noexcept
{
    for (int i = 0; i < numSamples; ++i)
    {
        for (int c = 0; c < channels; ++c)
            ring[(std::size_t) c][(std::size_t) position] = in[c][i];
        if (++position == size) position = 0;
        ++seen;
        if (++sinceFrame >= hop && seen >= size)
        {
            sinceFrame = 0;
            frameNow();
        }
    }
}

void ReferenceAnalyzer::frameNow() noexcept
{
    std::fill (power.begin(), power.end(), 0.0f);
    for (int c = 0; c < channels; ++c)
    {
        // position is the oldest sample of the ring
        for (int i = 0, at = position; i < size; ++i)
        {
            frame[(std::size_t) i] = ring[(std::size_t) c][(std::size_t) at] * window[(std::size_t) i];
            if (++at == size) at = 0;
        }
        fft.forward (frame.data(), spectrum.data());
        for (std::size_t k = 0; k < power.size(); ++k)
            power[k] += std::norm (spectrum[k]);
    }
    average.add (power.data());
}
} // namespace spectrair

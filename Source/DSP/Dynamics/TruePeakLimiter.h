#pragma once

#include "DSP/Core/MathUtils.h"
#include "DSP/Filtering/Resampler2x.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace spectrair
{
/** 8x interpolated peak of one channel (the method of BS.1770-5 Annex 2, with a longer filter: 32 taps per phase,
    Kaiser window). The 4x, 12-tap example of the standard reads material with energy up to 20 kHz 0.15-0.2 dB too
    low, and a limiter that trusts it lets that much through. */
class TruePeakDetector
{
public:
    static constexpr int kPhases = 8, kTapsPerPhase = 32, kDelay = kTapsPerPhase / 2;
    void prepare()
    {
        window.prepare (kTapsPerPhase);
        for (int p = 0; p < kPhases; ++p)
        {
            double sum = 0.0;
            std::array<double, kTapsPerPhase> h {};
            for (int i = 0; i < kTapsPerPhase; ++i)
            {
                // Sample i (0 = oldest) seen from the interpolated instant p / 8 after sample kDelay - 1.
                const double t = (double) i - (kDelay - 1) - (double) p / kPhases;
                const double r = t / (0.5 * kTapsPerPhase);
                const double w = std::abs (r) < 1.0 ? Fir2x::besselI0 (8.0 * std::sqrt (1.0 - r * r)) / Fir2x::besselI0 (8.0) : 0.0;
                h[(std::size_t) i] = (std::abs (t) < 1.0e-9 ? 1.0 : std::sin (kPi * t) / (kPi * t)) * w;
                sum += h[(std::size_t) i];
            }
            for (int i = 0; i < kTapsPerPhase; ++i)
                phases[(std::size_t) p][(std::size_t) i] = (float) (h[(std::size_t) i] / sum);
        }
    }
    void reset() noexcept { window.reset(); }
    /** Peak of the interpolated values between two samples, kDelay samples ago. */
    [[nodiscard]] float process (float x) noexcept
    {
        const float* w = window.push (x);
        float peak = 0.0f;
        for (const auto& h : phases)
            peak = std::max (peak, std::abs (dotProduct (h.data(), w, kTapsPerPhase)));
        return peak;
    }

private:
    SlidingWindow window;
    std::array<std::array<float, kTapsPerPhase>, (std::size_t) kPhases> phases {};
};

/** Lookahead true-peak limiter, channels linked: gain needed -> minimum over the lookahead -> release ->
    moving average no longer than the lookahead (so the gain has arrived when the peak does).
    Latency: latencySamples(). For a zero-latency path use softClip() instead. */
class TruePeakLimiter
{
public:
    void prepare (double sampleRate, int maxChannels)
    {
        hold = std::max (8, (int) std::lround (0.0015 * sampleRate));
        aRelease = onePoleCoefficient (0.080, sampleRate);
        detectors.assign ((std::size_t) maxChannels, TruePeakDetector {});
        for (auto& d : detectors)
            d.prepare();
        delay.assign ((std::size_t) maxChannels, std::vector<float> ((std::size_t) latencySamples() + 1, 0.0f));
        minValue.assign ((std::size_t) hold + 1, 0.0f);
        minIndex.assign ((std::size_t) hold + 1, 0);
        average.assign ((std::size_t) hold, 1.0f);
        reset();
    }
    [[nodiscard]] int latencySamples() const noexcept { return hold + TruePeakDetector::kDelay; }
    void reset() noexcept
    {
        for (auto& d : detectors) d.reset();
        for (auto& d : delay) std::fill (d.begin(), d.end(), 0.0f);
        std::fill (average.begin(), average.end(), 1.0f);
        head = tail = pos = avgPos = 0;
        time = 0;
        sum = hold;
        released = 1.0;
        gain = 1.0f;
    }
    void process (float* frame, int numChannels, double ceiling) noexcept
    {
        float peak = 0.0f;
        for (int c = 0; c < numChannels; ++c)
            peak = std::max (peak, detectors[(std::size_t) c].process (frame[c]));
        const float need = peak > ceiling ? (float) (ceiling / peak) : 1.0f;
        // Sliding minimum over `hold` samples (monotonic queue in a ring).
        const int size = (int) minValue.size();
        while (head != tail && minValue[(std::size_t) ((tail + size - 1) % size)] >= need)
            tail = (tail + size - 1) % size;
        minValue[(std::size_t) tail] = need;
        minIndex[(std::size_t) tail] = time;
        tail = (tail + 1) % size;
        while (minIndex[(std::size_t) head] <= time - hold)
            head = (head + 1) % size;
        ++time;
        const double target = minValue[(std::size_t) head];
        released = target < released ? target : target + aRelease * (released - target);
        sum += released - average[(std::size_t) avgPos];
        average[(std::size_t) avgPos] = (float) released;
        if (++avgPos == hold)
        {
            avgPos = 0;
            sum = 0.0; // re-sum once per turn: no rounding drift
            for (float v : average) sum += v;
        }
        gain = (float) (sum / hold);
        const int len = latencySamples();
        for (int c = 0; c < numChannels; ++c)
        {
            auto& d = delay[(std::size_t) c];
            const float out = d[(std::size_t) pos];
            d[(std::size_t) pos] = frame[c];
            frame[c] = out * gain;
        }
        if (++pos >= len) pos = 0;
    }
    [[nodiscard]] float currentGain() const noexcept { return gain; }

    /** Memoryless clipper with a soft knee from 3 dB below the ceiling; never exceeds the ceiling (sample peak). */
    [[nodiscard]] static float softClip (float x, double ceiling) noexcept
    {
        const double knee = 0.70794578 * ceiling, a = std::abs ((double) x);
        if (a <= knee)
            return x;
        const double range = ceiling - knee;
        return (float) std::copysign (knee + range * std::tanh ((a - knee) / range), (double) x);
    }

private:
    int hold = 72, head = 0, tail = 0, pos = 0, avgPos = 0;
    long long time = 0;
    double aRelease = 0.0, released = 1.0, sum = 72.0;
    float gain = 1.0f;
    std::vector<TruePeakDetector> detectors;
    std::vector<std::vector<float>> delay;
    std::vector<float> minValue, average;
    std::vector<long long> minIndex;
};
} // namespace spectrair

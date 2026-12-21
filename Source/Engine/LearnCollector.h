#pragma once

#include "Engine/ZAPE/SpectralAnalyzer.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

namespace spectrair
{
/** What Learn proposes, with the measurements behind it (shown to the user). */
struct LearnSuggestion
{
    bool valid = false;
    double depth = 0.5, sensitivity = 0.5, midAir = 0.0, highAir = 0.0, deEss = 0.0, restoreHz = 0.0;
    double background = 0.0, strongest = 0.0, brightnessDb = 0.0, sibilantShare = 0.0; // evidence dB, dB, dB, 0..1
};

/** LEARN: listens to the programme for a few seconds and derives starting points by fixed, documented rules
    (no training, same input gives the same result).

    Collected per frame (audio thread, fixed memory): histogram of the resonance evidence over the bins that
    carry programme (0.25 dB steps), strongest evidence of the frame, brightness, share of sibilant frames.
    Rules (suggest(), message thread, after the audio thread has finished):
      - the threshold goes just above what is normal for THIS programme: 95th percentile of the evidence
        + 0.5 dB, within the range of Sensitivity (9 - 7.5 s dB);
      - Depth grows with how far the frames' strongest peaks (their median) stand above that threshold:
        25 % when nothing sticks out, 75 % at 10 dB;
      - Mid / High Air only for dark programme (2-16 kHz more than 18 dB below 150 Hz-2 kHz), up to 40 / 50 %;
      - De-Ess from the share of sibilant frames above 6 %, up to 50 %. */
class LearnCollector
{
public:
    void start (double seconds, double frameRate) noexcept
    {
        histogram.fill (0);
        peaks.fill (0);
        brightness = sibilant = 0.0;
        frames = 0;
        wanted = std::max (1, (int) (seconds * frameRate));
        state.store (1, std::memory_order_release);
    }
    void cancel() noexcept { state.store (0, std::memory_order_release); }
    [[nodiscard]] bool running() const noexcept { return state.load (std::memory_order_acquire) == 1; }
    [[nodiscard]] bool finished() const noexcept { return state.load (std::memory_order_acquire) == 2; }
    [[nodiscard]] double progress() const noexcept { return wanted > 0 ? std::min (1.0, (double) seen.load (std::memory_order_relaxed) / wanted) : 0.0; }

    void collect (const SpectralAnalyzer& a, const float* evidence, double lowHz, double highHz) noexcept
    {
        if (! running())
            return;
        const int k0 = std::max (1, (int) (lowHz / a.binHz())), k1 = std::min (a.numBins() - 1, (int) (highHz / a.binHz()));
        float strongest = 0.0f;
        int present = 0;
        for (int k = k0; k <= k1; ++k)
        {
            if (a.presence()[k] < 0.5f)
                continue;
            ++present;
            strongest = std::max (strongest, evidence[k]);
            ++histogram[(std::size_t) std::clamp ((int) (evidence[k] * 4.0f), 0, (int) histogram.size() - 1)];
        }
        if (present < 8)
            return; // pauses do not count
        ++peaks[(std::size_t) std::clamp ((int) (strongest * 4.0f), 0, (int) peaks.size() - 1)];
        brightness += a.brightnessDb();
        sibilant += a.sibilance() > 0.5 ? 1.0 : 0.0;
        ++frames;
        seen.store (frames, std::memory_order_relaxed);
        if (frames >= wanted)
            state.store (2, std::memory_order_release);
    }

    [[nodiscard]] LearnSuggestion suggest (double detectedCutoffHz) const noexcept
    {
        LearnSuggestion s;
        if (! finished() || frames == 0)
            return s;
        s.valid = true;
        s.background = percentile (histogram, 0.95);
        s.strongest = percentile (peaks, 0.5);
        s.brightnessDb = brightness / frames;
        s.sibilantShare = sibilant / frames;
        const double threshold = std::clamp (s.background + 0.5, 1.5, 9.0);
        s.sensitivity = round5 ((9.0 - threshold) / 7.5);
        s.depth = round5 (std::clamp (0.25 + 0.05 * (s.strongest - threshold), 0.25, 0.75));
        const double dark = std::clamp ((-18.0 - s.brightnessDb) / 12.0, 0.0, 1.0);
        s.midAir = round5 (0.4 * dark);
        s.highAir = round5 (0.5 * dark);
        s.deEss = round5 (std::clamp ((s.sibilantShare - 0.06) * 4.0, 0.0, 0.5));
        s.restoreHz = detectedCutoffHz;
        return s;
    }

private:
    using Histogram = std::array<long long, 160>;
    static double round5 (double v) noexcept { return std::round (std::clamp (v, 0.0, 1.0) * 20.0) / 20.0; }
    static double percentile (const Histogram& h, double q) noexcept
    {
        long long total = 0, acc = 0;
        for (auto v : h) total += v;
        for (std::size_t i = 0; i < h.size(); ++i)
            if ((acc += h[i]) >= (long long) std::ceil (q * (double) total))
                return 0.25 * ((double) i + 0.5);
        return 0.0;
    }
    Histogram histogram {}, peaks {};
    double brightness = 0.0, sibilant = 0.0;
    int frames = 0, wanted = 0;
    std::atomic<int> state { 0 }, seen { 0 };
};
} // namespace spectrair

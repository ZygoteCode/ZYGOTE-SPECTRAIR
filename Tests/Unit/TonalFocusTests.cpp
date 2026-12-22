// Tonal Focus: the cut reaches only the sustained part of each bin (median masks), attacks pass.
#include "Engine/SpectrairEngine.h"
#include "Engine/ZTCE/TonalMask.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
constexpr double kFs = 48000.0;

/** Hits every 250 ms: a click plus a 1.2 kHz mode that rings for 150 ms. */
std::vector<float> ringingHits (int samples, std::vector<int>& onsets)
{
    std::vector<float> x ((std::size_t) samples, 0.0f);
    const auto n = noise (samples, 5, 1.0);
    for (int at = (int) (0.05 * kFs); at + (int) (0.2 * kFs) < samples; at += (int) (0.25 * kFs))
    {
        onsets.push_back (at);
        for (int i = 0; i < (int) (0.2 * kFs); ++i)
        {
            const double t = i / kFs;
            x[(std::size_t) (at + i)] += (float) (0.5 * n[(std::size_t) (at + i)] * std::exp (-t / 0.004)
                                                  + 0.3 * std::sin (kTwoPi * 1200.0 * t) * std::exp (-t / 0.05));
        }
    }
    return x;
}
} // namespace

TEST_CASE ("Tonal mask: a sustained tone is tonal, a click is not", "[tonal]")
{
    TonalMask m;
    const int n = 1025;
    m.prepare (n);
    std::vector<float> tone ((std::size_t) n, 1.0e-6f), click ((std::size_t) n, 1.0f);
    tone[200] = 1.0f;
    for (int f = 0; f < 8; ++f)
        m.update (tone.data());
    CHECK (m.weights()[200] > 0.9f);
    m.update (click.data()); // a broadband frame after the tone: not tonal where the tone was not
    CHECK (m.weights()[600] < 0.6f);
}

TEST_CASE ("Tonal Focus leaves the attacks and still removes the ring", "[tonal][engine]")
{
    std::vector<int> onsets;
    const auto x = ringingHits ((int) (6.0 * kFs), onsets);
    auto run = [&] (double focus) {
        EngineSettings s;
        s.selectivity = 0.8;
        s.depth = 1.0;
        s.tonalFocus = focus;
        SpectrairEngine e;
        e.prepare (kFs, 512, 1, s.quality, s.limiter);
        e.setSettings (s);
        auto y = x;
        for (int i = 0; i < (int) y.size(); i += 512)
        {
            float* io[1] = { y.data() + i };
            e.process (io, 1, std::min (512, (int) y.size() - i));
        }
        return std::vector<float> (y.begin() + e.latencySamples(), y.end());
    };
    auto attack = [&] (const std::vector<float>& y) {
        double sum = 0.0;
        int count = 0;
        for (int o : onsets)
            if (o > (int) (2.0 * kFs) && o + 480 < (int) y.size())
            {
                float peak = 0.0f;
                for (int i = 0; i < 480; ++i)
                    peak = std::max (peak, std::abs (y[(std::size_t) (o + i)]));
                sum += 20.0 * std::log10 (peak);
                ++count;
            }
        return sum / count;
    };
    const auto plain = run (0.0), focused = run (1.0);
    const double attackPlain = attack (plain) - attack (x), attackFocused = attack (focused) - attack (x);
    const double ringPlain = levelAt (plain, (int) (2.0 * kFs), 1200.0, kFs) - levelAt (x, (int) (2.0 * kFs), 1200.0, kFs);
    const double ringFocused = levelAt (focused, (int) (2.0 * kFs), 1200.0, kFs) - levelAt (x, (int) (2.0 * kFs), 1200.0, kFs);
    INFO ("attack " << attackPlain << " -> " << attackFocused << " dB, ring " << ringPlain << " -> " << ringFocused << " dB");
    CHECK (std::abs (attackFocused) < std::abs (attackPlain));
    CHECK (ringFocused < 0.5 * ringPlain); // keeps more than half of the cut of the ring
}

// Layouts with more than two channels (up to 9.1.6): groups of channels share one analysis, the LFE passes untouched,
// mono and stereo behave as before (bit-identity against the previous release is checked by
// Research/Experiments/v04_identity.py).
#include "Engine/SpectrairEngine.h"
#include "Support/AllocationCounter.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <array>
#include <cmath>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
constexpr double kFs = 48000.0;
constexpr int kLfe = 3;

/** 7.1.4 in the order of JUCE / VST3: L R C LFE Ls Rs Lrs Rrs Ltf Rtf Ltr Rtr. Pairs share a group. */
std::array<ChannelRole, 12> layout714 (bool allLinked = false)
{
    std::array<ChannelRole, 12> r {};
    const int pairGroup[12] = { 0, 0, 1, 0, 2, 2, 3, 3, 4, 4, 5, 5 };
    for (int c = 0; c < 12; ++c)
        r[(std::size_t) c] = ChannelRole { allLinked ? 0 : pairGroup[c], c != kLfe, (c == 4 || c == 5) ? 1.41 : 1.0 };
    return r;
}

using Channels = std::vector<std::vector<float>>;

Channels run (const Channels& in, const std::array<ChannelRole, 12>& roles, const EngineSettings& s, int block = 512, int* latency = nullptr)
{
    const int n = (int) in.size();
    SpectrairEngine e;
    e.prepare (kFs, block, n, s.quality, s.limiter);
    e.setChannelRoles (roles.data(), n);
    e.setSettings (s);
    if (latency != nullptr)
        *latency = e.latencySamples();
    Channels out = in;
    for (int i = 0; i < (int) out[0].size(); i += block)
    {
        float* io[kMaxChannels] {};
        for (int c = 0; c < n; ++c)
            io[c] = out[(std::size_t) c].data() + i;
        e.process (io, n, std::min (block, (int) out[0].size() - i));
    }
    return out;
}

/** A harmonic tone with a +12 dB resonance at 2.5 kHz in the channels marked, clean in the others; a bass tone in the LFE. */
Channels material (int samples, const std::vector<int>& resonant)
{
    const auto clean = harmonicTone (220.0, samples, kFs, -6.0, 0.2);
    const auto ringing = withResonance (clean, 2500.0, 12.0, 12.0, kFs);
    Channels x (12, clean);
    for (int c : resonant)
        x[(std::size_t) c] = ringing;
    x[kLfe] = sine (45.0, samples, kFs, 0.4);
    return x;
}

double change (const std::vector<float>& in, const std::vector<float>& out, int latency, double hz)
{
    std::vector<float> aligned (out.begin() + latency, out.end());
    std::vector<float> original (in.begin(), in.end() - latency);
    const int start = (int) (2.0 * kFs);
    return levelAt (aligned, start, hz, kFs) - levelAt (original, start, hz, kFs);
}
} // namespace

TEST_CASE ("Surround: the LFE passes untouched, delayed by the latency", "[engine][surround]")
{
    const auto quality = GENERATE (QualityMode::Balanced, QualityMode::ZeroLatency);
    EngineSettings s;
    s.quality = quality;
    s.highAir = 0.5;
    s.harmonicDensity = 0.4;
    const int samples = (int) (3.0 * kFs);
    const auto x = material (samples, { 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11 });
    int latency = 0;
    const auto y = run (x, layout714(), s, 512, &latency);
    for (int i = 0; i + latency < samples; ++i)
        REQUIRE (y[kLfe][(std::size_t) (i + latency)] == x[kLfe][(std::size_t) i]);
}

TEST_CASE ("Surround: channels of a group get the same cut, groups are independent", "[engine][surround]")
{
    EngineSettings s;
    const int samples = (int) (4.0 * kFs);
    // The resonance only in the side surrounds (group 2).
    const auto x = material (samples, { 4, 5 });
    int latency = 0;
    const auto pairs = run (x, layout714(), s, 512, &latency);
    // The 11th partial (2420 Hz) is the one the resonance lifts most.
    const double cutSurround = change (x[4], pairs[4], latency, 2420.0);
    const double cutFront = change (x[0], pairs[0], latency, 2420.0);
    INFO ("surrounds " << cutSurround << " dB, fronts " << cutFront << " dB");
    CHECK (cutSurround < -0.5);                 // Depth 50 %: about 0.9 dB on this tone
    CHECK (std::abs (cutFront) < 0.05);
    CHECK (pairs[4] == pairs[5]); // same input, same group: same output

    // All channels linked: the fronts follow the surrounds.
    const auto all = run (x, layout714 (true), s, 512, &latency);
    const double linkedFront = change (x[0], all[0], latency, 2420.0);
    INFO ("fronts linked " << linkedFront << " dB");
    CHECK (std::abs (linkedFront - cutSurround) < 0.05); // linked: the fronts get the surrounds' cut
}

TEST_CASE ("Surround: the latency is that of stereo, processing is block-size invariant and allocation-free", "[engine][surround][realtime]")
{
    EngineSettings s;
    s.highAir = 0.4;
    const int samples = (int) (1.5 * kFs);
    const auto x = material (samples, { 0, 1, 4, 5 });
    int latency = 0;
    const auto a = run (x, layout714(), s, 512, &latency);
    SpectrairEngine stereo;
    stereo.prepare (kFs, 512, 2, s.quality, s.limiter);
    CHECK (latency == stereo.latencySamples());
    const auto b = run (x, layout714(), s, 173);
    for (int c = 0; c < 12; ++c)
        REQUIRE (a[(std::size_t) c] == b[(std::size_t) c]);

    // Sixteen channels (9.1.6), no allocation once prepared.
    SpectrairEngine e;
    e.prepare (kFs, 512, 16, s.quality, s.limiter);
    std::array<ChannelRole, 16> roles {};
    for (int c = 0; c < 16; ++c)
        roles[(std::size_t) c] = ChannelRole { c / 2, c != 3, 1.0 };
    e.setChannelRoles (roles.data(), 16);
    e.setSettings (s);
    Channels buffer (16, std::vector<float> (512, 0.0f));
    for (int c = 0; c < 16; ++c)
        for (int i = 0; i < 512; ++i)
            buffer[(std::size_t) c][(std::size_t) i] = x[(std::size_t) (c % 12)][(std::size_t) i];
    float* io[16] {};
    for (int c = 0; c < 16; ++c)
        io[c] = buffer[(std::size_t) c].data();
    e.process (io, 16, 512); // first block outside the counter (lazy statics of the C++ runtime)
    ScopedAllocationCounter counter;
    for (int k = 0; k < 20; ++k)
        e.process (io, 16, 512);
    CHECK (counter.allocations() == 0);
}

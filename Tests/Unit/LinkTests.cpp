// Instances that talk: the shared board (groups, roles, play positions, stale frames) and the room an engine makes for
// the spectrum it hears through it.
#include "Engine/SpectrairEngine.h"
#include "Engine/ZLINK/LinkBoard.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
constexpr double kFs = 48000.0;

std::array<float, LinkBoard::kPoints> flat (float db)
{
    std::array<float, LinkBoard::kPoints> a {};
    a.fill (db);
    return a;
}

/** A crude voice for the lead: 40 partials at random frequencies between lo and hi Hz (band-limited by construction),
    in syllables of 300 ms with 200 ms pauses, so that it stands out from its own background as a voice does. */
std::vector<float> syllables (int samples, double lo, double hi, unsigned seed, double amp)
{
    std::vector<float> x ((std::size_t) samples, 0.0f);
    std::mt19937 rng (seed);
    std::uniform_real_distribution<double> u (0.0, 1.0);
    for (int p = 0; p < 40; ++p)
    {
        const double f = lo + (hi - lo) * u (rng), phase = kTwoPi * u (rng);
        for (int i = 0; i < samples; ++i)
            x[(std::size_t) i] += (float) (amp / 40.0 * std::sin (kTwoPi * f * i / kFs + phase));
    }
    const int on = (int) (0.3 * kFs), period = (int) (0.5 * kFs), ramp = 480;
    for (int i = 0; i < samples; ++i)
    {
        const int t = i % period;
        const double g = t < on ? std::min ({ 1.0, t / (double) ramp, (on - t) / (double) ramp }) : 0.0;
        x[(std::size_t) i] = (float) (x[(std::size_t) i] * g);
    }
    return x;
}
} // namespace

TEST_CASE ("Link board: groups and roles decide who is heard", "[link]")
{
    auto& board = LinkBoard::shared();
    board.clearForTests();
    const int lead = board.join(), bed = board.join(), other = board.join(), peer = board.join();
    REQUIRE (lead >= 0);
    REQUIRE (peer >= 0);
    board.setMembership (lead, 1, 0);   // A, Lead
    board.setMembership (bed, 1, 2);    // A, Background
    board.setMembership (other, 2, 0);  // B, Lead
    board.setMembership (peer, 1, 2);   // A, Background
    const auto loud = flat (-40.0f), quiet = flat (-90.0f);
    board.publish (lead, 48000, loud.data(), quiet.data());
    board.publish (other, 48000, loud.data(), quiet.data());
    board.publish (peer, 48000, loud.data(), quiet.data());

    std::array<float, LinkBoard::kPoints> level {}, floor {};
    // The background of A hears the Lead of A only (not the Lead of B, not the other Background).
    CHECK (board.combine (bed, 1, 2, 48000, kFs, level.data(), floor.data()) == 1);
    CHECK (std::abs (level[60] + 40.0f) < 1.0e-3f);
    // A Lead makes room for nobody.
    CHECK (board.combine (lead, 1, 0, 48000, kFs, level.data(), floor.data()) == 0);
    // Frames that end after the start of the reader's block (the current block of another track) are not used, nor
    // frames older than 250 ms: the result does not depend on the order in which the host runs the tracks.
    CHECK (board.combine (bed, 1, 2, 47999, kFs, level.data(), floor.data()) == 0);
    CHECK (board.combine (bed, 1, 2, 48000 + 13000, kFs, level.data(), floor.data()) == 0);
    // Two Leads add up (power).
    const int second = board.join();
    board.setMembership (second, 1, 0);
    board.publish (second, 48000, loud.data(), quiet.data());
    CHECK (board.combine (bed, 1, 2, 48000, kFs, level.data(), floor.data()) == 2);
    CHECK (std::abs (level[60] - (-40.0f + 3.0103f)) < 1.0e-2f);
    // Leaving removes it; without a play position the newest frame of the last 250 ms counts.
    board.leave (second);
    CHECK (board.combine (bed, 1, 2, -1, kFs, level.data(), floor.data()) == 1);
    board.clearForTests();
}

TEST_CASE ("Instances that talk: a background makes room where the lead plays, and nowhere else", "[link][engine]")
{
    const int samples = (int) (4.0 * kFs), block = 512;
    // In its band the lead's density is about that of the bed: there they compete.
    const auto vocal = syllables (samples, 1000.0, 3000.0, 3, 0.25);
    const auto bed = noise (samples, 9, 0.15);

    // The lead's spectrum, as the board would carry it, from an engine that analyses the vocal.
    SpectrairEngine leadEngine;
    EngineSettings s;
    leadEngine.prepare (kFs, block, 1, s.quality, s.limiter);
    leadEngine.setSettings (s);
    std::array<float, LinkBoard::kPoints> keyLevel {}, keyFloor {};

    auto runBed = [&] (double amount) {
        SpectrairEngine e;
        e.prepare (kFs, block, 1, s.quality, s.limiter);
        e.setSettings (s);
        auto lead = vocal;
        auto y = bed;
        for (int i = 0; i + block <= samples; i += block)
        {
            float* l[1] = { lead.data() + i };
            leadEngine.process (l, 1, block);
            leadEngine.linkSpectrum (keyLevel.data(), keyFloor.data());
            e.setLinkKey (amount > 0.0 ? keyLevel.data() : nullptr, keyFloor.data(), amount);
            float* io[1] = { y.data() + i };
            e.process (io, 1, block);
        }
        leadEngine.reset();
        return y;
    };
    const auto none = runBed (0.0);
    const auto room = runBed (1.0);
    const int latency = SpectrairEngine::latencyFor (s.quality, kFs);
    auto level = [&] (const std::vector<float>& y, double hz) {
        std::vector<float> aligned (y.begin() + latency, y.end());
        return levelAt (aligned, (int) (2.0 * kFs), hz, kFs, 150.0);
    };
    const double inBand = level (room, 1800.0) - level (none, 1800.0);
    const double below = level (room, 250.0) - level (none, 250.0);
    const double above = level (room, 9000.0) - level (none, 9000.0);
    INFO ("in the lead's band " << inBand << " dB, at 250 Hz " << below << " dB, at 9 kHz " << above << " dB");
    CHECK (inBand < -2.0);
    CHECK (below > -0.5);
    CHECK (above > -0.5);

    // Make Room at zero, or nothing heard: exactly what the engine does without the link.
    SpectrairEngine plain;
    plain.prepare (kFs, block, 1, s.quality, s.limiter);
    plain.setSettings (s);
    auto y = bed;
    for (int i = 0; i + block <= samples; i += block)
    {
        float* io[1] = { y.data() + i };
        plain.process (io, 1, block);
    }
    for (int i = 0; i + block <= samples; ++i)
        REQUIRE (y[(std::size_t) i] == none[(std::size_t) i]);
}

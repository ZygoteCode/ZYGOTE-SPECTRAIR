// LEARN's settings search (ZLS) and the session data of the song profile and the reference.
#include "DSP/Core/MathUtils.h"
#include "Engine/SessionData.h"
#include "Engine/ZLS/SettingsSearch.h"
#include "Engine/ZLS/SoundEvidence.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <numbers>
#include <random>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
constexpr double kFs = 48000.0;

SoundEvidence::Result listen (const std::vector<float>& x, int block = 4800)
{
    SoundEvidence ear;
    ear.prepare (kFs);
    for (int start = 0; start < (int) x.size(); start += block)
    {
        const float* p[1] { x.data() + start };
        ear.add (p, 1, std::min (block, (int) x.size() - start));
    }
    return ear.result();
}

/** Belief in a bump near a frequency. */
double beliefNear (const SoundEvidence::Result& r, double hz)
{
    double most = 0.0;
    for (double f = hz * 0.94; f <= hz * 1.06; f *= 1.01)
        most = std::max (most, r.probabilityAt (f));
    return most;
}

void learn (SettingsSearch& search, const std::vector<float>& x, const EngineSettings& s, const std::array<bool, (std::size_t) kNumBands>& free = { true, true, true, true, true, true })
{
    const float* p[1] = { x.data() };
    search.prepare (p, 1, (int) x.size(), kFs, s, free);
    const std::atomic<bool> cancel { false };
    REQUIRE (search.run (4, cancel));
}
} // namespace

TEST_CASE ("LEARN's ear believes different sounds, not a held note", "[learn][v06]")
{
    // The same +10 dB resonance at 3.2 kHz: over ten seconds of changing notes and vowels, and over ten seconds of one note.
    const auto line = differentSounds (10.0, kFs, false), note = differentSounds (10.0, kFs, true);
    const auto clean = listen (line), coloured = listen (withResonance (line, 3200.0, 10.0, 8.0, kFs)), held = listen (withResonance (note, 3200.0, 10.0, 8.0, kFs));
    INFO ("changing: " << coloured.voicedSounds << " voiced and " << coloured.noisySounds << " noise-like sounds, belief " << beliefNear (coloured, 3200.0) << " (clean "
          << beliefNear (clean, 3200.0) << "); held: " << held.voicedSounds << " sounds, belief " << beliefNear (held, 3200.0));
    CHECK (coloured.enough());
    CHECK (coloured.voicedSounds >= 3);
    CHECK (coloured.noisySounds >= 1);
    CHECK (beliefNear (coloured, 3200.0) > SoundEvidence::kPossible);
    CHECK (beliefNear (clean, 3200.0) < 0.3);
    CHECK (held.voicedSounds <= 2);
    CHECK_FALSE (held.enough());
    CHECK (beliefNear (held, 3200.0) < SoundEvidence::kShown);
    // And the place is where the resonance is.
    REQUIRE_FALSE (coloured.findings.empty());
    CHECK (std::abs (std::log2 (coloured.findings[0].hz / 3200.0)) < 0.1);
    CHECK (coloured.findings[0].heightDb > 5.0);
}

TEST_CASE ("LEARN's ear does not depend on how the audio arrives, nor on its level or sample rate", "[learn][v06]")
{
    const auto x = withResonance (differentSounds (6.0, kFs, false, 3u), 1800.0, 9.0, 6.0, kFs);
    const auto a = listen (x, 4800), b = listen (x, 777);
    CHECK (a.frames == b.frames);
    CHECK (a.probability == b.probability);
    auto quiet = x;
    for (auto& v : quiet) v *= 0.05f;
    const auto c = listen (quiet);
    INFO ("belief " << beliefNear (a, 1800.0) << ", 26 dB quieter " << beliefNear (c, 1800.0));
    CHECK (std::abs (beliefNear (a, 1800.0) - beliefNear (c, 1800.0)) < 0.05);
    CHECK (listen (std::vector<float> (48000, 0.0f)).frames == 0);
}

TEST_CASE ("LEARN puts a band on what sticks out and takes it away without touching the rest", "[learn][v06]")
{
    const auto x = withResonance (differentSounds (9.0, kFs, false), 3200.0, 10.0, 8.0, kFs);
    EngineSettings s;
    s.quality = QualityMode::Eco; // keeps the test short
    SettingsSearch search, again;
    learn (search, x, s);
    learn (again, x, s);
    const auto& natural = search.proposals()[SettingsSearch::Natural];
    const auto& now = search.current();
    INFO ("now: removed " << now.removed << ", collateral " << now.collateral << " dB; natural: removed " << natural.removed << ", collateral " << natural.collateral
          << " dB, worst " << natural.worst << " dB at " << natural.worstHz << " Hz, " << natural.corrections << " bands, " << natural.shields << " shields");
    REQUIRE (natural.valid);
    CHECK_FALSE (search.nothingToCorrect());
    CHECK (natural.corrections >= 1);
    CHECK (natural.removed > 1.5 * now.removed);
    CHECK (natural.collateral < 0.25);
    bool onIt = false;
    for (std::size_t b = 0; b < natural.bands.size(); ++b)
        onIt = onIt || (natural.set[b] && natural.bands[b].on && natural.bands[b].depth > 1.0 && std::abs (std::log2 (natural.bands[b].hz / 3200.0)) < 0.12);
    CHECK (onIt);
    // The same audio and settings, the same advice.
    for (int i = 0; i < 3; ++i)
    {
        const auto &p = search.proposals()[(std::size_t) i], &q = again.proposals()[(std::size_t) i];
        CHECK (p.valid == q.valid);
        CHECK (p.values.depth == q.values.depth);
        CHECK (p.removed == q.removed);
        CHECK (p.bands == q.bands);
    }
    // The settings of a proposal are the user's, with its knobs and bands.
    const auto applied = SettingsSearch::apply (s, natural);
    CHECK (applied.depth == natural.values.depth);
    CHECK (applied.bands == natural.bands);
    CHECK (applied.quality == s.quality);
}

TEST_CASE ("LEARN says when nothing needs correcting, and leaves the user's own bands alone", "[learn][v06]")
{
    const auto x = differentSounds (9.0, kFs, false);
    EngineSettings s;
    s.quality = QualityMode::Eco;
    s.bands[2] = { true, 500.0, -6.0, 0.4, 0.8, 1.0, 1.0 };
    SettingsSearch search;
    learn (search, x, s, { true, true, false, true, true, true });
    INFO (search.heard().findings.size() << " places");
    CHECK (search.nothingToCorrect());
    for (const auto& p : search.proposals())
        if (p.valid)
        {
            CHECK (p.corrections == 0);
            CHECK (p.bands[2] == s.bands[2]);
            CHECK_FALSE (p.set[2]);
        }
}

TEST_CASE ("LEARN sets De-Ess, air and Restore only where they are needed", "[learn][v06]")
{
    EngineSettings s;
    s.quality = QualityMode::Eco;
    s.mode = ProcessingMode::VocalIntegrity;
    const auto whole = differentSounds (9.0, kFs, false);
    auto advice = [&] (double endHz) {
        auto x = whole;
        if (endHz > 0.0) // everything above removed, linear phase
        {
            constexpr int kHalf = 256;
            const double pi = std::numbers::pi, rate = 2.0 * endHz / kFs;
            std::vector<double> h (2 * kHalf + 1);
            for (int i = -kHalf; i <= kHalf; ++i)
                h[(std::size_t) (i + kHalf)] = rate * (0.42 + 0.5 * std::cos (pi * i / kHalf) + 0.08 * std::cos (2.0 * pi * i / kHalf))
                                               * (i == 0 ? 1.0 : std::sin (pi * rate * i) / (pi * rate * i));
            for (int n = 0; n < (int) x.size(); ++n)
            {
                double y = 0.0;
                for (int k = std::max (0, kHalf + n + 1 - (int) x.size()); k <= std::min (2 * kHalf, n + kHalf); ++k)
                    y += h[(std::size_t) k] * whole[(std::size_t) (n + kHalf - k)];
                x[(std::size_t) n] = (float) y;
            }
        }
        const float* const p[] = { x.data() };
        SettingsSearch search;
        search.prepare (p, 1, (int) x.size(), kFs, s);
        search.predict();
        return search.others();
    };
    // A recording that ends at 8 kHz: Restore, and no air on top of nothing.
    const auto dull = advice (8000.0);
    INFO ("cutoff " << dull.cutoffHz << " Hz, Restore " << dull.restore << ", air " << dull.highAir << ", De-Ess " << dull.deEss);
    CHECK (dull.cutoffHz > 7000.0);
    CHECK (dull.cutoffHz < 9000.0);
    CHECK (dull.restore > 0.5);
    CHECK (dull.highAir < 0.0);
    CHECK (advice (0.0).restore < 0.0);
    // One that ends where hardly anybody hears, as many MP3 files do, is whole.
    const auto file = advice (18500.0);
    INFO ("cutoff " << file.cutoffHz << " Hz");
    CHECK (file.cutoffHz > 17000.0);
    CHECK (file.restore < 0.0);
}

TEST_CASE ("LEARN stops when it is cancelled", "[learn]")
{
    const auto x = harmonicTone (180.0, (int) kFs, kFs, -6.0, 0.2);
    EngineSettings s;
    s.quality = QualityMode::Eco;
    SettingsSearch search;
    const float* p[1] = { x.data() };
    search.prepare (p, 1, (int) x.size(), kFs, s);
    const std::atomic<bool> cancel { true };
    CHECK_FALSE (search.run (2, cancel));
}

TEST_CASE ("The song profile and a reference survive a session, also between versions", "[session]")
{
    SongProfile p;
    for (int i = 0; i < SongProfile::kPoints; ++i)
    {
        p.parts[SongProfile::Linked].narrow[(std::size_t) i] = 0.01f * (float) i;
        p.parts[SongProfile::Low].voice[(std::size_t) i] = 1.0f - 0.005f * (float) i;
        p.floor[(std::size_t) i] = -120.0f + 0.1f * (float) i;
    }
    p.seconds = 123.5; p.hfLevelDb = -42.0; p.voice = 0.75; p.cutoffHz = 15800.0; p.stereoMode = 1; p.keyed = true;
    for (int b = 0; b < LongTermSpectrum::kBands; ++b)
        p.spectrum.db[(std::size_t) b] = -50.0f - (float) b;
    p.spectrum.seconds = 60.0;
    p.spectrum.pauseSeconds = 7.0;
    auto bytes = session::write (p);
    SongProfile q;
    REQUIRE (session::read (bytes.data(), bytes.size(), q));
    CHECK (q.parts[SongProfile::Linked].narrow == p.parts[SongProfile::Linked].narrow);
    CHECK (q.parts[SongProfile::Low].voice == p.parts[SongProfile::Low].voice);
    CHECK (q.floor == p.floor);
    CHECK (q.seconds == p.seconds);
    CHECK (q.voice == p.voice);
    CHECK (q.cutoffHz == p.cutoffHz);
    CHECK (q.stereoMode == 1);
    CHECK (q.keyed);
    CHECK (q.spectrum.db == p.spectrum.db);
    CHECK (q.spectrum.pauseSeconds == 7.0);
    // Unknown blocks (a newer version) are skipped, bytes cut short are refused, other data is not taken for a profile.
    const std::uint8_t extra[] = { 'N', 'E', 'W', '!', 1, 0, 0, 0, 0, 0, 128, 63 };
    bytes.insert (bytes.end(), extra, extra + sizeof (extra));
    CHECK (session::read (bytes.data(), bytes.size(), q));
    CHECK_FALSE (session::read (bytes.data(), bytes.size() - 3, q));
    LongTermSpectrum r;
    CHECK_FALSE (session::read (bytes.data(), bytes.size(), r));
    const auto ref = session::write (p.spectrum);
    REQUIRE (session::read (ref.data(), ref.size(), r));
    CHECK (r.db == p.spectrum.db);
    CHECK (r.seconds == 60.0);
}

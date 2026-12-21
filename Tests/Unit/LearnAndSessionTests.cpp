// LEARN's settings search (ZLS) and the session data of the song profile and the reference.
#include "DSP/Core/MathUtils.h"
#include "Engine/SessionData.h"
#include "Engine/ZLS/SettingsSearch.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <cmath>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
constexpr double kFs = 48000.0;

SettingsSearch::Proposal natural (const std::vector<float>& x, const EngineSettings& s, std::vector<SettingsSearch::Proposal>* all = nullptr)
{
    SettingsSearch search;
    const float* p[1] = { x.data() };
    search.prepare (p, 1, (int) x.size(), kFs, s);
    const std::atomic<bool> cancel { false };
    REQUIRE (search.run (4, cancel));
    if (all != nullptr)
        *all = { search.current(), search.proposals()[0], search.proposals()[1], search.proposals()[2] };
    return search.proposals()[SettingsSearch::Natural];
}
} // namespace

TEST_CASE ("LEARN's proposals are repeatable, ordered and stronger than settings that do little", "[learn]")
{
    // Eco keeps the test short; a resonance of 12 dB at 3 kHz on a harmonic tone, and settings that hardly touch it.
    const auto x = withResonance (harmonicTone (180.0, (int) (2.5 * kFs), kFs, -6.0, 0.2), 3000.0, 12.0, 12.0, kFs);
    EngineSettings s;
    s.quality = QualityMode::Eco;
    s.depth = 0.2;
    s.sensitivity = 0.3;
    std::vector<SettingsSearch::Proposal> a, b;
    natural (x, s, &a);
    natural (x, s, &b);
    for (int i = 0; i < 4; ++i)
    {
        INFO ("proposal " << i << ": removed " << a[(std::size_t) i].removed << ", collateral " << a[(std::size_t) i].collateral << " dB");
        CHECK (a[(std::size_t) i].valid == b[(std::size_t) i].valid);
        CHECK (a[(std::size_t) i].removed == b[(std::size_t) i].removed);
        CHECK (a[(std::size_t) i].values.depth == b[(std::size_t) i].values.depth);
    }
    REQUIRE (a[2].valid);
    CHECK (a[2].removed > a[0].removed + 0.05);
    CHECK (a[2].collateral <= 0.25);
    if (a[1].valid)
        CHECK (a[1].collateral <= a[2].collateral);
    if (a[3].valid)
        CHECK (a[3].removed > a[2].removed);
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

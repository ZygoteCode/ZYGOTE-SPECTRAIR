// The match with a reference recording (ZRM): long-term spectra, the correction curve, its filters.
#include "DSP/Core/MathUtils.h"
#include "DSP/Filtering/Biquad.h"
#include "DSP/Metering/Loudness.h"
#include "Engine/SpectrairEngine.h"
#include "Engine/ZRM/SpectrumAverage.h"
#include "Engine/ZRM/ToneMatch.h"
#include "Support/AllocationCounter.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
constexpr double kFs = 48000.0;

/** Pink noise (Paul Kellet's filter on white noise). */
std::vector<float> pink (int samples, unsigned seed, double amp = 0.05)
{
    const auto w = noise (samples, seed, 1.0);
    std::vector<float> x ((std::size_t) samples);
    double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
    for (int i = 0; i < samples; ++i)
    {
        const double v = w[(std::size_t) i];
        b0 = 0.99886 * b0 + v * 0.0555179; b1 = 0.99332 * b1 + v * 0.0750759; b2 = 0.96900 * b2 + v * 0.1538520;
        b3 = 0.86650 * b3 + v * 0.3104856; b4 = 0.55000 * b4 + v * 0.5329522; b5 = -0.7616 * b5 - v * 0.0168980;
        x[(std::size_t) i] = (float) (amp * (b0 + b1 + b2 + b3 + b4 + b5 + b6 + v * 0.5362));
        b6 = v * 0.115926;
    }
    return x;
}

std::vector<float> shelved (const std::vector<float>& x, double hz, double db)
{
    Biquad f;
    f.design (Biquad::Type::HighShelf, hz, 0.7071, db, kFs);
    std::vector<float> y (x.size());
    for (std::size_t i = 0; i < x.size(); ++i)
        y[i] = (float) f.process (x[i]);
    return y;
}

LongTermSpectrum measure (const std::vector<float>& x)
{
    ReferenceAnalyzer a;
    a.prepare (kFs, 1);
    const float* p[1] = { x.data() };
    a.add (p, (int) x.size());
    LongTermSpectrum s;
    a.result (s);
    return s;
}

double kLoudness (const std::vector<float>& x)
{
    KWeighting k;
    k.prepare (kFs);
    double e = 0.0;
    for (float v : x)
    {
        const double z = k.process (v);
        e += z * z;
    }
    return 10.0 * std::log10 (e / (double) x.size());
}

int band (double hz) { return (int) std::lround (LongTermSpectrum::bandOf (hz)); }
} // namespace

TEST_CASE ("The long-term spectrum of white noise is flat, that of pink noise falls 3 dB per octave", "[match]")
{
    const int n = (int) (10.0 * kFs);
    const auto white = measure (noise (n, 1, 0.1));
    const double expected = 10.0 * std::log10 (4.0 * 0.01 / kFs); // density of the variance against a full-scale sine
    double worst = 0.0, low = 0.0; // below 200 Hz a band holds two or three bins: more scatter
    for (int b = band (100.0); b <= band (16000.0); ++b)
        (b < band (200.0) ? low : worst) = std::max (b < band (200.0) ? low : worst, std::abs (white.db[(std::size_t) b] - expected));
    INFO ("white noise: largest deviation from " << expected << " dB per Hz: " << worst << " dB above 200 Hz, " << low << " dB below");
    CHECK (worst < 0.5);
    CHECK (low < 1.0);
    CHECK (white.seconds > 9.0);

    const auto p = measure (pink (n, 2));
    double sumX = 0.0, sumY = 0.0, sumXX = 0.0, sumXY = 0.0;
    int count = 0;
    for (int b = band (100.0); b <= band (10000.0); ++b)
    {
        const double x = b / 6.0, y = p.db[(std::size_t) b];
        sumX += x; sumY += y; sumXX += x * x; sumXY += x * y; ++count;
    }
    const double slope = (count * sumXY - sumX * sumY) / (count * sumXX - sumX * sumX);
    INFO ("pink noise: " << slope << " dB per octave");
    CHECK (std::abs (slope + 3.0) < 0.3);
}

TEST_CASE ("Pauses and silence do not change the long-term spectrum", "[match]")
{
    // Five seconds of noise, three of digital silence, two of the same noise 50 dB down.
    const auto loud = noise ((int) (5.0 * kFs), 3, 0.1), quiet = noise ((int) (2.0 * kFs), 4, 0.1 * std::pow (10.0, -50.0 / 20.0));
    std::vector<float> x = loud;
    x.insert (x.end(), (std::size_t) (3.0 * kFs), 0.0f);
    x.insert (x.end(), quiet.begin(), quiet.end());
    const auto withPauses = measure (x), alone = measure (loud);
    double worst = 0.0;
    for (int b = band (100.0); b <= band (16000.0); ++b)
        worst = std::max (worst, (double) std::abs (withPauses.db[(std::size_t) b] - alone.db[(std::size_t) b]));
    INFO ("difference " << worst << " dB; programme " << withPauses.seconds << " s, left out " << withPauses.pauseSeconds << " s");
    CHECK (worst < 0.3);
    CHECK (std::abs (withPauses.seconds - alone.seconds) < 0.3);
    CHECK (withPauses.pauseSeconds > 1.5);
    CHECK (std::abs (withPauses.pauseDb[(std::size_t) band (1000.0)] - (alone.db[(std::size_t) band (1000.0)] - 50.0)) < 2.0);
}

TEST_CASE ("The engine measures a song as the file analyser measures a file", "[match]")
{
    const auto x = pink ((int) (8.0 * kFs), 5);
    SpectrairEngine e;
    e.prepare (kFs, 512, 1, QualityMode::Balanced);
    e.setSettings ({});
    e.startSong();
    auto y = x;
    for (int i = 0; i < (int) y.size(); i += 512)
    {
        float* io[1] = { y.data() + i };
        e.process (io, 1, std::min (512, (int) y.size() - i));
    }
    SongProfile song;
    e.captureSong (song);
    const auto file = measure (x);
    double worst = 0.0;
    for (int b = band (100.0); b <= band (10000.0); ++b)
        worst = std::max (worst, (double) std::abs (song.spectrum.db[(std::size_t) b] - file.db[(std::size_t) b]));
    INFO ("largest difference between the two measurements: " << worst << " dB");
    CHECK (worst < 0.3);
}

TEST_CASE ("Matching a copy with a shelf finds the shelf and keeps the loudness", "[match]")
{
    const int n = (int) (10.0 * kFs);
    const auto x = pink (n, 6), r = shelved (pink (n, 7), 3000.0, 6.0);
    const auto curve = designToneMatch (measure (x), measure (r), { 1.0, 12.0 });
    REQUIRE (curve.valid);
    // The shelf without its mean (only the balance counts) against what the filters do.
    Biquad f;
    f.design (Biquad::Type::HighShelf, 3000.0, 0.7071, 6.0, kFs);
    std::vector<double> truth, got;
    for (int b = band (100.0); b <= band (10000.0); ++b)
    {
        const double hz = LongTermSpectrum::hzOf (b);
        truth.push_back (20.0 * std::log10 (f.magnitude (hz, kFs)));
        got.push_back (curve.responseDb (hz) - curve.offsetDb);
    }
    double meanT = 0.0, meanG = 0.0;
    for (std::size_t i = 0; i < truth.size(); ++i) { meanT += truth[i] / truth.size(); meanG += got[i] / got.size(); }
    double worst = 0.0;
    for (std::size_t i = 0; i < truth.size(); ++i)
        worst = std::max (worst, std::abs ((got[i] - meanG) - (truth[i] - meanT)));
    INFO ("largest error of the shape between 100 Hz and 10 kHz: " << worst << " dB");
    CHECK (worst < 1.0);
    // Through the filters: same K-weighted loudness.
    ToneMatchEq eq;
    eq.prepare (kFs);
    eq.setTarget (curve, 0.0);
    auto y = x;
    float* io[1] = { y.data() };
    eq.process (io, 1, (int) y.size());
    INFO ("loudness change " << kLoudness (y) - kLoudness (x) << " dB");
    CHECK (std::abs (kLoudness (y) - kLoudness (x)) < 0.2);
}

TEST_CASE ("The match keeps to its range and amount and leaves alone what it should not touch", "[match]")
{
    LongTermSpectrum song, reference;
    song.seconds = reference.seconds = 30.0;
    for (int b = 0; b < LongTermSpectrum::kBands; ++b)
    {
        const double octave = b / 6.0;
        song.db[(std::size_t) b] = (float) (-60.0 - 3.0 * octave);
        reference.db[(std::size_t) b] = song.db[(std::size_t) b];
    }
    SECTION ("range and amount")
    {
        for (int b = band (2000.0); b < LongTermSpectrum::kBands; ++b) // 10 dB brighter above 2 kHz
            reference.db[(std::size_t) b] += 10.0f;
        const auto full = designToneMatch (song, reference, { 1.0, 4.0 }), half = designToneMatch (song, reference, { 0.5, 4.0 });
        float most = 0.0f;
        for (int b = 0; b < LongTermSpectrum::kBands; ++b)
        {
            most = std::max (most, std::abs (full.wantedDb[(std::size_t) b]));
            CHECK (std::abs (half.wantedDb[(std::size_t) b] - 0.5f * full.wantedDb[(std::size_t) b]) < 1.0e-4f);
        }
        INFO ("largest correction asked for " << most << " dB, range 4 dB");
        CHECK (most <= 4.0f);
        CHECK (most > 3.0f);
        CHECK (full.unsuitable == 0);
    }
    SECTION ("a difference of more than 12 dB is left alone")
    {
        for (int b = band (3000.0); b <= band (5000.0); ++b)
            reference.db[(std::size_t) b] += 25.0f;
        const auto c = designToneMatch (song, reference, { 1.0, 6.0 });
        CHECK (c.unsuitable > 0);
        CHECK (c.wantedDb[(std::size_t) band (4000.0)] <= 0.01f);
    }
    SECTION ("no boost where the song holds little more than its background")
    {
        song.pauseSeconds = 5.0;
        for (int b = 0; b < LongTermSpectrum::kBands; ++b)
            song.pauseDb[(std::size_t) b] = song.db[(std::size_t) b] - (b >= band (5000.0) ? 5.0f : 40.0f);
        for (int b = band (4000.0); b < LongTermSpectrum::kBands; ++b)
            reference.db[(std::size_t) b] += 6.0f;
        const auto c = designToneMatch (song, reference, { 1.0, 6.0 });
        INFO ("asked at 8 kHz " << c.wantedDb[(std::size_t) band (8000.0)] << " dB");
        CHECK (c.wantedDb[(std::size_t) band (8000.0)] <= 0.05f);
    }
    SECTION ("the same balance asks for nothing")
    {
        const auto c = designToneMatch (song, reference, { 1.0, 6.0 });
        for (int j = 0; j < ToneMatchCurve::kBells; ++j)
            CHECK (std::abs (c.bellDb[(std::size_t) j]) < 1.0e-3f);
        CHECK (std::abs (c.offsetDb) < 1.0e-3);
    }
}

TEST_CASE ("The match filters do what the curve says, without latency and without allocations", "[match][realtime]")
{
    LongTermSpectrum song, reference;
    song.seconds = reference.seconds = 30.0;
    for (int b = 0; b < LongTermSpectrum::kBands; ++b)
    {
        song.db[(std::size_t) b] = (float) (-60.0 - 0.5 * b);
        reference.db[(std::size_t) b] = song.db[(std::size_t) b] + (float) (3.0 * std::sin (b / 6.0));
    }
    const auto curve = designToneMatch (song, reference, { 1.0, 6.0 });
    ToneMatchEq eq;
    eq.prepare (kFs);
    SECTION ("response at single tones")
    {
        eq.setTarget (curve, 0.0);
        for (double hz : { 60.0, 250.0, 1000.0, 3000.0, 9000.0 })
        {
            auto x = sine (hz, (int) kFs, kFs, 0.3);
            auto y = x;
            eq.reset();
            float* io[1] = { y.data() };
            eq.process (io, 1, (int) y.size());
            double px = 0.0, py = 0.0;
            for (std::size_t i = y.size() / 2; i < y.size(); ++i) { px += (double) x[i] * x[i]; py += (double) y[i] * y[i]; }
            INFO (hz << " Hz: measured " << 10.0 * std::log10 (py / px) << " dB, curve " << curve.responseDb (hz) << " dB");
            CHECK (std::abs (10.0 * std::log10 (py / px) - curve.responseDb (hz)) < 0.05);
        }
    }
    SECTION ("no latency, the same result for any block size, no allocations")
    {
        std::vector<float> impulse ((std::size_t) 4096, 0.0f);
        impulse[0] = 1.0f;
        auto a = impulse, b = impulse;
        ToneMatchEq other;
        other.prepare (kFs);
        ScopedAllocationCounter counter;
        eq.setTarget (curve, 0.0);
        other.setTarget (curve, 0.0);
        for (int i = 0; i < 4096; i += 64) { float* io[1] = { a.data() + i }; eq.process (io, 1, 64); }
        for (int i = 0; i < 4096; i += 1000) { float* io[1] = { b.data() + i }; other.process (io, 1, std::min (1000, 4096 - i)); }
        const auto allocations = counter.allocations();
        CHECK (allocations == 0);
        CHECK (a == b);
        CHECK (std::abs (a[0]) > 0.3f); // minimum phase: most of the impulse comes out at once
    }
    SECTION ("a new curve is reached within the ramp, and nothing is applied when flat")
    {
        eq.setTarget (curve, 0.0);
        eq.setTarget (ToneMatchCurve {}, 0.5);
        auto x = sine (1000.0, (int) kFs, kFs, 0.3);
        auto y = x;
        float* io[1] = { y.data() };
        eq.process (io, 1, (int) y.size());
        CHECK (! eq.active());
        for (std::size_t i = (std::size_t) (0.6 * kFs); i < y.size(); ++i)
            REQUIRE (y[i] == x[i]); // bypassed, bit for bit
    }
}

// User controls of v0.2: bands, tilted Max Cut, band listen, loudness, learn, Mid/Side balance, limiter.
#include "DSP/Core/MathUtils.h"
#include "DSP/Dynamics/TruePeakLimiter.h"
#include "DSP/Metering/Loudness.h"
#include "Engine/SpectrairEngine.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <random>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
EngineSettings control()
{
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6; s.deEss = 0.0;
    return s;
}

using Stereo = std::vector<std::vector<float>>;
Stereo process (SpectrairEngine& e, Stereo x, double fs, const EngineSettings& s, int block = 512)
{
    const int channels = (int) x.size(), n = (int) x[0].size();
    e.prepare (fs, block, channels, s.quality, s.limiter);
    e.setSettings (s);
    for (int pos = 0; pos < n; pos += block)
    {
        float* io[2] = { x[0].data() + pos, channels > 1 ? x[1].data() + pos : nullptr };
        e.process (io, channels, std::min (block, n - pos));
    }
    return x;
}
std::vector<float> mono (const std::vector<float>& x, double fs, const EngineSettings& s)
{
    SpectrairEngine e;
    return process (e, { x }, fs, s)[0];
}
} // namespace

TEST_CASE ("Loudness follows ITU-R BS.1770 on the EBU Tech 3341 signals", "[metering][loudness]")
{
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    auto measure = [&] (std::initializer_list<std::pair<double, double>> parts, LoudnessMeter& m) {
        m.prepare (fs);
        double phase = 0.0;
        for (const auto& [seconds, db] : parts)
            for (int i = 0; i < (int) (seconds * fs); ++i)
            {
                const float v = (float) (dbToGain (db) * std::sin (phase));
                phase += 2.0 * kPi * 1000.0 / fs;
                const float frame[2] = { v, v };
                m.process (frame, 2);
            }
    };
    LoudnessMeter m;
    measure ({ { 20.0, -23.0 } }, m); // case 1: M, S and I = -23.0 +-0.1 LUFS
    INFO (fs << " Hz, case 1: M " << m.momentaryLufs() << " S " << m.shortTermLufs() << " I " << m.integratedLufs());
    CHECK (std::abs (m.momentaryLufs() + 23.0) < 0.1);
    CHECK (std::abs (m.shortTermLufs() + 23.0) < 0.1);
    CHECK (std::abs (m.integratedLufs() + 23.0) < 0.1);
    measure ({ { 10.0, -36.0 }, { 60.0, -23.0 }, { 10.0, -36.0 } }, m); // case 3: relative gate
    INFO ("case 3: I " << m.integratedLufs());
    CHECK (std::abs (m.integratedLufs() + 23.0) < 0.1);
    measure ({ { 10.0, -72.0 }, { 10.0, -36.0 }, { 60.0, -23.0 }, { 10.0, -36.0 }, { 10.0, -72.0 } }, m); // case 4: absolute gate too
    INFO ("case 4: I " << m.integratedLufs());
    CHECK (std::abs (m.integratedLufs() + 23.0) < 0.1);
}

TEST_CASE ("The true-peak detector sees peaks between the samples", "[metering][truepeak]")
{
    // fs/4 with 45 degrees of phase: samples at 0.707, true peak 1.0 (BS.1770 Annex 2: at 4x at most -0.69 dB).
    TruePeakDetector d;
    d.prepare();
    float peak = 0.0f, sample = 0.0f;
    for (int i = 0; i < 400; ++i)
    {
        const float x = (float) std::sin (0.5 * kPi * i + 0.25 * kPi);
        const float p = d.process (x);
        sample = std::max (sample, std::abs (x));
        if (i > 40) peak = std::max (peak, p);
    }
    INFO ("sample peak " << gainToDb (sample) << " dB, true peak " << gainToDb (peak) << " dB");
    CHECK (std::abs (gainToDb (sample) + 3.01) < 0.05);
    CHECK (std::abs (gainToDb (peak)) < 0.3);
}

TEST_CASE ("The limiter keeps the true peak below the ceiling and is a pure delay below it", "[limiter]")
{
    const double fs = 48000.0;
    const int n = (int) (2.0 * fs);
    TruePeakLimiter limiter;
    limiter.prepare (fs, 2);
    const int latency = limiter.latencySamples();
    const double ceiling = dbToGain (-1.0);
    std::mt19937 rng (3);
    std::normal_distribution<double> g (0.0, 1.0);
    TruePeakDetector check[2];
    for (auto& c : check) c.prepare();
    std::vector<float> in ((std::size_t) n);
    float peak = 0.0f, worstDelayError = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        // Quiet noise, then loud bursts with isolated clicks, up to about +12 dBFS.
        const bool loud = i > n / 2 && (i / 2400) % 3 == 0;
        double v = 0.05 * g (rng) + (loud ? 1.2 * std::sin (0.5 * kPi * i + 0.7) + 0.6 * g (rng) : 0.0);
        if (i > n / 2 && i % 7001 == 0) v += 4.0;
        in[(std::size_t) i] = (float) v;
        float frame[2] = { (float) v, (float) (0.5 * v) };
        limiter.process (frame, 2, ceiling);
        for (int c = 0; c < 2; ++c)
            peak = std::max (peak, check[c].process (frame[c]));
        if (i >= latency && i < n / 2)
            worstDelayError = std::max (worstDelayError, std::abs (frame[0] - in[(std::size_t) (i - latency)]));
    }
    INFO ("true peak " << gainToDb (peak) << " dB, latency " << latency << ", below the ceiling: worst error " << worstDelayError);
    CHECK (gainToDb (peak) < -1.0 + 0.1);
    CHECK (worstDelayError < 1.0e-6f);
    for (float x : { 0.1f, 0.6f, 0.9f, 3.0f, -50.0f })
        CHECK (std::abs (TruePeakLimiter::softClip (x, ceiling)) <= (float) ceiling + 1.0e-6f);
    CHECK (TruePeakLimiter::softClip (0.5f, ceiling) == 0.5f);
}

TEST_CASE ("Bands change the detection and the cut only around their frequency", "[controls][bands]")
{
    const double fs = 48000.0;
    const int n = (int) (3.0 * fs), start = (int) (1.5 * fs);
    const auto x = withResonance (withResonance (harmonicTone (200.0, n, fs, -6.0, 0.3), 3000.0, 12.0, 15.0, fs), 1000.0, 12.0, 12.0, fs);
    auto cut = [&] (const EngineSettings& s, double f) { return levelAt (mono (x, fs, s), start, f, fs) - levelAt (x, start, f, fs); };
    auto plain = control();
    plain.spectralBudget = 1.0; // the budget couples distant regions on purpose; not what is tested here
    const double c1 = cut (plain, 1000.0), c3 = cut (plain, 3000.0);
    auto off = plain;
    off.bands[2] = { true, 3000.0, 0.0, 0.0, 0.8, 1.0, 1.0 };       // depth 0 around 3 kHz
    auto more = plain;
    more.sensitivity = 0.0;
    const double weak3 = cut (more, 3000.0);
    more.bands[0] = { true, 3000.0, 7.5, 1.0, 0.8, 1.0, 1.0 };      // 7.5 dB more sensitive around 3 kHz
    INFO ("plain: 1 kHz " << c1 << ", 3 kHz " << c3 << " dB; depth 0 at 3 kHz: " << cut (off, 1000.0) << ", " << cut (off, 3000.0)
          << " dB; low sensitivity 3 kHz " << weak3 << " -> with a sensitive band " << cut (more, 3000.0) << " dB");
    CHECK (c1 < -2.0);
    CHECK (c3 < -2.0);
    CHECK (std::abs (cut (off, 3000.0)) < 0.2);
    CHECK (std::abs (cut (off, 1000.0) - c1) < 0.2);
    CHECK (cut (more, 3000.0) < weak3 - 1.5);
    CHECK (std::abs (cut (more, 1000.0) - cut ([&] { auto s = plain; s.sensitivity = 0.0; return s; }(), 1000.0)) < 0.2);
}

TEST_CASE ("Band attack and release scale the smoothing times", "[controls][bands]")
{
    EngineSettings s;
    s.bands[1] = { true, 4000.0, 0.0, 1.0, 1.0, 0.25, 4.0 };
    BandCurves c;
    const double df = 48000.0 / 2048;
    c.prepare (1025, df);
    REQUIRE (c.update (s));
    REQUIRE_FALSE (c.update (s)); // unchanged: nothing to do
    const int k4 = (int) std::lround (4000.0 / df), k500 = (int) std::lround (500.0 / df);
    CHECK (std::abs (c.attackScale()[k4] - 0.25f) < 0.01f);
    CHECK (std::abs (c.releaseScale()[k4] - 4.0f) < 0.05f);
    CHECK (std::abs (c.attackScale()[k500] - 1.0f) < 0.01f);
    GainSmoother g;
    g.prepare (1025, 48000.0, 2048, 512);
    g.setTimes (60.0, 60.0, c.attackScale(), c.releaseScale(), true);
    std::vector<float> target (1025, 6.0f);
    const float* y = g.process (target.data(), 1.0e6);
    INFO ("first frame of a 6 dB step: 4 kHz " << y[k4] << " dB, 12 kHz " << y[512] << " dB");
    CHECK (y[k4] > y[512] + 0.5f); // faster although the plain law is slower at 4 kHz than at 12 kHz
}

TEST_CASE ("The tilted Max Cut limits lows and highs differently and is never exceeded", "[controls][maxcut]")
{
    const double fs = 48000.0;
    const int n = (int) (3.0 * fs);
    const auto x = withResonance (withResonance (harmonicTone (200.0, n, fs, -6.0, 0.3), 8000.0, 18.0, 12.0, fs), 600.0, 18.0, 10.0, fs);
    auto s = control();
    s.sensitivity = 1.0; s.characterPreservation = 0.0; s.maxCutDb = 4.0; s.maxCutTiltDbPerOct = 1.0; // 3.3 dB at 600 Hz, 7 dB at 8 kHz
    SpectrairEngine e;
    process (e, { x }, fs, s);
    const float* r = e.displayReductionDb();
    float low = 0.0f, high = 0.0f, excess = -100.0f;
    for (int k = 1; k < e.numBins(); ++k)
    {
        const double f = k * fs / e.fftSize();
        const double limit = std::clamp (4.0 + std::log2 (f / 1000.0), 0.0, 24.0);
        excess = std::max (excess, r[k] - (float) limit);
        if (std::abs (f - 600.0) < 60.0) low = std::max (low, r[k]);
        if (std::abs (f - 8000.0) < 300.0) high = std::max (high, r[k]);
    }
    INFO ("cut at 600 Hz " << low << " dB, at 8 kHz " << high << " dB, largest excess over the limit " << excess);
    CHECK (high > low + 1.5f);
    CHECK (excess < 0.05f);
}

TEST_CASE ("Band listen outputs only what is removed inside the band", "[controls][listen]")
{
    const double fs = 48000.0;
    const int n = (int) (3.0 * fs), start = (int) (1.5 * fs);
    const auto x = withResonance (withResonance (harmonicTone (200.0, n, fs, -6.0, 0.3), 3000.0, 12.0, 15.0, fs), 1000.0, 12.0, 12.0, fs);
    auto s = control();
    const auto normal = mono (x, fs, s);
    s.bands[3].hz = 3000.0; s.bands[3].widthOct = 0.7; s.listenBand = 4; // the band need not be switched on
    const auto heard = mono (x, fs, s);
    const double gain = dbToGain (levelAt (normal, start, 3000.0, fs) - levelAt (x, start, 3000.0, fs));
    const double expected = levelAt (x, start, 3000.0, fs) + gainToDb (1.0 - gain);
    INFO ("3 kHz: heard " << levelAt (heard, start, 3000.0, fs) << " dB, removed " << expected << " dB; 1 kHz heard " << levelAt (heard, start, 1000.0, fs) << " dB");
    CHECK (std::abs (levelAt (heard, start, 3000.0, fs) - expected) < 0.5);
    CHECK (levelAt (heard, start, 1000.0, fs) < levelAt (x, start, 1000.0, fs) - 50.0);
}

TEST_CASE ("Gain match works at equal loudness", "[controls][gainmatch]")
{
    // A loud 3 kHz resonance over a strong 22 Hz sine: cutting it lowers the loudness while the energy, mostly
    // bass, hardly changes. Matching energies would leave the output quieter by about the unmatched difference.
    const double fs = 48000.0;
    const int n = (int) (12.0 * fs);
    auto x = withResonance (harmonicTone (200.0, n, fs, -4.0, 0.08), 3000.0, 20.0, 12.0, fs);
    const auto bass = sine (22.0, n, fs, 0.5);
    for (int i = 0; i < n; ++i) x[(std::size_t) i] += bass[(std::size_t) i];
    auto s = control();
    s.maxCutDb = 24.0; s.spectralBudget = 1.0;
    auto difference = [&] (bool match) {
        s.gainMatch = match;
        SpectrairEngine e;
        process (e, { x }, fs, s);
        return e.outputLoudness().shortTermLufs() - e.inputLoudness().shortTermLufs();
    };
    const double matched = difference (true), free = difference (false);
    INFO ("output - input loudness: matched " << matched << " LU, not matched " << free << " LU");
    CHECK (std::abs (matched) < 0.05);
    CHECK (free < -0.5);
}

TEST_CASE ("Mid/Side balance sends air to the sides only", "[controls][ms]")
{
    const double fs = 48000.0;
    const int n = (int) (3.0 * fs), start = (int) (1.5 * fs);
    const auto mid = harmonicTone (220.0, n, fs, -3.0, 0.2), side = harmonicTone (315.0, n, fs, -3.0, 0.1);
    Stereo x (2, std::vector<float> ((std::size_t) n));
    for (int i = 0; i < n; ++i)
    {
        x[0][(std::size_t) i] = mid[(std::size_t) i] + side[(std::size_t) i];
        x[1][(std::size_t) i] = mid[(std::size_t) i] - side[(std::size_t) i];
    }
    EngineSettings s;
    s.mode = ProcessingMode::SpectralEnhance;
    s.highAir = 1.0; s.midAir = 1.0; s.stereo = StereoMode::MidSide; s.msAir = 1.0; s.spectralBudget = 1.0;
    SpectrairEngine e;
    const auto y = process (e, x, fs, s);
    auto part = [&] (const Stereo& v, double sign) {
        std::vector<float> m ((std::size_t) n);
        for (int i = 0; i < n; ++i) m[(std::size_t) i] = 0.5f * (v[0][(std::size_t) i] + (float) sign * v[1][(std::size_t) i]);
        return m;
    };
    const double fm = 220.0 * 40, fsd = 315.0 * 28; // 8.8 kHz partials of the mid and of the side
    const double dm = levelAt (part (y, 1.0), start, fm, fs) - levelAt (part (x, 1.0), start, fm, fs);
    const double ds = levelAt (part (y, -1.0), start, fsd, fs) - levelAt (part (x, -1.0), start, fsd, fs);
    INFO ("lift at 8.8 kHz: mid " << dm << " dB, side " << ds << " dB");
    CHECK (std::abs (dm) < 0.05);
    CHECK (ds > 0.2);
}

TEST_CASE ("Learn proposes more depth where resonances stick out, and always the same", "[controls][learn]")
{
    const double fs = 48000.0;
    const int n = (int) (5.0 * fs);
    const auto tone = harmonicTone (180.0, n, fs, -6.0, 0.3);
    auto learn = [&] (const std::vector<float>& x) {
        EngineSettings s;
        SpectrairEngine e;
        e.prepare (fs, 512, 1, s.quality);
        e.setSettings (s);
        e.learn().start (4.0, fs / e.hopSize());
        auto y = x;
        for (int pos = 0; pos < n; pos += 512)
        {
            float* io[1] = { y.data() + pos };
            e.process (io, 1, std::min (512, n - pos));
        }
        REQUIRE (e.learn().finished());
        return e.learn().suggest (0.0);
    };
    const auto clean = learn (tone), harsh = learn (withResonance (withResonance (tone, 2900.0, 14.0, 15.0, fs), 900.0, 12.0, 12.0, fs)), again = learn (tone);
    INFO ("clean: depth " << clean.depth << " sensitivity " << clean.sensitivity << " (strongest " << clean.strongest << " dB); resonant: depth "
          << harsh.depth << " sensitivity " << harsh.sensitivity << " (strongest " << harsh.strongest << " dB)");
    CHECK (clean.valid);
    CHECK (harsh.depth > clean.depth + 0.1);
    CHECK (harsh.strongest > clean.strongest + 5.0);
    CHECK (clean.depth == again.depth);
    CHECK (clean.sensitivity == again.sensitivity);
}

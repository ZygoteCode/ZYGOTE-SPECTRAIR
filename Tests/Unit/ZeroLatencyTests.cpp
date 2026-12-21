// The Zero Latency mode: filters that follow the analysis (DynamicBank), and the monitor modes on both paths.
#include "DSP/Core/MathUtils.h"
#include "Engine/SpectrairEngine.h"
#include "Engine/ZRCS/DynamicBank.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <random>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
constexpr double kFs = 48000.0;

std::vector<float> run (const std::vector<float>& x, const EngineSettings& s, int block = 480)
{
    SpectrairEngine e;
    e.prepare (kFs, block, 1, s.quality, s.limiter);
    e.setSettings (s);
    auto y = x;
    for (int i = 0; i < (int) y.size(); i += block)
    {
        float* io[1] = { y.data() + i };
        e.process (io, 1, std::min (block, (int) y.size() - i));
    }
    return y;
}
} // namespace

TEST_CASE ("The filter bank follows a curve with many peaks", "[zero][bank]")
{
    const int bins = 1025, hop = 512;
    const double df = kFs / 2048.0;
    const int peaks = GENERATE (1, 4, 8, 12);
    std::mt19937 rng ((unsigned) peaks);
    std::uniform_real_distribution<double> u (0.0, 1.0);
    std::vector<float> cut ((std::size_t) bins, 0.0f), lift ((std::size_t) bins, 0.0f), realised ((std::size_t) bins);
    std::vector<double> centres;
    for (int p = 0; p < peaks; ++p)
    {
        const double hz = 150.0 * std::pow (12000.0 / 150.0, (p + 0.2 + 0.6 * u (rng)) / peaks), depth = 1.0 + 8.0 * u (rng);
        const double oct = std::max (0.10 + 0.25 * u (rng), 3.0 * df / hz); // no narrower than the analysis can draw
        centres.push_back (hz);
        for (int k = 1; k < bins; ++k)
        {
            const double z = std::log2 (k * df / hz) / (oct / 2.355);
            cut[(std::size_t) k] += (float) (depth * std::exp (-0.5 * z * z));
        }
    }
    DynamicBank bank;
    bank.prepare (bins, kFs, df, hop);
    std::vector<float> x ((std::size_t) hop), y ((std::size_t) hop);
    const float* in[1] { x.data() };
    float* out[1] { y.data() };
    for (int frame = 0; frame < 30; ++frame)
    {
        bank.update (0, cut.data(), lift.data(), realised.data());
        bank.process (in, out, nullptr, 1, hop);
    }
    double sum = 0.0, worst = 0.0;
    int count = 0;
    for (int k = 3; k < 700; ++k)
    {
        const double d = realised[(std::size_t) k] - cut[(std::size_t) k];
        sum += d * d;
        worst = std::max (worst, std::abs (d));
        ++count;
    }
    INFO (peaks << " peaks: fit error " << std::sqrt (sum / count) << " dB RMS, worst " << worst << " dB, bells " << bank.bellsInUse (0));
    CHECK (std::sqrt (sum / count) < (peaks <= 8 ? 0.3 : 0.65)); // twelve peaks: as many as there are bells
    CHECK (worst < 1.6);
    CHECK (bank.bellsInUse (0) <= DynamicBank::kBells);

    // What the filters do to a tone is what the fit says they do.
    for (double hz : centres)
    {
        const int k = (int) std::lround (hz / df), n = 96 * hop;
        double pin = 0.0, pout = 0.0, phase = 0.0;
        for (int at = 0; at < n; at += hop)
        {
            for (auto& v : x) { v = (float) (0.3 * std::sin (phase)); phase += kTwoPi * k * df / kFs; }
            bank.update (0, cut.data(), lift.data(), realised.data());
            bank.process (in, out, nullptr, 1, hop);
            if (at >= n / 2)
                for (int i = 0; i < hop; ++i) { pin += (double) x[(std::size_t) i] * x[(std::size_t) i]; pout += (double) y[(std::size_t) i] * y[(std::size_t) i]; }
        }
        INFO (k * df << " Hz: asked " << cut[(std::size_t) k] << " dB, fitted " << realised[(std::size_t) k] << " dB, measured " << 10.0 * std::log10 (pin / pout) << " dB");
        CHECK (std::abs (10.0 * std::log10 (pin / pout) - realised[(std::size_t) k]) < 0.1);
    }
}

TEST_CASE ("Moving gains of the filter bank leave no audible sidebands", "[zero][bank]")
{
    const int bins = 1025, hop = 512, frames = 200;
    const double df = kFs / 2048.0;
    std::vector<float> cut ((std::size_t) bins), lift ((std::size_t) bins, 0.0f), realised ((std::size_t) bins), x ((std::size_t) hop), y ((std::size_t) hop), all;
    DynamicBank bank;
    bank.prepare (bins, kFs, df, hop);
    const float* in[1] { x.data() };
    float* out[1] { y.data() };
    long long t = 0;
    for (int f = 0; f < frames; ++f)
    {
        // The cut swings between 0 and 6 dB within three frames, as fast as the smoother of the engine lets it.
        const double depth = 3.0 - 3.0 * std::cos (kTwoPi * f / 12.0);
        for (int k = 0; k < bins; ++k)
        {
            const double z = (k * df - 3000.0) / 150.0;
            cut[(std::size_t) k] = (float) (depth * std::exp (-0.5 * z * z));
        }
        bank.update (0, cut.data(), lift.data(), realised.data());
        for (auto& v : x) v = (float) (0.5 * std::sin (kTwoPi * 3000.0 * (double) t++ / kFs));
        bank.process (in, out, nullptr, 1, hop);
        all.insert (all.end(), y.begin(), y.end());
    }
    // Everything further than 300 Hz from the tone.
    double tone = 0.0, away = 0.0;
    const int n = 65536, start = (int) all.size() - n;
    for (double hz : { 3000.0 }) tone = levelAt (all, start, hz, kFs);
    away = -300.0;
    for (double hz = 500.0; hz < 12000.0; hz += 50.0)
        if (std::abs (hz - 3000.0) > 300.0)
            away = std::max (away, levelAt (all, start, hz, kFs));
    INFO ("tone " << tone << " dB, strongest component away from it " << away << " dB");
    CHECK (away < tone - 70.0);
}

TEST_CASE ("Zero Latency reduces a resonance without delaying the signal", "[zero][engine]")
{
    const int n = (int) (4.0 * kFs), start = (int) (2.0 * kFs);
    const auto tone = harmonicTone (200.0, n, kFs, -6.0, 0.3);
    const auto x = withResonance (tone, 3000.0, 12.0, 15.0, kFs);
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6; s.quality = QualityMode::ZeroLatency;
    const auto y = run (x, s);
    const double at = levelAt (y, start, 3000.0, kFs) - levelAt (x, start, 3000.0, kFs);
    INFO ("change at the resonance " << at << " dB");
    CHECK (at < -5.0);
    for (double f : { 400.0, 1000.0, 2000.0, 5000.0, 8000.0 })
        CHECK (std::abs (levelAt (y, start, f, kFs) - levelAt (x, start, f, kFs)) < 0.5);
    // Correlation with the input peaks at lag 0.
    auto correlation = [&] (int lag) {
        double sum = 0.0;
        for (int i = start; i < start + 24000; ++i) sum += (double) y[(std::size_t) (i + lag)] * x[(std::size_t) i];
        return sum;
    };
    for (int lag : { -2, -1, 1, 2 })
        CHECK (correlation (0) > correlation (lag));
    // An impulse comes out at once.
    std::vector<float> impulse ((std::size_t) n, 0.0f);
    std::copy (x.begin(), x.end(), impulse.begin());
    impulse[(std::size_t) start] += 0.5f;
    const auto z = run (impulse, s);
    CHECK (std::abs ((z[(std::size_t) start] - y[(std::size_t) start]) - 0.5f) < 0.05f);
    for (int i = start - 100; i < start; ++i)
        REQUIRE (z[(std::size_t) i] == y[(std::size_t) i]);
}

TEST_CASE ("The monitor modes add up to the output, harmonics included", "[monitor][engine]")
{
    const int n = (int) (3.0 * kFs), start = (int) (1.5 * kFs);
    const auto x = withResonance (harmonicTone (200.0, n, kFs, -6.0, 0.3), 3000.0, 12.0, 15.0, kFs);
    EngineSettings s;
    s.quality = GENERATE (QualityMode::Balanced, QualityMode::ZeroLatency);
    s.depth = 0.8; s.sensitivity = 0.6; s.midAir = 0.6; s.highAir = 0.6; s.harmonicDensity = 0.7; s.spectralBudget = 1.0;
    const auto output = run (x, s);
    s.monitor = MonitorMode::EnhancementOnly;
    const auto added = run (x, s);
    s.monitor = MonitorMode::ReductionOnly;
    const auto removed = run (x, s);
    const int lat = SpectrairEngine::latencyFor (s.quality, kFs);
    double worst = 0.0, peak = 0.0;
    for (int i = start; i < n; ++i)
    {
        const double sum = x[(std::size_t) (i - lat)] - removed[(std::size_t) i] + added[(std::size_t) i];
        worst = std::max (worst, std::abs (sum - output[(std::size_t) i]));
        peak = std::max (peak, (double) std::abs (added[(std::size_t) i]));
    }
    INFO ("quality " << (int) s.quality << ": input - removed + added differs from the output by " << worst << ", added peak " << peak);
    CHECK (peak > 1.0e-3);
    CHECK (worst < 2.0e-5);
}

// The Zero Latency mode: filters that follow the analysis (DynamicBank), and the monitor modes on both paths.
#include "DSP/Core/MathUtils.h"
#include "Engine/SpectrairEngine.h"
#include "DSP/Filtering/Biquad.h"
#include "Engine/ZRCS/DynamicBank.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <complex>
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

/** Plucked harmonic notes of 0.35 s at different pitches, 1.2 s apart, a fixed +12 dB resonance at hz on all of them;
    in the pauses hiss at -75 dBFS or digital silence. */
std::vector<float> notesWithPauses (double hz, bool hiss, std::vector<int>& onsets)
{
    const int length = (int) (0.35 * kFs), step = (int) (1.55 * kFs), count = 10;
    std::vector<float> x ((std::size_t) (count * step + (int) (0.2 * kFs)), 0.0f);
    for (int i = 0; i < count; ++i)
    {
        const int at = (int) (0.1 * kFs) + i * step;
        onsets.push_back (at);
        const double f0 = 110.0 * std::pow (2.0, (i * 5 % 13) / 12.0);
        for (int j = 0; j < length; ++j)
        {
            const double t = j / kFs, envelope = std::min (1.0, t / 0.003) * std::exp (-t / 0.5) * std::min (1.0, (0.35 - t) / 0.02);
            double v = 0.0;
            for (int h = 1; h * f0 < 16000.0; ++h)
                v += std::sin (kTwoPi * h * f0 * t + 1.7 * h) / h;
            x[(std::size_t) (at + j)] = (float) (0.08 * envelope * v);
        }
    }
    auto y = withResonance (x, hz, 12.0, 12.0, kFs);
    if (hiss)
    {
        const auto n = noise ((int) y.size(), 11, 1.8e-4);
        for (std::size_t i = 0; i < y.size(); ++i)
            y[i] += n[i];
    }
    return y;
}

/** Change of the energy around hz (dB) from `from` to `to` seconds after the onsets of the second half of the notes. */
double changeAfterOnsets (const std::vector<float>& x, const std::vector<float>& y, double hz, const std::vector<int>& onsets, double from, double to)
{
    Biquad a, b;
    a.design (Biquad::Type::BandPass, hz, 8.0, 0.0, kFs);
    b.design (Biquad::Type::BandPass, hz, 8.0, 0.0, kFs);
    std::vector<double> ex (x.size()), ey (y.size());
    for (std::size_t i = 0; i < x.size(); ++i)
    {
        const double u = a.process (x[i]), v = b.process (y[i]);
        ex[i] = u * u;
        ey[i] = v * v;
    }
    double sx = 0.0, sy = 0.0;
    for (std::size_t o = onsets.size() / 2; o < onsets.size(); ++o)
        for (int i = onsets[o] + (int) (from * kFs); i < onsets[o] + (int) (to * kFs); ++i)
        {
            sx += ex[(std::size_t) i];
            sy += ey[(std::size_t) i];
        }
    return 10.0 * std::log10 (sy / sx);
}

/** Level of one partial over 8 ms around a sample (Hann window), dB. */
double partialDb (const std::vector<float>& x, int centre, double hz)
{
    const int half = (int) (0.004 * kFs);
    std::complex<double> sum;
    for (int i = -half; i < half; ++i)
    {
        const double w = 0.5 + 0.5 * std::cos (kPi * i / half);
        sum += w * (double) x[(std::size_t) (centre + i)] * std::polar (1.0, -kTwoPi * hz * (centre + i) / kFs);
    }
    return 20.0 * std::log10 (std::abs (sum) + 1.0e-12);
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

TEST_CASE ("Zero Latency: a known resonance waits in the filter for the next note", "[zero][engine]")
{
    // The analysis is half a window behind the sound: without help, a note after a pause would be cut only from about
    // 30 ms on. What the past notes have shown stays in the filters, in hiss as in digital silence.
    const bool hiss = GENERATE (true, false);
    std::vector<int> onsets;
    const auto x = notesWithPauses (3000.0, hiss, onsets);
    EngineSettings s;
    s.quality = QualityMode::ZeroLatency;
    s.depth = 0.8;
    const auto y = run (x, s);
    const double first = changeAfterOnsets (x, y, 3000.0, onsets, 0.0, 0.01), soon = changeAfterOnsets (x, y, 3000.0, onsets, 0.01, 0.03),
                 settled = changeAfterOnsets (x, y, 3000.0, onsets, 0.2, 0.33);
    INFO ((hiss ? "hiss" : "digital silence") << " in the pauses: change in the first 10 ms " << first << " dB, 10-30 ms " << soon << " dB, settled " << settled << " dB");
    CHECK (settled < -2.0);
    CHECK (first < 0.4 * settled);
    CHECK (soon < 0.55 * settled);
}

TEST_CASE ("Zero Latency: a strong new resonance is cut within about 20 ms", "[zero][engine]")
{
    // The 15th partial of a steady 200 Hz tone rises by 20 dB at once. A short second analysis reports it until the
    // long one has caught up.
    const int n = (int) (3.0 * kFs), t0 = (int) (2.0 * kFs);
    auto x = harmonicTone (200.0, n, kFs, -6.0, 0.3);
    std::complex<double> partial;
    for (int i = 0; i < t0; ++i)
        partial += (double) x[(std::size_t) i] * std::polar (1.0, -kTwoPi * 3000.0 * i / kFs);
    partial *= 2.0 / t0;
    for (int i = t0; i < n; ++i)
        x[(std::size_t) i] += (float) (9.0 * std::real (partial * std::polar (1.0, kTwoPi * 3000.0 * i / kFs)));
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6; s.selectivity = 0.3; s.quality = QualityMode::ZeroLatency;
    const auto y = run (x, s, 256);
    auto change = [&] (double ms) { const int at = t0 + (int) (ms * 1.0e-3 * kFs); return partialDb (y, at, 3000.0) - partialDb (x, at, 3000.0); };
    INFO ("cut 20 ms after the rise " << change (20.0) << " dB, 150 ms after it " << change (150.0) << " dB");
    CHECK (change (150.0) < -3.0);
    CHECK (change (20.0) < 0.4 * change (150.0));
}

TEST_CASE ("Zero Latency: the short analysis leaves noise alone", "[zero][engine]")
{
    // One frame of noise in 1024 points looks as tonal as a voice: only clear peaks may count there.
    const int n = (int) (5.0 * kFs), start = (int) (1.0 * kFs);
    const auto x = noise (n, 5, 0.1);
    EngineSettings s;
    s.quality = QualityMode::ZeroLatency;
    s.depth = 1.0;
    const auto y = run (x, s);
    double worst = 0.0;
    for (double hz = 400.0; hz < 16000.0; hz *= 1.1)
        worst = std::max (worst, std::abs (levelAt (y, start, hz, kFs, 0.05 * hz) - levelAt (x, start, hz, kFs, 0.05 * hz)));
    INFO ("largest change of white noise in 10 % bands: " << worst << " dB");
    CHECK (worst < 0.3);
}

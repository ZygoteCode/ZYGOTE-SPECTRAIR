// v0.5: De-Ess by the sibilant share, noise-confirmed resonances on voices, Deep Range, the air above 7 kHz, Mid Air Focus.
#include "DSP/Core/Fft.h"
#include "DSP/Filtering/Biquad.h"
#include "Engine/SpectrairEngine.h"
#include "Engine/ZAPE/SpectralAnalyzer.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <complex>
#include <memory>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
constexpr double kFs = 48000.0;

std::vector<float> runEngine (const std::vector<float>& x, const EngineSettings& s)
{
    auto e = std::make_unique<SpectrairEngine>();
    e->prepare (kFs, 512, 1, s.quality, s.limiter);
    e->setSettings (s);
    auto y = x;
    for (int i = 0; i < (int) y.size(); i += 512)
    {
        float* io[1] = { y.data() + i };
        e->process (io, 1, std::min (512, (int) y.size() - i));
    }
    const int lat = e->latencySamples();
    std::vector<float> out (y.size(), 0.0f);
    for (std::size_t i = 0; i + (std::size_t) lat < y.size(); ++i)
        out[i] = y[i + (std::size_t) lat];
    return out;
}

std::vector<float> bandPass (const std::vector<float>& x, double lo, double hi)
{
    Biquad h1, h2, l1, l2;
    h1.design (Biquad::Type::HighPass, lo, 0.5412, 0.0, kFs);
    h2.design (Biquad::Type::HighPass, lo, 1.3066, 0.0, kFs);
    l1.design (Biquad::Type::LowPass, hi, 0.5412, 0.0, kFs);
    l2.design (Biquad::Type::LowPass, hi, 1.3066, 0.0, kFs);
    std::vector<float> y (x.size());
    for (std::size_t i = 0; i < x.size(); ++i)
        y[i] = (float) l2.process (l1.process (h2.process (h1.process (x[i]))));
    return y;
}

double energyDb (const std::vector<float>& x, const std::vector<std::pair<int, int>>& spans)
{
    double e = 1.0e-30;
    for (auto [a, b] : spans)
        for (int i = a; i < b && i < (int) x.size(); ++i)
            e += (double) x[(std::size_t) i] * x[(std::size_t) i];
    return 10.0 * std::log10 (e);
}
} // namespace

TEST_CASE ("v0.5 De-Ess cuts the sibilants at least as much and leaves breathy vowels alone", "[engine][deess][v05]")
{
    // 300 ms vowels (harmonic, with a little breath noise at 4-11 kHz) and 100 ms sibilants, eight seconds.
    const int n = (int) (8.0 * kFs), vowelLen = (int) (0.3 * kFs), sibLen = (int) (0.1 * kFs), period = vowelLen + sibLen;
    const auto tone = harmonicTone (200.0, n, kFs, -9.0, 0.3);
    const auto hiss = bandPass (noise (n, 3, 1.0), 4000.0, 11000.0);
    std::vector<float> x ((std::size_t) n);
    std::vector<std::pair<int, int>> vowels, sibilants;
    for (int start = 0; start < n; start += period)
    {
        for (int i = start; i < std::min (n, start + vowelLen); ++i)
            x[(std::size_t) i] = tone[(std::size_t) i] + 0.02f * hiss[(std::size_t) i];
        for (int i = start + vowelLen; i < std::min (n, start + period); ++i)
            x[(std::size_t) i] = 0.25f * hiss[(std::size_t) i];
        if (start > (int) (2.0 * kFs))
        {
            vowels.push_back ({ start + (int) (0.06 * kFs), start + vowelLen - (int) (0.06 * kFs) });
            sibilants.push_back ({ start + vowelLen + (int) (0.02 * kFs), start + period - (int) (0.02 * kFs) });
        }
    }
    auto change = [&] (int algorithm) {
        EngineSettings s;
        s.algorithm = algorithm;
        s.depth = 0.01;
        s.deEss = 0.5;
        const auto y = bandPass (runEngine (x, s), 5000.0, 11000.0), xb = bandPass (x, 5000.0, 11000.0);
        return std::pair { energyDb (y, vowels) - energyDb (xb, vowels), energyDb (y, sibilants) - energyDb (xb, sibilants) };
    };
    const auto [vowel4, sib4] = change (4);
    const auto [vowel5, sib5] = change (5);
    INFO ("vowels " << vowel4 << " -> " << vowel5 << " dB, sibilants " << sib4 << " -> " << sib5 << " dB");
    CHECK (sib4 < -1.0);
    CHECK (sib5 <= sib4 + 0.3);
    CHECK (std::abs (vowel5) <= std::abs (vowel4) + 0.02);
}

TEST_CASE ("Noise-like frames show a resonance of the chain and not a formant of the voice", "[analyzer][noise][v05]")
{
    // A voice-like part with a formant at 3 kHz, alternating with breath noise; all of it through a resonance at 6.5 kHz
    // (the chain). The noise evidence must see the resonance and not the formant.
    const int n = (int) (10.0 * kFs);
    const auto vowel = withResonance (harmonicTone (220.0, n, kFs, -6.0, 0.3), 3000.0, 10.0, 4.0, kFs);
    const auto breath = noise (n, 9, 0.05);
    std::vector<float> dry ((std::size_t) n);
    for (int i = 0; i < n; ++i)
        dry[(std::size_t) i] = (i % (int) (0.65 * kFs)) < (int) (0.5 * kFs) ? vowel[(std::size_t) i] : breath[(std::size_t) i];
    const auto x = withResonance (dry, 6500.0, 10.0, 12.0, kFs);

    SpectralAnalyzer a;
    SpectralAnalyzer::Config c;
    c.windowMean = 0.5;
    c.windowPower = 0.375; // Hann
    a.prepare (c);
    a.setNoiseEvidence (true);
    RealFft fft;
    fft.prepare (11);
    std::vector<float> seg (2048), power ((std::size_t) fft.numBins());
    std::vector<std::complex<float>> spec ((std::size_t) fft.numBins());
    for (int start = 0; start + 2048 <= n; start += 512)
    {
        for (int i = 0; i < 2048; ++i)
            seg[(std::size_t) i] = x[(std::size_t) (start + i)] * (float) (0.5 - 0.5 * std::cos (kTwoPi * i / 2048.0));
        fft.forward (seg.data(), spec.data());
        for (std::size_t k = 0; k < spec.size(); ++k)
            power[k] = std::norm (spec[k]);
        a.analyse (power.data(), 0.5, 1.0);
    }
    const double df = kFs / 2048.0;
    const int kRes = (int) std::lround (6500.0 / df), kFormant = (int) std::lround (3000.0 / df);
    REQUIRE (a.noiseBumpDb() != nullptr);
    INFO ("bump at 6.5 kHz " << a.noiseBumpDb()[kRes] << " dB (trust " << a.noiseTrust()[kRes] << "), at 3 kHz "
          << a.noiseBumpDb()[kFormant] << " dB (trust " << a.noiseTrust()[kFormant] << ")");
    CHECK (a.noiseTrust()[kRes] > 0.5f);
    CHECK (a.noiseBumpDb()[kRes] > 4.0f);
    CHECK (a.noiseBumpDb()[kFormant] < 1.5f);
}

TEST_CASE ("Deep Range goes deeper at 100 % and changes nothing up to 50 %", "[engine][deep][v05]")
{
    const auto x = withResonance (noise ((int) (6.0 * kFs), 4, 0.1), 2000.0, 12.0, 10.0, kFs);
    auto run = [&] (double depth, bool deep) {
        EngineSettings s;
        s.depth = depth;
        s.deepRange = deep;
        return runEngine (x, s);
    };
    const auto halfOff = run (0.5, false), halfOn = run (0.5, true);
    double maxDiff = 0.0;
    for (std::size_t i = 0; i < x.size(); ++i)
        maxDiff = std::max (maxDiff, (double) std::abs (halfOff[i] - halfOn[i]));
    CHECK (maxDiff == 0.0);
    const int at = (int) (3.0 * kFs);
    const double full = levelAt (run (1.0, false), at, 2000.0, kFs, 100.0) - levelAt (x, at, 2000.0, kFs, 100.0);
    const double deep = levelAt (run (1.0, true), at, 2000.0, kFs, 100.0) - levelAt (x, at, 2000.0, kFs, 100.0);
    INFO ("Depth 100 %: " << full << " dB, with Deep Range " << deep << " dB");
    CHECK (deep < full - 1.0);
}

TEST_CASE ("The air of v0.5 lands above 7 kHz and leaves 2-5 kHz alone", "[engine][air][v05]")
{
    const auto x = harmonicTone (180.0, (int) (6.0 * kFs), kFs, -9.0, 0.3);
    auto lift = [&] (int algorithm, double hz, double halfWidth) {
        EngineSettings s;
        s.algorithm = algorithm;
        s.mode = ProcessingMode::SpectralEnhance;
        s.depth = 0.0;
        s.midAir = 1.0;
        s.highAir = 1.0;
        s.harmonicDensity = 0.0;
        const auto y = runEngine (x, s);
        const int at = (int) (3.0 * kFs);
        return levelAt (y, at, hz, kFs, halfWidth) - levelAt (x, at, hz, kFs, halfWidth);
    };
    const double presence4 = lift (4, 3500.0, 1500.0), presence5 = lift (5, 3500.0, 1500.0);
    const double air4 = lift (4, 11000.0, 3000.0), air5 = lift (5, 11000.0, 3000.0);
    INFO ("2-5 kHz " << presence4 << " -> " << presence5 << " dB, 8-14 kHz " << air4 << " -> " << air5 << " dB");
    CHECK (presence5 < presence4);
    CHECK (air5 > air4);
    CHECK (air5 > presence5 + 1.0);
}

TEST_CASE ("Mid Air Focus moves the lift of Mid Air and nothing else", "[engine][air][focus][v05]")
{
    const auto x = harmonicTone (180.0, (int) (6.0 * kFs), kFs, -9.0, 0.3);
    const int at = (int) (3.0 * kFs);
    for (const auto quality : { QualityMode::Balanced, QualityMode::ZeroLatency })
    {
        auto run = [&] (int algorithm, double focus) {
            EngineSettings s;
            s.quality = quality;
            s.algorithm = algorithm;
            s.mode = ProcessingMode::SpectralEnhance;
            s.depth = 0.0;
            s.midAir = 0.6;
            s.midAirHz = focus;
            s.highAir = 0.0;
            s.harmonicDensity = 0.0;
            return runEngine (x, s);
        };
        auto lift = [&] (const std::vector<float>& y, double hz, double halfWidth) {
            return levelAt (y, at, hz, kFs, halfWidth) - levelAt (x, at, hz, kFs, halfWidth);
        };
        const auto presence = run (5, 5000.0), air = run (5, 7000.0);
        const double p5 = lift (presence, 5000.0, 600.0), p7 = lift (air, 5000.0, 600.0);
        const double a5 = lift (presence, 9500.0, 800.0), a7 = lift (air, 9500.0, 800.0);
        INFO ((quality == QualityMode::Balanced ? "Balanced" : "Zero Latency") << ": at 5 kHz " << p7 << " dB with the focus at 7 kHz, " << p5
              << " dB at 5 kHz; at 9.5 kHz " << a7 << " and " << a5 << " dB; at 2.5 kHz " << lift (presence, 2500.0, 400.0) << " dB");
        CHECK (p5 > p7 + 0.5);
        CHECK (a7 > a5);
        CHECK (p5 > 2.0 * std::abs (lift (presence, 2500.0, 400.0)));

        // Algorithm v0.4 keeps its bell at 5 kHz whatever the focus says.
        const auto oldA = run (4, 5000.0), oldB = run (4, 9000.0);
        double maxDiff = 0.0;
        for (std::size_t i = 0; i < x.size(); ++i)
            maxDiff = std::max (maxDiff, (double) std::abs (oldA[i] - oldB[i]));
        CHECK (maxDiff == 0.0);
    }
}

TEST_CASE ("Automating Mid Air Focus adds no sound of its own", "[engine][air][focus][v05]")
{
    // A steady tone while the bell of Mid Air passes over it, 3 to 10 kHz in three seconds: its level follows, and nothing
    // appears far from it (steps of the filters or of the frames would).
    const auto x = sine (6000.0, (int) (3.0 * kFs), kFs, 0.1);
    for (const auto quality : { QualityMode::Balanced, QualityMode::ZeroLatency })
    {
        EngineSettings s;
        s.quality = quality;
        s.mode = ProcessingMode::SpectralEnhance;
        s.depth = 0.0;
        s.midAir = 1.0;
        s.highAir = 0.0;
        s.harmonicDensity = 0.0;
        auto e = std::make_unique<SpectrairEngine>();
        e->prepare (kFs, 512, 1, s.quality, s.limiter);
        auto y = x;
        const int blocks = (int) y.size() / 512;
        for (int b = 0; b < blocks; ++b)
        {
            s.midAirHz = 3000.0 + 7000.0 * b / blocks;
            e->setSettings (s);
            float* io[1] = { y.data() + b * 512 };
            e->process (io, 1, 512);
        }
        const int at = (int) (0.5 * kFs);
        const double tone = levelAt (y, at, 6000.0, kFs, 100.0);
        double worst = -300.0;
        for (double f : { 300.0, 1000.0, 2500.0, 9000.0, 12000.0, 15000.0 })
            worst = std::max (worst, levelAt (y, at, f, kFs, 200.0) - tone);
        INFO ((quality == QualityMode::Balanced ? "Balanced" : "Zero Latency") << ": loudest band away from the tone " << worst << " dB");
        CHECK (worst < -70.0);
    }
}

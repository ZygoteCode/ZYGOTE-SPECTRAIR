#include "Engine/SpectrairEngine.h"
#include "Support/AllocationCounter.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <array>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
EngineSettings neutral()
{
    EngineSettings s;
    s.depth = 0.0; s.midAir = 0.0; s.highAir = 0.0; s.harmonicDensity = 0.0; s.deEss = 0.0;
    return s;
}

/** Processes mono x (copied to numChannels) and returns channel outputs. */
std::vector<std::vector<float>> run (const std::vector<float>& x, double fs, const EngineSettings& s, int block = 512,
                                     int channels = 1, const std::vector<float>* sidechain = nullptr, SpectrairEngine* keep = nullptr)
{
    SpectrairEngine local;
    SpectrairEngine& e = keep ? *keep : local;
    e.prepare (fs, block, channels, s.quality);
    e.setSettings (s);
    std::vector<std::vector<float>> io ((std::size_t) channels, x);
    std::vector<float*> ptr ((std::size_t) channels);
    for (int start = 0; start < (int) x.size(); start += block)
    {
        const int len = std::min (block, (int) x.size() - start);
        for (int c = 0; c < channels; ++c)
            ptr[(std::size_t) c] = io[(std::size_t) c].data() + start;
        const float* sc[1] = { sidechain ? sidechain->data() + start : nullptr };
        e.process (ptr.data(), channels, len, sidechain ? sc : nullptr, sidechain ? 1 : 0);
    }
    return io;
}
} // namespace

TEST_CASE ("Engine with no processing is a pure delay of its reported latency", "[engine]")
{
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    const int q = GENERATE (0, 1, 2, 3, 4);
    EngineSettings s = neutral();
    s.quality = (QualityMode) q;
    const auto x = noise ((int) (1.5 * fs), 5u, 0.2);
    SpectrairEngine e;
    const auto y = run (x, fs, s, 480, 1, nullptr, &e);
    const int lat = e.latencySamples();
    int order = 0, overlap = 0;
    SpectrairEngine::qualityGeometry ((QualityMode) q, fs, order, overlap);
    REQUIRE (lat == (1 << order) - 1 + HarmonicExciter::latencySamples());
    double maxErr = 0.0;
    for (int i = lat; i < (int) x.size(); ++i)
        maxErr = std::max (maxErr, (double) std::abs (y[0][(std::size_t) i] - x[(std::size_t) (i - lat)]));
    INFO ("fs " << fs << ", quality " << q << ", latency " << lat << ", max error " << maxErr);
    REQUIRE (maxErr < 3.0e-5);
}

TEST_CASE ("A resonance on a harmonic tone is reduced and the other harmonics are left alone", "[engine][resonance]")
{
    const double fs = 48000.0;
    const auto tone = harmonicTone (200.0, (int) (3.0 * fs), fs);
    const auto res = withResonance (tone, 3000.0, 12.0, 15.0, fs);
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6;
    SpectrairEngine e;
    const auto y = run (res, fs, s, 512, 1, nullptr, &e);
    const auto yClean = run (tone, fs, s);
    const int lat = e.latencySamples(), start = (int) fs;
    auto change = [&] (const std::vector<float>& out, const std::vector<float>& in, double f) {
        std::vector<float> aligned (out.begin() + lat, out.end());
        std::vector<float> ref (in.begin(), in.end() - lat);
        return levelAt (aligned, start, f, fs) - levelAt (ref, start, f, fs);
    };
    const double atRes = change (y[0], res, 3000.0);
    INFO ("change at the resonance " << atRes << " dB");
    CHECK (atRes < -3.0);
    for (double f : { 400.0, 1000.0, 2000.0, 5000.0, 8000.0 })
    {
        INFO ("harmonic " << f << " Hz: with resonance " << change (y[0], res, f) << " dB, clean " << change (yClean[0], tone, f) << " dB");
        CHECK (std::abs (change (y[0], res, f)) < 0.3);
        CHECK (std::abs (change (yClean[0], tone, f)) < 0.2);
    }
    CHECK (std::abs (change (yClean[0], tone, 3000.0)) < 0.2);
}

TEST_CASE ("Soft detection is independent of the input level", "[engine][resonance]")
{
    const double fs = 48000.0;
    const auto tone = harmonicTone (200.0, (int) (3.0 * fs), fs);
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6;
    double reduction[2] {};
    int i = 0;
    for (double gain : { 0.03, 0.5 })
    {
        auto x = withResonance (tone, 3000.0, 12.0, 15.0, fs);
        for (auto& v : x) v *= (float) gain;
        SpectrairEngine e;
        const auto y = run (x, fs, s, 512, 1, nullptr, &e);
        const int lat = e.latencySamples();
        std::vector<float> aligned (y[0].begin() + lat, y[0].end());
        std::vector<float> ref (x.begin(), x.end() - lat);
        reduction[i++] = levelAt (aligned, (int) fs, 3000.0, fs) - levelAt (ref, (int) fs, 3000.0, fs);
    }
    INFO ("reduction at -30 dB input " << reduction[0] << " dB, at -6 dB input " << reduction[1] << " dB");
    CHECK (std::abs (reduction[0] - reduction[1]) < 1.0);
}

TEST_CASE ("Max Cut is never exceeded", "[engine][resonance]")
{
    const double fs = 48000.0;
    const auto x = withResonance (harmonicTone (180.0, (int) (2.5 * fs), fs), 2500.0, 18.0, 10.0, fs);
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 1.0; s.maxCutDb = 3.0;
    SpectrairEngine e;
    e.prepare (fs, 512, 1, s.quality);
    e.setSettings (s);
    std::vector<float> io = x;
    double worst = 0.0;
    for (int start = 0; start < (int) io.size(); start += 512)
    {
        float* p[1] = { io.data() + start };
        e.process (p, 1, std::min (512, (int) io.size() - start));
        const float* r = e.displayReductionDb();
        for (int k = 0; k < e.numBins(); ++k)
            worst = std::max (worst, (double) r[k]);
    }
    INFO ("largest applied reduction " << worst << " dB");
    CHECK (worst <= 3.0 + 1.0e-4);
    CHECK (worst > 1.0);
}

TEST_CASE ("Processing is block-size invariant and allocation-free", "[engine][realtime]")
{
    const double fs = 48000.0;
    const auto x = withResonance (noise ((int) fs, 9u, 0.1), 3000.0, 12.0, 8.0, fs);
    EngineSettings s;
    s.depth = 0.8; s.midAir = 0.5; s.highAir = 0.5; s.harmonicDensity = 0.6; s.link = 0.5; s.gainMatch = true;
    s.sidechain = SidechainMode::Unmask;
    const auto sc = sine (1000.0, (int) fs, fs, 0.3);
    const auto a = run (x, fs, s, 1, 2, &sc);
    const auto b = run (x, fs, s, 77, 2, &sc);
    const auto c = run (x, fs, s, 512, 2, &sc);
    for (int ch = 0; ch < 2; ++ch)
        for (std::size_t i = 0; i < x.size(); ++i)
        {
            REQUIRE (a[(std::size_t) ch][i] == b[(std::size_t) ch][i]);
            REQUIRE (a[(std::size_t) ch][i] == c[(std::size_t) ch][i]);
        }

    SpectrairEngine e;
    e.prepare (fs, 512, 2, s.quality);
    e.setSettings (s);
    std::vector<float> l (512), r (512);
    float* io[2] = { l.data(), r.data() };
    const float* scp[1] = { sc.data() };
    ScopedAllocationCounter counter;
    for (int i = 0; i < 40; ++i)
    {
        std::copy (x.begin() + i * 512, x.begin() + (i + 1) * 512, l.begin());
        std::copy (x.begin() + i * 512, x.begin() + (i + 1) * 512, r.begin());
        e.setSettings (s);
        e.process (io, 2, 512, scp, 1);
    }
    REQUIRE (counter.allocations() == 0);
}

TEST_CASE ("The harmonic generator adds upper harmonics without aliasing and ignores the low band", "[engine][harmonics]")
{
    const double fs = 48000.0;
    EngineSettings s = neutral();
    s.mode = ProcessingMode::SpectralEnhance;
    s.harmonicDensity = 1.0; s.excitation = 0.7;
    SpectrairEngine e;
    const auto x = sine (3500.0, (int) (2.5 * fs), fs, 0.3);
    const auto y = run (x, fs, s, 512, 1, nullptr, &e);
    const int start = (int) fs;
    const double fund = levelAt (y[0], start, 3500.0, fs);
    const double third = levelAt (y[0], start, 10500.0, fs);
    double alias = -300.0;
    for (double f : { 1000.0, 5000.0, 8000.0, 12000.0, 15000.0 }) // not multiples of 3.5 kHz
        alias = std::max (alias, levelAt (y[0], start, f, fs, 200.0));
    INFO ("third harmonic " << third - fund << " dB, worst non-harmonic band " << alias - fund << " dB");
    CHECK (third - fund > -30.0);
    CHECK (alias - fund < -60.0);

    const auto low = sine (200.0, (int) (2.5 * fs), fs, 0.3);
    const auto yl = run (low, fs, s);
    const double f0 = levelAt (yl[0], start, 200.0, fs);
    CHECK (levelAt (yl[0], start, 400.0, fs) - f0 < -80.0);
    CHECK (levelAt (yl[0], start, 600.0, fs) - f0 < -80.0);
}

TEST_CASE ("The harmonic generator adds harmonics only and leaves the source frequencies untouched", "[engine][harmonics]")
{
    // A compressive shaper minus its small-signal slope still holds a component in phase with its
    // input (Bussgang): added in parallel it would cut the source band instead of adding harmonics.
    const double fs = 48000.0;
    EngineSettings s = neutral();
    s.mode = ProcessingMode::SpectralEnhance;
    s.harmonicDensity = 1.0; s.excitation = 0.7;
    const int n = (int) (3.0 * fs), start = (int) fs;

    const auto x = sine (12000.0, n, fs, 0.3);
    const auto y = run (x, fs, s);
    const double single = levelAt (y[0], start, 12000.0, fs) - levelAt (x, start, 12000.0, fs);

    auto pair = sine (4000.0, n, fs, 0.3);
    const auto weak = sine (12500.0, n, fs, 0.03);
    for (int i = 0; i < n; ++i)
        pair[(std::size_t) i] += weak[(std::size_t) i];
    const auto yp = run (pair, fs, s);
    const double strong = levelAt (yp[0], start, 4000.0, fs) - levelAt (pair, start, 4000.0, fs);
    const double weakChange = levelAt (yp[0], start, 12500.0, fs) - levelAt (pair, start, 12500.0, fs);
    const double second = levelAt (yp[0], start, 8000.0, fs) - levelAt (pair, start, 4000.0, fs);
    INFO ("12 kHz alone " << single << " dB; 4 kHz " << strong << " dB, weak 12.5 kHz " << weakChange
          << " dB, 8 kHz harmonic " << second << " dB");
    CHECK (std::abs (single) < 0.15);
    CHECK (std::abs (strong) < 0.15);
    CHECK (std::abs (weakChange) < 0.3);
    CHECK (second > -45.0); // harmonics are still generated
}

TEST_CASE ("A tighter spectral budget scales the processing down, enhancement first", "[engine][budget]")
{
    const double fs = 48000.0;
    struct Result { double reduction, lift, lambdaR, lambdaE; };
    auto measure = [&] (const std::vector<float>& x, EngineSettings s) {
        SpectrairEngine e;
        e.prepare (fs, 512, 1, s.quality);
        e.setSettings (s);
        std::vector<float> io = x;
        Result r { 0, 0, 0, 0 };
        int n = 0;
        for (int start = 0; start < (int) io.size(); start += 512)
        {
            float* p[1] = { io.data() + start };
            e.process (p, 1, std::min (512, (int) io.size() - start));
            if (start > (int) fs)
            {
                const auto& t = e.telemetry();
                r.reduction += t.meanReductionDb; r.lift += t.meanEnhanceDb; r.lambdaR += t.lambdaReduction; r.lambdaE += t.lambdaEnhance;
                ++n;
            }
        }
        r.reduction /= n; r.lift /= n; r.lambdaR /= n; r.lambdaE /= n;
        return r;
    };

    SECTION ("strong enhancement is scaled before the reduction")
    {
        const auto x = withResonance (harmonicTone (150.0, (int) (3.0 * fs), fs, -9.0), 3500.0, 10.0, 10.0, fs);
        EngineSettings s;
        s.depth = 0.6; s.midAir = 1.0; s.highAir = 1.0; s.harmonicDensity = 1.0; s.enhanceCeilingDb = 12.0;
        s.spectralBudget = 0.0;
        const auto tight = measure (x, s);
        s.spectralBudget = 1.0;
        const auto open = measure (x, s);
        INFO ("tight: lift " << tight.lift << " dB, lambda_e " << tight.lambdaE << ", lambda_r " << tight.lambdaR
              << "; unlimited: lift " << open.lift << " dB, lambda_e " << open.lambdaE);
        CHECK (tight.lambdaE < 0.6);
        CHECK (tight.lift < open.lift);
        CHECK (open.lambdaE > 0.999);
        CHECK (open.lambdaR > 0.999);
    }
    SECTION ("with no enhancement to give up, the reduction is scaled")
    {
        auto x = withResonance (harmonicTone (130.0, (int) (3.0 * fs), fs, -6.0), 2500.0, 15.0, 12.0, fs);
        x = withResonance (x, 5000.0, 15.0, 12.0, fs);
        EngineSettings s;
        s.mode = ProcessingMode::SpectralControl;
        s.depth = 1.0; s.sensitivity = 1.0; s.maxCutDb = 24.0; s.spectralBudget = 0.0;
        const auto tight = measure (x, s);
        s.spectralBudget = 1.0;
        const auto open = measure (x, s);
        INFO ("tight: reduction " << tight.reduction << " dB, lambda_r " << tight.lambdaR << "; unlimited: " << open.reduction << " dB");
        CHECK (tight.lambdaR < 0.95);
        CHECK (tight.reduction < open.reduction);
    }
}

TEST_CASE ("Mid/Side processing keeps a mono signal mono", "[engine][stereo]")
{
    const double fs = 48000.0;
    const auto x = withResonance (harmonicTone (220.0, (int) (2.0 * fs), fs), 2800.0, 10.0, 12.0, fs);
    EngineSettings s;
    s.stereo = StereoMode::MidSide;
    s.depth = 1.0; s.midAir = 0.5; s.harmonicDensity = 0.5; s.link = 0.3;
    const auto y = run (x, fs, s, 512, 2);
    double maxDiff = 0.0;
    for (std::size_t i = 0; i < x.size(); ++i)
        maxDiff = std::max (maxDiff, (double) std::abs (y[0][i] - y[1][i]));
    REQUIRE (maxDiff < 1.0e-6);
}

TEST_CASE ("Keyed sidechain detection reduces the main signal where the key resonates", "[engine][sidechain]")
{
    const double fs = 48000.0;
    const auto main = harmonicTone (200.0, (int) (3.0 * fs), fs);            // clean
    const auto key = withResonance (harmonicTone (200.0, (int) (3.0 * fs), fs), 3000.0, 14.0, 15.0, fs);
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6; s.sidechain = SidechainMode::Key;
    SpectrairEngine e;
    const auto y = run (main, fs, s, 512, 1, &key, &e);
    const int lat = e.latencySamples();
    std::vector<float> aligned (y[0].begin() + lat, y[0].end());
    std::vector<float> ref (main.begin(), main.end() - lat);
    const double atKey = levelAt (aligned, (int) fs, 3000.0, fs) - levelAt (ref, (int) fs, 3000.0, fs);
    const double away = levelAt (aligned, (int) fs, 1000.0, fs) - levelAt (ref, (int) fs, 1000.0, fs);
    INFO ("main change at the key's resonance " << atKey << " dB, at 1 kHz " << away << " dB");
    CHECK (atKey < -2.0);
    CHECK (std::abs (away) < 0.3);
}

TEST_CASE ("Delta monitoring outputs exactly the processed minus the delayed dry signal", "[engine][monitor]")
{
    const double fs = 48000.0;
    const auto x = withResonance (harmonicTone (200.0, (int) fs, fs), 3000.0, 12.0, 15.0, fs);
    EngineSettings s;
    s.depth = 1.0; s.midAir = 0.4; s.harmonicDensity = 0.4;
    SpectrairEngine e;
    const auto out = run (x, fs, s, 512, 1, nullptr, &e);
    s.monitor = MonitorMode::Delta;
    const auto delta = run (x, fs, s);
    const int lat = e.latencySamples();
    double maxErr = 0.0;
    for (int i = lat; i < (int) x.size(); ++i)
        maxErr = std::max (maxErr, (double) std::abs (delta[0][(std::size_t) i] - (out[0][(std::size_t) i] - x[(std::size_t) (i - lat)])));
    REQUIRE (maxErr < 1.0e-6);
}

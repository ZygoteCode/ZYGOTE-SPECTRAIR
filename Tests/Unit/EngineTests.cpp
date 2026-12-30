#include "Engine/SpectrairEngine.h"
#include "Engine/ZAPE/FormantTracker.h"
#include "Engine/ZAPE/MaskingModel.h"
#include "Engine/ZAPE/SpectralAnalyzer.h"
#include "DSP/Core/Fft.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Filtering/Resampler2x.h"
#include "Support/AllocationCounter.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <array>
#include <random>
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
    e.prepare (fs, block, channels, s.quality, s.limiter);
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
    const int q = GENERATE (0, 1, 2, 3, 4, 5);
    EngineSettings s = neutral();
    s.quality = (QualityMode) q;
    const auto x = noise ((int) (1.5 * fs), 5u, 0.2);
    SpectrairEngine e;
    const auto y = run (x, fs, s, 480, 1, nullptr, &e);
    const int lat = e.latencySamples();
    int order = 0, overlap = 0;
    SpectrairEngine::qualityGeometry ((QualityMode) q, fs, order, overlap);
    // STFT + long or short filters of the generator; Low Latency keeps the latency of its old 256-point STFT (v0.4: the
    // filters of Zero Latency with the audio that much behind the analysis).
    const int rateSteps = fs > 50000.0 ? 1 : 0;
    const int expected = q == 5 ? 0 : q == 1 ? (1 << (8 + rateSteps)) - 1 + 37 : (1 << order) - 1 + (q >= 2 ? 69 : 37);
    REQUIRE (lat == expected);
    REQUIRE (lat == SpectrairEngine::latencyFor ((QualityMode) q, fs));
    double maxErr = 0.0;
    for (int i = lat; i < (int) x.size(); ++i)
        maxErr = std::max (maxErr, (double) std::abs (y[0][(std::size_t) i] - x[(std::size_t) (i - lat)]));
    INFO ("fs " << fs << ", quality " << q << ", latency " << lat << ", max error " << maxErr);
    REQUIRE (maxErr < 3.0e-5);
    if (q == 5 || q == 1)
        REQUIRE (maxErr == 0.0); // nothing to do: every sample passes untouched (delayed in Low Latency)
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
    s.quality = GENERATE (QualityMode::Balanced, QualityMode::Eco, QualityMode::ZeroLatency);
    s.depth = 0.8; s.midAir = 0.5; s.highAir = 0.5; s.harmonicDensity = 0.6; s.link = 0.5; s.gainMatch = true;
    s.sidechain = SidechainMode::Unmask;
    s.timbre = 0.6; s.restore = 0.7; s.restoreAuto = false; s.restoreHz = 9000.0; s.maxCutTiltDbPerOct = 1.0;
    s.limiter = LimiterMode::TruePeak; s.limiterCeilingDb = -3.0;
    s.bands[0] = { true, 2500.0, 4.0, 1.5, 0.8, 0.5, 2.0 };
    s.bands[5] = { true, 9000.0, -3.0, 0.5, 1.5, 2.0, 0.5 };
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
    e.prepare (fs, 512, 2, s.quality, s.limiter);
    e.setSettings (s);
    e.learn().start (0.2, fs / e.hopSize());
    std::vector<float> l (512), r (512);
    float* io[2] = { l.data(), r.data() };
    const float* scp[1] = { sc.data() };
    ScopedAllocationCounter counter;
    for (int i = 0; i < 40; ++i)
    {
        std::copy (x.begin() + i * 512, x.begin() + (i + 1) * 512, l.begin());
        std::copy (x.begin() + i * 512, x.begin() + (i + 1) * 512, r.begin());
        s.bands[0].hz = 2000.0 + 50.0 * i; // automation: the curves are recomputed without allocating
        s.timbre = 0.01 * i;
        s.restoreHz = 8000.0 + 100.0 * i;
        s.midAirHz = 4000.0 + 100.0 * i;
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

TEST_CASE ("2x interpolation and decimation together are a pure delay in the pass band", "[dsp][resampler]")
{
    const int taps = GENERATE (127, 63);
    Fir2x f;
    f.design (taps, taps == 127 ? 0.4167 : 0.45, taps == 127 ? 0.5 : 0.55, taps == 127 ? 8.5 : 7.0);
    Upsampler2x up;
    Downsampler2x down;
    up.prepare (f);
    down.prepare (f);
    const double fs = 48000.0;
    const int n = 8192, delay = (taps - 1) / 2;
    const auto a = sine (997.0, n, fs, 0.4), b = sine (18000.0, n, fs, 0.4);
    double error = 0.0, power = 0.0;
    std::vector<float> x ((std::size_t) n);
    for (int i = 0; i < n; ++i)
    {
        x[(std::size_t) i] = a[(std::size_t) i] + b[(std::size_t) i];
        float h0 = 0.0f, h1 = 0.0f;
        up.process (f, x[(std::size_t) i], h0, h1);
        const float y = down.process (f, h0, h1);
        if (i >= 2 * taps)
        {
            const double e = y - x[(std::size_t) (i - delay)];
            error += e * e;
            power += x[(std::size_t) i] * x[(std::size_t) i];
        }
    }
    const double db = 10.0 * std::log10 (error / power);
    INFO (taps << " taps: error " << db << " dB");
    CHECK (db < -70.0);
}

TEST_CASE ("Loud high tones do not alias into the audible band", "[engine][harmonics][alias]")
{
    // Frequencies whose aliases do not fall on their own harmonics (6 or 12 kHz at 48 kHz would hide them).
    const double fs = 48000.0, f0 = GENERATE (5023.0, 9007.0, 11003.0, 15013.0);
    EngineSettings s = neutral();
    s.mode = ProcessingMode::SpectralEnhance;
    s.harmonicDensity = 1.0; s.excitation = 1.0;
    const int n = (int) (2.5 * fs), start = (int) fs;
    const auto x = sine (f0, n, fs, 0.5);
    const auto y = run (x, fs, s)[0];
    const double fundamental = levelAt (y, start, f0, fs);
    double worst = -300.0, at = 0.0;
    for (double f = 250.0; f < 19800.0; f += 100.0)
    {
        bool harmonic = false;
        for (int h = 1; h * f0 < fs; ++h)
            harmonic = harmonic || std::abs (f - h * f0) < 150.0;
        const double v = harmonic ? -300.0 : levelAt (y, start, f, fs, 50.0) - fundamental;
        if (v > worst) { worst = v; at = f; }
    }
    INFO (f0 << " Hz: worst audible non-harmonic component " << worst << " dB at " << at << " Hz");
    CHECK (worst < -80.0);
}

TEST_CASE ("Timbre moves the generated harmonics from odd to even", "[engine][harmonics][timbre]")
{
    const double fs = 48000.0;
    const int n = (int) (2.0 * fs), start = (int) fs;
    const auto x = sine (3517.0, n, fs, 0.3);
    double even[3] {}, odd[3] {};
    for (int i = 0; i < 3; ++i)
    {
        EngineSettings s = neutral();
        s.mode = ProcessingMode::SpectralEnhance;
        s.harmonicDensity = 1.0; s.excitation = 0.5; s.timbre = 0.5 * i;
        const auto y = run (x, fs, s)[0];
        even[i] = levelAt (y, start, 2.0 * 3517.0, fs);
        odd[i] = levelAt (y, start, 3.0 * 3517.0, fs);
    }
    INFO ("2nd / 3rd harmonic: timbre 0: " << even[0] << " / " << odd[0] << ", 0.5: " << even[1] << " / " << odd[1] << ", 1: " << even[2] << " / " << odd[2]);
    CHECK (even[0] < odd[0] - 40.0);  // odd only
    CHECK (even[2] > odd[2] + 6.0);   // mostly even
    CHECK (even[1] > even[0]);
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

TEST_CASE ("The long low-band analysis finds bass resonances in Balanced quality", "[engine][resonance][lowband]")
{
    // A 55 Hz bass has 2.3 main bins per harmonic at N = 2048: only the long analysis separates them.
    const double fs = 48000.0;
    EngineSettings s = neutral();
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6; s.lowHz = 30.0;
    const int n = (int) (4.0 * fs), start = (int) (1.5 * fs);
    const auto bass = harmonicTone (55.0, n, fs, -6.0, 0.3);
    const auto boomy = withResonance (bass, 220.0, 9.0, 8.0, fs);
    SpectrairEngine e;
    const auto y = run (boomy, fs, s, 512, 1, nullptr, &e);
    REQUIRE (e.lowBandFftSize() == 8192);
    auto change = [&] (const std::vector<float>& out, const std::vector<float>& in, double f) {
        return levelAt (out, start, f, fs, 20.0) - levelAt (in, start, f, fs, 20.0);
    };
    const double atBoom = change (y[0], boomy, 220.0);
    const double h110 = change (y[0], boomy, 110.0), h440 = change (y[0], boomy, 440.0);
    const auto yc = run (bass, fs, s);
    double clean = 0.0;
    for (int h = 1; h <= 16; ++h)
        clean = std::max (clean, std::abs (change (yc[0], bass, 55.0 * h)));
    INFO ("boom " << atBoom << " dB, 110 Hz " << h110 << " dB, 440 Hz " << h440 << " dB, clean worst " << clean << " dB");
    CHECK (atBoom < -1.0);
    CHECK (std::abs (h110) < 0.3);
    CHECK (std::abs (h440) < 0.3);
    CHECK (clean < 0.1);
}

TEST_CASE ("Wide resonances are found only when Detail asks for them", "[engine][resonance][wide]")
{
    const double fs = 48000.0;
    EngineSettings s = neutral();
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6;
    const int n = (int) (5.0 * fs), start = (int) (2.5 * fs);
    const auto tone = harmonicTone (200.0, n, fs, -6.0, 0.3);
    const auto wide = withResonance (tone, 5000.0, 8.0, 3.0, fs);
    auto change = [&] (const std::vector<float>& out, const std::vector<float>& in, double f) {
        return levelAt (out, start, f, fs) - levelAt (in, start, f, fs);
    };
    s.detail = 0.5; // default: narrow, level-relative detection only
    const double atDefault = change (run (wide, fs, s)[0], wide, 5000.0);
    s.detail = 0.0;
    const double atWide = change (run (wide, fs, s)[0], wide, 5000.0);
    const auto yc = run (tone, fs, s);
    double clean = 0.0;
    for (int h = 1; h <= 60; ++h)
        clean = std::max (clean, std::abs (change (yc[0], tone, 200.0 * h)));
    INFO ("default " << atDefault << " dB, Detail 0 " << atWide << " dB, clean worst " << clean << " dB");
    CHECK (atDefault > -0.5);
    CHECK (atWide < -1.5);
    CHECK (clean < 0.2);
}

TEST_CASE ("Persistent evidence holds while the programme pauses", "[engine][resonance][persistence]")
{
    // Frames of a resonant tone, then frames of a -60 dBFS noise floor: with presence-gated persistence the
    // evidence is still there when the programme comes back (drum rings, phrases); without it, it decays in
    // the gap. (An exactly silent input would not test anything: the smoothed level decays exponentially
    // and keeps the spectral shape, so the relative excess does not change.)
    const double fs = 48000.0;
    const int order = 11, n = 1 << order;
    RealFft fft;
    fft.prepare (order);
    const auto tone = withResonance (harmonicTone (200.0, 4 * n, fs, -6.0, 0.3), 3000.0, 12.0, 15.0, fs);
    std::vector<float> frame ((std::size_t) n);
    std::vector<std::complex<float>> spec ((std::size_t) n / 2 + 1);
    std::vector<float> power ((std::size_t) n / 2 + 1);
    constexpr int gapFrames = 141; // 1.5 s: the 40 ms level smoothing needs ~0.5 s to sink below the floor
    const auto floorNoise = noise ((gapFrames + 2) * n, 7u, 1.0e-3);
    std::vector<std::vector<float>> gap (gapFrames, std::vector<float> ((std::size_t) n / 2 + 1));
    for (int i = 0; i < n; ++i)
        frame[(std::size_t) i] = tone[(std::size_t) (2 * n + i)] * (float) std::sqrt (0.5 - 0.5 * std::cos (2.0 * kPi * i / n));
    fft.forward (frame.data(), spec.data());
    for (std::size_t k = 0; k < power.size(); ++k)
        power[k] = std::norm (spec[k]);
    for (int f = 0; f < gapFrames; ++f)
    {
        for (int i = 0; i < n; ++i)
            frame[(std::size_t) i] = floorNoise[(std::size_t) (f * n + i)] * (float) std::sqrt (0.5 - 0.5 * std::cos (2.0 * kPi * i / n));
        fft.forward (frame.data(), spec.data());
        for (std::size_t k = 0; k < power.size(); ++k)
            gap[(std::size_t) f][k] = std::norm (spec[k]);
    }
    const int k3 = (int) std::lround (3000.0 / (fs / n));
    auto evidenceAfterGap = [&] (bool gated, float& before) {
        SpectralAnalyzer a;
        a.prepare ({ fs, n, n / 4 });
        for (int f = 0; f < 200; ++f)   // ~2 s of programme
            a.analyse (power.data(), 0.5, 1.2, gated);
        before = a.persistentExcessDb()[k3];
        for (int f = 0; f < gapFrames; ++f)
            a.analyse (gap[(std::size_t) f].data(), 0.5, 1.2, gated);
        return a.persistentExcessDb()[k3];
    };
    float before = 0.0f, beforeFree = 0.0f;
    const float held = evidenceAfterGap (true, before);
    const float decayed = evidenceAfterGap (false, beforeFree);
    INFO ("before the gap " << before << " dB; after 1.5 s of background: gated " << held << " dB, ungated " << decayed << " dB");
    CHECK (before > 3.0f);
    CHECK (held > 0.7f * before);       // background noise still has some presence (~0.3): slow decay
    CHECK (decayed < 0.55f * beforeFree);
    CHECK (held > decayed + 1.5f);
}

TEST_CASE ("Adaptive link keeps the stereo image where the channels are coherent", "[engine][stereo][link]")
{
    // Left: a tone with a resonance; right: the same tone 3 dB lower without it (one source, two mics).
    // With Link at 0, independent cuts would move the image at the resonance; adaptive link (coherence
    // ~1) cuts both channels alike.
    const double fs = 48000.0;
    const int n = (int) (4.0 * fs), start = (int) (2.0 * fs);
    const auto tone = harmonicTone (200.0, n, fs, -6.0, 0.3);
    const auto left = withResonance (tone, 3000.0, 12.0, 15.0, fs);
    std::vector<float> right (tone.size());
    for (std::size_t i = 0; i < tone.size(); ++i)
        right[i] = 0.7f * tone[i];
    auto cuts = [&] (bool adaptive, double& dl, double& dr) {
        EngineSettings s = neutral();
        s.mode = ProcessingMode::SpectralControl;
        s.depth = 1.0; s.sensitivity = 0.6; s.link = 0.0; s.adaptiveLink = adaptive;
        SpectrairEngine e;
        e.prepare (fs, 512, 2, s.quality);
        e.setSettings (s);
        std::vector<float> l = left, r = right;
        for (int pos = 0; pos < n; pos += 512)
        {
            float* io[2] = { l.data() + pos, r.data() + pos };
            e.process (io, 2, std::min (512, n - pos));
        }
        dl = levelAt (l, start, 3000.0, fs) - levelAt (left, start, 3000.0, fs);
        dr = levelAt (r, start, 3000.0, fs) - levelAt (right, start, 3000.0, fs);
    };
    double al = 0, ar = 0, il = 0, ir = 0;
    cuts (true, al, ar);
    cuts (false, il, ir);
    INFO ("adaptive: left " << al << " dB, right " << ar << " dB; independent: left " << il << " dB, right " << ir << " dB");
    CHECK (al < -1.0);
    CHECK (std::abs (al - ar) < 0.5);
    CHECK (std::abs (il - ir) > 1.0);
}

TEST_CASE ("The formant tracker finds the formants of a synthetic vowel", "[engine][formants]")
{
    // A glottal-like pulse train through two-pole resonators at known frequencies (/a/: 730, 1090, 2440 Hz).
    const double fs = 48000.0, f0 = GENERATE (110.0, 220.0);
    const int n = (int) (1.0 * fs), order = 11, N = 1 << order;
    std::vector<double> x ((std::size_t) n, 0.0);
    for (double t = 0.0; t < n; t += fs / f0)
        x[(std::size_t) t] = 1.0;
    double lp = 0.0;
    for (auto& v : x) { lp = v + 0.97 * lp; v = lp; }            // about -6 dB/oct source
    const double formants[3][2] = { { 730.0, 90.0 }, { 1090.0, 110.0 }, { 2440.0, 170.0 } };
    for (const auto& f : formants)
    {
        const double r = std::exp (-kPi * f[1] / fs), c = 2.0 * r * std::cos (2.0 * kPi * f[0] / fs);
        double y1 = 0.0, y2 = 0.0;
        for (auto& v : x) { const double y = v + c * y1 - r * r * y2; y2 = y1; y1 = y; v = y; }
    }
    RealFft fft;
    fft.prepare (order);
    std::vector<float> frame ((std::size_t) N);
    std::vector<std::complex<float>> spec ((std::size_t) N / 2 + 1);
    std::vector<float> power ((std::size_t) N / 2 + 1);
    for (int i = 0; i < N; ++i)
        frame[(std::size_t) i] = (float) (x[(std::size_t) (n / 2 + i)] * (0.5 - 0.5 * std::cos (2.0 * kPi * i / N)));
    fft.forward (frame.data(), spec.data());
    double mean = 0.0;
    for (std::size_t k = 0; k < power.size(); ++k)
    {
        power[k] = std::norm (spec[k]);
        mean += power[k] / (double) power.size();
    }
    FormantTracker t;
    t.prepare (fs, N, N / 4);
    for (int i = 0; i < 40; ++i)
        t.analyse (power.data());
    INFO ("f0 " << f0 << ": " << t.numFormants() << " formants: " << t.formantHz (0) << ", " << t.formantHz (1) << ", " << t.formantHz (2)
          << " Hz, confidence " << t.confidence());
    REQUIRE (t.numFormants() >= 2);
    CHECK (t.confidence() > 0.9);
    // LPC accuracy is limited to about f0 / 4 (formant_tracking.md); the mask covers at least 0.5 ERB more.
    CHECK (std::abs (t.formantHz (0) - 730.0) < f0 / 4.0 + 60.0);
    CHECK (t.protectionAt (730.0) > 0.7f);
    CHECK (t.protectionAt (5000.0) == 0.0f);
    // Noise is not a voice: no confidence, no protection.
    std::mt19937 rng (3);
    std::exponential_distribution<double> e (1.0);
    for (int i = 0; i < 200; ++i)
    {
        for (auto& p : power)
            p = (float) (mean * e (rng));
        t.analyse (power.data());
    }
    CHECK (t.confidence() < 0.05);
    CHECK (t.protectionAt (730.0) < 0.05f);
}

TEST_CASE ("The masking model tells audible resonances from masked ones", "[engine][masking]")
{
    // The same +10 dB excess at 2.7 kHz: alone, below a loud band one octave down (91 dB SPL in all: its
    // upward spread reaches 2.7 kHz ~18 dB down), and below the threshold in quiet.
    SpectralAnalyzer a;
    const double fs = 48000.0;
    const int N = 2048;
    a.prepare ({ fs, N, N / 4 });
    const double df = fs / N, fsPower = dbToPower (a.fullScaleDb());
    auto weightAt = [&] (double loudDb, double weakDb) {
        std::vector<float> power ((std::size_t) N / 2 + 1), evidence ((std::size_t) N / 2 + 1, 0.0f);
        std::mt19937 rng (5);
        std::exponential_distribution<double> e (1.0);
        const int k0 = (int) std::lround (2700.0 / df);
        MaskingModel m;
        m.prepare (a);
        a.reset();
        for (int f = 0; f < 60; ++f)
        {
            for (int k = 0; k <= N / 2; ++k)
            {
                const double hz = k * df;
                double db = weakDb - 10.0;
                if (hz > 1200.0 && hz < 1900.0) db = loudDb;
                if (std::abs (k - k0) <= 1) db = weakDb;
                power[(std::size_t) k] = (float) (fsPower * dbToPower (db) * e (rng));
            }
            a.analyse (power.data(), 0.5, 0.5);
        }
        for (int k = k0 - 2; k <= k0 + 2; ++k)
            evidence[(std::size_t) k] = 10.0f;
        m.analyse (a, evidence.data());
        return m.weight()[k0];
    };
    const float alone = weightAt (-130.0, -62.0), masked = weightAt (-20.0, -62.0), quiet = weightAt (-130.0, -114.0);
    INFO ("audibility: alone " << alone << ", below a loud band " << masked << ", near the threshold in quiet " << quiet);
    CHECK (alone > 0.9f);
    CHECK (masked < 0.1f);
    CHECK (quiet < 0.1f);
}

TEST_CASE ("A fixed resonance on moving partials is confirmed by the long-term envelope", "[engine][resonance][fixed]")
{
    // A gliding harmonic tone (like speech intonation) through a +10 dB Q12 resonance at 2 kHz: at any moment
    // only some partial crosses it, over seconds the bump stays. Confirmation must deepen the cut there and
    // leave the same tone without resonance alone.
    const double fs = 48000.0;
    const int n = (int) (6.0 * fs), start = (int) (3.0 * fs);
    std::vector<float> tone ((std::size_t) n, 0.0f);
    std::vector<double> phase (60, 0.0);
    for (int i = 0; i < n; ++i)
    {
        const double f0 = 130.0 * std::pow (2.0, 0.12 * std::sin (2.0 * kPi * 0.3 * i / fs)); // at most 0.23 oct/s
        double v = 0.0;
        for (int h = 1; h <= 60; ++h)
        {
            phase[(std::size_t) h - 1] += 2.0 * kPi * f0 * h / fs;
            v += std::sin (phase[(std::size_t) h - 1]) / h;
        }
        tone[(std::size_t) i] = (float) (0.15 * v);
    }
    const auto resonant = withResonance (tone, 2000.0, 10.0, 12.0, fs);
    auto cut = [&] (const std::vector<float>& x, bool confirm) {
        EngineSettings s = neutral();
        s.mode = ProcessingMode::SpectralControl;
        s.depth = 0.5;              // the default depth and sensitivity
        s.fixedConfirmation = confirm;
        const auto y = run (x, fs, s)[0];
        return levelAt (y, start, 2000.0, fs, 120.0) - levelAt (x, start, 2000.0, fs, 120.0);
    };
    const double with = cut (resonant, true), without = cut (resonant, false), clean = cut (tone, true);
    INFO ("default settings: confirmed " << with << " dB, unconfirmed " << without << " dB, clean tone " << clean << " dB");
    CHECK (with < without - 0.5);
    CHECK (std::abs (clean) < 0.3);
}

TEST_CASE ("Band restoration continues a band-limited recording and leaves full-band ones alone", "[engine][restore]")
{
    // Noise with a -4.5 dB/octave slope (like a bright mix), cut at 12 kHz by a brick wall (a lossy encoder),
    // and the same noise with a gentle 12 dB/octave roll-off from 6 kHz (a naturally dark recording). Both generations.
    const int algorithm = GENERATE (5, 6);
    const double fs = 48000.0;
    const int order = 18, n = 1 << order, start = 3 * n / 4; // 5.5 s; measured after detection and settling
    RealFft fft;
    fft.prepare (order);
    const auto white = noise (n, 11u, 1.0);
    std::vector<std::complex<float>> spec ((std::size_t) n / 2 + 1);
    auto shaped = [&] (double cutHz, double darkHz) {
        fft.forward (white.data(), spec.data());
        for (int k = 0; k <= n / 2; ++k)
        {
            const double f = std::max (20.0, k * fs / n);
            double g = std::pow (f / 1000.0, -4.5 / 6.02);
            if (cutHz > 0.0 && f > cutHz) g = 0.0;
            if (darkHz > 0.0) g /= 1.0 + (f / darkHz) * (f / darkHz);
            spec[(std::size_t) k] *= (float) g;
        }
        std::vector<float> x ((std::size_t) n);
        fft.inverse (spec.data(), x.data());
        for (auto& v : x) v *= 0.02f;
        return x;
    };
    auto process = [&] (const std::vector<float>& x, double restore, double& cutoff) {
        EngineSettings s = neutral();
        s.mode = ProcessingMode::SpectralEnhance;
        s.restore = restore;
        s.algorithm = algorithm;
        SpectrairEngine e;
        const auto y = run (x, fs, s, 512, 1, nullptr, &e)[0];
        cutoff = e.bandRestorer().cutoffHz();
        return y;
    };
    const auto full = shaped (0.0, 0.0), cut = shaped (12000.0, 0.0), dark = shaped (0.0, 6000.0);
    auto quiet = cut;
    for (auto& v : quiet) v *= 0.03f; // 30 dB lower: the restored band must follow
    double fc = 0.0, fullFc = 0.0, darkFc = 0.0, off = 0.0, quietFc = 0.0;
    const double quietDb = levelAt (process (quiet, 1.0, quietFc), start, 14500.0, fs, 1500.0) + 30.458;
    const auto y = process (cut, 1.0, fc), yf = process (full, 1.0, fullFc), yd = process (dark, 1.0, darkFc), y0 = process (cut, 0.0, off);
    const double original = levelAt (full, start, 14500.0, fs, 1500.0), restored = levelAt (y, start, 14500.0, fs, 1500.0);
    const double without = levelAt (y0, start, 14500.0, fs, 1500.0);
    const double below = levelAt (y, start, 9000.0, fs, 1500.0) - levelAt (cut, start, 9000.0, fs, 1500.0);
    INFO ("algorithm " << algorithm << "; cutoffs: cut " << fc << ", full band " << fullFc << ", dark " << darkFc << " Hz; 13-16 kHz: original " << original
          << " dB, restored " << restored << " (30 dB quieter input: " << quietDb << ") dB, without " << without << " dB; 7.5-10.5 kHz change " << below << " dB");
    CHECK (std::abs (fc - 12000.0) <= 500.0);
    CHECK (fullFc == 0.0);
    CHECK (darkFc == 0.0);
    CHECK (without < original - 40.0);
    CHECK (std::abs (restored - original) < 6.0);
    CHECK (std::abs (quietDb - restored) < 1.5);
    CHECK (std::abs (below) < 0.3);
    CHECK (levelAt (yd, start, 14500.0, fs, 1500.0) - levelAt (dark, start, 14500.0, fs, 1500.0) < 0.3);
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
        // The air of v0.4 (a bell at 5 kHz) on a dark source; v0.5's sits above 7 kHz, where this tone has almost nothing.
        const auto x = withResonance (harmonicTone (150.0, (int) (3.0 * fs), fs, -9.0), 3500.0, 10.0, 10.0, fs);
        EngineSettings s;
        s.algorithm = 4;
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

    SECTION ("v0.5: strong air on a bright source is scaled by the budget too")
    {
        const auto x = withResonance (harmonicTone (150.0, (int) (3.0 * fs), fs, -3.0), 3500.0, 10.0, 10.0, fs);
        EngineSettings s;
        s.depth = 0.6; s.midAir = 1.0; s.highAir = 1.0; s.harmonicDensity = 1.0; s.enhanceCeilingDb = 12.0;
        s.spectralBudget = 0.0;
        const auto tight = measure (x, s);
        s.spectralBudget = 1.0;
        const auto open = measure (x, s);
        INFO ("tight: lift " << tight.lift << " dB, lambda_e " << tight.lambdaE << "; unlimited: lift " << open.lift << " dB");
        CHECK (tight.lambdaE < 0.9);
        CHECK (tight.lift < open.lift);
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

TEST_CASE ("Eco analyses every other frame, catches onsets and does not depend on the block size", "[engine][eco]")
{
    const double fs = 48000.0;
    const int n = (int) (4.0 * fs);
    auto x = withResonance (harmonicTone (200.0, n, fs, -6.0, 0.3), 3000.0, 12.0, 15.0, fs);
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 1.0; s.sensitivity = 0.6;
    auto atResonance = [&] (QualityMode q, int block, std::vector<float>* out = nullptr) {
        s.quality = q;
        SpectrairEngine e;
        const auto y = run (x, fs, s, block, 1, nullptr, &e);
        if (out != nullptr) *out = y[0];
        std::vector<float> aligned (y[0].begin() + e.latencySamples(), y[0].end()), ref (x.begin(), x.end() - e.latencySamples());
        return levelAt (aligned, (int) (2.0 * fs), 3000.0, fs) - levelAt (ref, (int) (2.0 * fs), 3000.0, fs);
    };
    std::vector<float> a, b;
    const double eco = atResonance (QualityMode::Eco, 512, &a), balanced = atResonance (QualityMode::Balanced, 512);
    INFO ("Eco " << eco << " dB, Balanced " << balanced << " dB");
    CHECK (std::abs (eco - balanced) < 1.5);
    atResonance (QualityMode::Eco, 37, &b);
    double d = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) d = std::max (d, (double) std::abs (a[i] - b[i]));
    CHECK (d < 1.0e-6);
    // A burst that starts anywhere in the two-frame cycle is analysed in the frame that shows it: the display
    // (and with it the reduction) must follow within one frame whatever the phase.
    for (int offset : { 0, 256, 512, 768 })
    {
        SpectrairEngine e;
        e.prepare (fs, 256, 1, QualityMode::Eco);
        s.quality = QualityMode::Eco;
        e.setSettings (s);
        std::vector<float> block (256);
        const int start = 40 * 512 + offset;
        int seen = -1;
        for (int at = 0; at < start + 4096 && seen < 0; at += 256)
        {
            for (int i = 0; i < 256; ++i)
                block[(std::size_t) i] = at + i >= start ? 0.3f * (float) std::sin (kTwoPi * 1000.0 * (at + i) / fs) : 0.0f;
            float* io[1] = { block.data() };
            e.process (io, 1, 256);
            if (e.linkedAnalysis().levelDb()[21] - e.linkedAnalysis().fullScaleDb() > -40.0)
                seen = at + 256 - start;
        }
        INFO ("burst offset " << offset << ": analysed " << seen << " samples after its start");
        CHECK (seen > 0);
        CHECK (seen <= 1024);
    }
}

TEST_CASE ("Silence rests, sound resumes, and the output stays silent in between", "[engine][silence]")
{
    const double fs = 48000.0;
    const int sound = (int) (2.0 * fs), pause = (int) (3.0 * fs), n = 2 * sound + pause;
    const auto tone = withResonance (harmonicTone (200.0, sound, fs, -6.0, 0.3), 3000.0, 12.0, 15.0, fs);
    std::vector<float> x ((std::size_t) n, 0.0f);
    std::copy (tone.begin(), tone.end(), x.begin());
    std::copy (tone.begin(), tone.end(), x.begin() + sound + pause);
    EngineSettings s;
    s.depth = 1.0; s.sensitivity = 0.6; s.midAir = 0.5; s.harmonicDensity = 0.5; s.quality = GENERATE (QualityMode::Eco, QualityMode::Balanced, QualityMode::LowLatency);
    SpectrairEngine e;
    const auto y = run (x, fs, s, 480, 1, nullptr, &e)[0];
    const int lat = e.latencySamples();
    double inPause = 0.0;
    for (int i = sound + (int) (0.5 * fs); i < sound + pause; ++i)
        inPause = std::max (inPause, (double) std::abs (y[(std::size_t) i]));
    CHECK (inPause < 1.0e-6);
    // The second time the resonance is cut like the first (the long-term evidence survives the pause).
    auto cut = [&] (int start) {
        std::vector<float> in (tone.begin() + (int) (1.0 * fs), tone.begin() + (int) (1.8 * fs)), out (y.begin() + start + lat + (int) (1.0 * fs), y.begin() + start + lat + (int) (1.8 * fs));
        return levelAt (out, 0, 3000.0, fs) - levelAt (in, 0, 3000.0, fs);
    };
    INFO ("quality " << (int) s.quality << ": cut before the pause " << cut (0) << " dB, after it " << cut (sound + pause) << " dB");
    CHECK (cut (0) < -2.0);
    CHECK (cut (sound + pause) < cut (0) + 0.5);
}

TEST_CASE ("The note profile finds a body resonance across the notes of a melody", "[engine][resonance][notes]")
{
    // Plucked notes, one every 0.3 s; a +10 dB resonance of the body at 165 Hz lifts the note that falls on it.
    // Inside a frame there is nothing below a fundamental to compare it with: only the other notes tell.
    const double fs = 48000.0;
    const int n = (int) (8.0 * fs), start = (int) (3.0 * fs), step = (int) (0.3 * fs);
    const double notes[] = { 98.0, 110.0, 130.8, 146.8, 164.8, 196.0, 220.0, 261.6, 329.6, 392.0 };
    std::mt19937 rng (5);
    std::vector<float> clean ((std::size_t) n, 0.0f);
    for (int at = 0; at < n; at += step)
    {
        const double f0 = notes[rng() % 10];
        for (int i = 0; i < 3 * step && at + i < n; ++i)
        {
            const double t = i / fs, attack = std::min (1.0, t / 0.004) * std::min (1.0, (3 * step - i) / (0.02 * fs));
            double v = 0.0;
            for (int h = 1; h <= 20; ++h)
                v += std::pow ((double) h, -1.5) * std::sin (kTwoPi * f0 * h * t + h) * std::exp (-t / 0.8 * (1.0 + 0.03 * h));
            clean[(std::size_t) (at + i)] += (float) (0.12 * attack * v);
        }
    }
    const auto boomy = withResonance (clean, 165.0, 10.0, 10.0, fs);
    EngineSettings s;
    s.mode = ProcessingMode::Instrument;
    s.depth = 0.6; s.lowHz = 60.0; s.characterPreservation = 0.4; s.midAir = s.highAir = s.harmonicDensity = 0.0;
    auto cut = [&] (const std::vector<float>& x) {
        SpectrairEngine e;
        const auto y = run (x, fs, s, 512, 1, nullptr, &e)[0];
        const std::vector<float> aligned (y.begin() + e.latencySamples(), y.end()), ref (x.begin(), x.end() - e.latencySamples());
        return levelAt (aligned, start, 164.8, fs) - levelAt (ref, start, 164.8, fs);
    };
    s.selectivity = 0.8;
    const double withProfile = cut (boomy), onClean = cut (clean);
    s.noteProfile = false;
    const double without = cut (boomy);
    s.noteProfile = true;
    s.selectivity = 0.5;
    const double atDefault = cut (boomy);
    s.noteProfile = false;
    const double defaultWithout = cut (boomy);
    INFO ("cut at 165 Hz: note profile " << withProfile << " dB (clean " << onClean << "), without it " << without << " dB; Selectivity 50 %: " << atDefault << " dB");
    CHECK (withProfile < -1.5);
    CHECK (withProfile < without - 1.0);
    CHECK (onClean > withProfile + 1.0);
    CHECK (atDefault == defaultWithout); // joins above 50 % only
}

namespace
{
/** A harmonic tone whose pitch glides like speech intonation, partials falling by 6 dB per octave. */
std::vector<float> glidingTone (double f0, double octaves, double rateHz, int n, double fs, int partials = 60)
{
    std::vector<float> x ((std::size_t) n, 0.0f);
    std::vector<double> phase ((std::size_t) partials, 0.0);
    for (int i = 0; i < n; ++i)
    {
        const double f = f0 * std::pow (2.0, octaves * std::sin (kTwoPi * rateHz * i / fs));
        double v = 0.0;
        for (int h = 1; h <= partials && h * f < 0.45 * fs; ++h)
        {
            phase[(std::size_t) h - 1] += kTwoPi * f * h / fs;
            v += std::sin (phase[(std::size_t) h - 1]) / h;
        }
        x[(std::size_t) i] = (float) (0.15 * v);
    }
    return x;
}
} // namespace

TEST_CASE ("Resonances are found between the sparse partials of a high voice", "[engine][resonance][voice]")
{
    // 350 Hz: the partials around 700 Hz are 3 to 5 ERB apart, more than the usual neighbourhood reaches.
    const double fs = 48000.0;
    const int n = (int) (5.0 * fs), start = (int) (2.5 * fs);
    const auto tone = glidingTone (350.0, 0.02, 5.0, n, fs, 40); // vibrato
    const auto resonant = withResonance (tone, 700.0, 10.0, 8.0, fs);
    EngineSettings s = neutral();
    s.mode = ProcessingMode::SpectralControl;
    s.depth = 0.5;
    auto change = [&] (const std::vector<float>& x, double f) {
        const auto y = run (x, fs, s)[0];
        return levelAt (y, start, f, fs, 60.0) - levelAt (x, start, f, fs, 60.0);
    };
    const double cut = change (resonant, 700.0), fundamental = change (resonant, 350.0), clean = change (tone, 700.0);
    INFO ("cut at 700 Hz " << cut << " dB, fundamental " << fundamental << " dB, clean " << clean << " dB");
    CHECK (cut < -1.0);
    CHECK (std::abs (fundamental) < 0.1); // nothing below it: no line, no cut
    CHECK (std::abs (clean) < 0.1);
}

TEST_CASE ("The tone of a drum is left alone until Selectivity asks for rings", "[engine][resonance][drums]")
{
    // Snare: a 190 Hz tone inside its own noise. With every hit it stands above the noise around it, like a ring does.
    const double fs = 48000.0;
    const int n = (int) (12.0 * fs), start = (int) (6.0 * fs), step = (int) (0.6 * fs);
    std::vector<float> snare ((std::size_t) n, 0.0f), ringing;
    const auto wires = noise (n, 11, 0.12);
    for (int i = 0; i < n; ++i)
    {
        const double t = (i % step) / fs;
        snare[(std::size_t) i] = (float) (0.12 * std::sin (kTwoPi * 190.0 * t) * std::exp (-t / 0.05) + wires[(std::size_t) i] * std::exp (-t / 0.07));
    }
    ringing = snare;
    for (int i = 0; i < n; ++i)
    {
        const double t = (i % step) / fs;
        ringing[(std::size_t) i] += (float) (0.04 * std::sin (kTwoPi * 900.0 * t) * std::exp (-t / 0.15));
    }
    EngineSettings s = neutral();
    s.mode = ProcessingMode::Instrument;
    s.depth = 0.5;
    auto change = [&] (const std::vector<float>& x, double f) {
        const auto y = run (x, fs, s)[0];
        return levelAt (y, start, f, fs, 20.0) - levelAt (x, start, f, fs, 20.0);
    };
    const double toneAtDefault = change (snare, 190.0);
    s.selectivity = 0.8;
    s.lowHz = 300.0; // as the presets for rings do: the tone of the drum stays out
    const double ring = change (ringing, 900.0), toneWithRingSettings = change (ringing, 190.0);
    INFO ("default: the drum's tone " << toneAtDefault << " dB; for rings: ring " << ring << " dB, the drum's tone " << toneWithRingSettings << " dB");
    CHECK (std::abs (toneAtDefault) < 0.3);
    CHECK (ring < -1.5);
    CHECK (std::abs (toneWithRingSettings) < 0.3);
}

TEST_CASE ("Vocal Integrity leaves moderate fixed peaks alone and cuts strong ones", "[engine][resonance][voice]")
{
    // Two fixed peaks on a gliding voice-like tone: +8 dB and broad, as a singer's upper formant, and +15 dB and narrow.
    // On instruments the confirmation lowers the threshold and takes both; on voices only the strong one goes.
    const double fs = 48000.0;
    const int n = (int) (10.0 * fs), start = (int) (6.0 * fs);
    const auto tone = glidingTone (150.0, 0.15, 0.4, n, fs);
    const auto natural = withResonance (tone, 3200.0, 8.0, 6.0, fs), resonant = withResonance (tone, 3200.0, 15.0, 12.0, fs);
    auto change = [&] (const std::vector<float>& x, ProcessingMode mode) {
        EngineSettings s = neutral();
        s.mode = mode;
        s.depth = 0.5;
        const auto y = run (x, fs, s)[0];
        return levelAt (y, start, 3200.0, fs, 150.0) - levelAt (x, start, 3200.0, fs, 150.0);
    };
    const double voiceNatural = change (natural, ProcessingMode::VocalIntegrity), voiceResonant = change (resonant, ProcessingMode::VocalIntegrity);
    const double instrumentNatural = change (natural, ProcessingMode::Instrument), instrumentResonant = change (resonant, ProcessingMode::Instrument);
    INFO ("voice: formant-like peak " << voiceNatural << " dB, resonance " << voiceResonant << " dB; instrument: " << instrumentNatural << " / " << instrumentResonant << " dB");
    CHECK (voiceNatural > -0.1);
    CHECK (instrumentNatural < -0.3);
    CHECK (voiceResonant < -1.2);
    CHECK (instrumentResonant < voiceResonant);
}

TEST_CASE ("The air does not fill in a confirmed resonance", "[engine][coordination]")
{
    // A gliding tone through a +12 dB resonance at 6 kHz, inside the region of Mid Air: the cut comes and goes with the
    // partials, and the lift must not return in between. Uncoordinated, the two work against each other.
    const double fs = 48000.0;
    const int n = (int) (10.0 * fs), start = (int) (6.0 * fs);
    const auto resonant = withResonance (glidingTone (150.0, 0.15, 0.4, n, fs, 110), 6000.0, 12.0, 8.0, fs);
    auto change = [&] (double air, bool coordinated, double f) {
        EngineSettings s = neutral();
        s.mode = ProcessingMode::Instrument;
        s.depth = 0.5;
        s.midAir = air;
        s.spectralBudget = 1.0;
        s.coordination = coordinated;
        const auto y = run (resonant, fs, s)[0];
        return levelAt (y, start, f, fs, 250.0) - levelAt (resonant, start, f, fs, 250.0);
    };
    const double alone = change (0.0, true, 6000.0), with = change (1.0, true, 6000.0), series = change (1.0, false, 6000.0);
    // The lift is there beside the resonance: v0.5's Mid Air sits at 7 kHz, steep below it (2-5 kHz is left alone).
    const double beside = change (1.0, true, 8500.0) - change (0.0, true, 8500.0);
    INFO ("at the resonance: control alone " << alone << " dB, with air " << with << " dB, uncoordinated " << series << " dB; lift beside it " << beside << " dB");
    CHECK (alone < -1.0);
    CHECK (with < alone + 0.3);
    CHECK (series > with + 0.7);
    CHECK (beside > 0.7);
}

TEST_CASE ("Surgical Bass cuts a low resonance deeper and leaves its neighbours", "[engine][bass]")
{
    // White noise with a +10 dB, Q 12 resonance at 100 Hz: the main path cuts about 80-120 Hz alike (a bin of 23.4 Hz),
    // the bells of the long analysis (5.9 Hz) cut the resonance itself.
    const double fs = 48000.0;
    const auto x = withResonance (noise ((int) (8.0 * fs), 7, 0.1), 100.0, 10.0, 12.0, fs);
    auto change = [&] (bool surgical, double f) {
        EngineSettings s;
        s.depth = 0.8;
        s.surgicalBass = surgical;
        SpectrairEngine e;
        const auto y = run (x, fs, s, 512, 1, nullptr, &e)[0];
        const int start = (int) (4.0 * fs);
        return levelAt (y, start + e.latencySamples(), f, fs, 6.0) - levelAt (x, start, f, fs, 6.0);
    };
    const double offAt = change (false, 100.0), onAt = change (true, 100.0);
    const double offBelow = change (false, 80.0), onBelow = change (true, 80.0);
    const double offAbove = change (false, 120.0), onAbove = change (true, 120.0);
    INFO ("100 Hz " << offAt << " -> " << onAt << ", 80 Hz " << offBelow << " -> " << onBelow << ", 120 Hz " << offAbove << " -> " << onAbove);
    CHECK (onAt < offAt - 0.3);
    CHECK (std::abs (onBelow) < 0.5 * std::abs (offBelow));
    CHECK (std::abs (onAbove) < 0.5 * std::abs (offAbove));
}

// The song profile: long-term evidence learned over a whole song and known from the first note on.
#include "DSP/Core/MathUtils.h"
#include "DSP/Filtering/Biquad.h"
#include "Engine/SpectrairEngine.h"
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

/** Applied cut (dB, the largest within 60 Hz of hz) at every frame, and the time in the signal its frame is centred on. */
struct Cut { std::vector<double> db, seconds; };

struct Run
{
    std::vector<float> out;
    Cut cut;
};

Run run (const std::vector<float>& x, const EngineSettings& s, const SongProfile* profile, double hz = 0.0, double fs = kFs, int block = 256)
{
    SpectrairEngine e;
    e.prepare (fs, block, 1, s.quality, s.limiter);
    e.setSettings (s);
    if (profile != nullptr)
        e.useSong (profile);
    e.reset();
    Run r { x, {} };
    long long frames = 0;
    for (int i = 0; i < (int) x.size(); i += block)
    {
        const int n = std::min (block, (int) x.size() - i);
        float* io[1] = { r.out.data() + i };
        e.process (io, 1, n);
        if (hz > 0.0 && e.framesProcessed() != frames)
        {
            frames = e.framesProcessed();
            const double df = fs / e.fftSize();
            float most = 0.0f;
            for (int k = std::max (1, (int) ((hz - 60.0) / df)); k <= (int) std::ceil ((hz + 60.0) / df); ++k)
                most = std::max (most, e.displayReductionDb()[k]);
            r.cut.db.push_back (most);
            r.cut.seconds.push_back ((i + n - e.fftSize() / 2) / fs);
        }
    }
    return r;
}

SongProfile learn (const std::vector<float>& x, const EngineSettings& s, double fs = kFs)
{
    SpectrairEngine e;
    e.prepare (fs, 512, 1, s.quality);
    e.setSettings (s);
    e.startSong();
    auto y = x;
    for (int i = 0; i < (int) y.size(); i += 512)
    {
        float* io[1] = { y.data() + i };
        e.process (io, 1, std::min (512, (int) y.size() - i));
    }
    SongProfile p;
    e.captureSong (p);
    return p;
}

double mean (const Cut& c, double from, double to)
{
    double sum = 0.0;
    int n = 0;
    for (std::size_t i = 0; i < c.db.size(); ++i)
        if (c.seconds[i] >= from && c.seconds[i] < to)
        {
            sum += c.db[i];
            ++n;
        }
    return n > 0 ? sum / n : 0.0;
}

/** Harmonic tone with a gliding pitch, like speech intonation. */
std::vector<float> gliding (double seconds, double f0 = 150.0, double fs = kFs)
{
    std::vector<float> x ((std::size_t) (seconds * fs));
    std::vector<double> phase (100, 0.0);
    for (std::size_t i = 0; i < x.size(); ++i)
    {
        const double f = f0 * std::pow (2.0, 0.15 * std::sin (kTwoPi * 0.4 * (double) i / fs));
        double v = 0.0;
        for (int h = 1; h <= 100 && h * f < 0.45 * fs; ++h)
        {
            phase[(std::size_t) h - 1] += kTwoPi * f * h / fs;
            v += std::sin (phase[(std::size_t) h - 1]) / h;
        }
        x[i] = (float) (0.12 * v);
    }
    return x;
}

EngineSettings control()
{
    EngineSettings s;
    s.mode = ProcessingMode::SpectralControl;
    return s;
}
} // namespace

TEST_CASE ("A known song is cut from the first note on", "[song]")
{
    const auto x = withResonance (gliding (12.0), 3200.0, 12.0, 12.0, kFs);
    const auto s = control();
    const auto profile = learn (x, s);
    REQUIRE (profile.seconds > 11.0);
    const auto adaptive = run (x, s, nullptr, 3200.0), known = run (x, s, &profile, 3200.0);
    const double settled = mean (known.cut, 6.0, 11.0);
    INFO ("settled " << settled << " dB; first 0.4 s: gathered on the fly " << mean (adaptive.cut, 0.0, 0.4) << " dB, known song " << mean (known.cut, 0.0, 0.4) << " dB");
    CHECK (settled > 2.0);
    CHECK (mean (adaptive.cut, 0.0, 0.4) < 0.2 * settled);
    CHECK (mean (known.cut, 0.0, 0.4) > 0.7 * settled);
}

TEST_CASE ("Zero Latency with a known song: the filters are in place before the first sample", "[song][zero]")
{
    // Without the song, the first notes of Zero Latency pass uncut for the first 30 ms or so, and longer while the
    // evidence builds up. With it, the filters already hold the cut that the song needs when playback starts.
    const auto x = withResonance (gliding (8.0), 3200.0, 12.0, 12.0, kFs);
    auto s = control();
    s.quality = QualityMode::ZeroLatency;
    const auto profile = learn (x, s);
    const auto adaptive = run (x, s, nullptr, 3200.0, kFs, 256), known = run (x, s, &profile, 3200.0, kFs, 256);
    auto level = [&] (const std::vector<float>& v, int from, int to) { // energy around 3.2 kHz
        Biquad f;
        f.design (Biquad::Type::BandPass, 3200.0, 8.0, 0.0, kFs);
        double e = 0.0;
        for (int i = 0; i < to; ++i)
        {
            const double u = f.process (v[(std::size_t) i]);
            if (i >= from)
                e += u * u;
        }
        return 10.0 * std::log10 (e);
    };
    const int ms10 = (int) (0.01 * kFs);
    const double first = level (known.out, 0, ms10) - level (x, 0, ms10), before = level (adaptive.out, 0, ms10) - level (x, 0, ms10);
    const double settled = level (known.out, 5 * (int) kFs, 7 * (int) kFs) - level (x, 5 * (int) kFs, 7 * (int) kFs);
    INFO ("change around the resonance in the first 10 ms: on the fly " << before << " dB, known song " << first << " dB; settled " << settled << " dB");
    CHECK (settled < -2.0);
    CHECK (before > 0.1 * settled);
    CHECK (first < 0.6 * settled);
}

TEST_CASE ("With a known song the place where playback starts hardly matters", "[song]")
{
    const auto x = withResonance (gliding (10.0), 3200.0, 12.0, 12.0, kFs);
    const auto s = control();
    const auto profile = learn (x, s);
    const int offset = 512 * 420; // 4.48 s, on the frame grid of the full run
    const std::vector<float> later (x.begin() + offset, x.end());
    auto difference = [&] (const SongProfile* p) { // mean |difference of the cut| in the first 0.5 s after the later start
        const auto whole = run (x, s, p, 3200.0, kFs, 512), part = run (later, s, p, 3200.0, kFs, 512);
        double sum = 0.0;
        int n = 0;
        for (std::size_t i = 0; i < part.cut.db.size() && part.cut.seconds[i] < 0.5; ++i)
            if (part.cut.seconds[i] >= 0.0)
            {
                sum += std::abs (part.cut.db[i] - whole.cut.db[i + 420]);
                ++n;
            }
        return sum / n;
    };
    const double adaptive = difference (nullptr), known = difference (&profile);
    INFO ("difference of the cut after a start in the middle: gathered on the fly " << adaptive << " dB, known song " << known << " dB");
    CHECK (known < 0.35 * adaptive);
    CHECK (known < 1.0);
}

TEST_CASE ("A profile fits every quality mode and sample rate", "[song]")
{
    const auto s = control();
    const auto profile = learn (withResonance (gliding (10.0), 3200.0, 12.0, 12.0, kFs), s);
    auto other = s;
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    other.quality = GENERATE (QualityMode::Eco, QualityMode::Balanced, QualityMode::Ultra, QualityMode::ZeroLatency);
    const auto x = withResonance (gliding (1.5, 150.0, fs), 3200.0, 12.0, 12.0, fs);
    const double known = mean (run (x, other, &profile, 3200.0, fs).cut, 0.1, 0.5), adaptive = mean (run (x, other, nullptr, 3200.0, fs).cut, 0.1, 0.5);
    INFO ("quality " << (int) other.quality << ", " << fs << " Hz: known " << known << " dB, on the fly " << adaptive << " dB");
    CHECK (known > 1.5);
    CHECK (known > adaptive + 1.0);
}

TEST_CASE ("Learning a song changes nothing in the sound and allocates nothing", "[song][realtime]")
{
    const auto x = withResonance (gliding (2.0), 3200.0, 12.0, 12.0, kFs);
    EngineSettings s; // Hybrid, with everything on
    s.midAir = 0.4; s.harmonicDensity = 0.3;
    s.quality = GENERATE (QualityMode::Balanced, QualityMode::ZeroLatency);
    SpectrairEngine a, b;
    for (auto* e : { &a, &b })
    {
        e->prepare (kFs, 480, 2, s.quality);
        e->setSettings (s);
    }
    b.startSong();
    auto ya = x, yb = x, ra = x, rb = x;
    SongProfile p;
    ScopedAllocationCounter counter;
    for (int i = 0; i + 480 <= (int) x.size(); i += 480)
    {
        float* ioA[2] = { ya.data() + i, ra.data() + i };
        float* ioB[2] = { yb.data() + i, rb.data() + i };
        a.process (ioA, 2, 480);
        b.process (ioB, 2, 480);
        if (i % 9600 == 0)
            b.captureSong (p);
    }
    b.stopSong();
    b.useSong (&p);
    b.useSong (nullptr);
    const auto allocations = counter.allocations();
    CHECK (allocations == 0);
    CHECK (ya == yb);
    CHECK (ra == rb);
}

TEST_CASE ("With a known song the result does not depend on the block size", "[song][realtime]")
{
    const auto x = withResonance (gliding (2.0), 3200.0, 12.0, 12.0, kFs);
    EngineSettings s;
    s.quality = GENERATE (QualityMode::Balanced, QualityMode::Eco, QualityMode::ZeroLatency);
    const auto profile = learn (x, s);
    const auto a = run (x, s, &profile, 0.0, kFs, 1024), b = run (x, s, &profile, 0.0, kFs, 77);
    CHECK (a.out == b.out);
}

TEST_CASE ("On a voice a known song tells the formant of a held vowel from a resonance", "[song][voice]")
{
    // A "song" of vowels: a formant-like peak that visits other places, and a fixed resonance at 4.6 kHz. Then a
    // passage that holds one vowel, with its peak above the range of the formant tracker: on the fly it looks as fixed
    // as the resonance.
    std::vector<float> song;
    for (const double formant : { 1300.0, 3100.0, 1000.0, 1900.0, 2500.0, 1600.0, 3600.0, 1150.0, 2100.0, 2800.0 })
    {
        const auto vowel = withResonance (gliding (2.5, 150.0 + 0.01 * formant), formant, 10.0, 8.0, kFs);
        song.insert (song.end(), vowel.begin(), vowel.end());
    }
    song = withResonance (song, 4600.0, 11.0, 10.0, kFs);
    const auto held = withResonance (withResonance (gliding (8.0, 170.0), 3100.0, 11.0, 10.0, kFs), 4600.0, 11.0, 10.0, kFs);
    EngineSettings s;
    s.mode = ProcessingMode::VocalIntegrity;
    s.depth = 0.7;
    s.characterPreservation = 0.6;
    const auto profile = learn (song, s);
    auto share = [&] (const SongProfile* p) { // cut of the vowel's peak against the cut of the resonance
        return mean (run (held, s, p, 3100.0).cut, 4.0, 8.0) / mean (run (held, s, p, 4600.0).cut, 4.0, 8.0);
    };
    const double adaptive = share (nullptr), known = share (&profile);
    const double resonance = mean (run (held, s, &profile, 4600.0).cut, 4.0, 8.0);
    INFO ("cut of the formant relative to the cut of the resonance: on the fly " << adaptive << ", known song " << known << " (resonance " << resonance << " dB)");
    CHECK (resonance > 1.0);
    CHECK (known < 0.3 * adaptive);
}

TEST_CASE ("Hiss after digital silence is background, not programme", "[engine][presence]")
{
    // A pause of zeros used to pull the noise floor to -200 dB; for minutes afterwards hiss got air like a programme.
    std::vector<float> x ((std::size_t) (12.0 * kFs), 0.0f);
    const auto hiss = noise ((int) x.size(), 3, 3.0e-4); // about -70 dBFS
    std::copy (hiss.begin() + (int) (2.0 * kFs), hiss.end(), x.begin() + (int) (2.0 * kFs));
    EngineSettings s;
    s.mode = ProcessingMode::SpectralEnhance;
    s.midAir = s.highAir = 1.0;
    SpectrairEngine e;
    e.prepare (kFs, 512, 1, s.quality);
    e.setSettings (s);
    auto y = x;
    for (int i = 0; i + 512 <= (int) y.size(); i += 512)
    {
        float* io[1] = { y.data() + i };
        e.process (io, 1, 512);
    }
    const int from = (int) (9.0 * kFs);
    const double lift = levelAt (y, from, 9000.0, kFs, 3000.0) - levelAt (x, from, 9000.0, kFs, 3000.0);
    INFO ("lift of the hiss seven seconds after it starts: " << lift << " dB");
    CHECK (lift < 0.6);
}

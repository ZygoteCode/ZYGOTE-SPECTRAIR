// Restore v0.6: the band a recording has lost, made of breath and harmonics (ZHRE/LostBand.h, ZHRE/BandRestorer.h).
#include "Engine/SpectrairEngine.h"
#include "Support/TestSignals.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <vector>

using namespace spectrair;
using namespace spectrair::test;

namespace
{
using Channels = std::vector<std::vector<float>>;

/** Everything above cutHz removed; slopeDbPerOct around 1 kHz and lowHz (nothing below) applied on the way. */
std::vector<float> shaped (std::vector<float> x, double fs, double cutHz, double slopeDbPerOct = 0.0, double lowHz = 0.0)
{
    int order = 0;
    while ((1 << order) < (int) x.size()) ++order;
    const std::size_t length = x.size();
    x.resize ((std::size_t) 1 << order, 0.0f);
    RealFft fft;
    fft.prepare (order);
    std::vector<std::complex<float>> spec (x.size() / 2 + 1);
    fft.forward (x.data(), spec.data());
    for (std::size_t k = 0; k < spec.size(); ++k)
    {
        const double f = std::max (20.0, (double) k * fs / (double) x.size());
        spec[k] *= (float) ((f > cutHz || f < lowHz) ? 0.0 : std::pow (f / 1000.0, slopeDbPerOct / 6.0206));
    }
    fft.inverse (spec.data(), x.data());
    x.resize (length);
    return x;
}

EngineSettings restoring (double hz, double amount = 1.0, int algorithm = 6)
{
    EngineSettings s;
    s.mode = ProcessingMode::SpectralEnhance;
    s.restore = amount;
    s.restoreAuto = hz <= 0.0;
    s.restoreHz = hz;
    s.algorithm = algorithm;
    return s;
}

/** Output in line with the input. */
Channels run (const Channels& x, double fs, const EngineSettings& s, double* cutoff = nullptr, int block = 512)
{
    SpectrairEngine e;
    e.prepare (fs, block, (int) x.size(), s.quality);
    e.setSettings (s);
    Channels io = x;
    const std::size_t length = x[0].size(), latency = (std::size_t) e.latencySamples();
    for (auto& c : io) c.resize (length + latency, 0.0f);
    for (int start = 0; start < (int) io[0].size(); start += block)
    {
        float* p[2] { io[0].data() + start, io.size() > 1 ? io[1].data() + start : nullptr };
        e.process (p, (int) io.size(), std::min (block, (int) io[0].size() - start));
    }
    for (auto& c : io) c.erase (c.begin(), c.begin() + (std::ptrdiff_t) latency);
    if (cutoff != nullptr) *cutoff = e.bandRestorer().cutoffHz();
    return io;
}

/** Mean power between two frequencies over [from, to) seconds, dB. */
double levelOf (const std::vector<float>& x, double fs, double from, double to, double lowHz, double highHz)
{
    Biquad hp[3], lp[3];
    constexpr double q[3] { 0.5176380902, 0.7071067812, 1.9318516526 };
    for (int i = 0; i < 3; ++i)
    {
        hp[i].design (Biquad::Type::HighPass, lowHz, q[i], 0.0, fs);
        lp[i].design (Biquad::Type::LowPass, highHz, q[i], 0.0, fs);
    }
    double sum = 0.0;
    const int a = (int) (from * fs), b = std::min ((int) x.size(), (int) (to * fs));
    for (int i = std::max (0, a - 2000); i < b; ++i)
    {
        double v = x[(std::size_t) i];
        for (auto& f : hp) v = f.process (v);
        for (auto& f : lp) v = f.process (v);
        if (i >= a) sum += v * v;
    }
    return powerToDb (sum / std::max (1, b - a));
}
} // namespace

TEST_CASE ("Restore gives a consonant more highs than a vowel, as real voices have them", "[restore][v06]")
{
    // Vowels (a harmonic tone that falls by 11 dB per octave) and consonants (noise from 2 kHz up), a quarter of a second each,
    // cut at 5 kHz. In real speech and singing cut there the first third of an octave lies 15 to 19 dB below the octave under
    // the cutoff in vowels and 7 dB below it in consonants (the recordings of Research/Experiments/v06_restore_fit.py).
    const double fs = 48000.0;
    const int n = 1 << 18, part = 12000;
    const auto vowel = shaped (harmonicTone (170.0, n, fs, -11.0, 0.4), fs, 5000.0);
    const auto hiss = shaped (noise (n, 5u, 0.05), fs, 5000.0, 0.0, 2000.0);
    std::vector<float> x ((std::size_t) n);
    for (int i = 0; i < n; ++i)
        x[(std::size_t) i] = (i / part) % 2 == 0 ? vowel[(std::size_t) i] : hiss[(std::size_t) i];
    auto ratio = [&] (const std::vector<float>& y, int kind) { // first band above the cutoff against the octave below it
        double above = 0.0, below = 0.0;
        for (int p = 10 + kind; p < 20; p += 2)
        {
            const double from = (p * part + 2400) / fs, to = ((p + 1) * part - 1200) / fs;
            above += dbToPower (levelOf (y, fs, from, to, 5300.0, 6300.0));
            below += dbToPower (levelOf (y, fs, from, to, 2500.0, 4800.0));
        }
        return powerToDb (above / below);
    };
    const auto now = run ({ x }, fs, restoring (5000.0))[0], before = run ({ x }, fs, restoring (5000.0, 1.0, 5))[0];
    const double vowelNow = ratio (now, 0), hissNow = ratio (now, 1), vowelBefore = ratio (before, 0), hissBefore = ratio (before, 1);
    INFO ("5.3-6.3 kHz against 2.5-4.8 kHz: vowel " << vowelNow << " dB, consonant " << hissNow << " dB (v0.5: " << vowelBefore << " and " << hissBefore << ")");
    CHECK (hissNow - vowelNow > 4.0);
    CHECK (hissNow - vowelNow > hissBefore - vowelBefore + 4.0);
    CHECK (vowelNow < -11.0);
    CHECK (hissNow > -11.0);
}

TEST_CASE ("The restored band keeps the stereo picture of the recording", "[restore][v06]")
{
    // The same noise 12 dB quieter and upside down on the right: so must be what is generated.
    const double fs = 48000.0;
    const auto left = shaped (noise (1 << 17, 9u, 0.1), fs, 8000.0, -3.0);
    auto right = left;
    for (auto& v : right) v *= -0.25f;
    const auto y = run ({ left, right }, fs, restoring (8000.0));
    std::vector<float> rest (left.size());
    for (std::size_t i = 0; i < rest.size(); ++i)
        rest[i] = y[1][i] + 0.25f * y[0][i];
    const double l = levelOf (y[0], fs, 1.0, 2.5, 8500.0, 14000.0), r = levelOf (y[1], fs, 1.0, 2.5, 8500.0, 14000.0), d = levelOf (rest, fs, 1.0, 2.5, 8500.0, 14000.0);
    INFO ("8.5-14 kHz: left " << l << " dB, right " << r << " dB, what does not fit the picture " << d << " dB");
    CHECK (l > -60.0);
    CHECK (std::abs (l - r - 12.04) < 0.5);
    CHECK (d < r - 20.0);
}

TEST_CASE ("The restored band falls silent with its source and with its control", "[restore][v06]")
{
    const double fs = 48000.0;
    auto x = shaped (noise (1 << 17, 3u, 0.1), fs, 8000.0, -3.0);
    std::fill (x.begin() + 72000, x.end(), 0.0f);
    const auto y = run ({ x }, fs, restoring (8000.0))[0];
    INFO ("while it plays " << levelOf (y, fs, 1.0, 1.4, 8500.0, 14000.0) << " dB, 60 ms after the end " << levelOf (y, fs, 1.56, 1.7, 8500.0, 14000.0) << " dB");
    CHECK (levelOf (y, fs, 1.0, 1.4, 8500.0, 14000.0) > -50.0);
    CHECK (levelOf (y, fs, 1.56, 1.7, 8500.0, 14000.0) < -110.0);

    // Restore turned down while the sound goes on: gone within 40 ms without a step, and the engine rests again.
    const auto steady = shaped (noise (1 << 17, 3u, 0.1), fs, 8000.0, -3.0);
    SpectrairEngine e;
    e.prepare (fs, 256, 1, QualityMode::ZeroLatency);
    auto s = restoring (8000.0);
    s.quality = QualityMode::ZeroLatency;
    auto io = steady;
    float largest = 0.0f, atSwitch = 0.0f;
    for (int start = 0; start + 256 <= (int) io.size(); start += 256)
    {
        s.restore = start < 96000 ? 1.0 : 0.0;
        e.setSettings (s);
        float* p[1] { io.data() + start };
        e.process (p, 1, 256);
        if (start > 48000)
            for (int i = start - 255; i < start + 256; ++i)
            {
                const float step = std::abs ((io[(std::size_t) i] - steady[(std::size_t) i]) - (io[(std::size_t) i - 1] - steady[(std::size_t) i - 1]));
                (start < 96000 ? largest : atSwitch) = std::max (start < 96000 ? largest : atSwitch, step);
            }
    }
    for (std::size_t i = 0; i < io.size(); ++i)
        io[i] -= steady[i]; // what is added
    INFO ("largest step of what is added: " << largest << " while on, " << atSwitch << " afterwards");
    CHECK (atSwitch <= 1.1f * largest);
    CHECK (levelOf (io, fs, 1.5, 1.9, 8500.0, 14000.0) > -50.0);
    CHECK (levelOf (io, fs, 2.06, 2.5, 8500.0, 14000.0) < -100.0);
    CHECK_FALSE (e.bandRestorer().active());
}

TEST_CASE ("A pure tone is not turned into hiss", "[restore][v06]")
{
    const double fs = 48000.0;
    const auto x = sine (6000.0, 1 << 17, fs, 0.25);
    const auto y = run ({ x }, fs, restoring (8000.0))[0];
    const double tone = levelOf (y, fs, 1.0, 2.5, 5000.0, 7500.0), hiss = levelOf (y, fs, 1.0, 2.5, 8300.0, 11500.0) , harmonic = levelOf (y, fs, 1.0, 2.5, 11700.0, 12300.0);
    INFO ("tone " << tone << " dB, 8.3-11.5 kHz " << hiss << " dB, second harmonic " << harmonic << " dB");
    CHECK (hiss < tone - 15.0);
    CHECK (harmonic < tone);
}

TEST_CASE ("The end of a telephone recording is found, a dark voice is not taken for one", "[restore][v06]")
{
    const double fs = 48000.0;
    const auto source = noise (1 << 18, 21u, 0.1);
    double found = 0.0, before = 0.0, dark = 0.0;
    const auto telephone = shaped (source, fs, 3500.0, -6.0);
    run ({ telephone }, fs, restoring (0.0), &found);
    run ({ telephone }, fs, restoring (0.0, 1.0, 5), &before);
    // Steep, but natural: 36 dB per octave from 3 kHz, with some background under it.
    Biquad f[3];
    for (auto& b : f) b.design (Biquad::Type::LowPass, 3000.0, 0.7071, 0.0, fs);
    auto steep = shaped (source, fs, 20000.0, -6.0);
    const auto air = noise (1 << 18, 22u, 1.0e-5);
    for (std::size_t i = 0; i < steep.size(); ++i)
    {
        double v = steep[i];
        for (auto& b : f) v = b.process (v);
        steep[i] = (float) v + air[i];
    }
    run ({ steep }, fs, restoring (0.0), &dark);
    INFO ("telephone " << found << " Hz (v0.5: " << before << "), steep voice " << dark << " Hz");
    CHECK (std::abs (found - 3500.0) <= 250.0);
    CHECK (before == 0.0);
    CHECK (dark == 0.0);
}

TEST_CASE ("Restore does not bury what is left of a voice that falls steeply before the end of the band", "[restore][v061]")
{
    // Like some basses and baritones cut at 4 kHz: above the singer's formant the voice falls by 34 dB within 500 Hz and goes on,
    // faintly, to the end of the band. v0.6.0 took the fall for the end and put new sound on top of what was still there.
    const double fs = 48000.0;
    auto x = shaped (noise (1 << 18, 41u, 0.1), fs, 3100.0);
    const auto middle = shaped (noise (1 << 18, 42u, 0.1), fs, 3500.0), faint = shaped (noise (1 << 18, 43u, 0.1), fs, 4000.0);
    for (std::size_t i = 0; i < x.size(); ++i)
        x[i] += 0.126f * middle[i] + 0.02f * faint[i];
    double cutoff = 0.0;
    const auto y = run ({ x }, fs, restoring (0.0), &cutoff)[0];
    const double added = levelOf (y, fs, 3.0, 5.0, 3560.0, 3700.0) - levelOf (x, fs, 3.0, 5.0, 3560.0, 3700.0);
    INFO ("starts at " << cutoff << " Hz, " << added << " dB added between 3.56 and 3.70 kHz");
    CHECK (cutoff >= 3750.0);
    CHECK (cutoff <= 4250.0);
    CHECK (added < 3.0);
    // And the drop that v0.5 finds at 4 kHz is still found: a bass-heavy song whose own level there is 30 dB above the floor.
    double song = 0.0;
    auto low = shaped (noise (1 << 18, 44u, 0.1), fs, 4000.0);
    const auto floor = shaped (noise (1 << 18, 45u, 0.1), fs, 20000.0);
    for (std::size_t i = 0; i < low.size(); ++i)
        low[i] += 0.0316f * floor[i];
    run ({ low }, fs, restoring (0.0), &song);
    INFO ("song cut at 4 kHz over a floor 30 dB lower: " << song << " Hz");
    CHECK (std::abs (song - 4000.0) <= 250.0);
}

TEST_CASE ("Restore sounds the same at every sample rate and in every quality mode", "[restore][v06]")
{
    // Mean level of the restored band against the octave below it.
    auto ratio = [] (double fs, QualityMode quality) {
        const auto x = shaped (noise ((int) (4.0 * fs), 31u, 0.1), fs, 8000.0, -4.5);
        auto s = restoring (8000.0);
        s.quality = quality;
        const auto y = run ({ x }, fs, s)[0];
        return levelOf (y, fs, 2.0, 3.9, 8300.0, 16000.0) - levelOf (y, fs, 2.0, 3.9, 4000.0, 7700.0);
    };
    const double reference = ratio (48000.0, QualityMode::Balanced);
    for (const double fs : { 44100.0, 96000.0 })
    {
        const double other = ratio (fs, QualityMode::Balanced);
        INFO (fs << " Hz: " << other << " dB, 48 kHz: " << reference << " dB");
        CHECK (std::abs (other - reference) < 1.0);
    }
    for (const auto q : { QualityMode::Eco, QualityMode::LowLatency, QualityMode::Ultra, QualityMode::ZeroLatency })
    {
        const double other = ratio (48000.0, q);
        INFO ("quality " << (int) q << ": " << other << " dB, Balanced: " << reference << " dB");
        CHECK (std::abs (other - reference) < 1.0);
    }
}

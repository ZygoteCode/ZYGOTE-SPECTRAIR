#include "Engine/ZRM/ToneMatch.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Metering/Loudness.h"
#include "DSP/Psychoacoustics/ErbScale.h"

#include <algorithm>
#include <iterator>

namespace spectrair
{
namespace
{
constexpr int kBands = LongTermSpectrum::kBands;
constexpr float kNothing = LongTermSpectrum::kNothing;

/** dB the bells deliver at their centres per dB asked of each, with all of them asking the same (their skirts overlap):
    the gains are divided by it. A constant of the bank's design, not a fit to any curve. */
double overlap() noexcept
{
    static const double value = [] {
        double sum = 0.0;
        int n = 0;
        for (int i = 7; i <= 25; ++i) // 125 Hz to 8 kHz: away from the ends of the bank
        {
            double at = 0.0;
            for (int j = 0; j < ToneMatchCurve::kBells; ++j)
                at += ToneMatchCurve::bellResponseDb (ToneMatchCurve::bellHz (i), ToneMatchCurve::bellHz (j), 1.0, 48000.0);
            sum += at;
            ++n;
        }
        return sum / n;
    }();
    return value;
}

/** Last band before a codec's low-pass, or the top: above 4 kHz, a band after which everything for an octave stays at
    least 20 dB below it. (A note that is missing makes a gap, not a cliff: the level comes back.) */
int lastBand (const LongTermSpectrum& s) noexcept
{
    const int from = (int) std::ceil (LongTermSpectrum::bandOf (4000.0));
    for (int b = from; b < kBands - 1; ++b)
    {
        float after = kNothing;
        for (int i = b + 1; i <= std::min (kBands - 1, b + 6); ++i)
            after = std::max (after, s.db[(std::size_t) i]);
        if (after < s.db[(std::size_t) b] - 20.0f)
            return b;
    }
    return kBands - 1;
}

float loudest (const LongTermSpectrum& s) noexcept
{
    float top = kNothing;
    for (int b = (int) LongTermSpectrum::bandOf (40.0); b <= (int) LongTermSpectrum::bandOf (16000.0); ++b)
        top = std::max (top, s.db[(std::size_t) b]);
    return top;
}
} // namespace

double ToneMatchCurve::bellQ (double centreHz, double sampleRate) noexcept
{
    const double w = kTwoPi * std::min (centreHz, 0.45 * sampleRate) / sampleRate;
    return std::clamp (0.5 / std::sinh (0.34657359 * kBellOctaves * w / std::sin (w)), 0.4, 20.0);
}

double ToneMatchCurve::bellResponseDb (double hz, double centreHz, double gainDb, double sampleRate) noexcept
{
    if (gainDb == 0.0)
        return 0.0;
    const double q = bellQ (centreHz, sampleRate), a = std::pow (10.0, gainDb / 40.0);
    const double w = std::tan (kPi * std::min (hz, 0.4999 * sampleRate) / sampleRate) / std::tan (kPi * std::min (centreHz, 0.4999 * sampleRate) / sampleRate);
    const double t = (1.0 - w * w) * (1.0 - w * w);
    return 10.0 * std::log10 ((t + (w * a / q) * (w * a / q)) / (t + (w / (a * q)) * (w / (a * q))));
}

double ToneMatchCurve::responseDb (double hz, double sampleRate) const noexcept
{
    double sum = offsetDb;
    for (int j = 0; j < kBells; ++j)
        if (bellHz (j) < 0.45 * sampleRate)
            sum += bellResponseDb (hz, bellHz (j), bellDb[(std::size_t) j], sampleRate);
    return sum;
}

ToneMatchCurve designToneMatch (const LongTermSpectrum& song, const LongTermSpectrum& reference, const MatchSettings& settings,
                                const SongProfile* profile) noexcept
{
    ToneMatchCurve c;
    if (song.empty() || reference.empty())
        return c;
    // 1. What can be compared: both spectra hold the band, within 60 dB of their loudest band and below a codec's
    //    low-pass.
    const float topSong = loudest (song), topReference = loudest (reference);
    const int last = std::min (lastBand (song), lastBand (reference));
    std::array<double, kBands> d {};
    double sum = 0.0;
    int n = 0, first = -1, lastCompared = -1;
    for (int b = 0; b < kBands; ++b)
    {
        const float s = song.db[(std::size_t) b], r = reference.db[(std::size_t) b];
        const bool ok = b <= last && s > kNothing + 1.0f && r > kNothing + 1.0f && s > topSong - 60.0f && r > topReference - 60.0f;
        c.compared[(std::size_t) b] = ok;
        if (! ok)
            continue;
        d[(std::size_t) b] = r - s;
        if (first < 0) first = b;
        lastCompared = b;
        const double hz = LongTermSpectrum::hzOf (b);
        if (hz >= 100.0 && hz <= 10000.0)
        {
            sum += d[(std::size_t) b];
            ++n;
        }
    }
    if (n < 6)
        return c; // nothing in common worth matching
    // 2. Levels aligned: only the balance counts. Beyond what was compared, the last difference is held and fades out
    //    within an octave.
    const double mean = sum / n;
    for (int b = 0; b < kBands; ++b)
    {
        if (c.compared[(std::size_t) b])
            d[(std::size_t) b] -= mean;
        else if (b < first)
            d[(std::size_t) b] = (d[(std::size_t) first] - mean) * std::max (0.0, 1.0 - (first - b) / 6.0);
        else if (b > lastCompared)
            d[(std::size_t) b] = (d[(std::size_t) lastCompared] - mean) * std::max (0.0, 1.0 - (b - lastCompared) / 6.0);
        else
            d[(std::size_t) b] = 0.0; // a hole between compared bands: filled by the smoothing
    }
    // 3. Smoothed over half an octave (the bank adds its own width: about three quarters of an octave in all).
    const double sigma = 0.5 * 6.0 / 2.355;
    for (int b = 0; b < kBands; ++b)
    {
        double sw = 0.0, swd = 0.0;
        for (int i = std::max (0, b - 6); i <= std::min (kBands - 1, b + 6); ++i)
        {
            const bool known = c.compared[(std::size_t) i] || i < first || i > lastCompared;
            if (! known)
                continue;
            const double w = std::exp (-0.5 * (i - b) * (i - b) / (sigma * sigma));
            sw += w;
            swd += w * d[(std::size_t) i];
        }
        c.differenceDb[(std::size_t) b] = (float) (sw > 0.0 ? swd / sw : 0.0);
    }
    // 4. Limits: no boost where the song stands less than 9-15 dB above what it holds in its pauses (that is background),
    //    nor on its fixed resonances; nothing where a boost of more than 12 dB would be needed (the reference does not
    //    suit the song there); a soft range, tighter below 100 Hz.
    const double range = std::max (0.5, settings.rangeDb), amount = clamp01 (settings.amount);
    for (int b = 0; b < kBands; ++b)
    {
        const double hz = LongTermSpectrum::hzOf (b);
        double v = c.differenceDb[(std::size_t) b];
        if (v > 12.0)
        {
            if (hz >= 60.0 && hz <= 12000.0)
                ++c.unsuitable;
            v = 0.0;
        }
        if (v > 0.0 && song.pauseSeconds >= 1.0 && song.pauseDb[(std::size_t) b] > kNothing + 1.0f)
            v *= smoothstep (song.db[(std::size_t) b] - song.pauseDb[(std::size_t) b], 9.0, 15.0);
        if (v > 0.0 && profile != nullptr && ! profile->empty())
        {
            const double z = erb::numberFromHz (hz);
            const auto& e = profile->parts[SongProfile::Linked];
            v *= 1.0 - smoothstep (std::max (SongProfile::at (e.narrow, z), SongProfile::at (e.wide, z)), 2.0, 5.0);
        }
        const double r = range * (1.0 - (1.0 - smoothstep (hz, 70.0, 140.0)) / 3.0);
        c.wantedDb[(std::size_t) b] = (float) (amount * r * std::tanh (v / r));
    }
    // 5. The bells read the curve at their centres; the broadband offset keeps the K-weighted loudness of the song.
    const double k = overlap();
    for (int j = 0; j < ToneMatchCurve::kBells; ++j)
    {
        const double pos = std::clamp (LongTermSpectrum::bandOf (ToneMatchCurve::bellHz (j)), 0.0, kBands - 1.0);
        const int i = std::min ((int) pos, kBands - 2);
        const double t = pos - i;
        c.bellDb[(std::size_t) j] = (float) (((1.0 - t) * c.wantedDb[(std::size_t) i] + t * c.wantedDb[(std::size_t) i + 1]) / k);
    }
    KWeighting kw;
    kw.prepare (48000.0);
    double before = 0.0, after = 0.0;
    for (int b = 0; b < kBands; ++b)
    {
        const float s = song.db[(std::size_t) b];
        if (s <= kNothing + 1.0f)
            continue;
        const double hz = LongTermSpectrum::hzOf (b), p = kw.powerAt (hz, 48000.0) * dbToPower (s) * hz; // bands are hz wide, to a constant
        before += p;
        after += p * dbToPower (c.responseDb (hz));
    }
    c.offsetDb = before > 0.0 && after > 0.0 ? -10.0 * std::log10 (after / before) : 0.0;
    c.valid = true;
    return c;
}

void ToneMatchEq::prepare (double sampleRate) noexcept
{
    fs = sampleRate;
    for (int j = 0; j < ToneMatchCurve::kBells; ++j)
    {
        auto& b = bells[(std::size_t) j];
        const double hz = std::min (ToneMatchCurve::bellHz (j), 0.45 * fs);
        b.g = std::tan (kPi * hz / fs);
        b.iq = 1.0 / ToneMatchCurve::bellQ (hz, fs);
        b.a = b.aTo = 1.0;
    }
    gain = gainTo = 1.0;
    reset();
}

void ToneMatchEq::reset() noexcept
{
    for (auto& b : bells)
    {
        b.a = b.aTo;
        b.da = 0.0;
        std::fill (std::begin (b.s1), std::end (b.s1), 0.0);
        std::fill (std::begin (b.s2), std::end (b.s2), 0.0);
        coefficients (b);
    }
    gain = gainTo;
    dGain = 0.0;
    left = phase = 0;
    running = gain != 1.0 || std::any_of (bells.begin(), bells.end(), [] (const Bell& b) { return b.a != 1.0; });
}

void ToneMatchEq::coefficients (Bell& b) noexcept
{
    const double inverse = 1.0 / b.a;
    b.a1 = 1.0 / (1.0 + b.g * (b.g + b.iq * inverse));
    b.a2 = b.g * b.a1;
    b.a3 = b.g * b.a2;
    b.mix = b.iq * (b.a - inverse);
}

void ToneMatchEq::setTarget (const ToneMatchCurve& curve, double rampSeconds) noexcept
{
    const bool wasRunning = running;
    for (int j = 0; j < ToneMatchCurve::kBells; ++j)
        bells[(std::size_t) j].aTo = ToneMatchCurve::bellHz (j) < 0.45 * fs ? std::pow (10.0, curve.bellDb[(std::size_t) j] / 40.0) : 1.0;
    gainTo = dbToGain (curve.offsetDb);
    left = std::max (0, (int) std::ceil (rampSeconds * fs / kUpdate));
    if (left == 0)
    {
        for (auto& b : bells)
        {
            b.a = b.aTo;
            coefficients (b);
        }
        gain = gainTo;
    }
    else
    {
        for (auto& b : bells)
            b.da = (b.aTo - b.a) / left;
        dGain = (gainTo - gain) / left;
    }
    running = left > 0 || gain != 1.0 || std::any_of (bells.begin(), bells.end(), [] (const Bell& b) { return b.a != 1.0; });
    if (running && ! wasRunning)
        for (auto& b : bells) // nothing passed through them for a while
        {
            std::fill (std::begin (b.s1), std::end (b.s1), 0.0);
            std::fill (std::begin (b.s2), std::end (b.s2), 0.0);
        }
}

void ToneMatchEq::advance() noexcept
{
    if (left <= 0)
        return;
    if (--left == 0)
    {
        for (auto& b : bells) b.a = b.aTo;
        gain = gainTo;
    }
    else
    {
        for (auto& b : bells) b.a += b.da;
        gain += dGain;
    }
    for (auto& b : bells)
        coefficients (b);
    if (left == 0)
        running = gain != 1.0 || std::any_of (bells.begin(), bells.end(), [] (const Bell& b) { return b.a != 1.0; });
}

void ToneMatchEq::process (float* const* io, int numChannels, int numSamples) noexcept
{
    if (! running)
        return;
    numChannels = std::min (numChannels, (int) std::size (bells[0].s1));
    for (int done = 0; done < numSamples;)
    {
        if (phase == 0)
            advance();
        const int run = std::min (numSamples - done, kUpdate - phase);
        for (int c = 0; c < numChannels; ++c)
            for (int i = done; i < done + run; ++i)
            {
                double x = io[c][i];
                for (auto& b : bells)
                {
                    if (b.mix == 0.0)
                    {
                        b.s1[c] = b.s2[c] = 0.0; // it starts again from rest, its gain from 0 dB
                        continue;
                    }
                    const double v3 = x - b.s2[c], v1 = b.a1 * b.s1[c] + b.a2 * v3, v2 = b.s2[c] + b.a2 * b.s1[c] + b.a3 * v3;
                    b.s1[c] = 2.0 * v1 - b.s1[c];
                    b.s2[c] = 2.0 * v2 - b.s2[c];
                    x += b.mix * v1;
                }
                io[c][i] = (float) (gain * x);
            }
        phase = (phase + run) % kUpdate;
        done += run;
        if (! running)
            return;
    }
}
} // namespace spectrair

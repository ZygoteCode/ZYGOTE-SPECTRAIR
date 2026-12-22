#include "Engine/ZRCS/DynamicBank.h"
#include "DSP/Core/MathUtils.h"
#include "DSP/Simd/Lanes.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
namespace
{
constexpr double kFollowOct = 1.0 / 6.0, kTakeDb = 0.35, kKeepDb = 0.1, kMinQ = 0.4, kMaxQ = 20.0;
// The curve's peaks are close to Gaussian, whose skirts fall faster than those of a bell: a bell of 0.8 times the
// width gives the smallest error (0.26 instead of 0.37 dB RMS with eight peaks).
constexpr double kWidth = 0.8;
constexpr double kMidAirHz = 5000.0, kMidAirQ = 0.83;     // the presence curve of SpectralAir: 1.65 octaves wide
constexpr double kHighAirHz = 10600.0, kHighAirQ = 0.9;   // its shelf: half gain at 10.6 kHz

/** Q of a bell whose half-gain points (in dB) are `octaves` apart (RBJ cookbook). */
double qFromOctaves (double octaves, double hz, double fs) noexcept
{
    const double w = kTwoPi * std::min (hz, 0.45 * fs) / fs;
    return std::clamp (0.5 / std::sinh (0.34657359 * octaves * w / std::sin (w)), kMinQ, kMaxQ);
}
} // namespace

void DynamicBank::prepare (int numBins, double sampleRate, double binHz, int hopSize)
{
    bins = numBins;
    fs = sampleRate;
    df = binHz;
    hop = std::max (1, hopSize);
    warp.assign ((std::size_t) bins, 0.0f);
    for (int k = 0; k < bins; ++k)
        warp[(std::size_t) k] = (float) std::tan (kPi * std::min (k * df / fs, 0.4995));
    residual.assign ((std::size_t) bins, 0.0f);
    reset();
}

void DynamicBank::reset() noexcept
{
    slots = {};
    bells = {};
    midAir = highAir = {};
    left = 0;
    for (int c = 0; c < kMaxChannels; ++c)
    {
        midAir.g[c] = midAir.gTo[c] = std::tan (kPi * std::min (kMidAirHz / fs, 0.45));
        midAir.iq[c] = midAir.iqTo[c] = 1.0 / kMidAirQ;
        highAir.g[c] = highAir.gTo[c] = std::tan (kPi * std::min (kHighAirHz / fs, 0.45));
        highAir.iq[c] = highAir.iqTo[c] = 1.0 / kHighAirQ;
    }
}

template <typename Function>
void DynamicBank::overBell (double hz, double q, double depth, Function&& f) const noexcept
{
    // Attenuation (dB > 0) of a bell of -depth dB at every bin where it exceeds 0.02 dB:
    //   10 log10 { [(1 - W^2)^2 + (W / (A Q))^2] / [(1 - W^2)^2 + (W A / Q)^2] },  W = tan(pi f / fs) / tan(pi f0 / fs)
    if (depth <= 0.0)
        return;
    const float a = (float) std::pow (10.0, -depth / 40.0), iq = (float) (1.0 / q);
    const float up = iq * iq / (a * a), down = iq * iq * a * a, scale = (float) (1.0 / std::tan (kPi * std::min (hz / fs, 0.4995)));
    auto at = [&] (int k) {
        const float w = warp[(std::size_t) k] * scale, x = w * w, t = (1.0f - x) * (1.0f - x);
        return 3.0102999566f * fastLog2 ((t + x * up) / (t + x * down));
    };
    const int centre = std::clamp ((int) std::lround (hz / df), 1, bins - 1);
    for (int k = centre; k < bins; ++k)
    {
        const float d = at (k);
        if (d < 0.02f) break;
        f (k, d);
    }
    for (int k = centre - 1; k >= 1; --k)
    {
        const float d = at (k);
        if (d < 0.02f) break;
        f (k, d);
    }
}

void DynamicBank::aim (Section& s, int c, double hz, double q, double gainDb) noexcept
{
    const double g = std::tan (kPi * std::min (hz / fs, 0.4995)), a = gainDb == 0.0 ? 1.0 : std::pow (10.0, gainDb / 40.0);
    if (s.a[c] == 1.0) // silent until now: it may start anywhere
    {
        s.g[c] = g;
        s.iq[c] = 1.0 / q;
    }
    s.gTo[c] = g;
    s.iqTo[c] = 1.0 / q;
    s.aTo[c] = a;
    // Fixed here rather than per block, so that the result does not depend on the host's block size.
    s.dg[c] = (s.gTo[c] - s.g[c]) / hop;
    s.diq[c] = (s.iqTo[c] - s.iq[c]) / hop;
    s.da[c] = (s.aTo[c] - s.a[c]) / hop;
}

void DynamicBank::update (int c, const float* cutDb, const float* liftDb, float* realised, bool jump) noexcept
{
    auto& mine = slots[(std::size_t) c];
    std::copy (cutDb, cutDb + bins, residual.begin());
    // The ramps have arrived: what was aimed at is where the filters are.
    auto settle = [c] (Section& s) { s.g[c] = s.gTo[c]; s.iq[c] = s.iqTo[c]; s.a[c] = s.aTo[c]; };
    for (auto& b : bells) settle (b);
    settle (midAir);
    settle (highAir);

    auto subtract = [this] (const Slot& s, double sign) { overBell (s.hz, s.q, s.depth, [&] (int k, float d) { residual[(std::size_t) k] -= (float) sign * d; }); };
    // Depth, position and width of the peak around bin k of what is left.
    auto shape = [this] (Slot& s, int k, bool isNew) {
        const float* r = residual.data();
        const double top = r[k];
        double shift = 0.0;
        if (k > 1 && k < bins - 1)
        {
            const double den = r[k - 1] - 2.0 * r[k] + r[k + 1];
            shift = den < -1.0e-6 ? std::clamp (0.5 * (r[k - 1] - r[k + 1]) / den, -0.5, 0.5) : 0.0;
        }
        const double hz = (k + shift) * df;
        // Half-depth points; a side that turns up again before (a neighbouring peak) mirrors the other one.
        auto side = [&] (int step) {
            for (int j = k + step; j >= 1 && j < bins; j += step)
            {
                if (r[j] <= 0.5 * top)
                {
                    const double t = (r[j - step] - 0.5 * top) / std::max (1.0e-9, (double) r[j - step] - r[j]);
                    return std::abs (std::log2 ((j - step + step * t) * df / hz));
                }
                if (r[j] > r[j - step] + 0.05f)
                    break;
            }
            return -1.0;
        };
        double l = side (-1), h = side (1);
        if (l < 0.0 && h < 0.0) l = h = 0.5;
        if (l < 0.0) l = h;
        if (h < 0.0) h = l;
        const double q = qFromOctaves (std::clamp (kWidth * (l + h), 0.05, 4.0), hz, fs);
        if (isNew)
        {
            s.hz = hz;
            s.q = q;
        }
        else // half way per frame, on logarithmic scales
        {
            s.hz *= std::sqrt (hz / s.hz);
            s.q = std::sqrt (s.q * q);
        }
        s.depth = top;
    };

    // Bells in use, deepest first, follow their peaks.
    std::array<int, kBells> order {};
    for (int i = 0; i < kBells; ++i) order[(std::size_t) i] = i;
    std::sort (order.begin(), order.end(), [&] (int a, int b) {
        const double da = mine[(std::size_t) a].used ? mine[(std::size_t) a].depth : -1.0, db = mine[(std::size_t) b].used ? mine[(std::size_t) b].depth : -1.0;
        return da != db ? da > db : a < b;
    });
    const double reach = std::exp2 (kFollowOct);
    for (int i : order)
    {
        Slot& s = mine[(std::size_t) i];
        if (! s.used)
            continue;
        if (s.depth <= 0.0 && bells[(std::size_t) i].a[c] == 1.0)
        {
            s.used = false; // faded out: free again
            continue;
        }
        int best = std::clamp ((int) std::lround (s.hz / df), 1, bins - 1);
        for (int k = std::max (1, (int) (s.hz / reach / df)), last = std::min (bins - 1, (int) std::ceil (s.hz * reach / df)); k <= last; ++k)
            if (residual[(std::size_t) k] > residual[(std::size_t) best])
                best = k;
        if (residual[(std::size_t) best] < (float) kKeepDb)
            s.depth = 0.0;
        else
            shape (s, best, false);
        subtract (s, 1.0);
    }
    // Free bells take the highest peaks that are left; without a free one, the shallowest makes room.
    for (;;)
    {
        const int peak = (int) (std::max_element (residual.begin() + 1, residual.end()) - residual.begin());
        const float top = residual[(std::size_t) peak];
        if (top < (float) kTakeDb)
            break;
        int free = -1, weakest = -1;
        for (int i = 0; i < kBells; ++i)
        {
            const Slot& s = mine[(std::size_t) i];
            if (! s.used) { free = i; break; }
            if (s.depth > 0.0 && (weakest < 0 || s.depth < mine[(std::size_t) weakest].depth)) weakest = i;
        }
        if (free < 0)
        {
            if (weakest >= 0 && mine[(std::size_t) weakest].depth + 1.0 < top)
                mine[(std::size_t) weakest].depth = 0.0; // free from the next frame on
            break;
        }
        Slot& s = mine[(std::size_t) free];
        s.used = true;
        shape (s, peak, true);
        subtract (s, 1.0);
    }
    // The skirts of the bells overlap: correct each depth by what is left (or too much) at its centre.
    for (int round = 0; round < 2; ++round)
        for (auto& s : mine)
        {
            if (! s.used || s.depth <= 0.0)
                continue;
            const float off = residual[(std::size_t) std::clamp ((int) std::lround (s.hz / df), 1, bins - 1)];
            if (std::abs (off) < 0.02f)
                continue;
            subtract (s, -1.0);
            s.depth = std::max (0.0, s.depth + off);
            subtract (s, 1.0);
        }
    for (int i = 0; i < kBells; ++i)
    {
        const Slot& s = mine[(std::size_t) i];
        if (s.used)
            aim (bells[(std::size_t) i], c, s.hz, s.q, -s.depth);
    }
    for (int k = 0; k < bins; ++k)
        realised[k] = std::max (0.0f, cutDb[k] - residual[(std::size_t) k]);

    // Air: the shelf takes the average lift of 12-16 kHz, the bell what is left around 5 kHz.
    auto mean = [&] (double lo, double hi) {
        const int a = std::clamp ((int) (lo / df), 1, bins - 1), b = std::clamp ((int) (std::min (hi, 0.4 * fs) / df), a, bins - 1);
        double sum = 0.0;
        for (int k = a; k <= b; ++k) sum += liftDb[k];
        return sum / (b - a + 1);
    };
    if (airV5)
    {
        // v0.5 curve: bell at 7 kHz (steep below, wide above; Mid Air Focus moves it) and a shelf from 7 to 11 kHz.
        // Of the shelf, 30 % is left at 7.2 kHz, about a third of that at 5 kHz, all of it well above 10 kHz.
        const double share = std::min (1.0, 0.3 * airFocus * airFocus * airFocus);
        const double high = mean (11000.0, 16000.0), mid = std::max (0.0, mean (6500.0 * airFocus, 8000.0 * airFocus) - share * high);
        aim (midAir, c, 7500.0 * airFocus, 1.2, mid < 0.01 ? 0.0 : mid);
        aim (highAir, c, 9000.0, 0.8, high < 0.01 ? 0.0 : high);
    }
    else
    {
        const double high = mean (12000.0, 16000.0), mid = std::max (0.0, mean (4200.0, 6000.0) - 0.06 * high); // the shelf at 5 kHz: 6 %
        aim (midAir, c, kMidAirHz, kMidAirQ, mid < 0.01 ? 0.0 : mid);
        aim (highAir, c, kHighAirHz, kHighAirQ, high < 0.01 ? 0.0 : high);
    }
    left = hop;
    if (jump)
    {
        for (auto& b : bells) settle (b);
        settle (midAir);
        settle (highAir);
        left = 0;
    }
}

void DynamicBank::copyUpdate (int to) noexcept
{
    const auto t = (std::size_t) to;
    slots[t] = slots[0];
    auto copy = [t] (Section& s) {
        s.g[t] = s.g[0]; s.iq[t] = s.iq[0]; s.a[t] = s.a[0];
        s.gTo[t] = s.gTo[0]; s.iqTo[t] = s.iqTo[0]; s.aTo[t] = s.aTo[0];
        s.dg[t] = s.dg[0]; s.diq[t] = s.diq[0]; s.da[t] = s.da[0];
    };
    for (auto& b : bells) copy (b);
    copy (midAir);
    copy (highAir);
}

int DynamicBank::bellsInUse (int c) const noexcept
{
    return (int) std::count_if (slots[(std::size_t) c].begin(), slots[(std::size_t) c].end(), [] (const Slot& s) { return s.used; });
}

void DynamicBank::runBell (Section& s, float* const* io, int numChannels, int n) noexcept
{
    if (s.idle())
    {
        s.s1.fill (0.0);
        s.s2.fill (0.0);
        return;
    }
    for (int first = 0; first < numChannels; first += 2)
        runBellPair (s, io, numChannels, n, first);
}

void DynamicBank::runBellPair (Section& s, float* const* io, int numChannels, int n, int first) noexcept
{
    const auto c0 = (std::size_t) first, c1 = c0 + 1;
    const Lanes one (1.0), two (2.0);
    Lanes g (s.g[c0], s.g[c1]), iq (s.iq[c0], s.iq[c1]), a (s.a[c0], s.a[c1]), s1 (s.s1[c0], s.s1[c1]), s2 (s.s2[c0], s.s2[c1]);
    const Lanes dg (s.dg[c0], s.dg[c1]), diq (s.diq[c0], s.diq[c1]), da (s.da[c0], s.da[c1]);
    float* x0 = io[first];
    float* x1 = numChannels > first + 1 ? io[first + 1] : nullptr;
    float unused = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        if (i < left)
        {
            g = g + dg;
            iq = iq + diq;
            a = a + da;
        }
        const Lanes x (x0[i], x1 != nullptr ? x1[i] : 0.0f);
        const Lanes inverse = one / a;
        const Lanes a1 = one / (one + g * (g + iq * inverse)), a2 = g * a1, a3 = g * a2;
        const Lanes v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = two * v1 - s1;
        s2 = two * v2 - s2;
        (x + iq * (a - inverse) * v1).store (x0[i], x1 != nullptr ? x1[i] : unused);
    }
    g.get (s.g[c0], s.g[c1]);
    iq.get (s.iq[c0], s.iq[c1]);
    a.get (s.a[c0], s.a[c1]);
    s1.get (s.s1[c0], s.s1[c1]);
    s2.get (s.s2[c0], s.s2[c1]);
}

void DynamicBank::runShelf (float* const* io, int numChannels, int n) noexcept
{
    Section& s = highAir;
    if (s.idle())
    {
        s.s1.fill (0.0);
        s.s2.fill (0.0);
        return;
    }
    for (int first = 0; first < numChannels; first += 2)
        runShelfPair (io, numChannels, n, first);
}

void DynamicBank::runShelfPair (float* const* io, int numChannels, int n, int first) noexcept
{
    // High shelf: g = tan(pi f / fs) sqrt(A), k = 1/Q, y = A^2 x + k (1 - A) A v1 + (1 - A^2) v2.
    Section& s = highAir;
    const auto c0 = (std::size_t) first, c1 = c0 + 1;
    const Lanes one (1.0), two (2.0), k (s.iq[c0], s.iq[c1]), g0 (s.g[c0], s.g[c1]);
    Lanes a (s.a[c0], s.a[c1]), s1 (s.s1[c0], s.s1[c1]), s2 (s.s2[c0], s.s2[c1]);
    const Lanes da (s.da[c0], s.da[c1]);
    float* x0 = io[first];
    float* x1 = numChannels > first + 1 ? io[first + 1] : nullptr;
    float unused = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        if (i < left)
            a = a + da;
        const Lanes x (x0[i], x1 != nullptr ? x1[i] : 0.0f);
        const Lanes g = g0 * squareRoot (a), square = a * a;
        const Lanes a1 = one / (one + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const Lanes v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = two * v1 - s1;
        s2 = two * v2 - s2;
        (square * x + k * (one - a) * a * v1 + (one - square) * v2).store (x0[i], x1 != nullptr ? x1[i] : unused);
    }
    a.get (s.a[c0], s.a[c1]);
    s1.get (s.s1[c0], s.s1[c1]);
    s2.get (s.s2[c0], s.s2[c1]);
}

void DynamicBank::process (const float* const* in, float* const* out, float* const* cutOnly, int numChannels, int n) noexcept
{
    for (int c = 0; c < numChannels; ++c)
        if (in[c] != out[c]) // in place is allowed
            std::copy (in[c], in[c] + n, out[c]);
    for (auto& b : bells)
        runBell (b, out, numChannels, n);
    if (cutOnly != nullptr)
        for (int c = 0; c < numChannels; ++c)
            std::copy (out[c], out[c] + n, cutOnly[c]);
    runBell (midAir, out, numChannels, n);
    runShelf (out, numChannels, n);
    left = std::max (0, left - n);
}
} // namespace spectrair

#pragma once

#include <algorithm>
#include <array>
#include <vector>

namespace spectrair
{
/** Tonal Focus (v0.4): how much of each bin is sustained, tonal content rather than an attack or noise, from two
    medians of the power spectrum (Fitzgerald, "Harmonic/percussive separation using median filtering", DAFx 2010):
      H(k) = median of the power of bin k over the last kTimeFrames frames (causal: a new note counts after about half of
             them, an attack never does)
      P(k) = median of the power of this frame over kFreqBins bins around k (an attack or noise is spread across them)
      m(k) = H / (H + P)                                    (the soft mask of the paper with p = 2 on magnitudes)
    The engine applies a cut g only to that part: g_eff = 1 - m (1 - g), one real gain per bin, the phase untouched.
    Allocation-free after prepare(). */
class TonalMask
{
public:
    static constexpr int kTimeFrames = 7, kFreqBins = 17;

    void prepare (int numBins)
    {
        n = numBins;
        history.assign ((std::size_t) (kTimeFrames * n), 0.0f);
        mask.assign ((std::size_t) n, 1.0f);
        reset();
    }
    void reset() noexcept
    {
        std::fill (history.begin(), history.end(), 0.0f);
        std::fill (mask.begin(), mask.end(), 1.0f);
        position = filled = 0;
    }

    /** Once per frame: the (linked) power spectrum. */
    void update (const float* power) noexcept
    {
        std::copy (power, power + n, history.begin() + (std::ptrdiff_t) position * n);
        position = (position + 1) % kTimeFrames;
        filled = std::min (filled + 1, kTimeFrames);
        constexpr int half = kFreqBins / 2;
        std::array<float, kTimeFrames> t {};
        std::array<float, kFreqBins> f {};
        for (int k = 0; k < n; ++k)
        {
            for (int i = 0; i < filled; ++i)
                t[(std::size_t) i] = history[(std::size_t) (i * n + k)];
            std::nth_element (t.begin(), t.begin() + filled / 2, t.begin() + filled);
            const float h = t[(std::size_t) (filled / 2)];
            const int lo = std::max (0, k - half), hi = std::min (n - 1, k + half), count = hi - lo + 1;
            std::copy (power + lo, power + hi + 1, f.begin());
            std::nth_element (f.begin(), f.begin() + count / 2, f.begin() + count);
            const float p = f[(std::size_t) (count / 2)];
            mask[(std::size_t) k] = h / (h + p + 1.0e-30f);
        }
    }

    [[nodiscard]] const float* weights() const noexcept { return mask.data(); }

private:
    int n = 0, position = 0, filled = 0;
    std::vector<float> history, mask;
};
} // namespace spectrair

#pragma once

#include "DSP/Psychoacoustics/ErbScale.h"
#include "DSP/Simd/Kernels.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace spectrair
{
/** Gaussian smoothing across FFT bins with a width given in ERBs at every frequency
    (sigma_k = width * ERB(f_k) / 2, at least `minSigmaBins`). Sparse kernels are built once in
    prepare(); apply() is allocation-free. Used for spectral smoothing of levels and of gains (ZTCE). */
class ErbKernel
{
public:
    void prepare (int numBins, double sampleRate, int fftSize, double widthErb, double minSigmaBins = 0.6)
    {
        starts.assign ((std::size_t) numBins, 0);
        lengths.assign ((std::size_t) numBins, 0);
        offsets.assign ((std::size_t) numBins + 1, 0);
        weights.clear();
        const double df = sampleRate / fftSize;
        for (int k = 0; k < numBins; ++k)
        {
            const double f = k * df;
            const double sigma = std::max (minSigmaBins, widthErb * erb::bandwidthHz (f) / 2.0 / df);
            const int half = (int) std::ceil (2.5 * sigma);
            const int lo = std::max (0, k - half), hi = std::min (numBins - 1, k + half);
            double sum = 0.0;
            const std::size_t first = weights.size();
            for (int j = lo; j <= hi; ++j)
            {
                const double d = (j - k) / sigma;
                const double wgt = std::exp (-0.5 * d * d);
                weights.push_back ((float) wgt);
                sum += wgt;
            }
            for (std::size_t i = first; i < weights.size(); ++i)
                weights[i] = (float) (weights[i] / sum);
            starts[(std::size_t) k] = lo;
            lengths[(std::size_t) k] = hi - lo + 1;
            offsets[(std::size_t) k] = (int) first;
        }
        n = numBins;
        simdKernels = &simd::kernels();
    }

    /** out[k] = sum_j w_kj in[j]. in and out must not alias. Returns false when in (and so out) is all zero. */
    bool apply (const float* in, float* out) const noexcept
    {
        // Curves are zero outside the processed range: only the bins whose window reaches it are worth computing.
        int first = 0, last = n - 1;
        while (first < n && in[first] == 0.0f) ++first;
        while (last > first && in[last] == 0.0f) --last;
        std::fill (out, out + n, 0.0f);
        if (first == n)
            return false;
        int k0 = 0, k1 = n - 1;
        while (starts[(std::size_t) k0] + lengths[(std::size_t) k0] <= first) ++k0;
        while (starts[(std::size_t) k1] > last) --k1;
        simdKernels->sparse (in, out + k0, starts.data() + k0, lengths.data() + k0, offsets.data() + k0, weights.data(), k1 - k0 + 1);
        return true;
    }

private:
    int n = 0;
    const simd::Kernels* simdKernels = &simd::portableKernels();
    std::vector<int> starts, lengths, offsets;
    std::vector<float> weights;
};
} // namespace spectrair

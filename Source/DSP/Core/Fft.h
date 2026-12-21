#pragma once

#include "DSP/Simd/Kernels.h"

#include <complex>
#include <vector>

namespace spectrair
{
/** Real-input FFT of size N = 2^order, computed as an N/2-point complex radix-2 transform of the
    even/odd samples packed into one complex sequence (the standard "real FFT by half-size complex
    FFT" factorisation). Spectra are N/2 + 1 complex bins, X[k] = sum_n x[n] e^{-j 2 pi k n / N}
    (unnormalised); inverse() includes the 1/N factor, so inverse(forward(x)) = x.

    From N = 64 on, CPUs with AVX2 and FMA use a radix-4 Stockham version of the same factorisation
    (Simd/KernelsAvx2.cpp); this portable code is the fallback and the reference of the tests.
    All storage is allocated by prepare(); forward() and inverse() never allocate. */
class RealFft
{
public:
    void prepare (int order);
    [[nodiscard]] int size() const noexcept { return n; }
    [[nodiscard]] int numBins() const noexcept { return n / 2 + 1; }

    /** time: N samples. spectrum: numBins() complex values. */
    void forward (const float* time, std::complex<float>* spectrum) noexcept;
    /** spectrum: numBins() complex values (imaginary parts of DC and Nyquist are ignored). */
    void inverse (const std::complex<float>* spectrum, float* time) noexcept;

private:
    void transformHalf (std::complex<float>* data, bool inverse) noexcept;

    int n = 0, half = 0;
    std::vector<std::complex<float>> work;        // N/2
    std::vector<std::complex<float>> twiddleHalf; // e^{-j 2 pi j / (N/2)}, j < N/4
    std::vector<std::complex<float>> twiddlePost; // e^{-j 2 pi k / N}, k <= N/2
    std::vector<int> bitReverse;                  // N/2
    const simd::Kernels* fast = nullptr;          // vectorised path, chosen by prepare()
    std::vector<float> fastTwiddles, fastScratch;
};
} // namespace spectrair

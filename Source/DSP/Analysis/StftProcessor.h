#pragma once

#include "DSP/Core/Fft.h"

#include <complex>
#include <vector>

namespace spectrair
{
/** Streaming short-time Fourier transform with weighted overlap-add resynthesis (WOLA).

      analysis   X_c(m, k) = sum_n x_c[n + mH] w[n] e^{-j 2 pi k n / N}
      synthesis  y_c[n] = (2H / N) sum_m w[n - mH] IDFT{ Y_c(m, .) }[n - mH]

    with w = sqrt(periodic Hann) on both sides, so w^2 = Hann and sum_m Hann[n - mH] = N / (2H)
    for H = N/2, N/4, N/8 (COLA): an unmodified spectrum is reconstructed exactly (to float
    rounding) with a constant latency of N - 1 samples. Every frame is handed to a Client, which
    may change the spectra of all channels in place (all channels share the frame clock).

    prepare() allocates; process() never allocates, locks or blocks. */
class StftProcessor
{
public:
    class Client
    {
    public:
        virtual ~Client() = default;
        /** spectra[c] points to numBins complex values of channel c for the current frame. */
        virtual void processFrame (std::complex<float>* const* spectra, int numChannels, int numBins) noexcept = 0;
    };

    /** fftOrder: N = 2^fftOrder; overlap: N / H (2, 4 or 8). */
    void prepare (int maxChannels, int fftOrder, int overlap);
    void reset() noexcept;

    /** In-place processing of numChannels <= maxChannels channels. */
    void process (float* const* io, int numChannels, int numSamples, Client& client) noexcept;

    [[nodiscard]] int fftSize() const noexcept { return n; }
    [[nodiscard]] int hopSize() const noexcept { return hop; }
    [[nodiscard]] int numBins() const noexcept { return n / 2 + 1; }
    [[nodiscard]] int latencySamples() const noexcept { return n - 1; }
    [[nodiscard]] const std::vector<float>& window() const noexcept { return win; }

private:
    void runFrame (int numChannels, Client& client) noexcept;

    RealFft fft;
    int n = 0, hop = 0, mask = 0, maxCh = 0, pos = 0, hopCount = 0;
    float synthesisScale = 1.0f;
    std::vector<float> win;
    std::vector<std::vector<float>> input, accumulator;
    std::vector<std::vector<std::complex<float>>> spectra;
    std::vector<std::complex<float>*> spectrumPointers;
    std::vector<float> frame;
};
} // namespace spectrair

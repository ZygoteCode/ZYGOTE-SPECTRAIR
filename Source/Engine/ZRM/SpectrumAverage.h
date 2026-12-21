#pragma once

#include "DSP/Core/Fft.h"
#include "Engine/ZRM/LongTermSpectrum.h"

#include <complex>
#include <vector>

namespace spectrair
{
/** Accumulates power spectra (|X(k)|^2 summed over the channels, one frame at a time) into a LongTermSpectrum. The
    same code measures a reference file and a song while it is learned. Fixed memory: a histogram of the loudness of
    the frames in 1 dB steps, each with the sums of the band powers, so that the relative gate can be applied at the end
    without keeping the frames. Allocation-free after prepare(). */
class SpectrumAverage
{
public:
    /** fftSize: N of the frames; windowPower: mean of the squared analysis window (Hann: 0.375); hop: samples between
        two frames. */
    void prepare (double sampleRate, int fftSize, double windowPower, int hop);
    void reset() noexcept;
    /** One frame: N/2 + 1 values. */
    void add (const float* power) noexcept;
    void result (LongTermSpectrum& out) const noexcept;
    [[nodiscard]] long long frames() const noexcept { return total; }

private:
    static constexpr int kSteps = 110;  // frame loudness from -100 to +10 dB below a full-scale sine
    int bins = 0;
    double frameSeconds = 0.0, densityDb = 0.0, fullScale = 1.0;
    long long total = 0;
    std::vector<int> bandFirst, bandLast;   // bins of each band (at least two; first > last: above Nyquist)
    std::vector<float> kWeight;             // K-weighting (power) per bin, for the loudness of a frame
    std::vector<double> sums;               // kSteps x kBands: band power summed over the frames of each step
    std::vector<double> energy;             // per step: sum of the frames' K-weighted power
    std::vector<long long> count;           // per step
};

/** Measures a reference recording: frames of 8192 samples (at 44.1/48 kHz, scaled with the rate), Hann window, half
    overlap. Feed it any number of samples, then read the result. Allocates in prepare() only. */
class ReferenceAnalyzer
{
public:
    void prepare (double sampleRate, int numChannels);
    void add (const float* const* channels, int numSamples) noexcept;
    void result (LongTermSpectrum& out) const noexcept { average.result (out); }

private:
    void frameNow() noexcept;

    RealFft fft;
    int size = 0, hop = 0, sinceFrame = 0, position = 0, seen = 0, channels = 1;
    std::vector<std::vector<float>> ring;   // per channel, the last `size` samples
    std::vector<float> window, frame, power;
    std::vector<std::complex<float>> spectrum;
    SpectrumAverage average;
};
} // namespace spectrair

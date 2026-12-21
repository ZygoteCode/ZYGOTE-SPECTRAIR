#pragma once

namespace spectrair::simd
{
/** Weighted sums over the neighbours of one spectral peak (SpectralAnalyzer::computeExcess), positions and
    levels relative to the peak itself: s0 = sum w, s1 = sum w x, s2 = sum w x^2, t0 = sum w y, t1 = sum w x y,
    below / above = sum of w on the two sides. */
struct NeighbourSums { float s0 = 0, s1 = 0, s2 = 0, t0 = 0, t1 = 0, below = 0, above = 0; };

/** The inner loops worth vectorising, as one table per instruction set. Two tables exist: portable C++ (also
    the reference in the tests) and AVX2 + FMA, chosen once at start-up from what the CPU and the operating
    system support. Within one table results do not depend on how a signal is cut into blocks: every element
    goes through the same sequence of operations, also in the remainder loops. */
struct Kernels
{
    const char* name;

    /** y[i] = sum_{k < taps} h[k] x[i + k], i < n. */
    void (*fir) (const float* x, const float* h, int taps, float* y, int n) noexcept;

    /** First-order antiderivative anti-aliasing of f(u) = tanh(u + b) - tanh(b) on two interleaved phases of an
        oversampled signal, minus its small-signal linear part (slope):
          r = (u + u') / 2,   y = (F(u) - F(u')) / (u - u') - slope r      (u': the previous sample)
        p0, p1: the even and odd samples; prevU, prevF: the last sample and its antiderivative, updated. */
    void (*shape) (const float* p0, const float* p1, float* y0, float* y1, float* r0, float* r1, int n,
                   double bias, double tanhBias, double slope, double& prevU, double& prevF) noexcept;

    /** Peaks from..to-1 around the peak (level0, erb0, tonality0); the peak itself must not be in the range's
        effect: it contributes only to s0 and above, which the caller corrects. */
    NeighbourSums (*neighbours) (const float* level, const float* erb, const float* tonality, const float* quality,
                                 int from, int to, float level0, float erb0, float tonality0) noexcept;

    /** out[k] = max(out[k], height exp(-z^2 / 2)), z = (position[k] - centre) scale, from <= k < to. */
    void (*spread) (const float* position, float* out, int from, int to, float centre, float scale, float height) noexcept;

    /** Largest of n >= 1 values. */
    float (*highest) (const float* x, int n) noexcept;

    /** out[k] = sum_i weights[offsets[k] + i] in[starts[k] + i], i < lengths[k]. */
    void (*sparse) (const float* in, float* out, const int* starts, const int* lengths, const int* offsets, const float* weights, int n) noexcept;

    /** One-pole smoothing with separate attack and release and a slew limit: state follows target. */
    void (*follow) (const float* target, float* state, const float* attack, const float* release, float maxStep, int n) noexcept;

    /** power[k] <- p + a (power[k] - p) with p = max(in[k], 1e-20), a = rise where p is above power[k] and fall
        elsewhere; level[k] = 10 log10(power[k]). */
    void (*level) (const float* in, float* power, float* level, float rise, float fall, int n) noexcept;

    /** x[2k], x[2k+1] *= 10^((lift[k] - cut[k]) / 20): interleaved complex bins. */
    void (*applyGain) (float* x, const float* lift, const float* cut, int n) noexcept;

    /** Real FFT of 2 m points (m >= 32, a power of two); nullptr: RealFft uses its portable code.
        twiddles: fillTwiddles(). scratch: 4 m floats. spectrum: m + 1 interleaved complex values. */
    void (*realForward) (const float* time, float* spectrum, int m, const float* twiddles, float* scratch) noexcept;
    void (*realInverse) (const float* spectrum, float* time, int m, const float* twiddles, float* scratch) noexcept;
};

/** The table in use. */
[[nodiscard]] const Kernels& kernels() noexcept;
[[nodiscard]] const Kernels& portableKernels() noexcept;
/** nullptr when this CPU or operating system cannot run them (or the build has none). */
[[nodiscard]] const Kernels* avx2Kernels() noexcept;
/** Tests and measurements only: false forces the portable table for everything prepared afterwards. */
void allowAvx2 (bool allowed) noexcept;

/** Twiddle table of realForward / realInverse: number of floats, and the table itself. */
[[nodiscard]] int twiddleCount (int m) noexcept;
void fillTwiddles (int m, float* table);
} // namespace spectrair::simd

#include "DSP/Core/Fft.h"
#include "DSP/Core/MathUtils.h"

#include <cassert>
#include <utility>

namespace spectrair
{
void RealFft::prepare (int order)
{
    assert (order >= 2 && order <= 16);
    n = 1 << order;
    half = n / 2;
    fast = (half >= 32 && simd::kernels().realForward != nullptr) ? &simd::kernels() : nullptr;
    if (fast != nullptr)
    {
        fastTwiddles.assign ((std::size_t) simd::twiddleCount (half), 0.0f);
        simd::fillTwiddles (half, fastTwiddles.data());
        fastScratch.assign ((std::size_t) (4 * half), 0.0f);
        return;
    }
    work.assign ((std::size_t) half, {});
    twiddleHalf.resize ((std::size_t) std::max (1, half / 2));
    for (int j = 0; j < (int) twiddleHalf.size(); ++j)
    {
        const double a = -kTwoPi * j / half;
        twiddleHalf[(std::size_t) j] = { (float) std::cos (a), (float) std::sin (a) };
    }
    twiddlePost.resize ((std::size_t) half + 1);
    for (int k = 0; k <= half; ++k)
    {
        const double a = -kTwoPi * k / n;
        twiddlePost[(std::size_t) k] = { (float) std::cos (a), (float) std::sin (a) };
    }
    bitReverse.resize ((std::size_t) half);
    int bits = 0;
    while ((1 << bits) < half)
        ++bits;
    for (int i = 0; i < half; ++i)
    {
        int r = 0;
        for (int b = 0; b < bits; ++b)
            if (i & (1 << b))
                r |= 1 << (bits - 1 - b);
        bitReverse[(std::size_t) i] = r;
    }
}

void RealFft::transformHalf (std::complex<float>* data, bool inverse) noexcept
{
    for (int i = 0; i < half; ++i)
    {
        const int r = bitReverse[(std::size_t) i];
        if (r > i)
            std::swap (data[i], data[r]);
    }
    for (int len = 2; len <= half; len <<= 1)
    {
        const int step = half / len;
        const int h = len / 2;
        for (int start = 0; start < half; start += len)
        {
            for (int j = 0; j < h; ++j)
            {
                std::complex<float> w = twiddleHalf[(std::size_t) (j * step)];
                if (inverse)
                    w = std::conj (w);
                const std::complex<float> u = data[start + j];
                const std::complex<float> v = data[start + j + h] * w;
                data[start + j] = u + v;
                data[start + j + h] = u - v;
            }
        }
    }
}

void RealFft::forward (const float* time, std::complex<float>* spectrum) noexcept
{
    if (fast != nullptr)
    {
        fast->realForward (time, reinterpret_cast<float*> (spectrum), half, fastTwiddles.data(), fastScratch.data());
        return;
    }
    for (int m = 0; m < half; ++m)
        work[(std::size_t) m] = { time[2 * m], time[2 * m + 1] };
    transformHalf (work.data(), false);

    const std::complex<float> z0 = work[0];
    spectrum[0] = { z0.real() + z0.imag(), 0.0f };
    spectrum[half] = { z0.real() - z0.imag(), 0.0f };
    const std::complex<float> minusHalfJ (0.0f, -0.5f);
    for (int k = 1; k < half; ++k)
    {
        const std::complex<float> zk = work[(std::size_t) k];
        const std::complex<float> zc = std::conj (work[(std::size_t) (half - k)]);
        const std::complex<float> even = 0.5f * (zk + zc);
        const std::complex<float> odd = minusHalfJ * (zk - zc);
        spectrum[k] = even + twiddlePost[(std::size_t) k] * odd;
    }
}

void RealFft::inverse (const std::complex<float>* spectrum, float* time) noexcept
{
    if (fast != nullptr)
    {
        fast->realInverse (reinterpret_cast<const float*> (spectrum), time, half, fastTwiddles.data(), fastScratch.data());
        return;
    }
    const std::complex<float> j (0.0f, 1.0f);
    for (int k = 0; k < half; ++k)
    {
        const std::complex<float> xk = (k == 0) ? std::complex<float> (spectrum[0].real(), 0.0f) : spectrum[k];
        const std::complex<float> xm = (k == 0) ? std::complex<float> (spectrum[half].real(), 0.0f) : std::conj (spectrum[half - k]);
        const std::complex<float> even = 0.5f * (xk + xm);
        const std::complex<float> odd = 0.5f * (xk - xm) * std::conj (twiddlePost[(std::size_t) k]);
        work[(std::size_t) k] = even + j * odd;
    }
    transformHalf (work.data(), true);
    const float scale = 1.0f / (float) half;
    for (int m = 0; m < half; ++m)
    {
        time[2 * m] = work[(std::size_t) m].real() * scale;
        time[2 * m + 1] = work[(std::size_t) m].imag() * scale;
    }
}
} // namespace spectrair

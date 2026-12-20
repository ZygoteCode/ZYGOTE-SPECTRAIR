#include "DSP/Analysis/StftProcessor.h"
#include "Support/AllocationCounter.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <random>
#include <vector>

using namespace spectrair;

namespace
{
struct Identity final : StftProcessor::Client
{
    int frames = 0;
    void processFrame (std::complex<float>* const*, int, const std::complex<float>* const*, int, int) noexcept override { ++frames; }
};

struct HalfGain final : StftProcessor::Client
{
    void processFrame (std::complex<float>* const* spectra, int numChannels, const std::complex<float>* const*, int, int numBins) noexcept override
    {
        for (int c = 0; c < numChannels; ++c)
            for (int k = 0; k < numBins; ++k)
                spectra[c][k] *= 0.5f;
    }
};

std::vector<std::vector<float>> noise (int channels, int n, unsigned seed)
{
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> u (-0.9f, 0.9f);
    std::vector<std::vector<float>> x ((std::size_t) channels, std::vector<float> ((std::size_t) n));
    for (auto& ch : x)
        for (auto& v : ch)
            v = u (rng);
    return x;
}

/** Runs the processor over x in blocks of `block` samples and returns the output. */
std::vector<std::vector<float>> run (StftProcessor& p, StftProcessor::Client& client, std::vector<std::vector<float>> x, int block)
{
    const int n = (int) x[0].size();
    std::vector<float*> ptr (x.size());
    for (int start = 0; start < n; start += block)
    {
        const int len = std::min (block, n - start);
        for (std::size_t c = 0; c < x.size(); ++c)
            ptr[c] = x[c].data() + start;
        p.process (ptr.data(), (int) x.size(), len, client);
    }
    return x;
}
} // namespace

TEST_CASE ("STFT without modification reconstructs the input with latency N - 1", "[stft]")
{
    const int order = GENERATE (8, 10, 11, 12);
    const int overlap = GENERATE (2, 4, 8);
    const int block = GENERATE (1, 37, 512);
    StftProcessor p;
    p.prepare (2, order, overlap);
    const int n = 1 << order;
    REQUIRE (p.latencySamples() == n - 1);
    const auto x = noise (2, 6 * n + 123, (unsigned) (order * 31 + overlap));
    Identity id;
    const auto y = run (p, id, x, block);
    double maxErr = 0.0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < (int) x[0].size(); ++i)
        {
            const float ref = (i >= n - 1) ? x[(std::size_t) c][(std::size_t) (i - (n - 1))] : 0.0f;
            maxErr = std::max (maxErr, (double) std::abs (y[(std::size_t) c][(std::size_t) i] - ref));
        }
    INFO ("N = " << n << ", overlap " << overlap << ", block " << block << ": max error " << maxErr);
    REQUIRE (maxErr < 2.0e-5);
    REQUIRE (id.frames == (int) x[0].size() / p.hopSize());
}

TEST_CASE ("STFT applies a spectral gain exactly", "[stft]")
{
    StftProcessor p;
    p.prepare (1, 10, 4);
    const auto x = noise (1, 8192, 7u);
    HalfGain g;
    const auto y = run (p, g, x, 256);
    const int lat = p.latencySamples();
    double maxErr = 0.0;
    for (int i = lat; i < 8192; ++i)
        maxErr = std::max (maxErr, (double) std::abs (y[0][(std::size_t) i] - 0.5f * x[0][(std::size_t) (i - lat)]));
    REQUIRE (maxErr < 2.0e-5);
}

TEST_CASE ("STFT processing does not allocate", "[stft][realtime]")
{
    StftProcessor p;
    p.prepare (2, 11, 4);
    auto x = noise (2, 4096, 3u);
    std::vector<float*> ptr { x[0].data(), x[1].data() };
    Identity id;
    spectrair::test::ScopedAllocationCounter counter;
    for (int i = 0; i < 8; ++i)
        p.process (ptr.data(), 2, 512, id);
    REQUIRE (counter.allocations() == 0);
}

#include "DSP/Analysis/StftProcessor.h"
#include "DSP/Core/Profile.h"
#include "DSP/Core/Windows.h"

#include <algorithm>
#include <cassert>

namespace spectrair
{
void StftProcessor::prepare (int maxChannels, int fftOrder, int overlap, int maxAnalysis)
{
    assert (maxChannels >= 1);
    assert (overlap == 2 || overlap == 4 || overlap == 8);
    fft.prepare (fftOrder);
    n = 1 << fftOrder;
    hop = n / overlap;
    mask = n - 1;
    maxCh = maxChannels;
    makeSqrtHann (win, n);
    synthesisScale = 2.0f * (float) hop / (float) n;
    input.assign ((std::size_t) maxCh, std::vector<float> ((std::size_t) n, 0.0f));
    accumulator.assign ((std::size_t) maxCh, std::vector<float> ((std::size_t) n, 0.0f));
    spectra.assign ((std::size_t) maxCh, std::vector<std::complex<float>> ((std::size_t) numBins()));
    spectrumPointers.resize ((std::size_t) maxCh);
    for (int c = 0; c < maxCh; ++c)
        spectrumPointers[(std::size_t) c] = spectra[(std::size_t) c].data();
    maxAn = std::max (0, maxAnalysis);
    analysisInput.assign ((std::size_t) maxAn, std::vector<float> ((std::size_t) n, 0.0f));
    analysisSpectra.assign ((std::size_t) maxAn, std::vector<std::complex<float>> ((std::size_t) numBins()));
    analysisPointers.resize ((std::size_t) std::max (1, maxAn));
    for (int a = 0; a < maxAn; ++a)
        analysisPointers[(std::size_t) a] = analysisSpectra[(std::size_t) a].data();
    frame.assign ((std::size_t) n, 0.0f);
    reset();
}

void StftProcessor::reset() noexcept
{
    for (auto& b : input)
        std::fill (b.begin(), b.end(), 0.0f);
    for (auto& b : accumulator)
        std::fill (b.begin(), b.end(), 0.0f);
    for (auto& b : analysisInput)
        std::fill (b.begin(), b.end(), 0.0f);
    pos = 0;
    hopCount = 0;
}

void StftProcessor::clearChannels (int from, int to) noexcept
{
    for (int c = std::max (0, from); c < std::min (to, maxCh); ++c)
    {
        std::fill (input[(std::size_t) c].begin(), input[(std::size_t) c].end(), 0.0f);
        std::fill (accumulator[(std::size_t) c].begin(), accumulator[(std::size_t) c].end(), 0.0f);
    }
}

void StftProcessor::runFrame (int numChannels, int numAnalysis, Client& client) noexcept
{
    SPECTRAIR_SCOPE ("frame (all)");
    // Oldest sample of the frame sits right after the newest one (pos) in each ring.
    for (int c = 0; c < numChannels; ++c)
    {
        const float* in = input[(std::size_t) c].data();
        for (int i = 0; i < n; ++i)
            frame[(std::size_t) i] = in[(pos + 1 + i) & mask] * win[(std::size_t) i];
        fft.forward (frame.data(), spectra[(std::size_t) c].data());
    }
    for (int a = 0; a < numAnalysis; ++a)
    {
        const float* in = analysisInput[(std::size_t) a].data();
        for (int i = 0; i < n; ++i)
            frame[(std::size_t) i] = in[(pos + 1 + i) & mask] * win[(std::size_t) i];
        fft.forward (frame.data(), analysisSpectra[(std::size_t) a].data());
    }
    {
        SPECTRAIR_SCOPE ("frame: engine");
        client.processFrame (spectrumPointers.data(), numChannels, analysisPointers.data(), numAnalysis, numBins());
    }
    for (int c = 0; c < numChannels; ++c)
    {
        fft.inverse (spectra[(std::size_t) c].data(), frame.data());
        float* acc = accumulator[(std::size_t) c].data();
        for (int i = 0; i < n; ++i)
            acc[(pos + 1 + i) & mask] += frame[(std::size_t) i] * win[(std::size_t) i] * synthesisScale;
    }
}

void StftProcessor::process (float* const* io, int numChannels, int numSamples, Client& client,
                             const float* const* analysisIn, int numAnalysis) noexcept
{
    numChannels = std::min (numChannels, maxCh);
    numAnalysis = (analysisIn != nullptr) ? std::min (numAnalysis, maxAn) : 0;
    for (int s = 0; s < numSamples; ++s)
    {
        for (int c = 0; c < numChannels; ++c)
            input[(std::size_t) c][(std::size_t) pos] = io[c][s];
        for (int a = 0; a < numAnalysis; ++a)
            analysisInput[(std::size_t) a][(std::size_t) pos] = analysisIn[a][s];
        if (++hopCount >= hop)
        {
            hopCount = 0;
            runFrame (numChannels, numAnalysis, client);
        }
        const int out = (pos + 1) & mask;
        for (int c = 0; c < numChannels; ++c)
        {
            float& a = accumulator[(std::size_t) c][(std::size_t) out];
            io[c][s] = a;
            a = 0.0f;
        }
        pos = out;
    }
}
} // namespace spectrair

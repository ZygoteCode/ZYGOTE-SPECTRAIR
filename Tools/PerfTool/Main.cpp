// spectrair_perf - CPU cost of the engine per quality mode, printed as Markdown tables, for two cases:
//   worst case: stereo, every module active, 50 % link (three analyses), unmasking sidechain, gain match;
//   typical:    stereo, linked analysis, resonance control + air + harmonics, no sidechain.

#include "DSP/Core/DspInfo.h"
#include "Engine/SpectrairEngine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

using namespace spectrair;

int main()
{
    std::printf ("# spectrair_perf (DSP %s)\n", DspInfo::versionString());
    const char* names[] = { "Eco", "Low Latency", "Balanced", "High Quality", "Ultra" };
    std::mt19937 rng (1);
    std::normal_distribution<float> n (0.0f, 0.1f);
    for (int scenario = 0; scenario < 2; ++scenario)
    {
    std::printf ("\n## %s\n\n", scenario == 0 ? "Typical: stereo, linked analysis, control + air + harmonics, no sidechain"
                                               : "Worst case: stereo, 50 %% link (three analyses), unmasking sidechain, every module, gain match");
    std::printf ("| Quality | fs (Hz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%%) |\n");
    std::printf ("|---|---|---|---|---|---|---|\n");
    for (int q = 0; q < 5; ++q)
        for (double fs : { 44100.0, 48000.0, 96000.0 })
        {
            const int block = 512;
            EngineSettings s;
            s.quality = (QualityMode) q;
            s.depth = 0.8; s.midAir = 0.6; s.highAir = 0.6; s.harmonicDensity = 0.6;
            if (scenario == 1)
            {
                s.link = 0.5; s.sidechain = SidechainMode::Unmask; s.gainMatch = true;
            }
            SpectrairEngine e;
            e.prepare (fs, block, 2, s.quality);
            e.setSettings (s);
            std::vector<float> l ((std::size_t) block), r ((std::size_t) block), sc ((std::size_t) block);
            float* io[2] = { l.data(), r.data() };
            const float* scp[1] = { sc.data() };
            const int blocks = (int) (8.0 * fs / block);
            std::vector<double> times;
            times.reserve ((std::size_t) blocks);
            for (int b = 0; b < blocks; ++b)
            {
                for (int i = 0; i < block; ++i)
                {
                    const double t = (b * block + i) / fs;
                    const float v = (float) (0.2 * std::sin (2.0 * 3.14159265 * 220.0 * t)) + n (rng);
                    l[(std::size_t) i] = v; r[(std::size_t) i] = 0.9f * v; sc[(std::size_t) i] = n (rng);
                }
                const auto t0 = std::chrono::high_resolution_clock::now();
                e.process (io, 2, block, scenario == 1 ? scp : nullptr, scenario == 1 ? 1 : 0);
                const auto t1 = std::chrono::high_resolution_clock::now();
                if (b > blocks / 8)
                    times.push_back (std::chrono::duration<double, std::micro> (t1 - t0).count());
            }
            std::sort (times.begin(), times.end());
            const double median = times[times.size() / 2], p99 = times[(std::size_t) (0.99 * (double) (times.size() - 1))];
            double mean = 0.0;
            for (double t : times) mean += t;
            mean /= (double) times.size();
            const double budget = 1.0e6 * block / fs;
            std::printf ("| %s | %.0f | %d | %d | %.1f | %.1f | %.2f |\n", names[q], fs, block, e.latencySamples(), median, p99, 100.0 * mean / budget);
        }
    }
    return 0;
}

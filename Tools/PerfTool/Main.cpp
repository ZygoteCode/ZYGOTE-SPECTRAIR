// spectrair_perf - CPU cost of the engine per quality mode, printed as Markdown tables, for two cases:
//   typical:    stereo, linked analysis, resonance control + air + harmonics, no sidechain;
//   worst case: stereo, every module active, 50 % link (three analyses), unmasking sidechain, restoration,
//               all six bands, the match with a reference, true-peak limiter, gain match.
//
// Every figure comes from the best of several passes (the lowest mean): on a desktop system other programs only
// ever add time.
//
//   spectrair_perf [--quality 0..5] [--rate Hz] [--case typical|worst] [--seconds s] [--passes n] [--portable]
//                  [--profile]
//   --portable: without AVX2, as on older CPUs.
//   --profile: time per section of the engine (needs a build with ZYGOTE_PROFILE=ON).

#include "DSP/Core/DspInfo.h"
#include "DSP/Core/Profile.h"
#include "DSP/Simd/Kernels.h"
#include "Engine/SpectrairEngine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

using namespace spectrair;

int main (int argc, char** argv)
{
    int onlyQuality = -1, onlyCase = -1, passes = 5;
    double onlyRate = 0.0, seconds = 1.0;
    bool profile = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i], v = i + 1 < argc ? argv[i + 1] : "";
        if (a == "--quality") { onlyQuality = std::atoi (v.c_str()); ++i; }
        else if (a == "--rate") { onlyRate = std::atof (v.c_str()); ++i; }
        else if (a == "--case") { onlyCase = v == "worst" ? 1 : 0; ++i; }
        else if (a == "--seconds") { seconds = std::atof (v.c_str()); ++i; }
        else if (a == "--passes") { passes = std::max (1, std::atoi (v.c_str())); ++i; }
        else if (a == "--portable") simd::allowAvx2 (false);
        else if (a == "--profile") profile = true;
        else { std::fprintf (stderr, "unknown argument: %s\n", a.c_str()); return 2; }
    }
    std::printf ("# spectrair_perf (DSP %s, %s kernels, best of %d passes of %.1f s)\n", DspInfo::versionString(), simd::kernels().name, passes, seconds);
    const char* names[] = { "Eco", "Low Latency", "Balanced", "High Quality", "Ultra", "Zero Latency" };
    std::mt19937 rng (1);
    std::normal_distribution<float> n (0.0f, 0.1f);
    for (int scenario = 0; scenario < 2; ++scenario)
    {
        if (onlyCase >= 0 && scenario != onlyCase)
            continue;
        std::printf ("\n## %s\n\n", scenario == 0 ? "Typical: stereo, linked analysis, control + air + harmonics, no sidechain"
                                                   : "Worst case: stereo, 50 % link (three analyses), unmasking sidechain, every module, all bands, limiter, gain match");
        std::printf ("| Quality | fs (Hz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%%) |\n");
        std::printf ("|---|---|---|---|---|---|---|\n");
        for (int q = 0; q < kNumQualityModes; ++q)
            for (double fs : { 44100.0, 48000.0, 96000.0 })
            {
                if ((onlyQuality >= 0 && q != onlyQuality) || (onlyRate > 0.0 && fs != onlyRate))
                    continue;
                const int block = 512;
                EngineSettings s;
                s.quality = (QualityMode) q;
                s.depth = 0.8; s.midAir = 0.6; s.highAir = 0.6; s.harmonicDensity = 0.6;
                if (scenario == 1)
                {
                    s.link = 0.5; s.sidechain = SidechainMode::Unmask; s.gainMatch = true; s.detail = 0.2;
                    s.restore = 0.5; s.restoreAuto = false; s.restoreHz = 12000.0; s.limiter = LimiterMode::TruePeak;
                    for (int b = 0; b < kNumBands; ++b)
                        s.bands[(std::size_t) b] = { true, 150.0 * std::pow (2.0, b), 3.0, 1.2, 1.0, 1.5, 1.5 };
                }
                SpectrairEngine e;
                e.prepare (fs, block, 2, s.quality, s.limiter);
                e.setSettings (s);
                if (scenario == 1) // the match with a reference: every one of its bells at work
                {
                    ToneMatchCurve curve;
                    for (int j = 0; j < ToneMatchCurve::kBells; ++j)
                        curve.bellDb[(std::size_t) j] = (float) (j % 2 == 0 ? 1.5 : -1.0);
                    e.setToneMatch (curve);
                }
                // Synthesised once: the generator is not part of the measurement (and slows it down).
                const int blocks = (int) (seconds * fs / block);
                std::vector<float> noise ((std::size_t) (2 * fs));
                for (auto& v : noise) v = n (rng);
                std::vector<float> l ((std::size_t) block), r ((std::size_t) block), sc ((std::size_t) block);
                float* io[2] = { l.data(), r.data() };
                const float* scp[1] = { sc.data() };
                std::vector<double> times, best;
                double bestMean = 1.0e30;
                times.reserve ((std::size_t) blocks);
#if SPECTRAIR_PROFILE
                std::uint64_t total = 0;
#endif
                long long position = 0;
                for (int pass = -1; pass < passes; ++pass) // the first one warms up
                {
                times.clear();
#if SPECTRAIR_PROFILE
                if (pass <= 0)
                {
                    for (auto& section : profile::sections()) section.cycles = 0;
                    total = 0;
                }
#endif
                for (int b = 0; b < blocks; ++b)
                {
                    for (int i = 0; i < block; ++i)
                    {
                        const std::size_t at = (std::size_t) position++;
                        const double t = (double) at / fs;
                        const float v = (float) (0.2 * std::sin (2.0 * 3.14159265 * 220.0 * t)) + noise[at % noise.size()];
                        l[(std::size_t) i] = v; r[(std::size_t) i] = 0.9f * v + 0.1f * noise[(at + 1000) % noise.size()];
                        sc[(std::size_t) i] = noise[(at + 7777) % noise.size()];
                    }
#if SPECTRAIR_PROFILE
                    const auto c0 = __rdtsc();
#endif
                    const auto t0 = std::chrono::high_resolution_clock::now();
                    e.process (io, 2, block, scenario == 1 ? scp : nullptr, scenario == 1 ? 1 : 0);
                    const auto t1 = std::chrono::high_resolution_clock::now();
#if SPECTRAIR_PROFILE
                    total += __rdtsc() - c0;
#endif
                    times.push_back (std::chrono::duration<double, std::micro> (t1 - t0).count());
                }
                double mean = 0.0;
                for (double t : times) mean += t / (double) times.size();
                if (pass >= 0 && mean < bestMean)
                {
                    bestMean = mean;
                    best = times;
                }
                }
                std::sort (best.begin(), best.end());
                const double median = best[best.size() / 2], p99 = best[(std::size_t) (0.99 * (double) (best.size() - 1))];
                const double budget = 1.0e6 * block / fs, load = 100.0 * bestMean / budget;
                std::printf ("| %s | %.0f | %d | %d | %.1f | %.1f | %.2f |\n", names[q], fs, block, e.latencySamples(), median, p99, load);
#if SPECTRAIR_PROFILE
                if (profile)
                    for (const auto& section : profile::sections())
                        if (section.cycles > 0)
                            std::printf ("    %-28s %5.1f %%   (%.2f %% of real time)\n", section.name, 100.0 * (double) section.cycles / (double) total,
                                         load * (double) section.cycles / (double) total);
#else
                if (profile)
                    std::printf ("(no section timers: configure with -DZYGOTE_PROFILE=ON)\n");
#endif
                std::fflush (stdout);
            }
    }
    return 0;
}

// spectrair_perf - CPU cost of the engine per quality mode, printed as Markdown tables, for three cases:
//   typical:    stereo, linked analysis, resonance control + air + harmonics, no sidechain;
//   worst case: stereo, every module active, 50 % link (three analyses), unmasking sidechain, restoration,
//               all six bands, the match with a reference, true-peak limiter, gain match;
//   surround:   the typical settings on 5.1, 7.1.4 and 9.1.6 at 48 kHz, mirrored pairs sharing one analysis, LFE dry.
//
// Every figure comes from the best of several passes (the lowest mean): on a desktop system other programs only
// ever add time.
//
//   spectrair_perf [--quality 0..5] [--rate Hz] [--case typical|worst|surround] [--seconds s] [--passes n] [--portable]
//                  [--profile]
//   --portable: without AVX2, as on older CPUs.
//   --no-learned: without the learned voice detector (on by default since v0.4), to compare with v0.3.
//   --algorithm 4|5: the engine of v0.4 or of v0.5 (default 5).
//   --profile: time per section of the engine (needs a build with ZYGOTE_PROFILE=ON).

#include "DSP/Core/DspInfo.h"
#include "DSP/Core/Profile.h"
#include "DSP/Simd/Kernels.h"
#include "Engine/Channels.h"
#include "Engine/SpectrairEngine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <random>
#include <string>
#include <vector>

using namespace spectrair;

namespace
{
struct Layout
{
    const char* name;
    int channels;
    std::vector<ChannelRole> roles;
};

// Mirrored pairs share one analysis, the centre has its own, the LFE (4th channel, as in the SMPTE order) stays dry.
Layout surround (const char* name, int channels)
{
    Layout l { name, channels, {} };
    int group = 0;
    for (int c = 0; c < channels; ++c)
    {
        ChannelRole r;
        if (c == 0 || c == 1) r.group = 0;
        else if (c == 2) r.group = ++group;
        else if (c == 3) { r.group = group; r.processed = false; }
        else
        {
            if ((c - 4) % 2 == 0) ++group;
            r.group = group;
            r.loudnessWeight = c < 6 ? 1.41 : 1.0;
        }
        l.roles.push_back (r);
    }
    return l;
}
} // namespace

int main (int argc, char** argv)
{
    int onlyQuality = -1, onlyCase = -1, passes = 5;
    double onlyRate = 0.0, seconds = 1.0;
    bool profile = false, learned = true;
    int algorithm = 5;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i], v = i + 1 < argc ? argv[i + 1] : "";
        if (a == "--quality") { onlyQuality = std::atoi (v.c_str()); ++i; }
        else if (a == "--rate") { onlyRate = std::atof (v.c_str()); ++i; }
        else if (a == "--case") { onlyCase = v == "worst" ? 1 : v == "surround" ? 2 : 0; ++i; }
        else if (a == "--seconds") { seconds = std::atof (v.c_str()); ++i; }
        else if (a == "--passes") { passes = std::max (1, std::atoi (v.c_str())); ++i; }
        else if (a == "--portable") simd::allowAvx2 (false);
        else if (a == "--profile") profile = true;
        else if (a == "--no-learned") learned = false;
        else if (a == "--algorithm") { algorithm = std::atoi (v.c_str()); ++i; }
        else { std::fprintf (stderr, "unknown argument: %s\n", a.c_str()); return 2; }
    }
    std::printf ("# spectrair_perf (DSP %s, %s kernels, best of %d passes of %.1f s)\n", DspInfo::versionString(), simd::kernels().name, passes, seconds);
    const char* names[] = { "Eco", "Low Latency", "Balanced", "High Quality", "Ultra", "Zero Latency" };
    std::mt19937 rng (1);
    std::normal_distribution<float> n (0.0f, 0.1f);
    const Layout stereo { "stereo", 2, {} };
    const Layout surrounds[] = { surround ("5.1", 6), surround ("7.1.4", 12), surround ("9.1.6", 16) };
    for (int scenario = 0; scenario < 3; ++scenario)
    {
        if (onlyCase >= 0 && scenario != onlyCase)
            continue;
        std::printf ("\n## %s\n\n", scenario == 0 ? "Typical: stereo, linked analysis, control + air + harmonics, no sidechain"
                                    : scenario == 1 ? "Worst case: stereo, 50 % link (three analyses), unmasking sidechain, every module, all bands, limiter, gain match"
                                                    : "Surround: the typical settings, mirrored pairs share one analysis, LFE dry");
        std::printf ("| Quality | %s | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%%) |\n",
                     scenario == 2 ? "layout (48 kHz)" : "fs (Hz)");
        std::printf ("|---|---|---|---|---|---|---|\n");
        for (int q = 0; q < kNumQualityModes; ++q)
            for (int config = 0; config < 3; ++config)
            {
                const double fs = scenario == 2 ? 48000.0 : (config == 0 ? 44100.0 : config == 1 ? 48000.0 : 96000.0);
                const Layout& layout = scenario == 2 ? surrounds[config] : stereo;
                const int numCh = layout.channels;
                if ((onlyQuality >= 0 && q != onlyQuality) || (onlyRate > 0.0 && fs != onlyRate))
                    continue;
                const int block = 512;
                EngineSettings s;
                s.quality = (QualityMode) q;
                s.depth = 0.8; s.midAir = 0.6; s.highAir = 0.6; s.harmonicDensity = 0.6;
                s.learnedGate = learned;
                s.algorithm = algorithm;
                if (scenario == 1)
                {
                    s.link = 0.5; s.sidechain = SidechainMode::Unmask; s.gainMatch = true; s.detail = 0.2;
                    s.restore = 0.5; s.restoreAuto = false; s.restoreHz = 12000.0; s.limiter = LimiterMode::TruePeak;
                    for (int b = 0; b < kNumBands; ++b)
                        s.bands[(std::size_t) b] = { true, 150.0 * std::pow (2.0, b), 3.0, 1.2, 1.0, 1.5, 1.5 };
                }
                auto engine = std::make_unique<SpectrairEngine>(); // large: not on the stack
                auto& e = *engine;
                e.prepare (fs, block, numCh, s.quality, s.limiter);
                if (numCh > 2)
                    e.setChannelRoles (layout.roles.data(), numCh);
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
                std::vector<std::vector<float>> chans ((std::size_t) numCh, std::vector<float> ((std::size_t) block));
                std::vector<float> sc ((std::size_t) block);
                std::vector<float*> io;
                for (auto& ch : chans) io.push_back (ch.data());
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
                        for (int c = 0; c < numCh; ++c)
                            chans[(std::size_t) c][(std::size_t) i] = c == 0 ? v : (0.9f - 0.03f * (float) c) * v + 0.1f * noise[(at + 1000 * (std::size_t) c) % noise.size()];
                        sc[(std::size_t) i] = noise[(at + 7777) % noise.size()];
                    }
#if SPECTRAIR_PROFILE
                    const auto c0 = __rdtsc();
#endif
                    const auto t0 = std::chrono::high_resolution_clock::now();
                    e.process (io.data(), numCh, block, scenario == 1 ? scp : nullptr, scenario == 1 ? 1 : 0);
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
                if (scenario == 2)
                    std::printf ("| %s | %s | %d | %d | %.1f | %.1f | %.2f |\n", names[q], layout.name, block, e.latencySamples(), median, p99, load);
                else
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

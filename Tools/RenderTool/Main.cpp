// spectrair_render - offline renderer driven by the Python research harness.
//
//   spectrair_render --in in.wav --out out.wav [--sc sidechain.wav] [--set key=value ...]
//                    [--telemetry tel.npy] [--curves curves.npy] [--block N] [--song learn.wav]
//
// --song learns the song profile from another file first (same settings) and processes with it; --song-dump writes
// it: 4 analyses (linked, low, first, second) x 7 curves (narrow, wide, narrow any, wide any, notes narrow, notes
// wide, voice), then the background, one row of 169 points (ERB 1 to 43) each, then a row that starts with the
// single values, then the song's long-term spectrum (61 sixth-octave bands from 20 Hz, then its seconds). --song-load
// uses such a file instead of learning.
// --reference ref.wav matches the tonal balance of another recording (--match amount,range, default 0.5,6): the song's
// long-term spectrum comes from the profile, or is measured on the input itself. --match-dump writes rows of 61 bands:
// correction asked for, smoothed difference, compared (0/1), response of the filters, song, reference, then the values
// (bands left alone as unsuitable, broadband offset, seconds of song and of reference).
// --learn S runs LEARN on the first S seconds of the input with the settings given and prints the three proposals and
// the measures of the settings given, one line each (no output file is written; --out is still required). --learn-rules S
// stops after what it hears and the knobs it sets by rules.
// --evidence-dump writes what LEARN's ear keeps of the whole input (no output file is written): one row per frame, 75 points of
// the envelope, 149 places of the excess (numerators, then denominators), flatness and level; what it concludes goes to the console.
// --restore-dump writes, per STFT frame, how Restore (algorithm 6) judged the moment: samples heard, level of the octave below
// the cutoff (dB), its seven inputs, eight levels of the slope rule, eight final levels, spread, steadiness, flatness, cutoff.
// --telemetry writes one row per STFT frame (columns listed in the sidecar <telemetry>.json together
// with the settings, the latency and the DSP version); --curves writes, per frame, the applied
// reduction and lift of channel 0 (2 x numBins columns), for analysis of what the engine did.

#include "DSP/Core/DspInfo.h"
#include "Engine/SpectrairEngine.h"
#include "Engine/ZLD/LearnedDetector.h"
#include "Engine/ZLS/SettingsSearch.h"
#include "Engine/ZLS/SoundEvidence.h"
#include "WavFile.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace spectrair;

namespace
{
/** --features: the inputs of the learned detector for the frame just analysed (LearnedDetector::features). */
void appendFeatures (const SpectrairEngine& engine, std::vector<float>& rows)
{
    std::array<float, LearnedDetector::kBands * LearnedDetector::kFeatures> f {};
    engine.learnedFeatures (f.data());
    rows.insert (rows.end(), f.begin(), f.end());
}
struct Options
{
    std::string in, out, sc, telemetry, curves, probe, song, songDump, songLoad, reference, matchDump, features, restoreDump, evidenceDump;
    double probeHz = 0.0, matchAmount = 0.5, matchRange = 6.0, learnSeconds = 0.0;
    std::vector<std::pair<std::string, std::string>> sets;
    int block = 512;
    bool rulesOnly = false;
};

void usage()
{
    std::fprintf (stderr,
                  "spectrair_render (DSP %s)\n"
                  "usage: spectrair_render --in in.wav --out out.wav [--sc sidechain.wav] [--set key=value ...]\n"
                  "                        [--telemetry tel.npy] [--curves curves.npy] [--block N] [--song learn.wav]\n"
                  "                        [--song-dump f.npy | --song-load f.npy] [--reference ref.wav [--match a,r] [--match-dump f.npy]]\n",
                  DspInfo::versionString());
}

bool parse (int argc, char** argv, Options& o)
{
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        auto next = [&]() -> std::string { return (i + 1 < argc) ? std::string (argv[++i]) : std::string(); };
        if (a == "--in") o.in = next();
        else if (a == "--out") o.out = next();
        else if (a == "--sc") o.sc = next();
        else if (a == "--telemetry") o.telemetry = next();
        else if (a == "--curves") o.curves = next();
        else if (a == "--features") o.features = next();
        else if (a == "--evidence-dump") o.evidenceDump = next();
        else if (a == "--restore-dump") o.restoreDump = next();
        else if (a == "--song") o.song = next();
        else if (a == "--song-dump") o.songDump = next();
        else if (a == "--song-load") o.songLoad = next();
        else if (a == "--reference") o.reference = next();
        else if (a == "--learn") o.learnSeconds = std::atof (next().c_str());
        else if (a == "--learn-rules") { o.learnSeconds = std::atof (next().c_str()); o.rulesOnly = true; }
        else if (a == "--match-dump") o.matchDump = next();
        else if (a == "--match")
        {
            const std::string v = next();
            o.matchAmount = std::atof (v.c_str());
            if (const auto comma = v.find (','); comma != std::string::npos)
                o.matchRange = std::atof (v.c_str() + comma + 1);
        }
        else if (a == "--probe") { o.probeHz = std::atof (next().c_str()); o.probe = next(); }
        else if (a == "--block") o.block = std::max (1, std::atoi (next().c_str()));
        else if (a == "--set")
        {
            const std::string kv = next();
            const auto eq = kv.find ('=');
            if (eq == std::string::npos) return false;
            o.sets.emplace_back (kv.substr (0, eq), kv.substr (eq + 1));
        }
        else { std::fprintf (stderr, "unknown argument: %s\n", a.c_str()); return false; }
    }
    return ! o.in.empty() && ! o.out.empty();
}

bool apply (EngineSettings& s, const std::string& key, const std::string& value, std::string& error)
{
    const double v = std::atof (value.c_str());
    static const std::map<std::string, std::function<void (EngineSettings&, double)>> numeric {
        { "depth", [] (EngineSettings& e, double x) { e.depth = x; } },
        { "sensitivity", [] (EngineSettings& e, double x) { e.sensitivity = x; } },
        { "detail", [] (EngineSettings& e, double x) { e.detail = x; } },
        { "selectivity", [] (EngineSettings& e, double x) { e.selectivity = x; } },
        { "attack", [] (EngineSettings& e, double x) { e.attackMs = x; } },
        { "release", [] (EngineSettings& e, double x) { e.releaseMs = x; } },
        { "maxcut", [] (EngineSettings& e, double x) { e.maxCutDb = x; } },
        { "low", [] (EngineSettings& e, double x) { e.lowHz = x; } },
        { "high", [] (EngineSettings& e, double x) { e.highHz = x; } },
        { "tilt", [] (EngineSettings& e, double x) { e.tiltDbPerOct = x; } },
        { "deess", [] (EngineSettings& e, double x) { e.deEss = x; } },
        { "midair", [] (EngineSettings& e, double x) { e.midAir = x; } },
        { "highair", [] (EngineSettings& e, double x) { e.highAir = x; } },
        { "density", [] (EngineSettings& e, double x) { e.harmonicDensity = x; } },
        { "timbre", [] (EngineSettings& e, double x) { e.timbre = x; } },
        { "restore", [] (EngineSettings& e, double x) { e.restore = x; } },
        { "restorehz", [] (EngineSettings& e, double x) { e.restoreAuto = x <= 0.0; e.restoreHz = x; } },
        { "excitation", [] (EngineSettings& e, double x) { e.excitation = x; } },
        { "ceiling", [] (EngineSettings& e, double x) { e.enhanceCeilingDb = x; } },
        { "dynamic", [] (EngineSettings& e, double x) { e.dynamicEnhance = x; } },
        { "budget", [] (EngineSettings& e, double x) { e.spectralBudget = x; } },
        { "character", [] (EngineSettings& e, double x) { e.characterPreservation = x; } },
        { "transient", [] (EngineSettings& e, double x) { e.transientProtection = x; } },
        { "sibilance", [] (EngineSettings& e, double x) { e.sibilanceProtection = x; } },
        { "amount", [] (EngineSettings& e, double x) { e.amount = x; } },
        { "link", [] (EngineSettings& e, double x) { e.link = x; } },
        { "scamount", [] (EngineSettings& e, double x) { e.sidechainAmount = x; } },
        { "schp", [] (EngineSettings& e, double x) { e.sidechainHpHz = x; } },
        { "sclp", [] (EngineSettings& e, double x) { e.sidechainLpHz = x; } },
        { "mix", [] (EngineSettings& e, double x) { e.mix = x; } },
        { "output", [] (EngineSettings& e, double x) { e.outputDb = x; } },
        { "drive", [] (EngineSettings& e, double x) { e.inputDriveDb = x; } },
        { "gainmatch", [] (EngineSettings& e, double x) { e.gainMatch = x > 0.5; } },
        { "coordination", [] (EngineSettings& e, double x) { e.coordination = x > 0.5; } },
        { "wide", [] (EngineSettings& e, double x) { e.wideDetection = x > 0.5; } },
        { "formants", [] (EngineSettings& e, double x) { e.formantProtection = x > 0.5; } },
        { "fixed", [] (EngineSettings& e, double x) { e.fixedConfirmation = x > 0.5; } },
        { "audible", [] (EngineSettings& e, double x) { e.audibleOnly = x; } },
        { "tonal", [] (EngineSettings& e, double x) { e.tonalFocus = x; } },
        { "learned", [] (EngineSettings& e, double x) { e.learnedGate = x > 0.5; } },
        { "bass", [] (EngineSettings& e, double x) { e.surgicalBass = x > 0.5; } },
        { "algorithm", [] (EngineSettings& e, double x) { e.algorithm = (int) std::lround (x); } },
        { "deep", [] (EngineSettings& e, double x) { e.deepRange = x > 0.5; } },
        { "midairhz", [] (EngineSettings& e, double x) { e.midAirHz = x; } },
        { "adaptivelink", [] (EngineSettings& e, double x) { e.adaptiveLink = x > 0.5; } },
        { "maxcuttilt", [] (EngineSettings& e, double x) { e.maxCutTiltDbPerOct = x; } },
        { "msdepth", [] (EngineSettings& e, double x) { e.msDepth = x; } },
        { "msair", [] (EngineSettings& e, double x) { e.msAir = x; } },
        { "listenband", [] (EngineSettings& e, double x) { e.listenBand = (int) x; } },
        { "limiter", [] (EngineSettings& e, double x) { e.limiter = (LimiterMode) (int) x; } },
        { "limiterceiling", [] (EngineSettings& e, double x) { e.limiterCeilingDb = x; } },
        { "notes", [] (EngineSettings& e, double x) { e.noteProfile = x > 0.5; } },
        { "eventpersist", [] (EngineSettings& e, double x) { e.eventPersistence = x > 0.5; } },
    };
    if (auto it = numeric.find (key); it != numeric.end()) { it->second (s, v); return true; }
    // bandN.hz / .sens / .depth / .width / .attack / .release (N = 1..6); setting any value switches the band on.
    if (key.size() > 6 && key.rfind ("band", 0) == 0 && key[4] >= '1' && key[4] <= '6' && key[5] == '.')
    {
        BandSettings& b = s.bands[(std::size_t) (key[4] - '1')];
        const std::string what = key.substr (6);
        const double x = std::atof (value.c_str());
        b.on = true;
        if (what == "hz") b.hz = x;
        else if (what == "sens") b.sensDb = x;
        else if (what == "depth") b.depth = x;
        else if (what == "width") b.widthOct = x;
        else if (what == "attack") b.attack = x;
        else if (what == "release") b.release = x;
        else return false;
        return true;
    }
    if (key == "detection") { s.detection = (value == "hard") ? DetectionMode::Hard : DetectionMode::Soft; return true; }
    if (key == "stereo") { s.stereo = (value == "ms") ? StereoMode::MidSide : StereoMode::LeftRight; return true; }
    if (key == "sc") { s.sidechain = (value == "key") ? SidechainMode::Key : (value == "unmask") ? SidechainMode::Unmask : SidechainMode::Off; return true; }
    if (key == "monitor")
    {
        static const std::map<std::string, MonitorMode> m { { "output", MonitorMode::Output }, { "delta", MonitorMode::Delta },
                                                            { "reduction", MonitorMode::ReductionOnly }, { "enhancement", MonitorMode::EnhancementOnly } };
        if (auto it = m.find (value); it != m.end()) { s.monitor = it->second; return true; }
    }
    if (key == "mode")
    {
        static const std::map<std::string, ProcessingMode> m {
            { "control", ProcessingMode::SpectralControl }, { "enhance", ProcessingMode::SpectralEnhance }, { "hybrid", ProcessingMode::Hybrid },
            { "vocal", ProcessingMode::VocalIntegrity }, { "instrument", ProcessingMode::Instrument }, { "mixbus", ProcessingMode::MixBus },
            { "creative", ProcessingMode::Creative } };
        if (auto it = m.find (value); it != m.end()) { s.mode = it->second; return true; }
    }
    if (key == "quality")
    {
        static const std::map<std::string, QualityMode> m {
            { "eco", QualityMode::Eco }, { "lowlatency", QualityMode::LowLatency }, { "balanced", QualityMode::Balanced },
            { "hq", QualityMode::HighQuality }, { "ultra", QualityMode::Ultra }, { "zero", QualityMode::ZeroLatency } };
        if (auto it = m.find (value); it != m.end()) { s.quality = it->second; return true; }
    }
    error = "unknown setting " + key + "=" + value;
    return false;
}
/** The profile as rows of 169 values, in the order documented above. */
template <typename Function>
void overCurves (SongProfile& p, Function&& f)
{
    for (auto& part : p.parts)
        for (auto* c : { &part.narrow, &part.wide, &part.narrowAny, &part.wideAny, &part.noteNarrow, &part.noteWide, &part.voice })
            f (*c);
    f (p.floor);
}
constexpr int kSongRows = 4 * 7 + 3;
} // namespace

int main (int argc, char** argv)
{
    Options o;
    if (! parse (argc, argv, o)) { usage(); return 2; }
    tools::AudioData in, sc, out;
    std::string error;
    if (! tools::readWav (o.in, in, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
    const bool haveSc = ! o.sc.empty();
    if (haveSc && ! tools::readWav (o.sc, sc, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }

    EngineSettings s;
    for (const auto& [k, v] : o.sets)
        if (! apply (s, k, v, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 2; }

    const int nCh = std::min (in.numChannels(), SpectrairEngine::kMaxChannels);
    const int nS = in.numSamples();
    if (o.learnSeconds > 0.0)
    {
        std::vector<const float*> p ((std::size_t) nCh);
        for (int c = 0; c < nCh; ++c)
            p[(std::size_t) c] = in.channels[(std::size_t) c].data();
        SettingsSearch search;
        search.prepare (p.data(), nCh, std::min (nS, (int) (o.learnSeconds * in.sampleRate)), in.sampleRate, s);
        const std::atomic<bool> cancel { false };
        if (o.rulesOnly)
            search.predict();
        else
            search.run ((int) std::max (1u, std::min (6u, std::thread::hardware_concurrency() - 1)), cancel);
        const auto& ear = search.heard();
        std::printf ("heard voiced=%d noisy=%d seconds=%.2f findings=%d nothing=%d\n", ear.voicedSounds, ear.noisySounds, ear.seconds, (int) ear.findings.size(), search.nothingToCorrect() ? 1 : 0);
        for (const auto& f : ear.findings)
            std::printf ("finding hz=%.1f height=%.2f doubt=%.2f probability=%.3f width=%.2f\n", f.hz, f.heightDb, f.doubtDb, f.probability, f.widthOct);
        const auto& rest = search.others();
        std::printf ("others deess=%.2f midair=%.2f highair=%.2f restore=%.2f cutoff=%.0f over=%.2f brightness=%.2f hiss=%d\n", rest.deEss, rest.midAir,
                     rest.highAir, rest.restore, rest.cutoffHz, rest.sibilantOverDb, rest.brightnessDb, rest.hiss ? 1 : 0);
        if (o.rulesOnly)
            return 0;
        auto show = [] (const char* name, const SettingsSearch::Proposal& q) {
            std::printf ("%s valid=%d depth=%.3f sensitivity=%.3f selectivity=%.3f detail=%.3f release=%.1f character=%.3f removed=%.4f collateral=%.4f flutter=%.4f caught=%.4f worst=%.3f worsthz=%.0f corrections=%d shields=%d",
                         name, q.valid ? 1 : 0, q.values.depth, q.values.sensitivity, q.values.selectivity, q.values.detail, q.values.releaseMs, q.values.character,
                         q.removed, q.collateral, q.flutter, q.caught, q.worst, q.worstHz, q.corrections, q.shields);
            for (std::size_t b = 0; b < q.bands.size(); ++b)
                if (q.set[b])
                    std::printf (" band%d.hz=%.1f band%d.sens=%.2f band%d.depth=%.2f band%d.width=%.2f", (int) b + 1, q.bands[b].hz, (int) b + 1, q.bands[b].sensDb,
                                 (int) b + 1, q.bands[b].depth, (int) b + 1, q.bands[b].widthOct);
            std::printf ("\n");
        };
        show ("current", search.current());
        const char* names[] = { "light", "natural", "firm" };
        for (int k = 0; k < 3; ++k)
            show (names[k], search.proposals()[(std::size_t) k]);
        return 0;
    }
    if (! o.evidenceDump.empty())
    {
        SoundEvidence ear;
        ear.prepare (in.sampleRate);
        std::vector<const float*> p ((std::size_t) nCh);
        for (int c = 0; c < nCh; ++c)
            p[(std::size_t) c] = in.channels[(std::size_t) c].data();
        ear.add (p.data(), nCh, nS);
        std::vector<float> rows;
        for (const auto& f : ear.frames())
        {
            rows.insert (rows.end(), f.envelope.begin(), f.envelope.end());
            rows.insert (rows.end(), f.excess.begin(), f.excess.end());
            rows.insert (rows.end(), f.weight.begin(), f.weight.end());
            rows.insert (rows.end(), { f.flatness, f.levelDb });
        }
        const auto r = ear.result();
        std::printf ("sounds voiced=%d noisy=%d seconds=%.2f\n", r.voicedSounds, r.noisySounds, r.seconds);
        const auto t = ear.tone();
        std::printf ("tone sibilants=%d sibilant=%.2f brightness=%.2f air=%.2f\n", t.sibilants, t.sibilantDb, t.brightnessDb, t.airOverPausesDb);
        for (const auto& f : r.findings)
            std::printf ("finding hz=%.1f height=%.2f doubt=%.2f probability=%.3f width=%.2f fewvoiced=%d fewnoisy=%d\n",
                         f.hz, f.heightDb, f.doubtDb, f.probability, f.widthOct, f.fewVoiced ? 1 : 0, f.fewNoisy ? 1 : 0);
        for (const auto* c : { &r.height, &r.doubt, &r.probability })
        {
            std::printf ("curve");
            for (const float v : *c) std::printf (" %.4g", (double) v);
            std::printf ("\n");
        }
        constexpr int cols = SoundEvidence::kPoints + 2 * SoundEvidence::kPlaces + 2;
        if (! tools::writeNpyFloat32 (o.evidenceDump, rows, (int) rows.size() / cols, cols, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
        return 0;
    }
    SpectrairEngine engine;
    engine.prepare (in.sampleRate, o.block, nCh, s.quality, s.limiter);
    engine.setSettings (s);
    // Song profile: learned from a file with the same settings, or loaded.
    auto learnSong = [&] (const tools::AudioData& learn, SongProfile& profile) {
        SpectrairEngine listener;
        const int channels = std::min (learn.numChannels(), SpectrairEngine::kMaxChannels);
        listener.prepare (learn.sampleRate, o.block, channels, s.quality);
        listener.setSettings (s);
        listener.startSong();
        std::vector<float*> p ((std::size_t) channels);
        std::vector<std::vector<float>> copy = learn.channels; // learning changes nothing, but process() works in place
        for (int start = 0; start < learn.numSamples(); start += o.block)
        {
            for (int c = 0; c < channels; ++c)
                p[(std::size_t) c] = copy[(std::size_t) c].data() + start;
            listener.process (p.data(), channels, std::min (o.block, learn.numSamples() - start));
        }
        listener.captureSong (profile);
    };
    SongProfile profile;
    bool haveProfile = false;
    if (! o.song.empty())
    {
        tools::AudioData learn;
        if (! tools::readWav (o.song, learn, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
        learnSong (learn, profile);
        haveProfile = true;
        std::printf ("song: %.1f s of programme, voice %.2f, HF %.1f dB, cutoff %.0f Hz\n", profile.seconds, profile.voice, profile.hfLevelDb, profile.cutoffHz);
        if (! o.songDump.empty())
        {
            std::vector<float> rows;
            overCurves (profile, [&rows] (const SongProfile::Curve& c) { rows.insert (rows.end(), c.begin(), c.end()); });
            SongProfile::Curve values {}, spectrum {};
            values[0] = (float) profile.seconds; values[1] = (float) profile.hfLevelDb; values[2] = (float) profile.voice;
            values[3] = (float) profile.cutoffHz; values[4] = (float) profile.stereoMode;
            std::copy (profile.spectrum.db.begin(), profile.spectrum.db.end(), spectrum.begin());
            spectrum[LongTermSpectrum::kBands] = (float) profile.spectrum.seconds;
            rows.insert (rows.end(), values.begin(), values.end());
            rows.insert (rows.end(), spectrum.begin(), spectrum.end());
            if (! tools::writeNpyFloat32 (o.songDump, rows, kSongRows, SongProfile::kPoints, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
        }
    }
    if (! o.songLoad.empty())
    {
        // Written by --song-dump: an .npy file (version 1) of float32 rows; files without the spectrum row still load.
        std::ifstream f (o.songLoad, std::ios::binary);
        std::vector<char> bytes ((std::istreambuf_iterator<char> (f)), {});
        const std::size_t start = bytes.size() > 10 ? 10 + (std::size_t) (unsigned char) bytes[8] + 256 * (std::size_t) (unsigned char) bytes[9] : bytes.size();
        const int rowsInFile = (int) ((bytes.size() - std::min (start, bytes.size())) / (SongProfile::kPoints * sizeof (float)));
        if (rowsInFile < kSongRows - 1) { std::fprintf (stderr, "not a song profile: %s\n", o.songLoad.c_str()); return 1; }
        std::vector<float> rows ((std::size_t) rowsInFile * SongProfile::kPoints);
        std::memcpy (rows.data(), bytes.data() + start, rows.size() * sizeof (float));
        std::size_t at = 0;
        overCurves (profile, [&] (SongProfile::Curve& c) { std::copy_n (rows.begin() + (std::ptrdiff_t) at, SongProfile::kPoints, c.begin()); at += SongProfile::kPoints; });
        profile.seconds = rows[at]; profile.hfLevelDb = rows[at + 1]; profile.voice = rows[at + 2]; profile.cutoffHz = rows[at + 3]; profile.stereoMode = (int) rows[at + 4];
        at += SongProfile::kPoints;
        if (rowsInFile >= kSongRows)
        {
            std::copy_n (rows.begin() + (std::ptrdiff_t) at, LongTermSpectrum::kBands, profile.spectrum.db.begin());
            profile.spectrum.seconds = rows[at + LongTermSpectrum::kBands];
        }
        haveProfile = true;
    }
    if (haveProfile)
    {
        engine.useSong (&profile);
        engine.reset(); // as if playback started now
    }
    if (! o.reference.empty())
    {
        tools::AudioData ref;
        if (! tools::readWav (o.reference, ref, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
        ReferenceAnalyzer analyzer;
        analyzer.prepare (ref.sampleRate, ref.numChannels());
        std::vector<const float*> p ((std::size_t) ref.numChannels());
        for (int c = 0; c < ref.numChannels(); ++c)
            p[(std::size_t) c] = ref.channels[(std::size_t) c].data();
        analyzer.add (p.data(), ref.numSamples());
        LongTermSpectrum reference;
        analyzer.result (reference);
        SongProfile measured; // without a profile: the input itself, for the match only
        if (! haveProfile || profile.spectrum.empty())
            learnSong (in, measured);
        const SongProfile& song = (haveProfile && ! profile.spectrum.empty()) ? profile : measured;
        const ToneMatchCurve curve = designToneMatch (song.spectrum, reference, { o.matchAmount, o.matchRange }, &song);
        engine.setToneMatch (curve);
        std::printf ("reference: %.1f s, song %.1f s, offset %.2f dB, %d bands left alone\n", reference.seconds, song.spectrum.seconds, curve.offsetDb, curve.unsuitable);
        if (! o.matchDump.empty())
        {
            std::vector<float> rows;
            for (int b = 0; b < LongTermSpectrum::kBands; ++b) rows.push_back (curve.wantedDb[(std::size_t) b]);
            for (int b = 0; b < LongTermSpectrum::kBands; ++b) rows.push_back (curve.differenceDb[(std::size_t) b]);
            for (int b = 0; b < LongTermSpectrum::kBands; ++b) rows.push_back (curve.compared[(std::size_t) b] ? 1.0f : 0.0f);
            for (int b = 0; b < LongTermSpectrum::kBands; ++b) rows.push_back ((float) curve.responseDb (LongTermSpectrum::hzOf (b), in.sampleRate));
            for (int b = 0; b < LongTermSpectrum::kBands; ++b) rows.push_back (song.spectrum.db[(std::size_t) b]);
            for (int b = 0; b < LongTermSpectrum::kBands; ++b) rows.push_back (reference.db[(std::size_t) b]);
            std::vector<float> values ((std::size_t) LongTermSpectrum::kBands, 0.0f);
            values[0] = (float) curve.unsuitable; values[1] = (float) curve.offsetDb; values[2] = (float) song.spectrum.seconds; values[3] = (float) reference.seconds;
            rows.insert (rows.end(), values.begin(), values.end());
            if (! tools::writeNpyFloat32 (o.matchDump, rows, 7, LongTermSpectrum::kBands, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
        }
    }
    out.sampleRate = in.sampleRate;
    out.channels.assign ((std::size_t) nCh, std::vector<float> ((std::size_t) nS, 0.0f));
    for (int c = 0; c < nCh; ++c)
        out.channels[(std::size_t) c] = in.channels[(std::size_t) c];

    std::vector<float> telRows, curveRows, probeRows;

    std::vector<float> restoreRows; // --restore-dump
    std::vector<float> featureRows; // --features: frames x (bands x features), see LearnedDetector
    const int nb = engine.numBins();
    long long lastFrame = 0;
    std::vector<float*> ptr ((std::size_t) nCh);
    std::vector<const float*> scPtr (2, nullptr);
    std::vector<float> scSilence ((std::size_t) o.block, 0.0f);
    for (int start = 0; start < nS; start += o.block)
    {
        const int len = std::min (o.block, nS - start);
        for (int c = 0; c < nCh; ++c)
            ptr[(std::size_t) c] = out.channels[(std::size_t) c].data() + start;
        int scCh = 0;
        if (haveSc)
        {
            scCh = std::min (sc.numChannels(), 2);
            for (int c = 0; c < scCh; ++c)
                scPtr[(std::size_t) c] = (start < sc.numSamples() && start + len <= sc.numSamples()) ? sc.channels[(std::size_t) c].data() + start : scSilence.data();
        }
        engine.process (ptr.data(), nCh, len, haveSc ? scPtr.data() : nullptr, scCh);
        if (engine.framesProcessed() != lastFrame)
        {
            lastFrame = engine.framesProcessed();
            const auto& t = engine.telemetry();
            for (float v : { (float) lastFrame, t.meanReductionDb, t.maxReductionDb, t.meanEnhanceDb, t.exciterLevelDb, t.transient,
                             t.sibilance, t.budgetCost, t.budgetLimit, t.lambdaReduction, t.lambdaEnhance, t.brightnessDb, (float) (start + len) })
                telRows.push_back (v);
            if (! o.curves.empty())
            {
                curveRows.insert (curveRows.end(), engine.displayReductionDb(), engine.displayReductionDb() + nb);
                curveRows.insert (curveRows.end(), engine.displayEnhanceDb(), engine.displayEnhanceDb() + nb);
            }
            if (! o.restoreDump.empty())
            {
                const auto& j = engine.bandRestorer().lostBand().judgement();
                restoreRows.insert (restoreRows.end(), { (float) j.sample, (float) j.sourceDb });
                for (const double v : j.feature) restoreRows.push_back ((float) v);
                for (const double v : j.slope) restoreRows.push_back ((float) v);
                for (const double v : j.level) restoreRows.push_back ((float) v);
                restoreRows.insert (restoreRows.end(), { (float) j.spread, (float) j.steady, (float) j.flatness, (float) engine.bandRestorer().cutoffHz() });
            }
            if (! o.features.empty())
                appendFeatures (engine, featureRows);
            if (! o.probe.empty())
            {
                // Analyser state at the probe frequency: the strongest value within +-2 bins.
                const auto& a = engine.linkedAnalysis();
                const int k0 = std::clamp ((int) std::lround (o.probeHz / a.binHz()), 2, a.numBins() - 3);
                auto peak = [&] (const float* v) { float m = v[k0]; for (int j = k0 - 2; j <= k0 + 2; ++j) m = std::max (m, v[j]); return m; };
                for (float v : { peak (a.instantExcessDb()), peak (a.persistentExcessDb()), peak (a.staticExcessDb()), peak (a.wideExcessDb()),
                                 peak (a.tonality()), peak (a.presence()), a.levelDb()[k0] - a.floorDb()[k0], (float) a.transient(),
                                 peak (engine.targetReductionDb()), peak (engine.displayReductionDb()) })
                    probeRows.push_back (v);
                const auto& b = engine.lowBandAnalysis();
                const int kl = std::clamp ((int) std::lround (o.probeHz / b.binHz()), 2, b.numBins() - 3);
                auto peakLow = [&] (const float* v) { float m = v[kl]; for (int j = kl - 2; j <= kl + 2; ++j) m = std::max (m, v[j]); return m; };
                for (float v : { peakLow (b.instantExcessDb()), peakLow (b.persistentExcessDb()), peakLow (b.staticExcessDb()), peakLow (b.wideExcessDb()),
                                 peakLow (b.presence()) })
                    probeRows.push_back (v);
            }
        }
    }
    if (! tools::writeWavFloat32 (o.out, out, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
    if (! o.restoreDump.empty())
    {
        const int cols = 2 + LostBand::kFeatures + 2 * LostBand::kMaxBands + 4;
        if (! tools::writeNpyFloat32 (o.restoreDump, restoreRows, (int) restoreRows.size() / cols, cols, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
    }
    if (! o.features.empty())
    {
        const int cols = (int) LearnedDetector::kBands * LearnedDetector::kFeatures;
        if (! tools::writeNpyFloat32 (o.features, featureRows, (int) featureRows.size() / cols, cols, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
    }

    if (! o.telemetry.empty())
    {
        const int cols = 13;
        if (! tools::writeNpyFloat32 (o.telemetry, telRows, (int) telRows.size() / cols, cols, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
        std::ofstream js (o.telemetry + ".json");
        js << "{\n  \"dsp_version\": \"" << DspInfo::versionString() << "\",\n  \"latency_samples\": " << engine.latencySamples()
           << ",\n  \"fft_size\": " << engine.fftSize() << ",\n  \"hop\": " << engine.hopSize() << ",\n  \"sample_rate\": " << in.sampleRate
           << ",\n  \"block\": " << o.block << ",\n  \"columns\": [\"frame\", \"mean_reduction_db\", \"max_reduction_db\", \"mean_enhance_db\", "
           << "\"exciter_level_db\", \"transient\", \"sibilance\", \"budget_cost\", \"budget_limit\", \"lambda_reduction\", \"lambda_enhance\", "
           << "\"brightness_db\", \"sample\"],\n  \"settings\": {";
        for (std::size_t i = 0; i < o.sets.size(); ++i)
            js << (i ? ", " : "") << "\"" << o.sets[i].first << "\": \"" << o.sets[i].second << "\"";
        js << "}\n}\n";
    }
    if (! o.curves.empty())
        if (! tools::writeNpyFloat32 (o.curves, curveRows, (int) curveRows.size() / (2 * nb), 2 * nb, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
    // --probe columns: instant, persistent, static, wide excess; tonality, presence, level - floor, transient,
    // target reduction, applied reduction; low-band analyser: instant, persistent, static, wide excess, presence.
    if (! o.probe.empty())
        if (! tools::writeNpyFloat32 (o.probe, probeRows, (int) probeRows.size() / 15, 15, error)) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
    std::printf ("latency %d\n", engine.latencySamples());
    return 0;
}

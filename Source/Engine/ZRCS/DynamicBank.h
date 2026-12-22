#pragma once

#include "Engine/Channels.h"

#include <algorithm>
#include <array>
#include <vector>

namespace spectrair
{
/** The audio path of the Zero Latency mode. The reduction curve that the analysis computes from past samples is
    followed by twelve bells in series, the spectral air by one bell and one high shelf. Nothing is buffered: every
    output sample contains the input sample of the same moment (minimum phase). What this costs is time: a change in
    the signal reaches the gains half an analysis window plus up to one hop later (about 20 to 30 ms; the engine bridges
    that time where it can, SpectrairEngine.h).

    Filters: state-variable, trapezoidal integration (Zavalishin 2012; Simper 2013), which stay stable while their
    coefficients move (Wishnick, DAFx-14). Bell of gain A^2 = 10^(G/20), g = tan(pi f / fs):
        k = 1 / (Q A),   a1 = 1 / (1 + g (g + k)),   a2 = g a1,   a3 = g a2
        v3 = x - s2,  v1 = a1 s1 + a2 v3,  v2 = s2 + a2 s1 + a3 v3,  s1 = 2 v1 - s1,  s2 = 2 v2 - s2
        y = x + (A - 1/A) / Q * v1
    A, g and 1/Q move linearly, sample by sample, over one hop: gain steps would be heard as sidebands.

    Fit, once per frame and channel: a bell already in use follows the highest point of the curve within a sixth of
    an octave; bells are placed one after the other, deepest first, each with the width of its peak at half depth,
    and subtracted from the curve (cascaded gains add in dB); free bells take the highest remaining peaks; two rounds
    correct the depths for the overlap of the skirts. Hysteresis: a peak gets a bell from 0.35 dB, keeps it down to
    0.1 dB, and a bell changes its frequency only while its gain is 0 dB or in small steps.
    Allocation-free after prepare(). */
class DynamicBank
{
public:
    static constexpr int kBells = 12;

    void prepare (int numBins, double sampleRate, double binHz, int hop);
    void reset() noexcept;

    /** New curves of one channel, dB >= 0 per bin. The gains arrive there after `hop` more samples (at once with
        jump, for a start: no signal has passed yet). realisedCut receives what the bells do at the bins. */
    void update (int channel, const float* cutDb, const float* liftDb, float* realisedCutDb, bool jump = false) noexcept;
    /** v0.5 air (SpectralAir): the bell around 7.5 kHz (for Mid Air Focus at 7 kHz, moving with it) and the shelf from
        9 kHz instead of 5 and 10.6 kHz. */
    void setAirV5 (bool on, double midAirHz) noexcept { airV5 = on; airFocus = std::clamp (midAirHz, 1000.0, 16000.0) / 7000.0; }
    /** Channel `to` gets what channel 0 has (linked channels). */
    void copyUpdate (int to = 1) noexcept;

    /** in -> out; cutOnly (may be nullptr) receives the signal after the bells and before the air. No aliasing
        between in and the outputs. */
    void process (const float* const* in, float* const* out, float* const* cutOnly, int numChannels, int n) noexcept;

    [[nodiscard]] int bellsInUse (int channel) const noexcept;

private:
    struct Slot { double hz = 1000.0, q = 1.0, depth = 0.0; bool used = false; }; // the fit
    using PerChannel = std::array<double, kMaxChannels>;
    static constexpr PerChannel ones() noexcept { PerChannel v {}; for (auto& x : v) x = 1.0; return v; }
    struct Section                                                              // one filter, every channel
    {
        PerChannel g {}, iq = ones(), a = ones();                               // now
        PerChannel gTo {}, iqTo = ones(), aTo = ones();                         // at the end of the ramp
        PerChannel dg {}, diq {}, da {};                                        // per sample
        PerChannel s1 {}, s2 {};
        [[nodiscard]] bool idle() const noexcept
        {
            for (int c = 0; c < kMaxChannels; ++c)
                if (a[(std::size_t) c] != 1.0 || aTo[(std::size_t) c] != 1.0)
                    return false;
            return true;
        }
    };
    template <typename Function> void overBell (double hz, double q, double depth, Function&& f) const noexcept;
    void aim (Section& s, int channel, double hz, double q, double gainDb) noexcept;
    /** Channels are filtered two at a time, side by side in SIMD lanes. */
    void runBell (Section& s, float* const* io, int numChannels, int n) noexcept;
    void runBellPair (Section& s, float* const* io, int numChannels, int n, int first) noexcept;
    void runShelf (float* const* io, int numChannels, int n) noexcept;
    void runShelfPair (float* const* io, int numChannels, int n, int first) noexcept;

    int bins = 0, hop = 512, left = 0; // left: samples until the ramps arrive
    double fs = 48000.0, df = 23.4375;
    std::vector<float> warp, residual; // tan(pi f / fs) per bin; what is left of the curve during the fit
    std::array<std::array<Slot, kBells>, kMaxChannels> slots {};
    std::array<Section, kBells> bells {};
    Section midAir {}, highAir {};
    bool airV5 = false;
    double airFocus = 1.0; // Mid Air Focus relative to 7 kHz
};
} // namespace spectrair

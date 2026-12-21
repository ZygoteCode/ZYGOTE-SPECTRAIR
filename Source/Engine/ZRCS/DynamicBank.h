#pragma once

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
    /** Channel 1 gets what channel 0 has (linked channels). */
    void copyUpdate() noexcept;

    /** in -> out; cutOnly (may be nullptr) receives the signal after the bells and before the air. No aliasing
        between in and the outputs. */
    void process (const float* const* in, float* const* out, float* const* cutOnly, int numChannels, int n) noexcept;

    [[nodiscard]] int bellsInUse (int channel) const noexcept;

private:
    struct Slot { double hz = 1000.0, q = 1.0, depth = 0.0; bool used = false; }; // the fit
    struct Section                                                              // one filter, both channels
    {
        double g[2] {}, iq[2] { 1.0, 1.0 }, a[2] { 1.0, 1.0 };                  // now
        double gTo[2] {}, iqTo[2] { 1.0, 1.0 }, aTo[2] { 1.0, 1.0 };            // at the end of the ramp
        double dg[2] {}, diq[2] {}, da[2] {};                                   // per sample
        double s1[2] {}, s2[2] {};
        [[nodiscard]] bool idle() const noexcept { return a[0] == 1.0 && a[1] == 1.0 && aTo[0] == 1.0 && aTo[1] == 1.0; }
    };
    template <typename Function> void overBell (double hz, double q, double depth, Function&& f) const noexcept;
    void aim (Section& s, int channel, double hz, double q, double gainDb) noexcept;
    void runBell (Section& s, float* const* io, int numChannels, int n) noexcept;
    void runShelf (float* const* io, int numChannels, int n) noexcept;

    int bins = 0, hop = 512, left = 0; // left: samples until the ramps arrive
    double fs = 48000.0, df = 23.4375;
    std::vector<float> warp, residual; // tan(pi f / fs) per bin; what is left of the curve during the fit
    std::array<std::array<Slot, kBells>, 2> slots {};
    std::array<Section, kBells> bells {};
    Section midAir {}, highAir {};
};
} // namespace spectrair

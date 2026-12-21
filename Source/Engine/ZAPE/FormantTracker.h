#pragma once

#include <array>
#include <vector>

namespace spectrair
{
/** Formant tracking for character preservation (docs/research/research_notes/Tecniche DSP per SPECTRAIR
    seconda versione/formant_tracking.md, docs/mathematics/dsp_formulation.md).

    Per main STFT frame, from the power spectrum already computed by the analysis:
      - autocorrelation of the band below the formant ceiling (5.5 kHz) as the inverse DFT of its
        pre-emphasised power (equivalent to decimating to twice the ceiling), with a Gaussian lag window
        (60 Hz bandwidth expansion: estimates lock less onto single harmonics of high voices);
      - LPC of order 12 (Levinson-Durbin), envelope 1/|A|^2 on the bins below the ceiling;
      - formant candidates: envelope peaks between 150 Hz and 3.2 kHz (F1-F3, the formants of vowel
        identity) with at least 2 dB of prominence and a -3 dB width below 600 Hz, the lowest three kept;
      - a protection mask per bin, 1 - S(|f - F|; hw, 2 hw) with hw = max(B/2, ERB(F)/2), scaled by a
        voice confidence (tonality and presence of 100 Hz-2 kHz, at least two candidates) and held with
        a 100 ms decay so that it does not flicker as formants move between frames.
    Deterministic, allocation-free after prepare(). */
class FormantTracker
{
public:
    static constexpr int kOrder = 12;
    static constexpr int kMaxFormants = 3;

    void prepare (double sampleRate, int fftSize, int hop);
    void reset() noexcept;

    /** power: the frame's power spectrum (fftSize / 2 + 1 bins); voicedness: 0..1 from the analysis. */
    void analyse (const float* power, double voicedness) noexcept;

    /** Per main bin (fftSize / 2 + 1 values): 0..1 protection, already scaled by the confidence. */
    [[nodiscard]] const float* mask() const noexcept { return maskHeld.data(); }
    /** Protection at an arbitrary frequency (linear interpolation of the mask). */
    [[nodiscard]] float protectionAt (double hz) const noexcept;
    [[nodiscard]] double confidence() const noexcept { return conf; }
    [[nodiscard]] int numFormants() const noexcept { return count; }
    [[nodiscard]] double formantHz (int i) const noexcept { return freq[(std::size_t) i]; }
    [[nodiscard]] double bandwidthHz (int i) const noexcept { return bw[(std::size_t) i]; }

private:
    double fs = 48000.0, df = 23.4375, conf = 0.0, aConf = 0.0, maskDecay = 0.0;
    int bins = 0, kc = 0, count = 0;
    std::vector<float> cosLag, sinLag; // (kOrder + 1) x (kc + 1): cos and sin of pi k m / kc
    std::vector<float> preEmphasis;   // kc + 1
    std::vector<float> envelopeDb;    // kc + 1
    std::vector<float> maskNow, maskHeld;
    std::array<double, kOrder + 1> lagWindow {};
    std::array<double, kMaxFormants> freq {}, bw {};
};
} // namespace spectrair

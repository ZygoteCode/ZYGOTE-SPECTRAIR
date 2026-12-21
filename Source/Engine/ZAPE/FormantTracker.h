#pragma once

#include <array>
#include <vector>

namespace spectrair
{
/** Formant tracking for character preservation (docs/research/research_notes/Tecniche DSP per SPECTRAIR
    seconda versione/formant_tracking.md, docs/mathematics/dsp_formulation.md).

    From its own frame of 2048 samples at 44.1/48 kHz (43 ms, Hann), about every 512 samples, whatever the quality
    mode: the main frame is too short in Low Latency (5 ms, less than a pitch period) and too long in Ultra
    (85 ms, a transition between two vowels):
      - autocorrelation of the band below the formant ceiling (5.5 kHz) as the inverse DFT of its
        pre-emphasised power (equivalent to decimating to twice the ceiling), with a Gaussian lag window
        (60 Hz bandwidth expansion: estimates lock less onto single harmonics of high voices);
      - LPC of order 12 (Levinson-Durbin), envelope 1/|A|^2 on the bins below the ceiling;
      - formant candidates: envelope peaks between 150 Hz and 3.2 kHz (F1-F3, the formants of vowel
        identity) with at least 2 dB of prominence and a -3 dB width below 600 Hz, the lowest three kept;
      - a protection mask per bin, 1 - S(|f - F|; hw, 2 hw) with hw = max(B/2, ERB(F)/2), scaled by a
        voice confidence (tonality of 100 Hz-2 kHz, at least two candidates) and held with
        a 100 ms decay so that it does not flicker as formants move between frames.
    Deterministic, allocation-free after prepare(). */
class FormantTracker
{
public:
    static constexpr int kOrder = 12;
    static constexpr int kMaxFormants = 3;

    /** hop: samples between two calls of analyse(). */
    void prepare (double sampleRate, int fftSize, int hop);
    void reset() noexcept;

    /** power: the power spectrum of a Hann-windowed frame (fftSize / 2 + 1 bins). */
    void analyse (const float* power) noexcept;

    /** 0..1 protection at any frequency (linear interpolation of the mask), already scaled by the confidence. */
    [[nodiscard]] float protectionAt (double hz) const noexcept;
    [[nodiscard]] double confidence() const noexcept { return conf; }
    [[nodiscard]] int numFormants() const noexcept { return count; }
    [[nodiscard]] double formantHz (int i) const noexcept { return freq[(std::size_t) i]; }
    [[nodiscard]] double bandwidthHz (int i) const noexcept { return bw[(std::size_t) i]; }

private:
    [[nodiscard]] double voicedness (const float* power) noexcept;
    double fs = 48000.0, df = 23.4375, conf = 0.0, aConf = 0.0, maskDecay = 0.0;
    int bins = 0, kc = 0, count = 0;
    std::vector<float> cosLag, sinLag; // (kOrder + 1) x (kc + 1): cos and sin of pi k m / kc
    std::vector<float> preEmphasis;   // kc + 1
    std::vector<float> envelopeDb;    // kc + 1
    std::vector<float> maskNow, maskHeld;
    int voiceLo = 1, voiceHi = 1, voiceHalf = 4; // bins of 100 Hz-2 kHz, half width of the flatness window
    double aLevel = 0.0, gateLo = 0.0;           // 40 ms smoothing; -110 dBFS in FFT power
    std::vector<double> smoothed, prefixLog, prefixLin;
    std::array<double, kOrder + 1> lagWindow {};
    std::array<double, kMaxFormants> freq {}, bw {};
};
} // namespace spectrair

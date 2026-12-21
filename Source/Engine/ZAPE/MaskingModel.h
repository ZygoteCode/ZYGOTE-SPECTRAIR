#pragma once

#include "Engine/ZAPE/SpectralAnalyzer.h"

#include <vector>

namespace spectrair
{
/** Audibility of the detected resonances (simultaneous masking), docs/research/research_notes/Tecniche DSP
    per SPECTRAIR seconda versione/masking_models.md.

    The resonant excess is treated like the noise of a perceptual coder and the signal WITHOUT it as the
    reference that masks it. Per frame, on a 0.5 Bark grid (z = 7 asinh(f / 650)):
      R(b)  = sum over the band of I(k) (1 - 10^(-s(k)/10))      resonant excess, s(k) the evidence in dB
      B(b)  = sum of I(k) 10^(-s(k)/10)                          the signal with the resonances removed
      M     = B spread with the PEAQ slopes: 27 dB/Bark towards low frequencies,
              24 + 230/f - 0.2 L dB/Bark towards high ones (L in dB SPL, at least 4 dB/Bark)
      O(b)  = t max(15.5 + z, 24.5) + (1 - t) 5.5 dB             tone- or noise-masker offset (model 2)
      T(b)  = max(threshold in quiet (Terhardt), M(b) 10^(-O(b)/10))
      w(b)  = S(10 log10 R/T; -3, 3)                             0: masked, 1: clearly audible
    A full-scale sine is taken as 96 dB SPL (ISO 11172 convention): a loud assumption, so quiet resonances
    are not judged inaudible by mistake. Deterministic, allocation-free after prepare(). */
class MaskingModel
{
public:
    void prepare (const SpectralAnalyzer& analyzer);

    /** evidence: per bin of the analyser, dB of resonant excess. Fills weight(): 0..1 per bin. */
    void analyse (const SpectralAnalyzer& analyzer, const float* evidence) noexcept;

    [[nodiscard]] const float* weight() const noexcept { return binWeight.data(); }

private:
    static constexpr double kStepBark = 0.5;
    int bins = 0, bands = 0;
    std::vector<int> bandOf;                 // band of each bin
    std::vector<float> bandPos;              // fractional band position of each bin (for interpolation)
    std::vector<double> hz, bark, quiet, norm, excess, base, tonal, spread, weightBand;
    std::vector<float> binWeight;
};
} // namespace spectrair

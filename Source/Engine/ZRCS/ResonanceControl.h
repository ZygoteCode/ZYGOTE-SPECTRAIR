#pragma once

#include "DSP/Core/MathUtils.h"
#include "Engine/EngineSettings.h"
#include "Engine/ZAPE/SpectralAnalyzer.h"
#include "Engine/ZRCS/BandCurves.h"

#include <algorithm>
#include <cmath>

namespace spectrair
{
/** ZRCS - ZYGOTE Resonance Control System: target reduction per bin (dB, >= 0) from the analysis.

      s(k)   = max((1 - sel) Xi + sel Xp, sel Xs, w(detail) Xw)  resonance evidence (dB of excess); Xs and Xw are
               bumps of the long-term peak envelope at the 1-3 and 2-6 ERB scales, w = 1 - S(detail; 0, 0.5)
               (Detail below 50 %: wide resonances count too)
      th(k)  = th0(sensitivity) - tilt * log2(f / 1 kHz)         threshold (soft mode: relative only)
      r(k)   = 1.5 depth * knee(s - th)                          knee: quadratic, 3 dB (soft) / 0.5 dB (hard)
      r(k)  *= range(f) * presence(k) * (1 - tp * transient) * (1 - cp * moving(k)) * (1 - cp F(k) - cp/2 identity(f) (1 - c))
               moving(k) = 1 - Xp/Xi (a peak that does not persist at its frequency: formant, transient)
               F(k): mask around tracked formants F1-F3 x voice confidence c (Vocal Integrity, Hybrid)
               identity(f): 150 Hz - 3 kHz (vowel formant region), weighted by half when no voice is tracked
      De-Ess (v0.4) is not part of these targets: the engine adds deEssDb() x deEssBand(f) after the smoothing, with its
      own 25 ms release, so that the reduction of a sibilant does not spill onto the vowel after it.

    Hard mode additionally requires the bin level to exceed a fixed absolute threshold, so it reacts to
    level like a classic dynamic EQ; soft mode is level-independent (the evidence is a level difference). */
/** Formant protection for character preservation: per-bin mask of the analyser's bins (already scaled by
    the voice confidence), and the confidence itself. Empty: the fixed vowel-formant region applies.
    voice: 0..1, how far the source counts as a voice (1 in Vocal Integrity); it decides what the confirmation of a
    fixed resonance does. */
struct FormantProtection
{
    const float* mask = nullptr;
    double confidence = 0.0, voice = 0.0;
};

/** What concerns the whole frame rather than one bin: onset strength, sibilance, HF level above its average (dB). */
struct FrameState
{
    double transient = 0.0, sibilance = 0.0, hfExcess = 0.0;
    double sibShare = 0.0, sibFlat = 0.0; // the two halves of sibilance (SpectralAnalyzer::sibilantShare, ...Flatness)
    static FrameState of (const SpectralAnalyzer& a) noexcept
    {
        return { a.transient(), a.sibilance(), std::clamp (a.hfLevelDb() - a.hfReferenceDb() - 2.0, 0.0, 12.0),
                 a.sibilantShare(), a.sibilantFlatness() };
    }
    /** The same frame for the resonance targets, which leave the sibilants to De-Ess. */
    [[nodiscard]] FrameState withoutSibilance() const noexcept { return { transient, 0.0, hfExcess, 0.0, 0.0 }; }
};

class ResonanceControl
{
public:
    /** The cut that the evidence of the past alone justifies, as if programme were playing: what the next note will
        meet here. audible: the usual audibility of each bin (0..1), as the current one says nothing in a pause. */
    struct Known { float* reductionDb = nullptr; const float* audible = nullptr; };

    static double threshold0 (double sensitivity) noexcept { return 9.0 - 7.5 * clamp01 (sensitivity); }
    /** Deep Range: how far Depth is into its deep half (0 up to 50 %, 1 at 100 %). */
    static double deepShare (const EngineSettings& s) noexcept { return s.deepRange ? smoothstep (clamp01 (s.depth), 0.5, 1.0) : 0.0; }

    /** De-Ess: broadband depth of this frame (dB) on its band. Only frames that are clearly sibilant count (the gate
        keeps vowels with some noise out of it), as much as the 4-11 kHz band stands above its own average. */
    static double deEssDb (const EngineSettings& s, const FrameState& frame) noexcept
    {
        if (s.algorithm >= 5)
        {
            // v0.5: the share of 4-11 kHz in the frame decides how sibilant it is (flatness only tells noise from tones):
            // a vowel with some breath in it no longer gets part of the cut. Above 50 % the control goes on 1.5 times as
            // fast. Ten held-out voices, frames told apart by laryngograph or periodicity (a rule based on the same share
            // would flatter this gate): for -2.46 dB on the sibilants the 5-11 kHz energy of voiced frames, /z/ included,
            // drops by 1.21 dB (v0.4: 1.47) and the worst band below 4 kHz by 0.01 dB (0.08); at 100 % -3.96 dB on the
            // sibilants (-3.30). A De-Ess in the time domain, with a fast detector and the latency as lookahead, was
            // tried: it touched vowels far from any sibilant and the band below 4 kHz.
            const double d = clamp01 (s.deEss);
            const double amount = d <= 0.5 ? d : 0.5 + (d - 0.5) * 1.5;
            const double gate = smoothstep (frame.sibShare, 0.55, 0.80) * smoothstep (frame.sibFlat, 0.15, 0.4);
            return 1.35 * amount * gate * frame.hfExcess * clamp01 (s.amount);
        }
        return 0.9 * clamp01 (s.deEss) * smoothstep (frame.sibilance, 0.35, 0.75) * frame.hfExcess * clamp01 (s.amount);
    }

    static double deEssBand (double f) noexcept
    {
        return smoothstep (f, 3200.0, 4500.0) * (1.0 - smoothstep (f, 11000.0, 14000.0));
    }

    /** Resonance evidence of one bin, dB: narrow (instantaneous / persistent by Selectivity) and long-term. */
    struct Evidence { double narrow, longTerm; };
    struct EvidenceWeights
    {
        explicit EvidenceWeights (const EngineSettings& s) noexcept
            : sel (clamp01 (s.selectivity)), fixedBump (s.wideDetection ? sel : 0.0),
              // Wide evidence is opt-in: Detail below 50 % (full at 0). Broad bumps of the long-term spectrum
              // cannot be told from natural spectral humps without a model of the source, so the default
              // keeps the narrow, level-relative detection only.
              wideBump (s.wideDetection ? 1.0 - smoothstep (clamp01 (s.detail), 0.0, 0.5) : 0.0) {}
        double sel, fixedBump, wideBump;
    };
    static Evidence evidenceAt (const SpectralAnalyzer& a, const EvidenceWeights& w, int k) noexcept
    {
        // Long-term evidence: fixed bumps of the averaged envelope count as much as Selectivity asks for
        // persistent resonances; wide ones only when Detail asks for them.
        return { (1.0 - w.sel) * a.instantExcessDb()[k] + w.sel * a.persistentExcessDb()[k],
                 std::max (w.fixedBump * a.staticExcessDb()[k], w.wideBump * a.wideExcessDb()[k]) };
    }
    /** max(narrow, long-term) per bin: the input of the masking model. */
    static void computeEvidence (const SpectralAnalyzer& a, const EngineSettings& s, float* evidenceDb) noexcept
    {
        const EvidenceWeights w (s);
        for (int k = 0; k < a.numBins(); ++k)
        {
            const Evidence e = evidenceAt (a, w, k);
            evidenceDb[k] = (float) std::max (e.narrow, e.longTerm);
        }
    }

    /** audible: 0..1 weight per bin from the masking model (nullptr: everything counts as audible).
        frame: onset, sibilance and HF level of the whole signal (the long low-band analyser sees only the low band).
        confirmed (may be nullptr) receives 0..1 per bin: a resonance that has stayed in place for seconds. */
    static void computeTargets (const SpectralAnalyzer& a, const EngineSettings& s, const BandCurves& curves, float* reductionDb,
                                const FrameState& frame, FormantProtection formants = {},
                                const float* audible = nullptr, float* confirmed = nullptr, Known known = {}) noexcept
    {
        const int n = a.numBins();
        const double df = a.binHz();
        const double th0 = threshold0 (s.sensitivity);
        const double knee = (s.detection == DetectionMode::Soft) ? 3.0 : 0.5;
        // Depth 0..1 removes 0..1.5 times the excess above threshold (capped by Max Cut): the measured
        // excess of a resonance underestimates its true lift because its skirt also lifts the neighbours.
        // Deep Range (v0.5, opt-in): above 50 % Depth keeps going. The threshold still decides WHETHER a peak is cut
        // (lowering it let the natural peaks of voices through: dev voices at 100 %, twice the change of the clean voice);
        // what passes it loses, towards 100 %, the part below the threshold as well - its whole excess. Letting the
        // protections of voices give way too was tried: hardly more catch, much more change. Up to 50 %, and with Deep
        // Range off, nothing changes.
        const bool v5 = s.algorithm >= 5;
        const double depth = 1.5 * clamp01 (s.depth) * clamp01 (s.amount);
        const double wholeExcess = deepShare (s);
        const double tp = clamp01 (s.transientProtection) * frame.transient;
        const double cp = clamp01 (s.characterPreservation);
        const double sp = clamp01 (s.deEss) * frame.sibilance;
        const EvidenceWeights weights (s);
        const double masked = audible != nullptr ? clamp01 (s.audibleOnly) : 0.0;
        const double voice = clamp01 (formants.voice);
        const float* songVoice = a.songVoiceDb();
        // v0.5: the noise-like frames tell a resonance of the chain (which filters them too) from a formant of the voice.
        const float* noiseBump = v5 ? a.noiseBumpDb() : nullptr;
        const float* noiseTrust = v5 ? a.noiseTrust() : nullptr;
        const double unproven = 0.6 * (1.0 - clamp01 (s.selectivity));
        const float* xi = a.instantExcessDb();
        const float* xp = a.persistentExcessDb();
        const float* xs = a.staticExcessDb();
        const float* xw = a.wideExcessDb();
        const float* L = a.levelDb();
        const float* pres = a.presence();
        const float* lf = a.log2Frequency();
        const double fsDb = a.fullScaleDb();
        const float* bandOffset = curves.thresholdOffsetDb();
        const float* bandDepth = curves.depthScale();
        const float* maxCut = curves.maxCutDb();
        for (int k = 0; k < n; ++k)
        {
            const double f = std::max (k * df, 1.0);
            const double range = smoothstep (f, s.lowHz / 1.41, s.lowHz) * (1.0 - smoothstep (f, s.highHz, s.highHz * 1.41));
            if (range <= 0.0 || depth <= 0.0)
            {
                reductionDb[k] = 0.0f;
                if (confirmed != nullptr)
                    confirmed[k] = 0.0f;
                if (known.reductionDb != nullptr)
                    known.reductionDb[k] = 0.0f;
                continue;
            }
            const Evidence e = evidenceAt (a, weights, k);
            const double narrow = e.narrow, wide = e.longTerm;
            const double evidence = std::max (narrow, wide);
            // A bump of several dB in the long-term envelope confirms a FIXED resonance: the character protections
            // withdraw (a peak that has stayed in place for seconds is not a moving formant), and the threshold
            // drops by up to a half. Not on voices: the formants of a held note and the upper formants of a singer
            // stay in place too. There the protections stay, the threshold is 1.1 dB higher, and the cut of what
            // passes it doubles instead: natural formants are smaller than resonances, so a higher threshold with a
            // steeper cut costs them less for the same effect (measured on 24 sung and 10 spoken recordings).
            // Either scale may confirm; the narrow evidence still has to pass the threshold.
            const double fixedPeak = s.fixedConfirmation ? smoothstep (std::max (xs[k], xw[k]), 3.0, 7.0) : 0.0;
            // On voices the confirmation doubles the cut. A song that is known judges better than the last seconds: its
            // average over many vowels and notes tells what stays (cut three times as deep) from what was only the
            // formant of a held note (from full strength down to nothing as Selectivity rises, a third at 50 %).
            // Six singers never used for tuning, profile from their other songs: 40 % more cut at an added resonance on
            // sung notes for about the same change of the clean voice.
            // v0.5, without a song: on a voice the confirmation counts as far as the noise-like frames show the bump too
            // (where little noise reached this frequency, as before). The singer's formant and the formants of held
            // vowels stay in place but do not shape breaths and fricatives; a resonance of microphone, room or EQ does.
            double heardInNoise = 1.0, notInNoise = 0.0;
            if (noiseBump != nullptr)
            {
                // (noiseTrust is 0 below about a kilohertz: breaths carry formants of their own there, see SpectralAnalyzer.)
                const double t = noiseTrust[k], seen = smoothstep (noiseBump[k], 2.0, 5.0);
                heardInNoise = 1.0 - t + t * seen;
                notInNoise = t * (1.0 - seen);
            }
            const double stays = songVoice != nullptr ? smoothstep (songVoice[k], 4.0, 8.0) : fixedPeak * heardInNoise;
            const double strength = songVoice != nullptr ? unproven + (3.0 - unproven) * stays : 1.0 + fixedPeak * heardInNoise;
            if (confirmed != nullptr)
                confirmed[k] = (float) (fixedPeak + voice * (stays - fixedPeak));
            const double th = std::max (0.5, (th0 + 1.1 * voice - s.tiltDbPerOct * lf[k]) * (1.0 - 0.5 * (1.0 - voice) * fixedPeak) - bandOffset[k]);
            auto above = [knee, th] (double e) {
                const double over = e - th;
                if (over <= -0.5 * knee) return 0.0;
                if (over >= 0.5 * knee) return over;
                return (over + 0.5 * knee) * (over + 0.5 * knee) / (2.0 * knee);
            };
            // ...and the cut itself withdraws where the noise is known and shows nothing there (dev voices, Depth 50 %:
            // clean sung straight -2.17 -> -1.63 dB, vibrato -1.39 -> -1.20, spoken -1.24 -> -1.03, read equal; the
            // catch at added resonances equal or larger in every group).
            const double scale = depth * bandDepth[k] * (1.0 + voice * (strength - 1.0)) * (1.0 - voice * notInNoise);
            const double over = above (evidence);
            double r = scale * (over + (wholeExcess > 0.0 ? wholeExcess * th * smoothstep (over, 0.0, knee) : 0.0));
            if (s.detection == DetectionMode::Hard)
                r *= smoothstep (L[k] - fsDb, -48.0, -36.0); // fixed absolute threshold, like a dynamic EQ
            // Never process background: presence combines an absolute gate and, for noise-like bins,
            // the distance from their own slow minimum (SpectralAnalyzer::analyse).
            r *= range * pres[k];
            // Transient protection and character preservation: moving peaks (a moving peak is character -
            // formant, transient; the long-term evidence is persistent by construction), and the formants
            // of vowel identity - tracked ones with full strength when the source is a voice (mask already
            // scaled by the confidence), the fixed 150 Hz - 3.5 kHz region at half strength otherwise.
            const double identity = smoothstep (f, 120.0, 220.0) * (1.0 - smoothstep (f, 2200.0, 3500.0));
            const double moving = (narrow >= wide) ? clamp01 (1.0 - xp[k] / std::max (0.5f, xi[k])) : 0.0;
            const double formant = formants.mask != nullptr ? formants.mask[k] : 0.0;
            const double fixedShare = formants.mask != nullptr ? 1.0 - clamp01 (formants.confidence) : 1.0;
            const double vowel = 1.0 - cp * formant - 0.5 * cp * identity * fixedShare;
            const double protect = 1.0 - (1.0 - cp * moving) * vowel;
            r *= (1.0 - tp) * (1.0 - protect * (1.0 - (1.0 - voice) * fixedPeak));
            if (masked > 0.0)
                r *= 1.0 - masked * (1.0 - audible[k]); // leave resonances that the rest of the signal masks
            if (known.reductionDb != nullptr)
            {
                // The next note is expected to exceed its neighbours here by what the last ones did on average.
                double before = scale * above (std::max ((double) xp[k], wide)) * range * (1.0 - (1.0 - vowel) * (1.0 - (1.0 - voice) * fixedPeak));
                if (known.audible != nullptr)
                    before *= 1.0 - masked * (1.0 - known.audible[k]);
                known.reductionDb[k] = (float) std::min (before, (double) maxCut[k]);
            }
            // Sibilance-sensitive attenuation: broadband 4-11 kHz reduction on loud sibilant frames.
            const double sibBand = smoothstep (f, 3200.0, 4500.0) * (1.0 - smoothstep (f, 11000.0, 14000.0));
            r += 0.75 * sp * frame.hfExcess * sibBand * range * clamp01 (s.amount);
            reductionDb[k] = (float) std::min (r, (double) maxCut[k]);
        }
    }
};
} // namespace spectrair

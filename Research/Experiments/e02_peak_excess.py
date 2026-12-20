"""E02 - Leave-one-out peak excess and persistence.

Hypothesis (from E01): with sparse harmonics a narrow resonance is only visible through the one or
two harmonics it lifts, so the right question is "is this spectral peak louder than its neighbouring
peaks predict?". Per frame: find peaks of the time-smoothed spectrum, fit a line (level vs ERB
number) through the neighbouring peaks within +-W ERB *excluding* the peak itself, and call the
residual the peak excess D_p. A stationary resonance keeps D_p at the same frequency over time; a
formant moves with the vowel. Persistence = time average (tau 0.6 s) of the excess per bin.

Scores as in E01, for the instantaneous excess and for the persistent excess.
"""
import sys
from pathlib import Path

import numpy as np
from scipy.signal import find_peaks

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Python"))
from zsp import signals as S  # noqa: E402
from e01_prominence import FS, N, HOP, DF, F, ERB, smoothed_db  # noqa: E402

E = 21.4 * np.log10(4.37 * F / 1000 + 1)   # ERB number of each bin


def frame_excess(L, w_erb=1.5, min_neighbours=2, kernel_erb=0.25):
    pk, _ = find_peaks(L, prominence=2.0)
    pk = pk[(F[pk] > 80) & (F[pk] < 0.45 * FS)]
    X = np.zeros_like(L)
    if len(pk) < min_neighbours + 1:
        return X
    for i, p in enumerate(pk):
        d = np.abs(E[pk] - E[p])
        nb = pk[(d <= w_erb) & (pk != p)]
        if len(nb) < min_neighbours:
            nb = pk[np.argsort(d)[1:min_neighbours + 1]]
        A = np.vstack([np.ones(len(nb)), E[nb] - E[p]]).T
        coef, *_ = np.linalg.lstsq(A, L[nb], rcond=None)
        excess = L[p] - coef[0]
        if excess <= 0:
            continue
        sig = kernel_erb
        X = np.maximum(X, excess * np.exp(-0.5 * ((E - E[p]) / sig) ** 2))
    return X


def analyse(x, tau_pers=0.6):
    L = smoothed_db(x, 0.05)
    inst = np.array([frame_excess(l) for l in L])
    a = np.exp(-HOP / (tau_pers * FS))
    pers = np.empty_like(inst)
    acc = inst[0].copy()
    for m in range(len(inst)):
        acc = inst[m] + a * (acc - inst[m])
        pers[m] = acc
    return inst, pers


def score(name, x_res, x_clean, f_res):
    sel = (F > 150) & (F < 16000)
    kres = int(round(f_res / DF))
    away = sel & (np.abs(F - f_res) > 1.5 * ERB[kres])
    ir, pr = analyse(x_res)
    ic, pc = analyse(x_clean)
    skip = int(1.0 * FS / HOP)  # let persistence settle
    print(f"\n{name}")
    print(f"{'measure':22s} {'at resonance':>13s} {'p99 elsewhere':>14s} {'p99 clean':>10s}")
    for label, R, C in (("instantaneous excess", ir, ic), ("persistent excess", pr, pc)):
        at = float(np.mean(R[skip:, kres - 2:kres + 3].max(axis=1)))
        print(f"{label:22s} {at:13.1f} {np.percentile(R[skip:, away], 99):14.1f} {np.percentile(C[skip:, sel], 99):10.1f}")


if __name__ == "__main__":
    res = (3000.0, 12.0, 15.0)
    for f0 in (200, 440):
        tone = S.harmonic_tone(f0, 3.0, FS, slope_db_oct=-6, amp=0.3)
        score(f"harmonic tone {f0} Hz, resonance 3 kHz +12 dB Q15", S.add_resonance(tone, FS, *res), tone, res[0])
    vib = S.harmonic_tone(300, 3.0, FS, slope_db_oct=-8, amp=0.3, vibrato_hz=5.5, vibrato_cents=60)
    score("tone 300 Hz with vibrato, resonance 3 kHz +12 dB Q15", S.add_resonance(vib, FS, *res), vib, res[0])
    pn = S.pink_noise(3.0, FS, seed=3)
    score("pink noise, resonance 3 kHz +12 dB Q15", S.add_resonance(pn, FS, *res), pn, res[0])
    v = S.voice_like(8.0, FS, seed=5).audio
    score("synthetic voice, resonance 3.5 kHz +10 dB Q12", S.add_resonance(v, FS, 3500, 10, 12), v, 3500)

"""E01 - How to measure the prominence of a resonance without flagging harmonics and formants.

Hypothesis: a prominence measured against the local mean of the log spectrum (spec 4.4, kernel that
includes valleys) flags every harmonic; a prominence measured on an envelope through the spectral
peaks (running maximum over about half an ERB, or over 0.6 f0 when the source is harmonic) flags
only bumps of the envelope, i.e. resonances and formants. Persistence (a fixed frequency over time)
is then needed to separate a stationary resonance from moving formants.

Score per method and signal: mean prominence at the true resonance frequency (should be high) and
the 99th percentile of prominence away from it and in the same signal without the resonance
(false positives). Run: .venv/Scripts/python.exe Research/Experiments/e01_prominence.py
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Python"))
from zsp import signals as S  # noqa: E402
from zsp import metrics as M  # noqa: E402

FS = 48000.0
N, HOP = 2048, 512
DF = FS / N
F = np.fft.rfftfreq(N, 1 / FS)
ERB = 24.7 * (4.37 * F / 1000 + 1)


def smoothed_db(x, tau=0.05):
    f, P = M.stft_power(x, FS, N, HOP)
    a = np.exp(-HOP / (tau * FS))
    out = np.empty_like(P)
    acc = P[0].copy()
    for m in range(P.shape[0]):
        acc = P[m] + a * (acc - P[m])
        out[m] = acc
    return 10 * np.log10(np.maximum(out, 1e-20))


def gauss_smooth(L, width_erb):
    # per-bin Gaussian with sigma = width_erb * ERB / 2 (in bins), vectorised via a dense kernel matrix
    sig = np.maximum(width_erb * ERB / 2 / DF, 0.5)
    k = np.arange(len(F))
    W = np.exp(-0.5 * ((k[None, :] - k[:, None]) / sig[:, None]) ** 2)
    W /= W.sum(axis=1, keepdims=True)
    return L @ W.T


def running_max(L, half_bins):
    out = np.empty_like(L)
    nb = L.shape[1]
    for k in range(nb):
        h = int(half_bins[k])
        out[:, k] = L[:, max(0, k - h): min(nb, k + h + 1)].max(axis=1)
    return out


def prominence_mean(L):
    return L - gauss_smooth(L, 2.0)


def prominence_peak_env(L, f0=None):
    half = np.maximum(1, np.round(0.5 * ERB / DF))
    if f0:
        half = np.maximum(half, np.round(0.6 * f0 / DF))
    fine = gauss_smooth(running_max(L, half), 0.25)
    return fine - gauss_smooth(fine, 3.0)


def score(name, x_res, x_clean, f_res, f0=None):
    sel = (F > 150) & (F < 16000)
    kres = int(round(f_res / DF))
    away = sel & (np.abs(F - f_res) > 1.5 * ERB[kres])
    rows = []
    for mname, fn in (("local mean (2 ERB)", lambda L: prominence_mean(L)),
                      ("peak envelope", lambda L: prominence_peak_env(L)),
                      ("peak envelope + f0", lambda L: prominence_peak_env(L, f0))):
        Rr = fn(smoothed_db(x_res))
        Rc = fn(smoothed_db(x_clean))
        at = float(np.mean(Rr[:, kres - 1:kres + 2]))
        fp_away = float(np.percentile(Rr[:, away], 99))
        fp_clean = float(np.percentile(Rc[:, sel], 99))
        rows.append((mname, at, fp_away, fp_clean))
    print(f"\n{name}")
    print(f"{'method':22s} {'at resonance':>13s} {'p99 elsewhere':>14s} {'p99 clean':>10s}")
    for r in rows:
        print(f"{r[0]:22s} {r[1]:13.1f} {r[2]:14.1f} {r[3]:10.1f}")
    return rows


if __name__ == "__main__":
    res = (3000.0, 12.0, 15.0)
    tone = S.harmonic_tone(200, 3.0, FS, slope_db_oct=-6, amp=0.3)
    score("harmonic tone 200 Hz, resonance 3 kHz +12 dB Q15", S.add_resonance(tone, FS, *res), tone, res[0], f0=200)
    hi = S.harmonic_tone(440, 3.0, FS, slope_db_oct=-6, amp=0.3)
    score("harmonic tone 440 Hz, resonance 3 kHz +12 dB Q15", S.add_resonance(hi, FS, *res), hi, res[0], f0=440)
    pn = S.pink_noise(3.0, FS, seed=3)
    score("pink noise, resonance 3 kHz +12 dB Q15", S.add_resonance(pn, FS, *res), pn, res[0])
    v = S.voice_like(6.0, FS, seed=5).audio
    score("synthetic voice, resonance 3.5 kHz +10 dB Q12", S.add_resonance(v, FS, 3500, 10, 12), v, 3500, f0=140)

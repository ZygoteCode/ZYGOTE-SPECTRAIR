"""Perceptual metrics for the harmonic generator (docs/research/.../perceptual_distortion_metrics.md).

anmr_db     A-weighted noise-to-mask ratio of the aliasing of a sine through a nonlinearity (Kahles, Esqueda,
            Valimaki, JAES 2019; masking model of Valimaki, Pekonen, Nam, JASA 2012). Below -10 dB: inaudible.
rnonlin     Weighted auditory cross-correlation between reference and output (Tan, Moore, Zacharov, Mattila,
            JAES 2004, constants from the re-implementation of de Santis and Henin 2007): 1 = undistorted.
two_tone_imd  Difference and third-order products of two equal tones, relative to the sum of the tones.

Not verified against the authors' code: the placement of the A-weighting and the outer/middle-ear curve are
approximations. Against the published hard-clipping curve (calibration()) the ANMR crosses -10 dB at the same
place (0.8-1 kHz) and has the right shape, 10-13 dB steeper at the two ends: a screening value, not a certificate.
"""
from __future__ import annotations

import numpy as np
from scipy import signal as sps

_BARK_EDGES = np.array([0, 100, 200, 300, 400, 510, 630, 770, 920, 1080, 1270, 1480, 1720, 2000, 2320, 2700, 3150, 3700,
                        4400, 5300, 6400, 7700, 9500, 12000, 15500, 20500], float)


def a_weight_db(f: np.ndarray) -> np.ndarray:
    f2 = np.maximum(np.asarray(f, float), 1.0) ** 2
    r = (12194.0 ** 2 * f2 ** 2) / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194.0 ** 2))
    return 20 * np.log10(r) + 2.0


def threshold_in_quiet_db(f: np.ndarray) -> np.ndarray:
    k = np.maximum(np.asarray(f, float), 20.0) / 1000.0
    return 3.64 * k ** -0.8 - 6.5 * np.exp(-0.6 * (k - 3.3) ** 2) + 1e-3 * k ** 4


def split_harmonic(y: np.ndarray, fs: float, f0: float) -> tuple[np.ndarray, np.ndarray]:
    """Least-squares harmonic series at k f0 below Nyquist, and what is left (aliasing, noise)."""
    t = np.arange(len(y)) / fs
    k = np.arange(1, int(np.ceil(fs / 2 / f0)))
    basis = np.concatenate([np.cos(2 * np.pi * np.outer(k * f0, t)), np.sin(2 * np.pi * np.outer(k * f0, t))])
    coef = np.linalg.solve(basis @ basis.T + 1e-9 * np.eye(len(basis)), basis @ y)
    ideal = coef @ basis
    return ideal, y - ideal


def _band_spl(x: np.ndarray, fs: float) -> np.ndarray:
    n = 1024
    w = np.hanning(n)
    starts = np.arange(0, len(x) - n + 1, n // 2)
    p = np.mean([np.abs(np.fft.rfft(x[s:s + n] * w)) ** 2 for s in starts], axis=0)
    p *= 2.0 / (n * np.sum(w ** 2)) * 2.0            # a full-scale sine sums to 1 over its main lobe
    f = np.fft.rfftfreq(n, 1 / fs)
    p *= 10 ** (a_weight_db(f) / 10)
    return np.array([p[(f >= a) & (f < b)].sum() for a, b in zip(_BARK_EDGES[:-1], _BARK_EDGES[1:])]) * 10 ** 9.6


def nmr_db(reference: np.ndarray, error: np.ndarray, fs: float) -> float:
    ref, err = _band_spl(reference, fs), _band_spl(error, fs)
    centres = 0.5 * (_BARK_EDGES[:-1] + _BARK_EDGES[1:])
    use = centres < fs / 2
    level = 10 * np.log10(np.maximum(ref, 1e-12))
    mask = np.zeros(len(ref))
    for j in range(len(ref)):
        dz = np.arange(len(ref)) - j
        slope = -27.0 + np.where(dz >= 0, 0.37 * max(level[j] - 40.0, 0.0), 0.0)
        mask += 10 ** ((level[j] + slope * np.abs(dz) - 10.0) / 10)
    mask += 10 ** (threshold_in_quiet_db(centres) / 10)
    # Mean over the bands of error / mask (as the total NMR of PEAQ). Dividing the two sums instead lets the
    # threshold in quiet at 18 kHz (105 dB SPL) hide everything: 70 dB off the published curve.
    return float(10 * np.log10(np.mean(np.maximum(err[use], 1e-12) / mask[use])))


def anmr_db(y: np.ndarray, fs: float, f0: float) -> float:
    seg = y[-int(fs):] if len(y) > fs else y
    ideal, alias = split_harmonic(seg, fs, f0)
    return nmr_db(ideal, alias, fs)


def calibration(fs: float = 44100.0, notes=(27.5, 110.0, 440.0, 880.0, 1760.0, 4186.0)) -> dict[float, float]:
    """Hard clipping at 0.1 without oversampling: published curve about -40 dB at 27.5 Hz, crossing -10 dB near
    0.8-1 kHz, about +25 to +30 dB near 4 kHz (Kahles et al. 2019, Fig. 11, read off the figure)."""
    t = np.arange(int(fs)) / fs
    return {f: anmr_db(np.clip(np.sin(2 * np.pi * f * t), -0.1, 0.1), fs, f) for f in notes}


def _gammatone(x: np.ndarray, fc: float, fs: float) -> np.ndarray:
    """4th-order gammatone, 1 ERB wide: four complex one-pole low-passes around the shifted band (stable at
    50 Hz, where the direct-form IIR of scipy overflows)."""
    pole = np.exp(-2 * np.pi * 1.019 * (0.108 * fc + 24.7) / fs)
    osc = np.exp(-2j * np.pi * fc * np.arange(len(x)) / fs)
    z = x * osc
    for _ in range(4):
        z = sps.lfilter([1 - pole], [1, -pole], z)
    return 2.0 * np.real(z * np.conj(osc))


def rnonlin(x: np.ndarray, y: np.ndarray, fs: float) -> float:
    n, lag = int(round(0.030 * fs)), int(round(0.010 * fs))
    e = np.linspace(21.4 * np.log10(4.37 * 0.05 + 1), 21.4 * np.log10(4.37 * 19.739 + 1), 40)
    fc = (10 ** (e / 21.4) - 1) * 1000 / 4.37
    fc = fc[fc < 0.45 * fs]
    # Outer/middle ear, coarse approximation of Glasberg and Moore 2002: loss below 500 Hz and above 5 kHz.
    curve_f = [0, 50, 100, 200, 500, 1000, 3000, 5000, 8000, 12000, 16000, fs / 2]
    curve_db = [-60, -22, -14, -7, -1.5, 0, 6, 2, -5, -9, -15, -30]
    ome = sps.firwin2(1025, curve_f, 10 ** (np.array(curve_db) / 20), fs=fs)
    X, Y = sps.fftconvolve(x, ome, "same"), sps.fftconvolve(y, ome, "same")
    best, level = [], []
    frames = range(1, len(x) // n - 1)
    for f in fc:
        gx, gy = _gammatone(X, f, fs), _gammatone(Y, f, fs)
        cx = np.concatenate([[0.0], np.cumsum(gx ** 2)])
        rb, rl = [], []
        for i in frames:
            s = i * n
            seg = gy[s:s + n]
            ref = gx[s - lag:s + n + lag]
            num = sps.fftconvolve(ref, seg[::-1], "valid")
            ex = cx[s - lag + n: s + lag + n + 1] - cx[s - lag: s + lag + 1]
            rb.append(np.max(num / np.sqrt(np.maximum(ex * np.sum(seg ** 2), 1e-24))))
            rl.append(10 * np.log10(np.mean(seg ** 2) + 1e-20))
        best.append(rb); level.append(rl)
    best, level = np.clip(np.array(best), 0, 1), np.array(level)
    w = np.clip((level - level.max(axis=0) + 80.0) / 40.0, 0.0, 1.0)
    audible = level.max(axis=0) > level.max() - 60.0        # pauses have nothing to correlate
    return float(np.mean(((w * best).sum(axis=0) / np.maximum(w.sum(axis=0), 1e-9))[audible]))


def predicted_rating(r: float) -> float:
    """10 = undistorted, 1 = very distorted (fit of de Santis and Henin 2007 on one guitar excerpt)."""
    a, b, c = 0.1674, 9.063, 10.1
    return (a + b * r ** c) / (a + r ** c)


def two_tone_imd(y: np.ndarray, fs: float, f1: float, f2: float) -> dict[str, float]:
    seg = y[-int(fs):]
    sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg))))
    amp = lambda f: np.sqrt(np.sum(sp[max(0, int(round(f)) - 3):int(round(f)) + 4] ** 2))
    ref = amp(f1) + amp(f2)
    return {name: float(20 * np.log10(amp(f) / ref + 1e-15)) for name, f in (("f2-f1", f2 - f1), ("2f1-f2", 2 * f1 - f2), ("2f2-f1", 2 * f2 - f1))}

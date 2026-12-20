"""Objective measures used by the ZYGOTE SPECTRAIR validation protocol (docs/validation/).

None of these is a measure of "naturalness": each one isolates one property (energy distribution,
harmonic structure, transients, distortion) so that a change can be attributed and bounded.
"""
from __future__ import annotations

import numpy as np
from scipy import signal as sps


def stft_power(x: np.ndarray, fs: float, n: int = 2048, hop: int = 512):
    """Power spectrogram with a periodic Hann window: (freqs, P[frames, bins])."""
    w = sps.get_window("hann", n, fftbins=True)
    frames = 1 + max(0, (len(x) - n) // hop)
    idx = np.arange(n)[None, :] + hop * np.arange(frames)[:, None]
    X = np.fft.rfft(x[idx] * w, axis=1)
    return np.fft.rfftfreq(n, 1 / fs), np.abs(X) ** 2


def ltas_db(x: np.ndarray, fs: float, n: int = 8192):
    """Long-term average spectrum (Welch, Hann, 50 % overlap): (freqs, dB)."""
    f, p = sps.welch(x, fs, window="hann", nperseg=n, noverlap=n // 2, scaling="spectrum")
    return f, 10 * np.log10(np.maximum(p, 1e-20))


def band_energy_db(x: np.ndarray, fs: float, f_lo: float, f_hi: float) -> float:
    f, p = sps.welch(x, fs, nperseg=4096, scaling="spectrum")
    sel = (f >= f_lo) & (f < f_hi)
    return float(10 * np.log10(max(np.sum(p[sel]), 1e-20)))


def spectral_centroid_hz(x: np.ndarray, fs: float, n: int = 2048) -> float:
    f, P = stft_power(x, fs, n, n // 4)
    e = P.sum(axis=1)
    c = (P * f[None, :]).sum(axis=1) / np.maximum(e, 1e-20)
    return float(np.sum(c * e) / max(np.sum(e), 1e-20))


def spectral_flatness(P: np.ndarray) -> np.ndarray:
    """Wiener entropy per frame: geometric / arithmetic mean of the power spectrum (0..1)."""
    g = np.exp(np.mean(np.log(np.maximum(P, 1e-20)), axis=-1))
    return g / np.maximum(np.mean(P, axis=-1), 1e-20)


def crest_factor_db(x: np.ndarray) -> float:
    return float(20 * np.log10(np.max(np.abs(x)) / max(np.sqrt(np.mean(x ** 2)), 1e-20)))


def erb_smooth_db(f: np.ndarray, level_db: np.ndarray, width_erb: float = 1.0) -> np.ndarray:
    """Smooths a dB spectrum with a Gaussian kernel whose width is width_erb ERBs at every frequency."""
    erb = 24.7 * (4.37 * f / 1000 + 1)
    out = np.empty_like(level_db)
    for i, fc in enumerate(f):
        sigma = width_erb * erb[i] / 2.0
        wgt = np.exp(-0.5 * ((f - fc) / sigma) ** 2)
        out[i] = np.sum(wgt * level_db) / np.sum(wgt)
    return out


def _peak_power(spec: np.ndarray, k: int, half: int = 3) -> float:
    lo, hi = max(0, k - half), min(len(spec), k + half + 1)
    return float(np.sum(spec[lo:hi]))


def thd_percent(y: np.ndarray, fs: float, f0: float, n_harm: int = 10) -> float:
    """THD (power ratio of harmonics 2..n to the fundamental), Blackman-Harris window."""
    y = y[len(y) // 4:]
    w = sps.get_window("blackmanharris", len(y))
    spec = np.abs(np.fft.rfft(y * w)) ** 2
    df = fs / len(y)
    fund = _peak_power(spec, int(round(f0 / df)))
    harm = sum(_peak_power(spec, int(round(h * f0 / df))) for h in range(2, n_harm + 1) if h * f0 < fs / 2)
    return float(100 * np.sqrt(harm / max(fund, 1e-30)))


def nonharmonic_ratio_db(y: np.ndarray, fs: float, f0: float, guard_bins: int = 6,
                         f_lo: float = 0.0, f_hi: float | None = None) -> float:
    """Energy outside the harmonics of f0 (aliasing, noise, IMD) between f_lo and f_hi (default: up to
    Nyquist) relative to the harmonic energy, dB. A harmonic that falls exactly on Nyquist is a harmonic."""
    y = y[len(y) // 4:]
    w = sps.get_window("blackmanharris", len(y))
    spec = np.abs(np.fft.rfft(y * w)) ** 2
    df = fs / len(y)
    f = np.arange(len(spec)) * df
    mask = np.zeros(len(spec), bool)
    h = 1
    while h * f0 <= fs / 2 + 0.5 * df:
        k = int(round(h * f0 / df))
        mask[max(0, k - guard_bins): k + guard_bins + 1] = True
        h += 1
    mask[:guard_bins] = True
    band = (f >= f_lo) & (f <= (fs / 2 if f_hi is None else f_hi))
    return float(10 * np.log10(max(np.sum(spec[~mask & band]), 1e-30) / max(np.sum(spec[mask]), 1e-30)))


def smpte_imd_percent(y: np.ndarray, fs: float, f1: float = 60.0, f2: float = 7000.0, orders: int = 3) -> float:
    """SMPTE-style IMD: sidebands f2 +- k f1 relative to f2."""
    y = y[len(y) // 4:]
    w = sps.get_window("blackmanharris", len(y))
    spec = np.abs(np.fft.rfft(y * w)) ** 2
    df = fs / len(y)
    carrier = _peak_power(spec, int(round(f2 / df)))
    side = sum(_peak_power(spec, int(round((f2 + s * k * f1) / df))) for k in range(1, orders + 1) for s in (-1, 1))
    return float(100 * np.sqrt(side / max(carrier, 1e-30)))


def level_matched_gain_db(x: np.ndarray, y: np.ndarray) -> float:
    """Gain (dB) that brings y to the RMS of x: comparisons are made at equal level."""
    return float(10 * np.log10(np.mean(x ** 2) / max(np.mean(y ** 2), 1e-30)))

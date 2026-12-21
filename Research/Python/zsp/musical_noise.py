"""Objective indicators of musical noise (isolated, short-lived spectral peaks left or made by a time-varying gain).

  log_kurtosis_ratio()  Uemura et al., IWAENC 2008: ln(kurt_out / kurt_in) of noise that went through the gains;
                        every bin divided by its long-term mean, raw moments (Gaussian noise: 6). Positive:
                        peakier, i.e. more musical noise; listeners' scale of that paper: 2.235 per unit.
                        For a processor that reacts to the programme, the noise goes through the main input and the
                        programme drives the gains from the sidechain.
  delta_kurt_pi()       Torcoli, WASPAA 2019 (arXiv 2105.13079): change of the spectral shape per frame, on the
                        programme itself: A-weighted dB spectrogram floored 20 dB below the overall level, kurtosis
                        along frequency in three bands, |log ratio| capped at 0.5, worst band, energy-weighted mean.
                        It reacts to any change of shape, so it is read against a control: the same signal through
                        a static EQ with the time-averaged gain curve (static_control()).

Neither has been validated on resonance suppressors; they rank settings at equal average cut. Notes:
docs/research/research_notes/Tecniche DSP per SPECTRAIR seconda versione/musical_noise_measures.md.
"""
from __future__ import annotations

import numpy as np
from scipy import signal as sps

from .perceptual import a_weight_db


def _stft(x: np.ndarray, n: int, hop: int, window: np.ndarray, nfft: int | None = None) -> np.ndarray:
    frames = 1 + max(0, (len(x) - n) // hop)
    idx = np.arange(n)[None, :] + hop * np.arange(frames)[:, None]
    return np.fft.rfft(x[idx] * window, nfft or n, axis=1)


def raw_kurtosis(x: np.ndarray, fs: float, f_lo: float = 100.0, f_hi: float = 16000.0, n: int = 1024) -> float:
    """E[x^4] / E[x^2]^2 of the power values, each bin normalised by its own mean. White Gaussian noise: 6."""
    P = np.abs(_stft(x, n, n // 2, sps.get_window("hann", n))) ** 2
    f = np.fft.rfftfreq(n, 1 / fs)
    P = P[:, (f >= f_lo) & (f <= f_hi)]
    P = P / np.maximum(P.mean(axis=0, keepdims=True), 1e-30)
    return float(np.mean(P ** 4) / np.mean(P ** 2) ** 2)


def log_kurtosis_ratio(noise_in: np.ndarray, noise_out: np.ndarray, fs: float, **kw) -> float:
    return float(np.log(raw_kurtosis(noise_out, fs, **kw) / raw_kurtosis(noise_in, fs, **kw)))


def delta_kurt_pi(x: np.ndarray, y: np.ndarray, fs: float) -> float:
    if fs != 48000.0:
        x, y = (sps.resample_poly(v, 48000, int(fs)) for v in (x, y))
    n, nfft = 1024, 2048
    w = np.sin(np.pi * (np.arange(n) + 0.5) / n)
    f = np.fft.rfftfreq(nfft, 1 / 48000.0)
    aw = a_weight_db(np.maximum(f, 1.0))

    def spectrogram(v):
        dba = 10 * np.log10(np.maximum(np.abs(_stft(v, n, n // 2, w, nfft)) ** 2, 1e-20)) + aw
        overall = 10 * np.log10(np.mean(10 ** (dba[:, (f >= 50) & (f <= 16000)] / 10)))
        return np.maximum(dba, overall - 20.0) - (overall - 20.0)

    X, Y = spectrogram(x), spectrogram(y)
    frames = min(len(X), len(Y))
    X, Y = X[:frames], Y[:frames]
    keep = (Y[:, (f >= 50) & (f <= 16000)] > 0).any(axis=1)
    X, Y = X[keep], Y[keep]

    def kurt(Z):
        d = Z - Z.mean(axis=1, keepdims=True)
        m2 = np.mean(d ** 2, axis=1)
        return np.where(m2 > 1e-9, np.mean(d ** 4, axis=1) / np.maximum(m2, 1e-9) ** 2, np.nan)

    best = (-1.0, 0.0)
    for lo, hi in ((50, 750), (750, 6000), (6000, 16000)):
        b = (f >= lo) & (f < hi)
        kx, ky = kurt(X[:, b]), kurt(Y[:, b])
        ok = np.isfinite(kx) & np.isfinite(ky)
        weight = 10 * np.log10(np.mean(10 ** (Y[ok][:, b] / 10), axis=1))
        ratio = np.minimum(np.abs(np.log(ky[ok] / kx[ok])), 0.5)
        total = float(np.sum(weight * ratio))
        if total > best[0]:
            best = (total, total / max(float(np.sum(weight)), 1e-9))
    return best[1]


def static_control(x: np.ndarray, curves: np.ndarray, fs: float, fft_size: int) -> np.ndarray:
    """x through one fixed EQ: the time average (dB) of the applied reduction and lift. Linear phase, latency
    removed. curves: (frames, 2 * bins) from spectrair_render --curves."""
    bins = curves.shape[1] // 2
    gain_db = (curves[:, bins:] - curves[:, :bins]).mean(axis=0)
    h = np.fft.irfft(10 ** (gain_db / 20), fft_size)
    h = np.roll(h, fft_size // 2) * sps.get_window("hann", fft_size)
    return sps.fftconvolve(x, h)[fft_size // 2: fft_size // 2 + len(x)]


def self_test() -> dict[str, float]:
    """White noise must give 6; power spectral subtraction of b times the mean must give a ratio of e^b."""
    rng = np.random.default_rng(1)
    x = rng.standard_normal(60 * 48000)
    n = 1024
    P = np.abs(_stft(x, n, n, np.ones(n))) ** 2      # independent frames, exponential power values
    P = P[:, 1:-1] / P[:, 1:-1].mean()
    kurt = lambda p: float(np.mean(p ** 4) / np.mean(p ** 2) ** 2)  # noqa: E731
    return {"white noise (6)": raw_kurtosis(x, 48000.0), "subtraction b = 1 (2.718)": kurt(np.maximum(P - 1.0, 0.0)) / kurt(P)}

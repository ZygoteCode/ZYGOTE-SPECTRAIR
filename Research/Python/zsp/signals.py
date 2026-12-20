"""Synthetic, labelled test material for ZYGOTE SPECTRAIR.

Every generator is deterministic (seeded) and returns float64 arrays at the requested sample rate.
Ground truth (resonance frequency/gain/Q, segment labels) is returned where it exists, so that
metrics can tell a resonance apart from the source's own harmonics, formants and consonants.
These are engineering signals, not substitutes for real recordings (see docs/validation/).
"""
from __future__ import annotations

from dataclasses import dataclass, field

import numpy as np
from scipy import signal as sps

FS = 48000.0


def rbj_peak(f: float, q: float, gain_db: float, fs: float):
    """RBJ cookbook peaking EQ (b, a)."""
    A = 10.0 ** (gain_db / 40.0)
    w0 = 2 * np.pi * f / fs
    alpha = np.sin(w0) / (2 * q)
    b = np.array([1 + alpha * A, -2 * np.cos(w0), 1 - alpha * A])
    a = np.array([1 + alpha / A, -2 * np.cos(w0), 1 - alpha / A])
    return b / a[0], a / a[0]


def add_resonance(x: np.ndarray, fs: float, f: float, gain_db: float, q: float) -> np.ndarray:
    """Applies a peaking resonance (the "problem" a processor should find) to x."""
    b, a = rbj_peak(f, q, gain_db, fs)
    return sps.lfilter(b, a, x, axis=-1)


def sine(f: float, seconds: float, fs: float = FS, amp: float = 0.5, phase: float = 0.0) -> np.ndarray:
    t = np.arange(int(round(seconds * fs))) / fs
    return amp * np.sin(2 * np.pi * f * t + phase)


def twin_tone(f1: float, f2: float, seconds: float, fs: float = FS, amp1: float = 0.4, amp2: float = 0.1) -> np.ndarray:
    return sine(f1, seconds, fs, amp1) + sine(f2, seconds, fs, amp2)


def log_sweep(f0: float, f1: float, seconds: float, fs: float = FS, amp: float = 0.5) -> np.ndarray:
    t = np.arange(int(round(seconds * fs))) / fs
    k = np.log(f1 / f0) / seconds
    return amp * np.sin(2 * np.pi * f0 * (np.exp(k * t) - 1) / k)


def white_noise(seconds: float, fs: float = FS, seed: int = 0, rms_db: float = -20.0) -> np.ndarray:
    rng = np.random.default_rng(seed)
    x = rng.standard_normal(int(round(seconds * fs)))
    return x / np.sqrt(np.mean(x ** 2)) * 10 ** (rms_db / 20)


def pink_noise(seconds: float, fs: float = FS, seed: int = 0, rms_db: float = -20.0) -> np.ndarray:
    n = int(round(seconds * fs))
    rng = np.random.default_rng(seed)
    spec = rng.standard_normal(n // 2 + 1) + 1j * rng.standard_normal(n // 2 + 1)
    f = np.fft.rfftfreq(n, 1 / fs)
    f[0] = f[1]
    spec /= np.sqrt(f)
    x = np.fft.irfft(spec, n)
    return x / np.sqrt(np.mean(x ** 2)) * 10 ** (rms_db / 20)


def harmonic_tone(f0: float, seconds: float, fs: float = FS, slope_db_oct: float = -6.0, amp: float = 0.3,
                  vibrato_hz: float = 0.0, vibrato_cents: float = 0.0, max_harmonic_hz: float | None = None,
                  seed: int = 0) -> np.ndarray:
    """Additive harmonic tone with a spectral slope (dB/octave) and optional vibrato. Harmonics stay
    below max_harmonic_hz (default 0.45 fs) at all times, so the tone itself never aliases."""
    n = int(round(seconds * fs))
    t = np.arange(n) / fs
    rng = np.random.default_rng(seed)
    ratio = 2 ** (vibrato_cents / 1200 * np.sin(2 * np.pi * vibrato_hz * t)) if vibrato_hz > 0 else np.ones(n)
    inst_f0 = f0 * ratio
    phase0 = np.cumsum(2 * np.pi * inst_f0 / fs)
    top = max_harmonic_hz or 0.45 * fs
    x = np.zeros(n)
    k = 1
    while k * f0 * (2 ** (abs(vibrato_cents) / 1200)) < top:
        a = 10 ** (slope_db_oct * np.log2(k) / 20)
        x += a * np.sin(k * phase0 + rng.uniform(0, 2 * np.pi))
        k += 1
    return amp * x / np.max(np.abs(x))


@dataclass
class Segment:
    kind: str          # "vowel", "fricative", "plosive", "silence"
    start: int
    end: int
    info: dict = field(default_factory=dict)


@dataclass
class Corpus:
    fs: float
    audio: np.ndarray
    segments: list[Segment]
    resonances: list[tuple[float, float, float]] = field(default_factory=list)  # (f, gain_db, q)
    f0: np.ndarray | None = None      # per-sample f0 (Hz) for voiced material, 0 elsewhere


# Formant frequencies / bandwidths (Hz) of some vowels, adult male-like values (order of magnitude
# of Peterson & Barney 1952); used only to make a plausible synthetic voice.
VOWELS = {
    "a": ((730, 90), (1090, 110), (2440, 170), (3400, 250)),
    "i": ((270, 60), (2290, 100), (3010, 200), (3700, 250)),
    "u": ((300, 60), (870, 90), (2240, 170), (3300, 250)),
    "e": ((530, 70), (1840, 110), (2480, 170), (3500, 250)),
    "o": ((570, 80), (840, 90), (2410, 170), (3300, 250)),
}


def _formant_filter(x: np.ndarray, fs: float, formants) -> np.ndarray:
    y = np.zeros_like(x)
    for f, bw in formants:
        q = f / bw
        b, a = sps.iirpeak(f, q, fs)
        y += sps.lfilter(b, a, x)
    return y


def voice_like(seconds: float, fs: float = FS, seed: int = 0, f0: float = 140.0, slope_db_oct: float = -12.0,
               sibilance_db: float = -6.0, plosives: bool = True, level_db: float = -18.0) -> Corpus:
    """Syllables of a synthetic voice: harmonic source (jitter, intonation, slight vibrato) through
    vowel formant resonators, fricative noise bursts (/s/-like, 4-10 kHz) and plosive clicks."""
    rng = np.random.default_rng(seed)
    n = int(round(seconds * fs))
    out = np.zeros(n)
    f0_track = np.zeros(n)
    segments: list[Segment] = []
    pos = int(0.05 * fs)
    names = list(VOWELS)
    while pos < n - int(0.3 * fs):
        if rng.random() < 0.45:   # fricative onset
            L = int(rng.uniform(0.06, 0.13) * fs)
            noise = rng.standard_normal(L)
            sos = sps.butter(4, [4000, min(10000, 0.45 * fs)], btype="band", fs=fs, output="sos")
            burst = sps.sosfilt(sos, noise) * np.hanning(L) * 10 ** (sibilance_db / 20)
            out[pos:pos + L] += burst * 0.25
            segments.append(Segment("fricative", pos, pos + L))
            pos += L
        elif plosives and rng.random() < 0.3:
            L = int(0.008 * fs)
            click = rng.standard_normal(L) * np.exp(-np.arange(L) / (0.002 * fs))
            out[pos:pos + L] += click * 0.3
            segments.append(Segment("plosive", pos, pos + L))
            pos += L + int(0.01 * fs)
        L = int(rng.uniform(0.15, 0.35) * fs)
        if pos + L >= n:
            break
        v = names[rng.integers(len(names))]
        base = f0 * 2 ** (rng.uniform(-3, 4) / 12)
        t = np.arange(L) / fs
        contour = base * (1 + 0.01 * np.sin(2 * np.pi * 5.5 * t)) * (1 - 0.04 * t / max(t[-1], 1e-9))
        contour *= 1 + 0.002 * rng.standard_normal(L).cumsum() / np.sqrt(np.arange(1, L + 1))
        phase = np.cumsum(2 * np.pi * contour / fs)
        src = np.zeros(L)
        k = 1
        while k * base * 1.1 < 0.45 * fs:
            src += 10 ** (slope_db_oct * np.log2(k) / 20) * np.sin(k * phase)
            k += 1
        syl = _formant_filter(src, fs, VOWELS[v])
        env = np.minimum(1.0, np.minimum(t / 0.02, (t[-1] - t) / 0.04 + 0.05))
        env = np.clip(env, 0, 1) * (0.6 + 0.4 * rng.random())
        out[pos:pos + L] += syl * env
        f0_track[pos:pos + L] = contour
        segments.append(Segment("vowel", pos, pos + L, {"vowel": v, "f0": float(base)}))
        pos += L + int(rng.uniform(0.02, 0.12) * fs)
    out *= 10 ** (level_db / 20) / max(np.sqrt(np.mean(out ** 2)), 1e-12)
    return Corpus(fs, out, segments, [], f0_track)


def drum_loop(seconds: float, fs: float = FS, seed: int = 0, bpm: float = 100.0) -> Corpus:
    """Kick (pitch-swept sine), snare (tone + noise) and closed hats (high-passed noise) on a grid."""
    rng = np.random.default_rng(seed)
    n = int(round(seconds * fs))
    out = np.zeros(n)
    segments: list[Segment] = []
    step = int(60 / bpm / 4 * fs)
    hp = sps.butter(4, 7000, btype="high", fs=fs, output="sos")
    for i, pos in enumerate(range(0, n - step, step)):
        if i % 8 == 0:
            L = int(0.35 * fs); t = np.arange(L) / fs
            f = 50 + 120 * np.exp(-t / 0.03)
            k = np.sin(2 * np.pi * np.cumsum(f) / fs) * np.exp(-t / 0.12)
            out[pos:pos + L] += 0.8 * k[: max(0, min(L, n - pos))]
            segments.append(Segment("kick", pos, pos + L))
        if i % 8 == 4:
            L = int(0.25 * fs); t = np.arange(L) / fs
            s = 0.4 * np.sin(2 * np.pi * 190 * t) * np.exp(-t / 0.05) + 0.5 * rng.standard_normal(L) * np.exp(-t / 0.07)
            out[pos:pos + L] += s[: max(0, min(L, n - pos))]
            segments.append(Segment("snare", pos, pos + L))
        L = int(0.05 * fs)
        h = sps.sosfilt(hp, rng.standard_normal(L)) * np.exp(-np.arange(L) / (0.012 * fs))
        out[pos:pos + L] += 0.25 * h[: max(0, min(L, n - pos))]
    return Corpus(fs, 0.5 * out / np.max(np.abs(out)), segments)

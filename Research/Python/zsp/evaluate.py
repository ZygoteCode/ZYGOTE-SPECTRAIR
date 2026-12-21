"""Segment-aware, perceptually binned comparison of input and output (used by experiments and reports)."""
from __future__ import annotations

import numpy as np

from .signals import Corpus


def erb_band_edges(f_lo: float = 100.0, f_hi: float = 16000.0, step: float = 1.0) -> np.ndarray:
    e_lo = 21.4 * np.log10(4.37 * f_lo / 1000 + 1)
    e_hi = 21.4 * np.log10(4.37 * f_hi / 1000 + 1)
    e = np.arange(e_lo, e_hi + 1e-9, step)
    return (10 ** (e / 21.4) - 1) * 1000 / 4.37


def band_levels_db(x: np.ndarray, fs: float, edges: np.ndarray, mask: np.ndarray | None = None, n: int = 4096) -> np.ndarray:
    """Mean power per ERB band over the frames whose centre lies in mask (Hann, 75 % overlap)."""
    hop = n // 4
    w = np.hanning(n)
    starts = np.arange(1 + (len(x) - n) // hop) * hop
    if mask is not None:
        starts = starts[np.asarray(mask)[starts + n // 2]]
    f = np.fft.rfftfreq(n, 1 / fs)
    # Bins of band b: edges[b] <= f < edges[b + 1], summed through a cumulative sum.
    first = np.searchsorted(f, edges[:-1], side="left")
    last = np.searchsorted(f, edges[1:], side="left")
    acc = np.zeros(len(edges) - 1)
    for i in range(0, len(starts), 256):
        block = np.stack([x[s:s + n] for s in starts[i:i + 256]]) * w
        total = (np.abs(np.fft.rfft(block, axis=1)) ** 2).sum(axis=0)
        cs = np.concatenate([[0.0], np.cumsum(total)])
        acc += cs[last] - cs[first]
    return 10 * np.log10(acc / max(len(starts), 1) + 1e-30)


def segment_mask(c: Corpus, kinds: tuple[str, ...], n: int) -> np.ndarray:
    m = np.zeros(n, bool)
    for s in c.segments:
        if s.kind in kinds:
            m[s.start:s.end] = True
    return m


def compare(c: Corpus, y: np.ndarray, x: np.ndarray | None = None, resonance_hz: float | None = None) -> dict:
    """Per-ERB-band level change (dB) on vowels and on fricatives, and the change at a resonance."""
    x = c.audio if x is None else x
    edges = erb_band_edges()
    centres = np.sqrt(edges[:-1] * edges[1:])
    out = {}
    for name, kinds in (("vowel", ("vowel",)), ("fricative", ("fricative",))):
        m = segment_mask(c, kinds, len(x))
        if m.sum() < 4096:
            continue
        d = band_levels_db(y, c.fs, edges, m) - band_levels_db(x, c.fs, edges, m)
        out[name] = d
    out["centres"] = centres
    if resonance_hz and "vowel" in out:
        b = int(np.argmin(np.abs(centres - resonance_hz)))
        away = np.abs(np.arange(len(centres)) - b) > 1
        out["at_resonance"] = float(out["vowel"][b])
        out["vowel_median_elsewhere"] = float(np.median(out["vowel"][away]))
    return out

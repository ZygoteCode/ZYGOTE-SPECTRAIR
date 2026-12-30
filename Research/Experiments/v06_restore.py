"""How close Restore comes to the highs a recording has lost, separately for voiced sounds and for consonants and breaths.

Every clip of v06_material.py is cut at 4, 8, 12 or 16 kHz (linear phase, brick wall) and restored by the engine; the level
of each 1-ERB band above the cut is compared, 10 ms by 10 ms, with that of the untouched recording.

Kinds of frame come from the ORIGINAL and from nothing the plug-in looks at: voiced = periodic below 1.2 kHz (normalised
autocorrelation above 0.55), unvoiced = not periodic (below 0.35) and at most 45 dB below the loud passages.
What nobody hears does not count: levels are held at the threshold in quiet (Terhardt), loud passages taken as 78 dB SPL.

  bias     mean error, dB (positive: too much)
  error    root mean square error, dB
  over     share of band-frames with more than 6 dB too much, %
  missing  the same error for the cut recording, not restored

usage: v06_restore.py [--set dev|held] [--cuts 4,8,12,16] [--group read|sung|guitar] name[:key=value,...] ...
"""
from __future__ import annotations

import os
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal as sps

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp.render import render  # noqa: E402
import v06_material as M  # noqa: E402

FS = 48000
HOP, N = 480, 1024
START = 4.0                      # seconds: the plug-in's detector and averages have settled
CUTS = (4000, 8000, 12000, 16000)
WORKERS = max(2, (os.cpu_count() or 4) // 2)


def erb(f):
    return 21.4 * np.log10(4.37 * np.asarray(f) / 1000 + 1)


def hz(e):
    return (10 ** (np.asarray(e) / 21.4) - 1) * 1000 / 4.37


EDGES = hz(np.arange(erb(200.0), erb(20000.0) + 1e-6, 1.0))
CENTRES = hz(0.5 * (erb(EDGES[:-1]) + erb(EDGES[1:])))
QUIET = 3.64 * (CENTRES / 1000) ** -0.8 - 6.5 * np.exp(-0.6 * (CENTRES / 1000 - 3.3) ** 2) + 1e-3 * (CENTRES / 1000) ** 4


def brickwall(x: np.ndarray, cut: float) -> np.ndarray:
    h = sps.firwin(1023, cut, window=("kaiser", 9.0), fs=FS)
    return np.convolve(x, h, "same")


def spectrogram(x: np.ndarray) -> np.ndarray:
    """Power per bin, one row per 10 ms (centred)."""
    pad = np.pad(x, (N // 2, N))
    frames = np.lib.stride_tricks.sliding_window_view(pad, N)[::HOP][: len(x) // HOP] * np.hanning(N)
    return np.abs(np.fft.rfft(frames, axis=1)) ** 2


F = np.fft.rfftfreq(N, 1 / FS)
FIRST, LAST = np.searchsorted(F, EDGES[:-1]), np.searchsorted(F, EDGES[1:])


def band_power(x: np.ndarray) -> np.ndarray:
    """Power per band, 30 ms average, one row per 10 ms."""
    c = np.concatenate([np.zeros((len(x) // HOP, 1)), np.cumsum(spectrogram(x), axis=1)], axis=1)
    p = c[:, LAST] - c[:, FIRST]
    return sps.lfilter([1 / 3] * 3, [1], np.pad(p, ((0, 1), (0, 0))), axis=0)[1:]


def kinds(x: np.ndarray) -> tuple[np.ndarray, np.ndarray, float]:
    """voiced, unvoiced (one flag per 10 ms) and the level of the loud passages (total power of a frame, dB)."""
    low = sps.sosfiltfilt(sps.butter(4, (70, 1200), "band", fs=FS, output="sos"), x)[::8]   # 6 kHz
    n, hop = 240, HOP // 8                                                                  # 40 ms
    pad = np.pad(low, (n // 2, n + 120))
    count = len(x) // HOP
    r = np.zeros(count)
    lags = np.arange(12, 93)                                                                # 500 to 65 Hz
    frames = np.lib.stride_tricks.sliding_window_view(pad, n + 93)[::hop][:count]
    a = frames[:, :n]
    ea = (a ** 2).sum(axis=1)
    for lag in lags:
        b = frames[:, lag: lag + n]
        r = np.maximum(r, (a * b).sum(axis=1) / np.sqrt(ea * (b ** 2).sum(axis=1) + 1e-20))
    total = 10 * np.log10(spectrogram(x).sum(axis=1) + 1e-20)
    loud = float(np.quantile(total, 0.95))
    lowlevel = 10 * np.log10(ea + 1e-20)
    voiced = (r > 0.55) & (lowlevel > np.quantile(lowlevel, 0.95) - 35)
    unvoiced = (r < 0.35) & (total > loud - 45)
    return voiced, unvoiced, loud


def errors(x: np.ndarray, y: np.ndarray, cut: float, frames: tuple) -> dict:
    """Level errors above the cut for one clip: {kind: matrix of dB}, clamped at the threshold in quiet."""
    voiced, unvoiced, loud = frames
    bands = np.flatnonzero(EDGES[:-1] >= cut * 1.03)
    floor = 10 ** ((loud - 78 + QUIET[bands]) / 10)
    a = 10 * np.log10(np.maximum(band_power(x)[:, bands], floor))
    b = 10 * np.log10(np.maximum(band_power(y)[:, bands], floor))
    start = int(START * FS / HOP)
    out = {}
    for name, mask in (("voiced", voiced), ("unvoiced", unvoiced)):
        m = mask.copy()
        m[:start] = False
        out[name] = (b - a)[m]
    return out


def summary(rows: list[np.ndarray]) -> tuple[float, float, float]:
    """Mean over clips of bias, RMS error and share over 6 dB."""
    rows = [r for r in rows if r.size]
    if not rows:
        return (np.nan,) * 3
    return (float(np.mean([r.mean() for r in rows])), float(np.mean([np.sqrt((r ** 2).mean()) for r in rows])),
            float(np.mean([100 * (r > 6).mean() for r in rows])))


def main():
    args, part, cuts, groups = sys.argv[1:], "dev", CUTS, None
    while args and args[0].startswith("--"):
        key, value, args = args[0], args[1], args[2:]
        if key == "--set":
            part = value
        elif key == "--cuts":
            cuts = tuple(int(1000 * float(v)) for v in value.split(","))
        elif key == "--group":
            groups = value.split(",")
    clips = [c for c in M.load(part) if groups is None or c[0] in groups]
    with ThreadPoolExecutor(WORKERS) as pool:
        labels = list(pool.map(lambda c: kinds(c[2].astype(float)), clips))
        table = {}
        for cut in cuts:
            short = list(pool.map(lambda c: brickwall(c[2].astype(float), cut), clips))
            results = {"missing": short}
            for a in args or ["v0.5:algorithm=5"]:
                name, _, sets = a.partition(":")
                settings = {"mode": "enhance", "restore": 1.0, "restorehz": cut, **dict(kv.split("=") for kv in sets.split(",") if kv)}
                results[name] = list(pool.map(lambda x: render(x, FS, settings).aligned()[0], short))
            for name, ys in results.items():
                es = list(pool.map(lambda i: errors(clips[i][2].astype(float), ys[i], cut, labels[i]), range(len(clips))))
                for group in dict.fromkeys(c[0] for c in clips):
                    for kind in ("voiced", "unvoiced"):
                        table[(cut, group, kind, name)] = summary([e[kind] for e, c in zip(es, clips) if c[0] == group])
    names = list(dict.fromkeys(k[3] for k in table))
    print(f"{part}: bias / RMS error (dB) / share more than 6 dB over (%), bands above the cut")
    print(f"{'cut':>7s}  {'group':8s}{'frames':10s}" + "".join(f"{n:>24s}" for n in names))
    for cut in cuts:
        for group in dict.fromkeys(c[0] for c in clips):
            for kind in ("voiced", "unvoiced"):
                print(f"{cut / 1000:5.0f} k  {group:8s}{kind:10s}" + "".join("{:+9.1f} /{:5.1f} /{:4.0f} ".format(*table[(cut, group, kind, n)]) for n in names))


if __name__ == "__main__":
    main()

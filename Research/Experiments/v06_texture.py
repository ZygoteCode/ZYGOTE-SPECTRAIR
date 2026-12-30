"""What the band above a cut is made of, in voiced frames: repeating every pitch period (harmonics) or noise, and noise
that is steady or follows the pitch period (breath in a voice does).

For each frame of 30 ms that repeats below 1.2 kHz, with its period T:
  fine       normalised autocorrelation at T of the band itself (1: harmonics, about 0.1 to 0.2: noise)
  envelope   the same for its envelope (0: steady noise; the more, the more it follows the pitch period)

usage: v06_texture.py [--set dev|held] [--cut 4] [--group read,sung] name[:key=value,...] ...   (the original always comes first)
"""
from __future__ import annotations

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
import v06_restore as R  # noqa: E402

FS = 48000
BANDS = ((4200, 6000), (6000, 8000), (8300, 12000), (12000, 16000))
WINDOW, HOP = 1440, 2400


def periods(x: np.ndarray) -> list[tuple[int, int]]:
    """(start, period in samples) of the frames that clearly repeat below 1.2 kHz."""
    low = sps.sosfiltfilt(sps.butter(4, (70, 1200), "band", fs=FS, output="sos"), x)
    level = np.sqrt(np.convolve(low ** 2, np.ones(WINDOW) / WINDOW, "same"))
    loud = np.quantile(level, 0.95)
    out = []
    d = low[::4]
    for start in range(int(4 * FS), len(x) - 2 * WINDOW, HOP):
        if level[start + WINDOW // 2] < 0.1 * loud:
            continue
        a = d[start // 4: start // 4 + WINDOW // 4]
        lags = np.arange(24, 186)
        b = np.lib.stride_tricks.sliding_window_view(d[start // 4: start // 4 + WINDOW // 4 + 186], WINDOW // 4)[lags]
        r = (b @ a) / np.sqrt((a @ a) * (b ** 2).sum(axis=1) + 1e-20)
        k = int(np.argmax(r))
        if r[k] < 0.8:
            continue
        k = next((j for j in range(k // 2 - 6) if r[j] > 0.93 * r[k] and r[j] >= r[max(0, j - 1): j + 2].max()), k)  # not an octave below
        out.append((start, 4 * int(lags[k])))
    return out


def repeat(b: np.ndarray, frames, wide: int) -> float:
    values = []
    for start, period in frames:
        a = b[start: start + WINDOW]
        a = a - a.mean()
        best = -1.0
        for lag in range(period - wide, period + wide + 1):
            c = b[start + lag: start + lag + WINDOW]
            c = c - c.mean()
            best = max(best, float(a @ c / np.sqrt((a @ a) * (c @ c) + 1e-30)))
        values.append(best)
    return float(np.mean(values)) if values else np.nan


def texture(x: np.ndarray, frames, cut: float) -> list[tuple[float, float]]:
    out = []
    for lo, hi in BANDS:
        if lo < cut:
            out.append((np.nan, np.nan))
            continue
        b = sps.sosfiltfilt(sps.butter(6, (lo, hi), "band", fs=FS, output="sos"), x)
        env = sps.sosfiltfilt(sps.butter(2, 1500, fs=FS, output="sos"), np.abs(sps.hilbert(b)))
        out.append((repeat(b, frames, 6), repeat(env, frames, 6)))
    return out


def main():
    args, part, cut, groups = sys.argv[1:], "dev", 4000.0, ("read", "sung")
    while args and args[0].startswith("--"):
        key, value, args = args[0], args[1], args[2:]
        part = value if key == "--set" else part
        cut = 1000 * float(value) if key == "--cut" else cut
        groups = tuple(value.split(",")) if key == "--group" else groups
    clips = [c for c in M.load(part) if c[0] in groups]
    with ThreadPoolExecutor(R.WORKERS) as pool:
        frames = list(pool.map(lambda c: periods(c[2].astype(float)), clips))
        rows = {"original": list(pool.map(lambda i: texture(clips[i][2].astype(float), frames[i], cut), range(len(clips))))}
        noise = np.random.default_rng(0).normal(size=len(clips[0][2]))
        rows["steady noise"] = list(pool.map(lambda i: texture(noise[: len(clips[i][2])], frames[i], cut), range(0, len(clips), 4)))
        short = list(pool.map(lambda c: R.brickwall(c[2].astype(float), cut), clips)) if args else []
        for a in args:
            name, _, sets = a.partition(":")
            settings = {"mode": "enhance", "restore": 1.0, "restorehz": cut, **dict(kv.split("=") for kv in sets.split(",") if kv)}
            ys = list(pool.map(lambda x: render(x, FS, settings).aligned()[0], short))
            rows[name] = list(pool.map(lambda i: texture(ys[i], frames[i], cut), range(len(clips))))
    print(f"{part}, cut {cut / 1000:.0f} kHz, {sum(map(len, frames))} voiced frames: fine / envelope repetition at the pitch period")
    print(f"{'':16s}{'group':8s}" + "".join(f"{f'{lo / 1000:.1f}-{hi / 1000:.0f} kHz':>18s}" for lo, hi in BANDS))
    for name, rs in rows.items():
        for group in groups:
            idx = [i for i, r in enumerate(rs) if name == "steady noise" or clips[i][0] == group]
            values = np.nanmean([rs[i] for i in idx], axis=0) if idx else np.full((len(BANDS), 2), np.nan)
            print(f"{name:16s}{group:8s}" + "".join(f"{v[0]:9.2f} /{v[1]:5.2f}  " for v in values))


if __name__ == "__main__":
    import warnings
    warnings.simplefilter("ignore")
    main()

"""LEARN v0.6: which bumps belong to the microphone, the room or an EQ, and which to the source? Evidence counted by DIFFERENT
SOUNDS instead of seconds (docs/mathematics/neural_design.md, without the network: closed-form statistics only).

  frame      the envelope through the spectral peaks on a grid of 0.5 ERB, mean level removed
  expected   what each point should be, given all the others at least `margin` away: a straight line on the points on both
             sides (line), or a least-squares prediction from the whole spectrum, fitted on the "fit" recordings (fitted)
  sounds     frames of similar shape are one sound, however long it lasts; every sound has one vote
  witnesses  voiced sounds and noise-like ones (breaths, consonants) vote apart

The exam: a resonance (+4, +7 or +10 dB, Q 4 to 14, 250 Hz to 9 kHz) is added to recordings of the "dev" people; every point of
the grid is judged; area under the ROC curve of "added here (more than 2 dB)" against "nothing added", per kind of material.
The curves of the song profile of the same seconds (what LEARN judged by until v0.5) are the comparison.
"""
from __future__ import annotations

import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
import v06_material as M  # noqa: E402

FS = 48000
N, HOP = 2048, 512
STEP = 0.5
ERB0, POINTS = 3.0, 75                     # 87 Hz to 21 kHz
F = np.fft.rfftfreq(N, 1 / FS)
Z = 21.4 * np.log10(4.37 * F / 1000 + 1)
GRID = ERB0 + STEP * np.arange(POINTS)
HZ = (10 ** (GRID / 21.4) - 1) * 1000 / 4.37
USED = (HZ > 120) & (HZ < 14000)


def envelopes(x: np.ndarray):
    """Per frame: envelope (dB) at the grid, trust 0..1 of each point (a peak is close), noise-like share, level."""
    w = 0.5 - 0.5 * np.cos(2 * np.pi * np.arange(N) / N)
    frames = np.lib.stride_tricks.sliding_window_view(x, N)[::HOP] * w
    P = np.abs(np.fft.rfft(frames, axis=1)) ** 2 + 1e-14
    L = 10 * np.log10(P)
    total = 10 * np.log10(P[:, 2:].sum(axis=1))
    keep = total > np.quantile(total, 0.95) - 35
    env, trust, flat = [], [], []
    k0, k1 = 4, int(16000 / F[1])
    mid = slice(int(100 / F[1]), int(4000 / F[1]))
    for l, p in zip(L[keep], P[keep]):
        k = np.arange(k0, k1)
        peak = k[(l[k] > l[k - 1]) & (l[k] >= l[k + 1]) & (l[k] > np.minimum(l[k - 2], l[k + 2]) + 1.5)]
        if len(peak) < 8:
            continue
        z, v = Z[peak], l[peak]
        # only peaks within 30 dB of the strongest one within 3 ERB describe the envelope
        near = np.abs(z[:, None] - z[None, :]) <= 3.0
        good = v > np.where(near, v[None, :], -300).max(axis=1) - 30
        z, v = z[good], v[good]
        env.append(np.interp(GRID, z, v))
        i = np.clip(np.searchsorted(z, GRID), 1, len(z) - 1)
        d = np.minimum(np.abs(GRID - z[i - 1]), np.abs(z[i] - GRID))
        trust.append(np.clip((0.6 - d) / 0.4, 0, 1))
        q = p[mid]
        # flatness over 9-bin pieces of the voice band: 0.56 noise, near 0 partials
        q = q[: len(q) // 9 * 9].reshape(-1, 9)
        flat.append(np.average(np.exp(np.log(q).mean(axis=1)) / q.mean(axis=1), weights=np.sqrt(q.mean(axis=1))))
    if not env:
        return np.zeros((0, POINTS)), np.zeros((0, POINTS)), np.zeros(0)
    env = np.array(env)
    env -= env[:, USED].mean(axis=1, keepdims=True)
    return env, np.array(trust), np.array(flat)


def line_expected(env: np.ndarray, inner: int, outer: int) -> np.ndarray:
    """Straight line through the points inner..outer steps away on both sides."""
    out = np.full_like(env, np.nan)
    d = np.concatenate([-np.arange(inner, outer + 1), np.arange(inner, outer + 1)])
    for b in range(outer, POINTS - outer):
        y = env[:, b + d]
        out[:, b] = y.mean(axis=1)           # symmetric points: the line at the centre is their mean
    return out


def fit_expected(rows: list[np.ndarray], margin: int, ridge: float = 0.02) -> np.ndarray:
    """Weights (POINTS x POINTS+1) of the least-squares prediction of every point from those more than `margin` steps away."""
    X = np.concatenate(rows)
    X = np.hstack([X, np.ones((len(X), 1))])
    C = X.T @ X / len(X)
    W = np.zeros((POINTS, POINTS + 1))
    for b in range(POINTS):
        use = np.flatnonzero((np.abs(np.arange(POINTS) - b) > margin) & USED)
        use = np.append(use, POINTS)
        A = C[np.ix_(use, use)] + ridge * np.diag(np.append(np.full(len(use) - 1, C.diagonal()[:POINTS][USED].mean()), 0.0))
        W[b, use] = np.linalg.solve(A, C[use, b])
    return W


def sounds(env: np.ndarray, radius: float) -> np.ndarray:
    """Which sound each frame belongs to: the nearest one heard so far (RMS distance of the smoothed shape), or a new one."""
    k = np.exp(-0.5 * (np.arange(-4, 5) * STEP / 0.75) ** 2)
    k /= k.sum()
    s = np.apply_along_axis(lambda r: np.convolve(np.pad(r, 4, "edge"), k, "valid"), 1, env)[:, (HZ > 200) & (HZ < 9000)]
    s = s - s.mean(axis=1, keepdims=True)
    centres, count, out = [], [], np.zeros(len(s), int)
    for t, v in enumerate(s):
        if centres:
            d = np.sqrt(((np.array(centres) - v) ** 2).mean(axis=1))
            j = int(np.argmin(d))
            if d[j] < radius:
                count[j] += 1
                centres[j] = centres[j] + (v - centres[j]) / min(count[j], 40)
                out[t] = j
                continue
        centres.append(v.copy())
        count.append(1)
        out[t] = len(centres) - 1
    return out


def votes(res: np.ndarray, trust: np.ndarray, noisy: np.ndarray, which: np.ndarray, least: float = 3.0, clip: float = 15.0):
    """Mean over sounds of the residual, its spread between sounds and how many sounds: for voiced and for noise-like ones."""
    out = []
    for kind in (False, True):
        m = noisy == kind
        D, W = [], []
        for k in np.unique(which[m]):
            q = m & (which == k)
            w = trust[q]
            n = w.sum(axis=0)
            D.append(np.where(n > 0, (w * np.clip(np.nan_to_num(res[q]), -clip, clip)).sum(axis=0) / np.maximum(n, 1e-9), 0.0))
            W.append(np.where(n >= least, n / (n + 6.0), 0.0))
        if not D:
            out.append((np.zeros(POINTS), np.full(POINTS, 99.0), np.zeros(POINTS)))
            continue
        D, W = np.array(D), np.array(W)
        s = np.maximum(W.sum(axis=0), 1e-9)
        mean = (W * D).sum(axis=0) / s
        var = (W * (D - mean) ** 2).sum(axis=0) / s
        out.append((mean, var, W.sum(axis=0)))
    return out


def auc(good: np.ndarray, bad: np.ndarray) -> float:
    v = np.concatenate([good, bad])
    r = np.empty(len(v))
    r[np.argsort(v, kind="mergesort")] = np.arange(1, len(v) + 1)
    return float((r[: len(good)].sum() - len(good) * (len(good) + 1) / 2) / (len(good) * len(bad)))


def load_envelopes(part: str, groups=("read", "sung", "guitar", "music")):
    path = M.CACHE / f"env_{part}.npz"
    if not path.exists():
        clips = M.load(part)
        with ThreadPoolExecutor(6) as pool:
            r = list(pool.map(lambda c: envelopes(c[2].astype(float)), clips))
        np.savez(path, names=np.array([f"{g}|{p}" for g, p, _ in clips]),
                 **{f"{k}{i}": np.asarray(q[j], np.float32) for i, q in enumerate(r) for j, k in enumerate("etf")})
    d = np.load(path)
    return [(*n.split("|"), d[f"e{i}"], d[f"t{i}"], d[f"f{i}"]) for i, n in enumerate(d["names"]) if n.split("|")[0] in groups]


if __name__ == "__main__":
    for part in sys.argv[1:]:
        r = load_envelopes(part)
        for g in ("read", "sung", "guitar", "music"):
            f = np.concatenate([q[4] for q in r if q[0] == g])
            print(part, g, len(f), "frames; flatness deciles", np.percentile(f, [10, 30, 50, 70, 90]).round(2))

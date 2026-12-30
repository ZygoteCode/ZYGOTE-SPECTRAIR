"""Which rule guesses the lost band best? Closed-form estimates of the level above the cut from what is left below it (no
network: averages and least squares), fitted on the "fit" people of v06_material.py, judged on "dev".

Bands above the cut: thirds of an octave from the cut up to 20 kHz. Everything is relative to the level of the octave below
the cut in the same 30 ms, so that the estimate does not depend on how loud the recording is.
  slope      the rule of v0.2: the slope of the long-term spectrum in the octave below the cut goes on above it
  now        a straight line on the levels below the cut: four half octaves, then octaves down to 200 Hz
  gated      two such lines, blended by how much of the energy below the cut sits high (consonants, cymbals) or low (vowels)
  + slope    the same with what the slope rule says as one more input

usage: v06_envelope.py [cut in kHz ...]
"""
from __future__ import annotations

import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy.signal import lfilter

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
import v06_material as M  # noqa: E402
import v06_restore as R  # noqa: E402

GROUPS = ("read", "sung", "guitar", "music")
TOP = 20000.0
GRID = 24                          # points per octave of the power that is kept for every frame
LOW = 200.0
LEVELS = LOW * 2.0 ** (np.arange(0, int(np.log2(TOP * 1.05 / LOW) * GRID) + 2) / GRID)


def frames_of(x: np.ndarray) -> np.ndarray:
    """Cumulative power below each frequency of LEVELS, 30 ms average, one row per 10 ms."""
    p = R.spectrogram(x)
    c = np.concatenate([np.zeros((len(p), 1)), np.cumsum(p, axis=1)], axis=1)
    f = np.concatenate([[0.0], R.F + 0.5 * R.F[1]])
    at = np.stack([np.interp(LEVELS, f, row) for row in c])
    return lfilter([1 / 3] * 3, [1], np.pad(at, ((0, 1), (0, 0))), axis=0)[1:].astype(np.float32)


def between(c: np.ndarray, lo: float, hi: float) -> np.ndarray:
    """Power between two frequencies from the cumulative rows."""
    def at(f):
        pos = np.clip(np.log2(max(f, LOW) / LOW) * GRID, 0, len(LEVELS) - 1.001)
        i = int(pos)
        return c[:, i] + (pos - i) * (c[:, i + 1] - c[:, i])
    return np.maximum(at(hi) - at(lo), 0.0)


def db(p):
    return 10 * np.log10(np.maximum(p, 1e-20))


def prepared(part: str):
    """Per clip: group, person, cumulative rows, voiced, unvoiced, loud level."""
    path = M.CACHE / f"frames_{part}.npz"
    if not path.exists():
        clips = M.load(part)
        with ThreadPoolExecutor(6) as pool:
            rows = list(pool.map(lambda c: (frames_of(c[2].astype(float)), *R.kinds(c[2].astype(float))), clips))
        np.savez(path, names=np.array([f"{g}|{p}" for g, p, _ in clips]),
                 **{f"{k}{i}": np.asarray(r[j]) for i, r in enumerate(rows) for j, k in enumerate(("c", "v", "u", "l"))})
    d = np.load(path)
    return [(*n.split("|"), d[f"c{i}"], d[f"v{i}"], d[f"u{i}"], float(d[f"l{i}"])) for i, n in enumerate(d["names"])]


def slow(level: np.ndarray, active: np.ndarray, tau: float) -> np.ndarray:
    """One-pole average of power over the active frames only (held in between)."""
    a, at = np.exp(-0.01 / tau), np.flatnonzero(active)
    if len(at) == 0:
        return level.copy()
    y = lfilter([1 - a], [1, -a], level[at], axis=0, zi=a * level[at[:1]])[0]
    return y[np.clip(np.searchsorted(at, np.arange(len(level)), side="right") - 1, 0, None)]


def targets(cut: float) -> np.ndarray:
    """Edges of the bands above the cut."""
    e = cut * 2.0 ** (np.arange(0, 12) / 3.0)
    return np.append(e[e < TOP * 0.97], TOP)


def groups(cut: float) -> list[tuple[float, float]]:
    """Bands below the cut that the estimate looks at: four half octaves, then octaves down to 200 Hz."""
    edges = [cut * 0.97 * 2 ** (-k / 2) for k in range(5)]
    while edges[-1] > 420:
        edges.append(max(LOW, edges[-1] / 2))
    return [(b, a) for a, b in zip(edges[:-1], edges[1:])]


def quiet(edges: np.ndarray) -> np.ndarray:
    f = np.sqrt(edges[:-1] * edges[1:]) / 1000
    return 3.64 * f ** -0.8 - 6.5 * np.exp(-0.6 * (f - 3.3) ** 2) + 1e-3 * f ** 4


def slope_rule(c: np.ndarray, active: np.ndarray, cut: float, edges: np.ndarray, safety: float = 6.0) -> np.ndarray:
    """The rule of v0.2 per band above the cut, relative to the octave below it (dB per frame)."""
    f = np.arange(2000.0, cut - 500.0 + 1, 250.0)
    f = f[(f + 125 >= 0.5 * cut) & (f + 125 <= cut - 500)]
    average = slow(np.stack([between(c, a, a + 250) for a in f], axis=1), active, 3.0)
    x = np.log2((f + 125) / cut)
    y = db(average)
    s = ((x - x.mean()) @ (y - y.mean(axis=1, keepdims=True)).T) / ((x - x.mean()) ** 2).sum()
    s = np.clip(s, -36, 0)
    level = y.mean(axis=1) - s * x.mean()          # of 250 Hz at the cut
    centre = np.sqrt(edges[:-1] * edges[1:])
    width = (edges[1:] - edges[:-1]) / 250.0
    return level[:, None] + (s - safety)[:, None] * np.log2(centre / cut) + 10 * np.log10(width) - db(average.sum(axis=1))[:, None]


def gate(f: np.ndarray) -> np.ndarray:
    """1: the energy sits just below the cut (consonants, cymbals), 0: far below it (vowels). f: levels of groups(cut)."""
    low = 10 * np.log10((10 ** (f[:, 4:] / 10)).sum(axis=1) + 1e-9)
    return 1 / (1 + np.exp(low / 3.0))


def design(data, cut: float):
    """clip, unvoiced, features now, slope rule, target, threshold in quiet: all relative to the octave below the cut."""
    edges = targets(cut)
    rows = []
    for i, (group, person, c, voiced, unvoiced, loud) in enumerate(data):
        source = db(between(c, cut / 2, cut * 0.97))
        f = np.stack([db(between(c, lo, hi)) for lo, hi in groups(cut)], axis=1)
        active = db(between(c, LOW, cut)) > loud - 45
        m = active & (voiced | unvoiced)
        m[:300] = False
        floor = loud - 78 + quiet(edges)
        t = np.stack([db(between(c, lo, hi)) for lo, hi in zip(edges[:-1], edges[1:])], axis=1)
        rows.append((np.full(m.sum(), i), unvoiced[m], (f - source[:, None])[m], slope_rule(c, active, cut, edges)[m],
                     (np.maximum(t, floor - 10) - source[:, None])[m], floor - source[m][:, None]))
    return [np.concatenate([r[k] for r in rows]) for k in range(6)]


def ridge(X, Y, lam=30.0):
    A = X.T @ X + lam * np.diag([0.0] + [1.0] * (X.shape[1] - 1)) * len(X) / 1e4
    return np.linalg.solve(A, X.T @ Y)


def score(pred, T, floor, clip, unv, groups_of):
    e = np.maximum(pred, floor) - np.maximum(T, floor)
    return [R.summary([e[(clip == i) & (unv == u)] for i in np.unique(clip) if groups_of[i] == g]) for g in GROUPS for u in (False, True)]


def weights(clip, group_of) -> np.ndarray:
    """Every kind of material counts the same, and every clip inside it."""
    g = np.array([group_of[i] for i in clip])
    w = np.zeros(len(clip))
    for name in set(g):
        people = np.unique(clip[g == name])
        for i in people:
            w[clip == i] = 1.0 / (len(people) * (clip == i).sum())
    return w * len(w) / w.sum()


def fitted(X, T, D, w):
    """X, D: features (no constant) of the people to fit and of those to judge."""
    s = np.sqrt(w)[:, None]
    W = ridge(np.hstack([np.ones((len(X), 1)), X]) * s, T * s)
    return np.hstack([np.ones((len(D), 1)), D]) @ W


def main():
    fit, dev = prepared("fit"), prepared("dev")
    for cut in [1000 * float(a) for a in sys.argv[1:]] or [4000.0, 8000.0]:
        ci, cu, cf, cr, ct, cq = design(fit, cut)
        di, du, df, dr, dt, dq = design(dev, cut)
        w = weights(ci, [c[0] for c in fit])
        table = {"missing": np.full_like(dt, -300.0), "slope (v0.2 rule)": dr}
        table["now"] = fitted(cf, ct, df, w)

        def gated(f):
            g = gate(f)[:, None]
            return np.hstack([f, g, g * f])

        def with_rule(X, D, band_wise=True):
            g, h = gate(cf)[:, None], gate(df)[:, None]
            return np.concatenate([fitted(np.hstack([X, cr[:, b: b + 1], g * cr[:, b: b + 1]]), ct[:, b: b + 1],
                                          np.hstack([D, dr[:, b: b + 1], h * dr[:, b: b + 1]]), w) for b in range(ct.shape[1])], axis=1)
        table["gated"] = fitted(gated(cf), ct, gated(df), w)
        table["now + slope"] = with_rule(cf, df)
        table["gated + slope"] = with_rule(gated(cf), gated(df))
        print(f"\ncut {cut / 1000:.0f} kHz, {ct.shape[1]} bands: bias / RMS / over 6 dB (%)")
        print(f"{'':20s}" + "".join(f"{g + (' unv' if u else ' voi'):>22s}" for g in GROUPS for u in (False, True)) + f"{'mean RMS':>12s}")
        for name, pred in table.items():
            s = score(pred, dt, dq, di, du, [c[0] for c in dev])
            print(f"{name:20s}" + "".join("{:+8.1f} /{:5.1f} /{:4.0f} ".format(*v) for v in s) + f"{np.mean([v[1] for v in s]):10.2f}")


if __name__ == "__main__":
    main()

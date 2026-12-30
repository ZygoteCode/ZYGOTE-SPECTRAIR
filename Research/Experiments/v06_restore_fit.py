"""The two straight lines of Restore v0.6 (Source/Engine/ZHRE/LostBand.h): least squares, no network.

Every full-band recording of the "fit" people (v06_material.py) is cut at eight frequencies, a third of an octave apart. The
renderer writes what the engine hears below the cut every 10 ms (--restore-dump: seven levels relative to the octave below
the cut); the target is the level of each third of an octave above it in the untouched recording, in the same 13 ms, held at
85 dB below the loud passages (the background of a recording). Both lines are fitted at once, each input also times
the share g of "energy just below the cut" that the engine computes; every kind of material counts the same, and every
recording inside it. The result is judged on the "dev" people, twice: levels held at the threshold in quiet (loud passages
taken as 78 dB SPL: what is heard), and held 65 dB below the loud passages at every frequency (loud playback). It is written to Source/Engine/ZHRE/LostBandWeights.h.

usage: v06_restore_fit.py gather fit|dev [group ...]    render and collect (cached in build/v06)
       v06_restore_fit.py fit [--write]                 fit, judge on dev, write the header
"""
from __future__ import annotations

import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal as sps
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp.render import exe  # noqa: E402
import v06_material as M  # noqa: E402
import v06_restore as R  # noqa: E402

FS = 48000
CUTS = 4000.0 * 2.0 ** ((np.arange(8) - 1) / 3)
FEATURES, MOST = 7, 8
WINDOW = 640
GROUPS = ("read", "sung", "guitar", "music")
OUT = ROOT / "Source" / "Engine" / "ZHRE" / "LostBandWeights.h"


def edges_of(cut: float) -> np.ndarray:
    """As LostBand::setCutoff()."""
    top, out = 20000.0, [cut]
    for j in range(1, MOST + 1):
        e = cut * 2 ** (j / 3)
        if e > top / 2 ** (1 / 6) or j == MOST:
            return np.array(out + [top])
        out.append(e)
    return np.array(out)


def quiet(edges: np.ndarray) -> np.ndarray:
    f = np.sqrt(edges[:-1] * edges[1:]) / 1000
    return 3.64 * f ** -0.8 - 6.5 * np.exp(-0.6 * (f - 3.3) ** 2) + 1e-3 * f ** 4


def heard(x: np.ndarray, cut: float) -> np.ndarray:
    with tempfile.TemporaryDirectory() as d:
        wavfile.write(Path(d) / "in.wav", FS, x.astype(np.float32))
        cmd = [str(exe()), "--in", str(Path(d) / "in.wav"), "--out", str(Path(d) / "out.wav"), "--restore-dump", str(Path(d) / "r.npy")]
        for kv in (f"restorehz={cut:.3f}", "restore=1", "mode=enhance", "quality=zero", "algorithm=6"):
            cmd += ["--set", kv]
        subprocess.run(cmd, check=True, capture_output=True)
        return np.load(Path(d) / "r.npy")


def gather(part: str, group: str):
    clips = M.load(part, (group,))

    def one(i):
        x = clips[i][2].astype(float)
        voiced, unvoiced, loud = R.kinds(x)
        rows = []
        # total power of R.kinds is that of a Hann frame of 1024: to the mean power of a sample
        loud -= 10 * np.log10((np.hanning(R.N) ** 2).sum() * R.N / 2)
        for cut in CUTS:
            r = heard(R.brickwall(x, cut), cut)
            at = r[:, 0].astype(int)
            keep = (at >= WINDOW) & (at <= len(x))
            r, at = r[keep], at[keep]
            e = edges_of(cut)
            t = np.zeros((len(r), len(e) - 1))
            for j, (lo, hi) in enumerate(zip(e[:-1], e[1:])):
                y = sps.sosfilt(sps.butter(3, (lo, hi), "band", fs=FS, output="sos"), x)
                c = np.concatenate([[0.0], np.cumsum(y ** 2)])
                t[:, j] = (c[at] - c[at - WINDOW]) / WINDOW
            k = np.clip((at - WINDOW // 2) // R.HOP, 0, len(voiced) - 1)
            m = (voiced[k] | unvoiced[k]) & (at > 3 * FS) & (r[:, 1] > -120)
            rows.append((r[m].astype(np.float32), (10 * np.log10(t[m] + 1e-20)).astype(np.float32), unvoiced[k][m], loud))
        return rows

    with ThreadPoolExecutor(int(os.environ.get("WORKERS", "5"))) as pool:
        out = list(pool.map(one, range(len(clips))))
    data = {"names": np.array([f"{g}|{p}" for g, p, _ in clips])}
    for i, rows in enumerate(out):
        for c, (r, t, u, loud) in enumerate(rows):
            data[f"r{i}_{c}"], data[f"t{i}_{c}"], data[f"u{i}_{c}"], data[f"l{i}_{c}"] = r, t, u, loud
    np.savez(M.CACHE / f"restore_{part}_{group}.npz", **data)


def table(part: str, c: int, quiet_floor: bool = True):
    """One cutoff: clip, unvoiced, source level, features, slope rule, target and threshold relative to the source, spread, steady."""
    e = edges_of(CUTS[c])
    n = len(e) - 1
    rows, names, files = [], [], []
    for group in GROUPS:
        d = np.load(M.CACHE / f"restore_{part}_{group}.npz")
        files += [(d, k) for k in range(len(d["names"]))]
        names += [n.split("|")[0] for n in d["names"]]
    for i, (d, at) in enumerate(files):
        r, t, u, loud = (d[f"{k}{at}_{c}"] for k in "rtul")
        floor = float(loud) + (quiet(e) - 78 if quiet_floor else np.full(n, -65.0)) - r[:, 1:2]
        rows.append((np.full(len(r), i), u, r[:, 1], r[:, 2: 9], r[:, 9: 9 + n], np.maximum(t, float(loud) - 85) - r[:, 1:2], floor, r[:, 25], r[:, 26]))
    return names, [np.concatenate([q[k] for q in rows]) for k in range(9)]


def gate(f: np.ndarray) -> np.ndarray:
    low = 10 * np.log10((10 ** (f[:, 4:] / 10)).sum(axis=1) + 1e-9)
    return 1 / (1 + np.exp(low / 3.0))


def inputs(f: np.ndarray) -> np.ndarray:
    g = gate(f)[:, None]
    return np.hstack([np.ones((len(f), 1)), f, g, g * f])


def weights(clip, names):
    g = np.array([names[i] for i in clip])
    w = np.zeros(len(clip))
    for name in set(g):
        people = np.unique(clip[g == name])
        for i in people:
            w[clip == i] = 1.0 / (len(people) * (clip == i).sum())
    return w * len(w) / w.sum()


def score(pred, t, floor, clip, unv, names):
    e = np.maximum(pred, floor) - np.maximum(t, floor)
    return [R.summary([e[(clip == i) & (unv == u)] for i in np.unique(clip) if names[i] == g]) for g in GROUPS for u in (False, True)]


def fit(write: bool, ridge: float = 0.003):
    lines, limits = [], []
    for c, cut in enumerate(CUTS):
        names, (clip, u, s, f, rule, t, floor, spread, steady) = table("fit", c)
        # Outside what the recordings contain (a pure tone, a cymbal alone) a line says nothing: its inputs stop at the
        # range of 99 % of the frames, its result at the level that one frame in two hundred exceeds.
        low, high, ceiling = np.percentile(f, 0.5, axis=0), np.percentile(f, 99.5, axis=0), np.percentile(t, 99.5, axis=0)
        limits.append((low, high, ceiling))
        f = np.clip(f, low, high)
        X, w = inputs(f), weights(clip, names)
        XW = X * w[:, None]
        penalty = np.diag([0.0] + [1.0] * (X.shape[1] - 1)) * ridge * np.trace(XW.T @ X) / X.shape[1]
        W = np.linalg.solve(XW.T @ X + penalty, XW.T @ t).T          # bands x inputs
        lines.append(W)
        names, (clip, u, s, f, rule, t, floor, spread, steady) = table("dev", c)
        loud = table("dev", c, False)[1][6]
        p = np.minimum(inputs(np.clip(f, low, high)) @ W.T, ceiling)
        q = np.clip((np.log2(cut) - np.log2(4500)) / 1, 0, 1)
        r = np.clip((cut - 4500) / 3000, 0, 1)
        q = (r * r * (3 - 2 * r)) / (1 + np.exp(spread - 4.0))[:, None]
        both = p + q * (rule - p)
        print(f"cut {cut:6.0f} Hz" + "".join(f"{g[:5] + (' unv' if v else ' voi'):>18s}" for g in GROUPS for v in (0, 1)) + "    mean")
        for name, y in (("slope rule", rule), ("lines", p), ("both", both)):
            v = score(np.clip(y, -80, 12), t, floor, clip, u, names)
            print(f"  {name:12s}" + "".join("{:+7.1f}/{:4.1f}/{:3.0f} ".format(*q) for q in v) + f"  {np.mean([q[1] for q in v]):5.2f}")
        for name, y in (("slope, loud", rule), ("both, loud", both)):
            v = score(np.clip(y, -80, 12), t, loud, clip, u, names)
            print(f"  {name:12s}" + "".join("{:+7.1f}/{:4.1f}/{:3.0f} ".format(*q) for q in v) + f"  {np.mean([q[1] for q in v]):5.2f}")
    if write:
        text = ["#pragma once", "", "// Written by Research/Experiments/v06_restore_fit.py: do not edit by hand. Least-squares fits on recordings of VCTK,",
                "// VocalSet, URSing, GuitarSet and the Free Music Archive (CC BY and CC0 only; see THIRD_PARTY_NOTICES.md).",
                "namespace spectrair::lostband", "{", f"constexpr int kCutoffs = {len(CUTS)};",
                "constexpr double kCutoffHz[kCutoffs] = { " + ", ".join(f"{c:.4f}" for c in CUTS) + " };",
                "constexpr int kBandsOf[kCutoffs] = { " + ", ".join(str(len(W)) for W in lines) + " };",
                "/** [cutoff][band]: constant, seven levels, then the same eight for the share g of energy just below the cutoff. */",
                "constexpr float kWeights[kCutoffs][8][16] = {"]
        for W in lines:
            text.append("    {")
            for row in W:
                text.append("        { " + ", ".join(f"{v:.5g}f" if any(ch in f"{v:.5g}" for ch in ".e") else f"{v:.5g}.0f" for v in row) + " },")
            text.append("    },")
        text.append("};")
        number = lambda v: f"{v:.2f}f"
        for name, doc, k, size in (("kLowestInput", "Range of the seven levels in the recordings (99 % of the frames).", 0, FEATURES), ("kHighestInput", "", 1, FEATURES),
                                   ("kCeiling", "Level that one frame in two hundred exceeds.", 2, MOST)):
            text += ([f"/** {doc} */"] if doc else []) + [f"constexpr float {name}[kCutoffs][{size}] = {{"]
            text += ["    { " + ", ".join(number(v) for v in row[k]) + " }," for row in limits] + ["};"]
        text += ["} // namespace spectrair::lostband", ""]
        OUT.write_text("\n".join(text), encoding="utf-8")
        print("written:", OUT)


if __name__ == "__main__":
    if sys.argv[1:2] == ["gather"]:
        for group in sys.argv[3:] or GROUPS:
            gather(sys.argv[2], group)
    elif sys.argv[1:2] == ["fit"]:
        fit("--write" in sys.argv)
    else:
        sys.exit(__doc__)

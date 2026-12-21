"""Harm and catch on real voices, spoken and sung, for the engine or for several settings side by side.

Material (local copies, never distributed): VocalSet (CC BY 4.0, SPECTRAIR_VOCALSET), its spoken excerpts and its sung
ones, straight and vibrato; PTDB-TUG (ODbL 1.0, SPECTRAIR_PTDB, folder "SPEECH DATA"), read sentences.
Two disjoint sets of people: "dev" was used to tune the detector, "held" never.

  harm    worst ERB band (150 Hz-16 kHz) of the untouched recording, mean over the files; low: the same from 200 to 3000 Hz
  catch   change at an added +10 dB Q12 resonance MINUS the change of the untouched file in the same band (cutting the
          clean voice there is no merit), mean over 400, 700, 1500, 3000 and 6000 Hz
Steady state: every file repeated up to 16 s, measured from 6 s on (the long-term evidence needs seconds; with ten-second
files a slower detector looked gentler than it is).

usage: v02_voices.py [--set dev|held|all] [--curve 0.35,0.5,0.7] [--detail] name[:key=value,...] ...
       a name that starts with "v01" uses the renderer of SPECTRAIR_RENDER_V01
"""
from __future__ import annotations

import os
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal as sps
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp import signals as S  # noqa: E402
from zsp.evaluate import band_levels_db, erb_band_edges  # noqa: E402
from zsp.render import render  # noqa: E402

FS = 48000.0
EDGES = erb_band_edges(150, 16000)
CENTRES = np.sqrt(EDGES[:-1] * EDGES[1:])
FREQS = (400, 700, 1500, 3000, 6000)
GROUPS = ("spoken", "read", "sung, straight", "sung, vibrato")
SINGERS = {"dev": ("female1", "female4", "female7", "male2", "male5", "male9"),
           "held": ("female2", "female5", "female8", "male1", "male4", "male8")}
READERS = {"dev": ("F01", "F03", "M01", "M03"), "held": ("F05", "F08", "M06", "M09")}
LENGTH, START = 16.0, 6.0


def read(path: Path, seconds: float) -> np.ndarray:
    """Mono, 48 kHz, silence trimmed, peak at 0.5."""
    fs, d = wavfile.read(path)
    x = d.astype(np.float64)
    x = x.mean(axis=1) if x.ndim > 1 else x
    if fs != FS:
        x = sps.resample_poly(x, int(FS), int(fs))
    i = np.flatnonzero(np.abs(x) > 0.02 * np.abs(x).max())
    x = x[max(0, i[0] - 2400): i[-1] + 4800][: int(seconds * FS)]
    return 0.5 * x / np.abs(x).max()


def folder(variable: str) -> Path | None:
    root = os.environ.get(variable)
    return Path(root) if root and Path(root).exists() else None


def vocalset(singer: str, style: str, seconds: float, index: int = 0) -> np.ndarray | None:
    """style: spoken, straight or vibrato (the excerpts of VocalSet)."""
    root = folder("SPECTRAIR_VOCALSET")
    files = sorted((root / singer / "excerpts" / style).glob("*.wav")) if root else []
    return read(files[min(index, len(files) - 1)], seconds) if files else None


def tile(x: np.ndarray, seconds: float) -> np.ndarray:
    n = int(seconds * FS)
    return np.tile(x, int(np.ceil(n / len(x))))[:n]


def material(which: str = "dev") -> list[tuple[str, str, str, np.ndarray]]:
    """(set, group, name, signal)"""
    out = []
    for part in ("dev", "held") if which == "all" else (which,):
        for s in SINGERS[part]:
            for group, style in (("spoken", "spoken"), ("sung, straight", "straight"), ("sung, vibrato", "vibrato")):
                x = vocalset(s, style, LENGTH)
                if x is not None:
                    out.append((part, group, s, tile(x, LENGTH)))
        ptdb = folder("SPECTRAIR_PTDB")
        for r in READERS[part] if ptdb else ():
            files = sorted((ptdb / ("FEMALE" if r[0] == "F" else "MALE") / "MIC" / r).glob("*.wav"))[2:5]
            out.append((part, "read", r, tile(np.concatenate([read(f, 8) for f in files]), LENGTH)))
    return out


def measure(mat, settings: dict, pool, renderer: str | None = None) -> list[dict]:
    """One dict per file: harm, low, median, where (Hz of the worst band), net (one value per frequency)."""
    jobs = [(i, hz) for i in range(len(mat)) for hz in (0, *FREQS)]
    before = os.environ.get("SPECTRAIR_RENDER")
    if renderer:
        os.environ["SPECTRAIR_RENDER"] = renderer

    def one(job):
        i, hz = job
        x = mat[i][3]
        x = S.add_resonance(x, FS, hz, 10, 12) if hz else x
        y = render(x, FS, settings).aligned()[0]
        a = int(START * FS)
        return band_levels_db(y[a:], FS, EDGES) - band_levels_db(x[a:], FS, EDGES)

    try:
        changes = dict(zip(jobs, pool.map(one, jobs)))
    finally:
        if renderer:
            if before is None:
                del os.environ["SPECTRAIR_RENDER"]
            else:
                os.environ["SPECTRAIR_RENDER"] = before
    rows = []
    for i in range(len(mat)):
        clean = changes[(i, 0)]
        at = [int(np.argmin(np.abs(CENTRES - hz))) for hz in FREQS]
        rows.append({"harm": float(clean.min()), "where": float(CENTRES[int(np.argmin(clean))]), "median": float(np.median(clean)),
                     "low": float(clean[(CENTRES > 200) & (CENTRES < 3000)].min()),
                     "net": [float(changes[(i, hz)][b] - clean[b]) for hz, b in zip(FREQS, at)]})
    return rows


def summary(mat, rows, group: str, part: str | None = None) -> dict:
    idx = [i for i, m in enumerate(mat) if m[1] == group and part in (None, m[0])]
    return {"n": len(idx), "harm": float(np.mean([rows[i]["harm"] for i in idx])), "low": float(np.mean([rows[i]["low"] for i in idx])),
            "median": float(np.mean([rows[i]["median"] for i in idx])), "net": [float(np.mean([rows[i]["net"][k] for i in idx])) for k in range(len(FREQS))]}


def main():
    args, which, depths, detail = sys.argv[1:], "dev", [None], False
    while args and args[0].startswith("--"):
        if args[0] == "--set":
            which, args = args[1], args[2:]
        elif args[0] == "--curve":
            depths, args = [float(v) for v in args[1].split(",")], args[2:]
        elif args[0] == "--detail":
            detail, args = True, args[1:]
        else:
            sys.exit(__doc__)
    mat = material(which)
    if not mat:
        sys.exit("SPECTRAIR_VOCALSET or SPECTRAIR_PTDB must point to a local copy of the dataset")
    print(f"{which}: harm, harm 0.2-3 kHz | net catch: mean ({'/'.join(map(str, FREQS))} Hz)")
    print(f"{'':22s}" + "".join(f"{g:>44s}" for g in GROUPS))
    with ThreadPoolExecutor(max(4, (os.cpu_count() or 4) * 3 // 4)) as pool:
        for a in args or ["vocal"]:
            name, _, sets = a.partition(":")
            for depth in depths:
                st = {"mode": "vocal", **dict(kv.split("=") for kv in sets.split(",") if kv)}
                if depth is not None:
                    st["depth"] = depth
                rows = measure(mat, st, pool, os.environ["SPECTRAIR_RENDER_V01"] if name.startswith("v01") else None)
                line = f"{name if depth is None else f'{name} D{depth:.2f}':22s}"
                for g in GROUPS:
                    r = summary(mat, rows, g)
                    line += f"  {r['harm']:+5.2f} {r['low']:+5.2f} | {np.mean(r['net']):+5.2f} " + ("(" + "/".join(f"{-v:.1f}" for v in r["net"]) + ")").rjust(22)
                print(line, flush=True)
                if detail:
                    for m, r in zip(mat, rows):
                        print(f"    {m[1]:15s}{m[2]:9s} worst {r['harm']:+.2f} at {r['where']:6.0f} Hz  net " + " ".join(f"{v:+.2f}" for v in r["net"]))


if __name__ == "__main__":
    main()

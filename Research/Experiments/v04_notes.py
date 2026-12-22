"""Melodic lines and the note profile (v0.4, items 9 and 10), current build against the previous release.

  home      what the note profile alone moves on clean lines (worst band, profile on minus off), 24 lines over four ranges
            and 9 lines that keep coming back to one note; Selectivity 75 %, Depth 60 %, Mode Instrument (v0.2 report:
            -1.97 dB in the worst case, from a recurring note taken for a resonance)
  catch     change at a fixed body resonance (+10 dB, Q 10) at 165, 280, 420 and 900 Hz on four lines, same settings
  buildup   a resonance (+10 dB, Q 12) that only two of eight notes reach: the cut at the resonance in each of the first
            occurrences of those notes (first 150 ms of each, dB), against the settled one

usage: v04_notes.py [home] [catch] [buildup]   (SPECTRAIR_RENDER_OLD: previous renderer, compared side by side)
"""
from __future__ import annotations

import os
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp import signals as S  # noqa: E402
from zsp.render import render  # noqa: E402
import v02_presets as PR  # noqa: E402

FS = 48000.0
BASE = {"mode": "instrument", "depth": 0.6, "character": 0.4, "low": 60, "selectivity": 0.75}
RANGES = {"guitar": ([110, 123.5, 146.8, 164.8, 174.6, 196, 220, 246.9, 293.7], -7, 0.5),
          "wide": ([98, 110, 130.8, 146.8, 164.8, 196, 220, 261.6, 329.6, 392], -9, 0.8),
          "strings": ([196, 220, 246.9, 261.6, 293.7, 329.6, 392, 440], -7, 3.0),
          "bass": ([41.2, 49, 55, 61.7, 73.4, 82.4, 98], -6, 0.8)}
RECURRING = [([164.8, 110, 164.8, 146.8, 164.8, 196, 164.8, 220], -7, 0.5), ([98, 146.8, 98, 164.8, 98, 196, 98, 220], -7, 0.5),
             ([220, 261.6, 220, 293.7, 220, 329.6, 220, 196], -8, 0.7)]


def renderer(exe: str | None):
    def run(x, st):
        before = os.environ.get("SPECTRAIR_RENDER")
        if exe:
            os.environ["SPECTRAIR_RENDER"] = exe
        try:
            return render(x, FS, st).aligned()[0]
        finally:
            if exe:
                if before is None:
                    del os.environ["SPECTRAIR_RENDER"]
                else:
                    os.environ["SPECTRAIR_RENDER"] = before
    return run


def change(run, x, st):
    y = run(x, st)
    a = int(4.0 * FS)
    return PR.band_levels_db(y[a:], FS, PR.EDGES) - PR.band_levels_db(x[a:], FS, PR.EDGES)


def home(run, pool):
    jobs = [(r, seed) for seed in range(1, 7) for r in RANGES.values()] + [(r, seed) for seed in range(1, 4) for r in RECURRING]

    def cost(job):
        (notes, slope, decay), seed = job
        x = PR.melody(notes, 10, slope, decay, seed)
        a = PR.band_levels_db(x, FS, PR.EDGES)
        use = a > a.max() - 55
        on, off = (change(run, x, dict(BASE, notes=v))[use] for v in (1, 0))
        return float((on - off).min()), float(on.min())
    r = np.array(list(pool.map(cost, jobs)))
    return {"alone_worst": float(r[:, 0].min()), "alone_median": float(np.median(r[:, 0])), "total_worst": float(r[:, 1].min()),
            "recurring_worst": float(r[-9:, 0].min())}


def catch(run, pool):
    out = {}
    for name, (notes, slope, decay) in RANGES.items():
        x = PR.melody(notes, 10, slope, decay, 1)
        clean = change(run, x, BASE)
        def one(hz):
            b = int(np.argmin(np.abs(PR.CENTRES - hz)))
            return float(change(run, S.add_resonance(x, FS, hz, 10, 10), BASE)[b] - clean[b])
        out[name] = list(pool.map(one, (165, 280, 420, 900)))
    return out


def buildup(run):
    """Notes of 0.4 s; only two of eight pitches have a partial at 700 Hz (175 Hz x4, 350 Hz x2)."""
    rng = np.random.default_rng(3)
    notes = [175.0, 233.1, 261.6, 293.7, 350.0, 392.0, 440.0, 493.9]
    seq = [notes[i] for i in rng.integers(0, 8, 40)]
    step = int(0.4 * FS)
    x = np.zeros(step * (len(seq) + 2))
    starts = []
    for i, f0 in enumerate(seq):
        t = np.arange(step) / FS
        k = np.arange(1, int(16000 / f0))
        note = sum(10 ** (-7 * np.log2(h) / 20) * np.sin(2 * np.pi * f0 * h * t + h) for h in k) * np.exp(-t / 0.6)
        note *= np.minimum(1, t / 0.004) * np.minimum(1, (step / FS - t) / 0.02)
        x[i * step:(i + 1) * step] += 0.05 * note
        starts.append((i * step, f0))
    xr = S.add_resonance(x, FS, 700.0, 10, 12)
    st = dict(BASE, selectivity=0.75)
    y, yc = run(xr, st), run(x, st)

    def level(sig, a, b):
        seg = sig[a:b] * np.hanning(b - a)
        sp = np.abs(np.fft.rfft(seg)) ** 2
        f = np.fft.rfftfreq(b - a, 1 / FS)
        return 10 * np.log10(sp[(f > 680) & (f < 720)].sum() + 1e-30)
    cuts = []
    for a, f0 in starts:
        if f0 in (175.0, 350.0):
            b = a + int(0.15 * FS)
            cuts.append((level(y, a, b) - level(xr, a, b)) - (level(yc, a, b) - level(x, a, b)))
    return [round(c, 2) for c in cuts[:8]], round(float(np.mean(cuts[-4:])), 2)


def main() -> None:
    what = sys.argv[1:] or ["home", "catch", "buildup"]
    runs = {"current": renderer(None)}
    if os.environ.get("SPECTRAIR_RENDER_OLD"):
        runs = {"previous": renderer(os.environ["SPECTRAIR_RENDER_OLD"]), **runs}
    with ThreadPoolExecutor(8) as pool:
        for name, run in runs.items():
            print(f"== {name}")
            if "home" in what:
                print("  home:", {k: round(v, 2) for k, v in home(run, pool).items()})
            if "catch" in what:
                print("  catch (165/280/420/900 Hz):", {k: [round(v, 2) for v in vs] for k, vs in catch(run, pool).items()})
            if "buildup" in what:
                first, settled = buildup(run)
                print(f"  buildup, first occurrences: {first}, settled {settled}")


if __name__ == "__main__":
    main()

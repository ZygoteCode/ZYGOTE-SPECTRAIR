"""Song profile (v0.3): what it changes, against the evidence gathered on the fly.

  first     cut at a fixed resonance in the first moments after playback starts, as a share of the settled cut
  start     the same passage played from its beginning and from five seconds before: difference of the applied cuts
  voices    harm and net catch on real voices, the profile learned from OTHER recordings of the same person with the
            same resonance (VocalSet, PTDB-TUG); conventions as in v02_voices.py

usage: v03_song_profile.py [first|start|voices ...] [--set dev|held|all]
"""
from __future__ import annotations

import os
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
import v02_presets as PR  # noqa: E402
import v02_voices as VO  # noqa: E402
from zsp import signals as S  # noqa: E402
from zsp.evaluate import band_levels_db  # noqa: E402
from zsp.render import render  # noqa: E402

FS = 48000.0
WORKERS = max(4, (os.cpu_count() or 4) * 3 // 4)


def pmap(f, items):
    with ThreadPoolExecutor(WORKERS) as pool:
        return list(pool.map(f, items))


def gliding(f0: float, octaves: float, rate: float, seconds: float, partials: int = 80) -> np.ndarray:
    t = np.arange(int(seconds * FS)) / FS
    f = f0 * 2 ** (octaves * np.sin(2 * np.pi * rate * t))
    phase = 2 * np.pi * np.cumsum(f) / FS
    return 0.12 * sum(np.sin(h * phase) / h for h in range(1, partials) if h * f0 * 2 ** octaves < 20000)


def cut_over_time(x, settings, hz, song=None, half_width=1):
    """Applied cut (dB) around hz per frame, and the time of each frame relative to the aligned audio."""
    r = render(x, FS, settings, curves=True, song=song)
    n = r.curves.shape[1] // 2
    k = int(round(hz / (FS / r.fft_size)))
    # Frame m ends at sample (m + 1) hop; what it changes is centred half a window earlier.
    t = ((np.arange(len(r.curves)) + 1) * r.hop - r.fft_size / 2) / FS
    return r.curves[:, k - half_width:k + half_width + 1].max(axis=1), t


def materials():
    guitar = PR.melody([110, 123.5, 146.8, 164.8, 174.6, 196, 220, 246.9, 293.7], 16, -7, 0.5, seed=3)
    bass = PR.melody([41.2, 49, 55, 61.7, 73.4, 82.4, 98], 16, -6, 0.8, seed=4)
    out = [("gliding tone, 3.2 kHz", gliding(150, 0.15, 0.4, 16), 3200, {"mode": "hybrid"}),
           ("plucked line, 900 Hz", guitar, 900, {"mode": "instrument"}),
           ("plucked line, 165 Hz, Selectivity 75 %", guitar, 165, {"mode": "instrument", "selectivity": 0.75, "low": 60}),
           ("bass line, 220 Hz", bass, 220, {"mode": "instrument", "low": 60}),
           ("pink noise, 3 kHz", S.pink_noise(16.0, FS, seed=3), 3000, {"mode": "control"}),
           ("synthetic voice, 3.5 kHz", S.voice_like(16.0, FS, seed=5).audio[: int(16 * FS)], 3500, {"mode": "vocal"})]
    return [(n, S.add_resonance(x, FS, hz, 12, 12), hz, st) for n, x, hz, st in out]


def section_first():
    windows = [(0.0, 0.1), (0.1, 0.25), (0.25, 0.5), (0.5, 1.0), (1.0, 2.0)]
    print("\ncut at the resonance after playback starts, share of the settled cut (8-15 s)")
    print(f"{'':42s}{'':10s}" + "".join(f"{f'{a}-{b} s':>12s}" for a, b in windows) + f"{'settled dB':>12s}")
    rows = {}

    def one(job):
        (name, x, hz, st), known = job
        c, t = cut_over_time(x, st, hz, song=x if known else None)
        settled = c[(t > 8) & (t < 15)].mean()
        return name, known, [c[(t >= a) & (t < b)].mean() / max(settled, 1e-6) for a, b in windows], settled

    for name, known, shares, settled in pmap(one, [(m, k) for m in materials() for k in (False, True)]):
        rows[(name, known)] = (shares, settled)
        print(f"{name:42s}{'profile' if known else 'v0.2 way':10s}" + "".join(f"{100 * s:11.0f}%" for s in shares) + f"{-settled:12.2f}")
    return rows


def section_start():
    windows = [(0.0, 0.1), (0.1, 0.25), (0.25, 0.5), (0.5, 1.0), (1.0, 2.0), (2.0, 5.0)]
    print("\nsame passage, playback started at its beginning or 5 s earlier: mean / largest difference of the cut (dB) at any frequency")
    print(f"{'':42s}{'':10s}" + "".join(f"{f'{a}-{b} s':>14s}" for a, b in windows))
    hop = 512
    shift = 5 * 48000 // hop * hop      # the same frames in both runs

    def one(job):
        (name, x, hz, st), known = job
        song = x if known else None
        whole, late = render(x, FS, st, curves=True, song=song), render(x[shift:], FS, st, curves=True, song=song)
        n = whole.curves.shape[1] // 2
        a, b = whole.curves[shift // hop:, :n], late.curves[:, :n]
        m = min(len(a), len(b))
        d = np.abs(a[:m] - b[:m])
        t = ((np.arange(m) + 1) * hop - whole.fft_size / 2) / FS
        return name, known, [(d[(t >= p) & (t < q)].max(axis=1).mean(), d[(t >= p) & (t < q)].max()) for p, q in windows]

    rows = {}
    for name, known, v in pmap(one, [(m, k) for m in materials() for k in (False, True)]):
        rows[(name, known)] = v
        print(f"{name:42s}{'profile' if known else 'v0.2 way':10s}" + "".join(f"{f'{a:.2f} / {b:.2f}':>14s}" for a, b in v))
    return rows


def people(which: str):
    """(set, group, name, test signal, other recordings of the same person)"""
    out = []
    for part in ("dev", "held") if which == "all" else (which,):
        for s in VO.SINGERS[part]:
            styles = {k: [VO.vocalset(s, k, 25.0, i) for i in range(3)] for k in ("straight", "vibrato")}
            if styles["straight"][0] is None:
                continue
            spoken = VO.vocalset(s, "spoken", 25.0)
            for group, style in (("sung, straight", "straight"), ("sung, vibrato", "vibrato")):
                # The first excerpt is the test, the other two songs (in both styles) are what the profile hears.
                others = [x for k in styles for x in styles[k][1:]]
                out.append((part, group, s, VO.tile(styles[style][0], VO.LENGTH), np.concatenate(others)))
            out.append((part, "spoken", s, VO.tile(spoken, VO.LENGTH), np.concatenate(styles["straight"])))
    return out


def section_voices(which="dev", settings=None, quiet=False):
    mat = people(which)
    st = {"mode": "vocal", **(settings or {})}
    jobs = [(i, hz, known) for i in range(len(mat)) for hz in (0, *VO.FREQS) for known in (False, True)]

    def one(job):
        i, hz, known = job
        x, song = mat[i][3], mat[i][4]
        if hz:
            x, song = S.add_resonance(x, FS, hz, 10, 12), S.add_resonance(song, FS, hz, 10, 12)
        y = render(x, FS, st, song=song if known else None).aligned()[0]
        a = int(VO.START * FS)
        return band_levels_db(y[a:], FS, VO.EDGES) - band_levels_db(x[a:], FS, VO.EDGES)

    changes = dict(zip(jobs, pmap(one, jobs)))
    at = [int(np.argmin(np.abs(VO.CENTRES - hz))) for hz in VO.FREQS]
    out = {}
    for known in (False, True):
        rows = []
        for i in range(len(mat)):
            clean = changes[(i, 0, known)]
            rows.append({"harm": float(clean.min()), "low": float(clean[(VO.CENTRES > 200) & (VO.CENTRES < 3000)].min()), "median": float(np.median(clean)),
                         "where": 0.0, "net": [float(changes[(i, hz, known)][b] - clean[b]) for hz, b in zip(VO.FREQS, at)]})
        for g in ("spoken", "sung, straight", "sung, vibrato"):
            out[(g, known)] = VO.summary(mat, rows, g)
    if not quiet:
        print(f"\n{which}: harm, harm 0.2-3 kHz | net catch: mean ({'/'.join(map(str, VO.FREQS))} Hz)")
        for known in (False, True):
            line = f"{'profile' if known else 'v0.2 way':10s}"
            for g in ("spoken", "sung, straight", "sung, vibrato"):
                r = out[(g, known)]
                line += f"  {r['harm']:+5.2f} {r['low']:+5.2f} | {np.mean(r['net']):+5.2f} (" + "/".join(f"{-v:.1f}" for v in r["net"]) + ")"
            print(line)
    return out


if __name__ == "__main__":
    args = sys.argv[1:]
    which = "dev"
    if "--set" in args:
        i = args.index("--set")
        which = args[i + 1]
        del args[i:i + 2]
    t0 = time.time()
    for name in args or ["first", "start", "voices"]:
        {"first": section_first, "start": section_start, "voices": lambda: section_voices(which)}[name]()
    print(f"{time.time() - t0:.0f} s")

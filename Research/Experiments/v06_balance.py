"""Restore: the long-term balance above the cut (mean power, what a spectrum analyser shows) and what it does just BELOW the cut,
where the recording still is, against the full recording.

v06_restore.py judges moment by moment, in dB, above the cut only; this is the other view: loud moments weigh most, and new sound
on top of what is still there counts as a fault. Per recording, from three seconds on:

  above   level from the cut to an octave above it (at most 16 kHz) minus that of the full recording
  below   the same from 0.82 to 0.97 of the cut: 0 is right; "buried": more than 6 dB too loud
  missed  the end of the band was never found (left out of the two others)

usage: v06_balance.py [--set fit,dev|held] [--cuts 4,8] name=algorithm[@renderer] ...
       v06_balance.py --jumps   how much louder than right below it the sound above a frequency is in the full "fit" and "dev"
                                recordings, over seconds: where the ceiling of LostBand.h (kMostJumpDb) comes from
"""
from __future__ import annotations

import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp.render import render  # noqa: E402
import v06_material as M  # noqa: E402
import v06_restore as R  # noqa: E402

FS = 48000


def jumps() -> None:
    clips = M.load("fit") + M.load("dev")
    f = np.fft.rfftfreq(4096, 1 / FS)

    def spectrum(c):
        frames = np.lib.stride_tricks.sliding_window_view(c[2].astype(float)[3 * FS:], 4096)[::2048] * np.hanning(4096)
        return (np.abs(np.fft.rfft(frames, axis=1)) ** 2).mean(axis=0)

    with ThreadPoolExecutor(6) as pool:
        spectra = list(pool.map(spectrum, clips))
    density = lambda p, lo, hi: 10 * np.log10(p[(f >= lo) & (f < hi)].mean() + 1e-30)
    print(f"{len(clips)} full recordings: density of each third of an octave above a cut minus that right below it, dB; percentiles 50 / 95 / 99")
    for cut in (3750, 4000, 4250, 4500, 5000, 6000, 8000, 11000):
        near = (0.87, 0.97) if cut < 7000 else (0.80, 0.87)
        bands = [j for j in range(5) if cut * 2 ** (j / 3) < 17000]
        d = np.array([[density(p, cut * 2 ** (j / 3), min(20000, cut * 2 ** ((j + 1) / 3))) - density(p, near[0] * cut, near[1] * cut) for j in bands] for p in spectra])
        print(f"{cut:6d} Hz  " + "   ".join(" ".join(f"{v:+4.0f}" for v in np.percentile(d[:, j], (50, 95, 99))) for j in range(d.shape[1])))


def main() -> None:
    args, parts, cuts, runs = sys.argv[1:], ["dev"], [4, 8], []
    while args:
        if args[0] == "--set":
            parts, args = args[1].split(","), args[2:]
        elif args[0] == "--cuts":
            cuts, args = [float(v) for v in args[1].split(",")], args[2:]
        else:
            name, rest = args[0].split("=", 1)
            algorithm, _, exe = rest.partition("@")
            runs.append((name, int(algorithm), exe or None))
            args = args[1:]
    clips = [c for p in parts for c in M.load(p)]
    print(f"{'+'.join(parts)}, {len(clips)} recordings: level minus the full recording's, dB; median (half of the recordings between), mean size of the error")
    for cut in (1000 * c for c in cuts):
        areas = ((1.06 * cut, min(2.0 * cut, 16000.0)), (0.82 * cut, 0.97 * cut))

        def one(c):
            x = c[2].astype(float)
            y = R.brickwall(x, cut)
            level = lambda z: np.array([M.level_db(z[3 * FS:], *a) for a in areas])
            return [level(render(y, FS, {"restore": 1, "mode": "enhance", "algorithm": a}, renderer=e).aligned()[0]) - level(x) for _, a, e in runs]

        with ThreadPoolExecutor(6) as pool:
            d = np.array(list(pool.map(one, clips)))
        for g in M.GROUPS + ("all",):
            m = np.array([g in (c[0], "all") for c in clips])
            for i, (name, *_) in enumerate(runs):
                v, found = d[m, i], d[m, i, 0] > -40.0
                a, b = v[found, 0], v[found, 1]
                print(f"{cut / 1000:4.0f} k  {g:7s}{name:8s} above {np.median(a):+5.1f} ({np.quantile(a, 0.25):+5.1f} to {np.quantile(a, 0.75):+5.1f}) {np.abs(a).mean():5.1f}"
                      f"   below {np.median(b):+5.1f} {np.abs(b).mean():5.1f}, buried {int((b > 6).sum()):2d}   missed {int((~found).sum())} of {m.sum()}")


if __name__ == "__main__":
    jumps() if "--jumps" in sys.argv else main()

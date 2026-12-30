"""What a user band placed right on a resonance does, against the default settings and against turning everything up.

A resonance of +10 dB (Q 12) is added at 700, 1500, 3000 and 6000 Hz to voices of people no constant comes from. All values are
changes of level over an ERB, dB, from four seconds on:

  catch      at the resonance
  clean      at the same place of the same recording without the resonance (what the band does when it is wrong)
  elsewhere  the deepest cut more than half an octave away from it

LEARN sets such bands (Sensitivity 4 to 12 dB, Depth 100 to 200 %, by belief) where it is sure enough.

usage: v06_bands.py [--set dev|held] [--each 3]
"""
from __future__ import annotations

import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp import signals as S  # noqa: E402
from zsp.render import render  # noqa: E402
import v02_voices as V  # noqa: E402
import v06_material as M  # noqa: E402

FS = 48000.0
FREQS = (700, 1500, 3000, 6000)
SETTINGS = {"default settings": {},
            "Depth 100 %, Deep Range": {"depth": 1, "deep": 1},
            "band, Sensitivity 0 dB, Depth 200 %": {"band1.hz": "F", "band1.sens": 0, "band1.depth": 2, "band1.width": 0.5},
            "band, Sensitivity +8 dB, Depth 200 %": {"band1.hz": "F", "band1.sens": 8, "band1.depth": 2, "band1.width": 0.5},
            "band, Sensitivity +12 dB, Depth 200 %": {"band1.hz": "F", "band1.sens": 12, "band1.depth": 2, "band1.width": 0.5}}


def main() -> None:
    args = dict(zip(sys.argv[1::2], sys.argv[2::2]))
    which, each = args.get("--set", "dev"), int(args.get("--each", 3))
    clips = [c for g in ("read", "sung") for c in [k for k in M.load(which, (g,))][::each]]

    def level(x: np.ndarray) -> np.ndarray:
        return V.band_levels_db(x[int(4 * FS):], FS, V.EDGES)

    def one(job: tuple[str, int, int]) -> tuple[float, float, float]:
        name, i, hz = job
        x = clips[i][2].astype(float)
        settings = {"mode": "vocal", **{k: (hz if v == "F" else v) for k, v in SETTINGS[name].items()}}
        r = S.add_resonance(x, FS, hz, 10, 12)
        clean = level(render(x, FS, settings).aligned()[0]) - level(x)
        added = level(render(r, FS, settings).aligned()[0]) - level(r)
        k = int(np.argmin(np.abs(V.CENTRES - hz)))
        away = np.abs(np.log2(V.CENTRES / hz)) > 0.5
        return float(added[k]), float(clean[k]), float(added[away].min())

    jobs = [(n, i, f) for n in SETTINGS for i in range(len(clips)) for f in FREQS]
    with ThreadPoolExecutor(4) as pool:
        out = dict(zip(jobs, pool.map(one, jobs)))
    print(f"{which}: {len(clips)} voices, +10 dB (Q 12) at {'/'.join(map(str, FREQS))} Hz; change of level, dB")
    print(f"{'':40s}{'catch':>8s}{'(at each frequency)':>28s}{'clean':>8s}{'elsewhere':>11s}")
    for n in SETTINGS:
        v = np.array([[out[(n, i, f)] for f in FREQS] for i in range(len(clips))])
        each_hz = "/".join(f"{a:.1f}" for a in v[..., 0].mean(axis=0))
        print(f"{n:40s}{v[..., 0].mean():8.2f}{each_hz:>28s}{v[..., 1].mean():8.2f}{v[..., 2].mean():11.2f}")


if __name__ == "__main__":
    main()

"""The knobs LEARN sets by rules (De-Ess, air, Restore), on recordings as they are and with a known fault:

  as it is        nothing should be proposed that the recording does not need
  loud consonants 4-11 kHz raised by 8 dB (a shelf of an over-bright microphone or EQ): De-Ess
  ends at 8 kHz   brick wall: Restore, and no air on top of nothing
  dark with hiss  highs taken off by 12 dB per octave from 2 kHz, pink noise 50 dB below the loud passages: no air

usage: v06_knobs.py [--set dev|held] [--each 5]
"""
from __future__ import annotations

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


def advice(x: np.ndarray) -> dict:
    """The line "others" of --learn-rules: what LEARN sets besides the resonance control (no search)."""
    with tempfile.TemporaryDirectory() as d:
        wavfile.write(Path(d) / "in.wav", FS, x.astype(np.float32))
        out = subprocess.run([str(exe()), "--in", str(Path(d) / "in.wav"), "--out", "-", "--learn-rules", "12"], check=True, capture_output=True, text=True).stdout
    line = next(q for q in out.splitlines() if q.startswith("others"))
    return {k: float(v) for k, v in (p.split("=") for p in line.split()[1:])}


def bright(x):
    b, a = sps.butter(2, (4000, 11000), "band", fs=FS)
    return x + 1.5 * sps.lfilter(b, a, x)


def hissy(x):
    b, a = sps.butter(2, 2000, fs=FS)
    n = np.random.default_rng(1).normal(size=len(x))
    n = sps.lfilter([0.049922, -0.095993, 0.050612, -0.004408], [1, -2.494956, 2.017265, -0.522189], n)
    loud = np.sqrt(np.quantile(sps.lfilter(np.ones(960) / 960, [1], x ** 2), 0.95))
    return sps.lfilter(b, a, x) + n / n.std() * loud * 10 ** (-50 / 20)


def main():
    args = sys.argv[1:]
    part = args[args.index("--set") + 1] if "--set" in args else "dev"
    each = int(args[args.index("--each") + 1]) if "--each" in args else 99
    clips = [c for g in M.GROUPS for c in [q for q in M.load(part) if q[0] == g][:each]]
    print(f"{part}: share of the recordings that get each knob (mean setting of those), and cutoffs found")
    print(f"{'':18s}{'':8s}{'n':>3s}{'De-Ess':>14s}{'High Air':>14s}{'Restore':>14s}{'consonants (dB over usual)':>28s}")
    for name, change in (("as it is", lambda x: x), ("loud consonants", bright), ("ends at 8 kHz", lambda x: R.brickwall(x, 8000)), ("dark with hiss", hissy)):
        with ThreadPoolExecutor(5) as pool:
            out = list(pool.map(lambda c: advice(change(c[2].astype(float))), clips))
        for g in M.GROUPS:
            o = [q for q, c in zip(out, clips) if c[0] == g]
            if not o:
                continue
            cell = lambda k: (lambda v: f"{100 * len(v) / len(o):.0f}% ({np.mean(v):.2f})" if v else "0%")([q[k] for q in o if q[k] > 0])
            print(f"{name:18s}{g:8s}{len(o):3d}{cell('deess'):>14s}{cell('highair'):>14s}{cell('restore'):>14s}{np.mean([q['over'] for q in o]):28.1f}")


if __name__ == "__main__":
    main()

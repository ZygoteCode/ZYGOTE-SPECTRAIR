"""Musical-noise indicators of the resonance control (v0.2), per quality mode and setting.

  noise   ln(kurt_out / kurt_in) of white noise through gains that the programme drives from the sidechain (Key)
  shape   Torcoli's Delta-kurt-PI on the programme, minus the same measure for a static EQ with the average curve
  cut     mean applied reduction (dB, power-weighted): compare settings only at a similar cut

  python Research/Experiments/v02_musical_noise.py [--set key=value ...] [--quality eco,lowlatency,balanced,hq,ultra]
"""
from __future__ import annotations

import argparse
import os
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Research" / "Python"))
sys.path.insert(0, str(ROOT / "Research" / "Experiments"))
from v02_regression import drum_ring, load_voices  # noqa: E402
from zsp import musical_noise as MN  # noqa: E402
from zsp import signals as S  # noqa: E402
from zsp.render import render  # noqa: E402

FS = 48000.0


def programmes(seconds: float):
    n = int(seconds * FS)
    out = {
        "pink noise": S.pink_noise(seconds, FS, seed=21),
        "cymbal-like noise": S.add_resonance(S.white_noise(seconds, FS, seed=22, rms_db=-24), FS, 6500, 6, 2),
        "synthetic voice": S.voice_like(seconds, FS, seed=11).audio[:n],
        "drums with ring": np.tile(drum_ring()[0], 1 + int(seconds // 6))[:n],
    }
    for name, x in load_voices(seconds):
        if name in ("spoken female1", "sung female4", "sung male5"):
            out[f"real voice, {name}"] = x
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--set", action="append", default=[])
    ap.add_argument("--quality", default="balanced")
    ap.add_argument("--seconds", type=float, default=12.0)
    a = ap.parse_args()
    extra = dict(kv.split("=", 1) for kv in a.set)
    t0 = time.time()
    progs = programmes(a.seconds)
    noise = S.white_noise(a.seconds, FS, seed=77, rms_db=-20)
    settings = {"default": {}, "strong": {"depth": 1, "sensitivity": 0.8}}
    jobs = []
    for q in a.quality.split(","):
        for tag, st in settings.items():
            for name, x in progs.items():
                jobs.append((q, tag, name, x, {"mode": "control", "quality": q, **st, **extra}))

    def one(job):
        q, tag, name, x, st = job
        x = x[: len(noise)]
        r = render(noise[: len(x)], FS, {**st, "sc": "key"}, sidechain=x)
        ratio = MN.log_kurtosis_ratio(noise[: len(x)], r.aligned()[0], FS)
        d = render(x, FS, st, curves=True)
        y = d.aligned()[0]
        shape = MN.delta_kurt_pi(x, y, FS)
        control = MN.delta_kurt_pi(x, MN.static_control(x, d.curves, FS, d.fft_size), FS)
        return ratio, shape, control, float(np.mean(d.column("mean_reduction_db")))

    with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as pool:
        res = list(pool.map(one, jobs))
    print("self test:", {k: round(v, 3) for k, v in MN.self_test().items()})
    print(f"{'quality':10s} {'setting':8s} {'programme':22s}  noise   shape  static   excess  mean cut dB")
    for (q, tag, name, _, _), (ratio, shape, control, cut) in zip(jobs, res):
        print(f"{q:10s} {tag:8s} {name:22s} {ratio:+6.3f}  {shape:6.3f}  {control:6.3f}   {shape - control:+6.3f}  {cut:6.2f}")
    for tag in settings:
        sel = [r for j, r in zip(jobs, res) if j[1] == tag]
        print(f"{'mean':10s} {tag:8s} {'':22s} {np.mean([r[0] for r in sel]):+6.3f}  {'':6s}  {'':6s}   {np.mean([r[1] - r[2] for r in sel]):+6.3f}  {np.mean([r[3] for r in sel]):6.2f}")
    print(f"{len(jobs)} cases in {time.time() - t0:.0f} s")


if __name__ == "__main__":
    main()

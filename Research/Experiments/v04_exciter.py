"""Aliasing and strength of the harmonic generator, previous release against the current build (v0.4, item 13).

  ANMR        A-weighted noise-to-mask ratio of what is not a harmonic of the tone (Kahles et al. 2019: below -10 dB the
              aliasing is taken as inaudible), sine of 0.5, Harmonic Density 100 %, Mode Spectral Enhance
  strength    level of what the generator adds to a synthetic voice above 5 kHz (output minus input, dB re input), Density
              100 %, Excitation 70 %: the effect must stay
  rnonlin     Rnonlin of the voice (1 = no perceptible distortion)

usage: v04_exciter.py        (SPECTRAIR_RENDER_OLD: previous renderer; SPECTRAIR_RENDER or the build: current)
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
from zsp import perceptual as P  # noqa: E402
from zsp import signals as S  # noqa: E402
from zsp.render import render  # noqa: E402

NOTES = (3520.0, 4186.0, 5587.7, 7040.0, 9397.3, 11175.3, 14080.0)
ST = {"mode": "enhance", "density": 1.0, "excitation": 1.0}


def with_renderer(exe: str, f):
    before = os.environ.get("SPECTRAIR_RENDER")
    os.environ["SPECTRAIR_RENDER"] = exe
    try:
        return f()
    finally:
        if before is None:
            del os.environ["SPECTRAIR_RENDER"]
        else:
            os.environ["SPECTRAIR_RENDER"] = before


def measure() -> dict:
    def anmr(a):
        f0, exc, fs = a
        y = render(S.sine(f0, 2.2, fs, amp=0.5), fs, dict(ST, excitation=exc)).aligned()[0]
        return P.anmr_db(y[: int(2.0 * fs)], fs, f0)
    jobs = [(f, e, fs) for fs in (44100.0, 48000.0) for e in (0.5, 1.0) for f in NOTES]
    with ThreadPoolExecutor(8) as pool:
        values = list(pool.map(anmr, jobs))
    v = S.voice_like(4.0, 44100.0, seed=2).audio
    y = render(v, 44100.0, dict(ST, excitation=0.7)).aligned()[0]
    f = np.fft.rfftfreq(len(v), 1 / 44100.0)
    hi = f > 5000
    add = np.abs(np.fft.rfft(y - v)) ** 2
    ref = np.abs(np.fft.rfft(v)) ** 2
    strength = 10 * np.log10(add[hi].sum() / ref[hi].sum())
    return {"anmr": dict(zip(jobs, values)), "strength": float(strength), "rnonlin": float(P.rnonlin(v, y, 44100.0))}


def main() -> None:
    old = os.environ.get("SPECTRAIR_RENDER_OLD")
    new = os.environ.get("SPECTRAIR_RENDER", str(ROOT / "build" / "release" / "Tools" / "spectrair_render.exe"))
    runs = {"previous": with_renderer(old, measure) if old else None, "current": with_renderer(new, measure)}
    print("ANMR (dB), sine 0.5, Harmonic Density 100 %:")
    print("| Renderer | Setting | " + " | ".join(f"{f / 1000:.1f} kHz" for f in NOTES) + " |")
    for name, r in runs.items():
        if r is None:
            continue
        for fs in (44100.0, 48000.0):
            for e in (0.5, 1.0):
                print(f"| {name} | {fs / 1000:g} kHz, Excitation {e * 100:.0f} % | " + " | ".join(f"{r['anmr'][(f, e, fs)]:+.0f}" for f in NOTES) + " |")
    for name, r in runs.items():
        if r is not None:
            print(f"{name}: added above 5 kHz on a voice {r['strength']:+.2f} dB re input, Rnonlin {r['rnonlin']:.3f}")


if __name__ == "__main__":
    main()

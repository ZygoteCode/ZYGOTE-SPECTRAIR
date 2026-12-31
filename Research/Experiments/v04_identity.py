"""Bit-identity against a previous build: every quality mode and the features around it, mono and stereo.

For changes that must not change the sound (surround, instances that talk, speed-ups): the renderer of the previous
release (SPECTRAIR_RENDER_OLD, e.g. built from the v0.3.0 tag) and the current one (SPECTRAIR_RENDER or the build)
render the same cases, the current one with the learned voice detector off (new in v0.4), and the outputs are compared
sample by sample. Prints the largest difference of each case;
exit code 1 if any case differs by more than --tolerance (default 0: bit for bit).

usage: v04_identity.py [--tolerance 0] [--only substring] [--drop restore,restorehz] [--list]
--drop: settings left out on both sides (v0.6 equals v0.5 wherever Restore is off).
"""
from __future__ import annotations

import json
import os
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal as sps

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp import signals as S  # noqa: E402
from zsp.render import render  # noqa: E402

# Settings the current renderer needs to reproduce the previous release (SPECTRAIR_IDENTITY_NEW, JSON): against v0.3
# {"learned": 0} (the default), against v0.4 {"algorithm": 4}, against v0.5 {"algorithm": 5}. SPECTRAIR_IDENTITY_OLD: the same
# for the previous one (v0.5 rendering with its own Algorithm v0.4: {"algorithm": 4}).
NEW_EXTRA = json.loads(os.environ.get("SPECTRAIR_IDENTITY_NEW", '{"learned": 0}'))
OLD_EXTRA = json.loads(os.environ.get("SPECTRAIR_IDENTITY_OLD", "{}"))
DROP = sys.argv[sys.argv.index("--drop") + 1].split(",") if "--drop" in sys.argv else []
FS = 48000.0


def material() -> dict[str, np.ndarray]:
    voice = S.voice_like(6.0, FS, seed=3).audio
    voice = S.add_resonance(voice, FS, 3150, 9, 10)
    drums = S.drum_loop(6.0, FS, seed=2).audio
    noise = S.pink_noise(6.0, FS, seed=5, rms_db=-24)
    left = voice + 0.3 * drums
    right = 0.8 * voice + 0.35 * np.roll(drums, 480) + noise
    # A recording that ends at 10 kHz (v0.6: Restore has a generation of its own for each algorithm).
    ends = sps.firwin(1023, 10000.0, window=("kaiser", 9.0), fs=FS)
    cut = np.stack([np.convolve(c, ends, "same") for c in (left, right)])
    return {"mono": voice[None, :], "stereo": np.stack([left, right]), "drums": np.stack([drums, drums]), "cut": cut}


def cases() -> list[tuple[str, str, dict, dict]]:
    """(name, material, settings, extra render arguments)"""
    out = []
    for q in ("eco", "lowlatency", "balanced", "hq", "ultra", "zero"):
        out.append((f"{q} mono", "mono", {"quality": q}, {}))
        out.append((f"{q} stereo", "stereo", {"quality": q}, {}))
    full = {"depth": 0.8, "midair": 0.5, "highair": 0.6, "density": 0.5, "restore": 0.4, "deess": 0.5}
    out += [
        ("balanced stereo, air and harmonics", "stereo", full, {}),
        ("zero-latency stereo, air and harmonics", "stereo", full | {"quality": "zero"}, {}),
        ("balanced mid/side", "stereo", {"stereo": "ms", "msdepth": 0.4, "msair": -0.3, "highair": 0.5}, {}),
        ("balanced link 40 %", "stereo", {"link": 0.4}, {}),
        ("zero-latency link 40 %", "stereo", {"link": 0.4, "quality": "zero"}, {}),
        ("ultra selectivity 80 %, rings", "drums", {"quality": "ultra", "selectivity": 0.8}, {}),
        ("balanced limiter and gain match", "stereo", {"limiter": 2, "gainmatch": 1, "output": 3.0}, {}),
        ("balanced restore", "cut", {"restore": 1.0, "highair": 0.3}, {}),
        ("eco restore from 9 kHz", "cut", {"restore": 0.7, "restorehz": 9000, "quality": "eco"}, {}),
        ("zero-latency restore", "cut", {"restore": 1.0, "quality": "zero"}, {}),
        ("balanced delta", "stereo", {"monitor": "delta"}, {}),
        ("balanced reduction only", "stereo", {"monitor": "reduction"}, {}),
        ("balanced enhancement only", "stereo", full | {"monitor": "enhancement"}, {}),
        ("balanced sidechain key", "stereo", {"sc": "key"}, {"sidechain": True}),
        ("balanced sidechain unmask", "stereo", {"sc": "unmask", "scamount": 0.8}, {"sidechain": True}),
        ("balanced song profile", "stereo", {}, {"song": True}),
        ("zero-latency song profile", "stereo", {"quality": "zero"}, {"song": True}),
        ("balanced reference match", "stereo", {}, {"reference": True}),
        ("hybrid vocal integrity", "mono", {"mode": "vocal"}, {}),
        ("44.1 kHz balanced", "stereo", {}, {"fs": 44100.0}),
        ("96 kHz balanced", "stereo", {}, {"fs": 96000.0}),
    ]
    return out


def one(case, mats, old: str, new: str) -> tuple[str, float, str]:
    name, mat, settings, extra = case
    x = mats[mat]
    fs = extra.get("fs", FS)
    kwargs = {}
    if extra.get("sidechain"):
        kwargs["sidechain"] = np.roll(mats["drums"], 2400, axis=1)
    if extra.get("song"):
        kwargs["song"] = x
    if extra.get("reference"):
        kwargs["reference"] = mats["drums"]
    outs = []
    for exe in (old, new):
        st = {**(OLD_EXTRA if exe == old else NEW_EXTRA), **{k: v for k, v in settings.items() if k not in DROP}}
        try:
            outs.append(render(x, fs, st, renderer=exe, **kwargs).aligned())
        except Exception as e:  # noqa: BLE001
            return name, float("inf"), f"error: {e}"
    a, b = outs
    if a.shape != b.shape:
        return name, float("inf"), f"shapes {a.shape} {b.shape}"
    return name, float(np.max(np.abs(a - b))), ""


def main() -> None:
    args = sys.argv[1:]
    tol = float(args[args.index("--tolerance") + 1]) if "--tolerance" in args else 0.0
    only = args[args.index("--only") + 1] if "--only" in args else ""
    old = os.environ.get("SPECTRAIR_RENDER_OLD")
    new = os.environ.get("SPECTRAIR_RENDER", str(ROOT / "build" / "release" / "Tools" / "spectrair_render.exe"))
    if "--list" in args:
        for c in cases():
            print(c[0])
        return
    if not old:
        raise SystemExit("set SPECTRAIR_RENDER_OLD to the renderer of the previous release")
    mats = material()
    todo = [c for c in cases() if only in c[0]]
    # One renderer process per call; the environment variable is per process, so run the cases one after the other
    # inside each worker thread with a lock-free copy of the paths.
    worst = 0.0
    failed = []
    with ThreadPoolExecutor(1) as pool:
        for name, diff, note in pool.map(lambda c: one(c, mats, old, new), todo):
            worst = max(worst, diff)
            flag = "" if diff <= tol else "  <-- DIFFERS"
            print(f"{name:45s} max |diff| {diff:.3g} {note}{flag}", flush=True)
            if diff > tol:
                failed.append(name)
    print(f"{len(todo)} cases, {len(failed)} differ (tolerance {tol})")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()

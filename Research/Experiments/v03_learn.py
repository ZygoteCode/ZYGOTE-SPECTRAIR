"""LEARN on one recording, judged on another of the same person: do its proposals do better than the settings it
started from?

For every singer (VocalSet, sung straight: excerpt 0 to learn, excerpt 1 to judge) and reader (PTDB-TUG: sentences 2-4 to
learn, 5-7 to judge), LEARN runs on 8 s of the first recording; the settings it started from and its three proposals are
then measured on the second one with the method of v02_voices.py (worst ERB band of the clean recording; net catch of an
added +10 dB Q12 resonance at 400 to 6000 Hz). Both sets of people; none was used to set the rules of LEARN.

usage: v03_learn.py [mode]      (vocal by default)
"""
from __future__ import annotations

import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp.render import exe  # noqa: E402
import v02_voices as V  # noqa: E402

FS = 48000.0
KINDS = ("current", "light", "natural", "firm")


def learn(x: np.ndarray, mode: str) -> dict:
    with tempfile.TemporaryDirectory() as d:
        wavfile.write(Path(d) / "in.wav", int(FS), x.astype(np.float32))
        r = subprocess.run([str(exe()), "--in", str(Path(d) / "in.wav"), "--out", str(Path(d) / "o.wav"), "--learn", "8", "--set", f"mode={mode}"],
                           capture_output=True, text=True, check=True)
    out = {}
    for line in r.stdout.splitlines():
        name, *pairs = line.split()
        out[name] = {k: float(v) for k, v in (p.split("=") for p in pairs)}
    return out


def pairs():
    """(set, group, name, signal to learn on, signal to judge on)"""
    out = []
    for part in ("dev", "held"):
        for s in V.SINGERS[part]:
            a, b = V.vocalset(s, "straight", 12.0, 0), V.vocalset(s, "straight", 16.0, 1)
            if a is not None and b is not None:
                out.append((part, "sung, straight", s, V.tile(a, 8.0), V.tile(b, V.LENGTH)))
        ptdb = V.folder("SPECTRAIR_PTDB")
        for r in V.READERS[part] if ptdb else ():
            files = sorted((ptdb / ("FEMALE" if r[0] == "F" else "MALE") / "MIC" / r).glob("*.wav"))
            a = np.concatenate([V.read(f, 8) for f in files[2:5]])
            b = np.concatenate([V.read(f, 8) for f in files[5:8]])
            out.append((part, "read", r, V.tile(a, 8.0), V.tile(b, V.LENGTH)))
    return out


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "vocal"
    items = pairs()
    with ThreadPoolExecutor(2) as pool: # each LEARN uses several threads itself
        learned = list(pool.map(lambda it: learn(it[3], mode), items))
    keys = ("depth", "sensitivity", "selectivity", "detail", "release", "character")
    with ThreadPoolExecutor(10) as pool:
        results = {}
        for kind in KINDS:
            rows = []
            for it, l in zip(items, learned):
                p = l[kind]
                if not p["valid"]:
                    rows.append(None) # LEARN offers no such proposal for this recording
                    continue
                settings = {"mode": mode, "midair": 0, "highair": 0, "density": 0} | {k: p[k] for k in keys}
                rows.append(V.measure([(it[0], it[1], it[2], it[4])], settings, pool)[0])
            results[kind] = rows
    print(f"LEARN on one recording, judged on another of the same person (mode {mode}): worst band, worst 200-3000 Hz | net catch (mean of 400-6000 Hz)")
    for part in ("dev", "held"):
        for group in ("sung, straight", "read"):
            idx = [i for i, it in enumerate(items) if it[0] == part and it[1] == group]
            if not idx:
                continue
            print(f"  {part} / {group} ({len(idx)})")
            for kind in KINDS:
                have = [i for i in idx if results[kind][i] is not None]
                if not have:
                    print(f"    {kind:8s} offered for none")
                    continue
                r = [results[kind][i] for i in have]
                # Against the settings LEARN started from, on the same recordings.
                base = [results["current"][i] for i in have]
                print(f"    {kind:8s} {np.mean([q['harm'] for q in r]):6.2f} {np.mean([q['low'] for q in r]):6.2f} | {np.mean([np.mean(q['net']) for q in r]):6.2f}"
                      f"   offered for {len(have)} of {len(idx)}"
                      + ("" if kind == "current" else f"; on those: started at {np.mean([q['harm'] for q in base]):.2f} {np.mean([q['low'] for q in base]):.2f} | {np.mean([np.mean(q['net']) for q in base]):.2f}")
                      + f"   (on the first recording: removed {np.mean([learned[i][kind]['removed'] for i in have]):.3f}, collateral {np.mean([learned[i][kind]['collateral'] for i in have]):.3f})")


if __name__ == "__main__":
    main()

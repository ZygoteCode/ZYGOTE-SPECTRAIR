"""LEARN on one recording, judged on ANOTHER of the same person (guitar, song) through the same coloured chain.

Chain: none, or two resonances (+5 to +10 dB, Q 4 to 12, 300 Hz to 8 kHz, at least an octave apart). LEARN hears twelve seconds
of the first recording; the settings it proposes process the second one. Judged is the change of the long-term spectrum
against the SAME recording without the chain, in 1-ERB bands from 150 Hz to 12 kHz, mean level removed:

  colour    mean size of that difference, dB; without processing it is what the chain adds
  taken     share of it that the plug-in takes away (100 %: as if there had been no chain; negative: made worse)
  damage    without a chain: the same difference, all of it is damage; worst: the deepest band

De-Ess, air and Restore are left out here (v06_knobs.py). The previous release is judged through its own renderer
(SPECTRAIR_RENDER_OLD).

usage: v06_learn.py [--set dev|held] [--each 6] [--old] [--group read,sung,guitar,music] [--worst]
--worst: also the worst cases, which an average hides: how often a proposal leaves more coloration than there was, and the deepest
bands on clean recordings.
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
from zsp import signals as S  # noqa: E402
from zsp.evaluate import band_levels_db, erb_band_edges  # noqa: E402
from zsp.render import exe, render  # noqa: E402
import v06_material as M  # noqa: E402

FS = 48000.0
EDGES = erb_band_edges(150, 12000)
KINDS = ("light", "natural", "firm")
KNOBS = ("depth", "sensitivity", "selectivity", "detail", "release", "character")


def learn(x: np.ndarray, renderer: str, seconds: float) -> dict:
    with tempfile.TemporaryDirectory() as d:
        wavfile.write(Path(d) / "in.wav", int(FS), x.astype(np.float32))
        r = subprocess.run([renderer, "--in", str(Path(d) / "in.wav"), "--out", str(Path(d) / "o.wav"), "--learn", str(seconds)], capture_output=True, text=True, check=True)
    out = {}
    for line in r.stdout.splitlines():
        name, *pairs = line.split()
        values = {k: float(v) for k, v in (p.split("=") for p in pairs)}
        out.setdefault("findings", []).append(values) if name == "finding" else out.__setitem__(name, values)
    return out


def coloured(x: np.ndarray, chain) -> np.ndarray:
    for hz, gain, q in chain:
        x = S.add_resonance(x, FS, hz, gain, q)
    return x


def spectrum(x: np.ndarray) -> np.ndarray:
    return band_levels_db(x[int(3 * FS):], FS, EDGES)


def main():
    args, part, each, old, groups, worst = sys.argv[1:], "dev", 6, False, M.GROUPS, False
    while args:
        if args[0] == "--old":
            old, args = True, args[1:]
        elif args[0] == "--worst":
            worst, args = True, args[1:]
        else:
            key, value, args = args[0], args[1], args[2:]
            part = value if key == "--set" else part
            each = int(value) if key == "--each" else each
            groups = tuple(value.split(",")) if key == "--group" else groups
    renderer = os.environ["SPECTRAIR_RENDER_OLD"] if old else str(exe())
    seconds = 8.0 if old else 12.0                         # what each version captures
    first, second = M.load(part, groups), {c[1]: c[2] for c in M.load(part, groups, take=2)}
    rng = np.random.default_rng(23)
    items = []
    for g in groups:
        mine = [c for c in first if c[0] == g and c[1] in second and len(second[c[1]]) > 7 * FS]
        for c in mine[:: max(1, len(mine) // each)][:each]:
            a = float(np.exp(rng.uniform(np.log(300), np.log(8000))))
            b = a
            while abs(np.log2(b / a)) < 1:
                b = float(np.exp(rng.uniform(np.log(300), np.log(8000))))
            chain = [(a, float(rng.uniform(5, 10)), float(rng.uniform(4, 12))), (b, float(rng.uniform(5, 10)), float(rng.uniform(4, 12)))]
            items += [(c, second[c[1]].astype(float), []), (c, second[c[1]].astype(float), chain)]
    with ThreadPoolExecutor(1 if old else 2) as pool:      # LEARN uses six threads itself
        advice = list(pool.map(lambda it: learn(coloured(it[0][2].astype(float), it[2]), renderer, seconds), items))
    default = {"mode": "hybrid", "midair": 0, "highair": 0, "density": 0, "deess": 0, **({} if old else {"algorithm": 6})}

    def judge(job):
        i, kind = job
        c, x, chain = items[i]
        y = coloured(x, chain)
        if kind == "none":
            out = y
        else:
            p = advice[i].get(kind, {}) if kind != "default" else {}
            if kind != "default" and not p.get("valid"):
                return None
            knobs = {k: v for k, v in p.items() if k in KNOBS or k.startswith("band")}
            out = render(y, FS, default | knobs, renderer=renderer).aligned()[0]
        d = spectrum(out) - spectrum(x)
        d = d - d.mean()
        return float(np.abs(d).mean()), float(d.min()), float(np.sqrt(EDGES[int(d.argmin())] * EDGES[int(d.argmin()) + 1]))

    kinds = ("none", "default", *KINDS)
    jobs = [(i, k) for i in range(len(items)) for k in kinds]
    with ThreadPoolExecutor(6) as pool:
        out = dict(zip(jobs, pool.map(judge, jobs)))
    print(f"{part}, {'previous release' if old else 'now'}: learned on one recording, judged on another")
    print(f"{'':8s}{'settings':10s}{'colour left (dB)':>18s}{'taken':>9s}{'damage, clean (dB)':>21s}{'worst band':>12s}{'offered':>9s}")
    for g in (*groups, "all"):
        for k in kinds:
            both = [(out[(i, k)], out[(i, "none")], items[i][2]) for i in range(len(items)) if g in (items[i][0][0], "all")]
            col = [(a, n) for a, n, chain in both if chain and a]
            cle = [a for a, n, chain in both if not chain and a]
            if not col or not cle:
                continue
            left, was = np.mean([a[0] for a, _ in col]), np.mean([n[0] for _, n in col])
            print(f"{g:8s}{k:10s}{left:18.2f}{100 * (1 - left / was):8.0f}%{np.mean([a[0] for a in cle]):21.2f}{np.mean([a[1] for a in cle]):12.2f}{len(col) + len(cle):6d}/{len(both)}")
    if worst:
        for k in kinds[1:]:
            col = [(out[(i, k)][0] / out[(i, "none")][0], items[i][0][1]) for i in range(len(items)) if items[i][2] and out[(i, k)]]
            cle = sorted((out[(i, k)][1], out[(i, k)][2], items[i][0][1]) for i in range(len(items)) if not items[i][2] and out[(i, k)])
            print(f"{k:10s}more coloration than before in {sum(r > 1.05 for r, _ in col)} of {len(col)} (worst x {max(r for r, _ in col):.2f}, {max(col)[1]}); "
                  f"clean, deepest bands: " + ", ".join(f"{v:.1f} dB at {hz:.0f} Hz ({n})" for v, hz, n in cle[:3]))
    if not old:
        hit = [any(abs(np.log2(f["hz"] / hz)) < 0.2 for f in a.get("findings", []) if f["probability"] > 0.4) for it, a in zip(items, advice) for hz, *_ in it[2]]
        wrong = [sum(f["probability"] > 0.4 for f in a.get("findings", [])) for it, a in zip(items, advice) if not it[2]]
        print(f"resonances found (belief > 0.4): {100 * np.mean(hit):.0f} % of {len(hit)}; places found in clean recordings: {np.mean(wrong):.2f} each; "
              f"nothing to correct: {sum(a['heard']['nothing'] > 0 for it, a in zip(items, advice) if not it[2])} of {len(wrong)} clean ones")


if __name__ == "__main__":
    main()

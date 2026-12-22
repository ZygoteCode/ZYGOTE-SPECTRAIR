"""The factory presets that use the parts v0.5 changed for everybody (Mid / High Air, De-Ess) on the clean material of their
family (v02_presets.py): the preset of v0.4.0 with Algorithm v0.4 against the preset of today with v0.5, that is what somebody
hears who loads it in a new instance. (It showed that the presence presets had lost their 4-6.3 kHz lift when Mid Air moved to
7 kHz: hence Mid Air Focus.) The other presets run the same rules in both on anything but voices (v02_regression.py).

usage: v05_presets.py --before DIR [--threads N] [--part I/N] [--only-changed] [--raw out.json]
       v05_presets.py --read part.json [...]          (the summary of raw files; later files replace presets of earlier ones)
DIR: the factory presets of v0.4.0, e.g. from  git archive v0.4.0 Presets/Factory | tar -x -C DIR
"""
from __future__ import annotations

import argparse
import json
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Research" / "Python"))
sys.path.insert(0, str(ROOT / "Research" / "Experiments"))
sys.path.insert(0, str(ROOT / "Presets" / "Authoring"))
import factory_presets as FP  # noqa: E402
import v02_presets as P  # noqa: E402
from zsp.evaluate import band_levels_db  # noqa: E402

KEYS = ("lift", "presence", "clean", "lu")


def measure(doc: dict, algorithm: int, mat: dict) -> dict:
    p, st = doc["parameters"], {**P.engine_settings(doc["parameters"]), "algorithm": algorithm}
    family = doc["family"]
    if p.get("highHz", 18000) <= 900 and family in ("Drums", "Repair"):
        family = "low drums" if family == "Drums" else "low repair"
    rows = []
    for x in mat[family][0]:
        d, y = P.change(x, st)
        level = band_levels_db(x, P.FS, P.EDGES)
        audible = level > level.max() - 60
        rows.append([d[(P.CENTRES > 8000) & (P.CENTRES < 16000)].mean(), d[(P.CENTRES > 4000) & (P.CENTRES < 6300)].mean(),
                     min(0.0, d[audible & (P.CENTRES < 4000)].min()), P.loudness(y) - P.loudness(x)])
    return dict(zip(KEYS, np.mean(rows, axis=0).tolist()))


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--threads", type=int, default=3)
    ap.add_argument("--part", default="0/1")
    ap.add_argument("--raw")
    ap.add_argument("--read", nargs="*", help="raw files of the parts: print the summary only")
    ap.add_argument("--before", help="folder with the factory presets of v0.4.0")
    ap.add_argument("--only-changed", action="store_true", help="only presets whose parameters changed since v0.4.0")
    a = ap.parse_args()
    if a.read:
        rows = list({r["name"]: r for f in a.read for r in json.loads(Path(f).read_text(encoding="utf-8"))}.values())
    else:
        i, n = map(int, a.part.split("/"))
        mat = P.materials()
        old = {}
        for f in Path(a.before).rglob("*.json"):
            d = json.loads(f.read_text(encoding="utf-8"))
            if "parameters" in d and "name" in d:
                old[d["name"]] = d["parameters"]
        docs = [d for d in FP.build(use_tuned=True) if any(d["parameters"].get(k, 0) for k in ("midAir", "highAir", "deEss"))
                and (not a.only_changed or d["parameters"] != old[d["name"]])][i::n]
        with ThreadPoolExecutor(a.threads) as pool:
            res = list(pool.map(lambda j: measure(j[0], j[1], mat),
                                [j for d in docs for j in (({**d, "parameters": old[d["name"]]}, 4), (d, 5))]))
        rows = [{"name": d["name"], "category": d["category"], "intensity": d["intensity"],
                 "air": bool(d["parameters"].get("midAir", 0) or d["parameters"].get("highAir", 0)), "v0.4": res[2 * k], "v0.5": res[2 * k + 1]}
                for k, d in enumerate(docs)]
        if a.raw:
            Path(a.raw).write_text(json.dumps(rows, indent=1), encoding="utf-8")
    for name, part in (("with air", [r for r in rows if r["air"]]), ("De-Ess without air", [r for r in rows if not r["air"]])):
        if not part:
            continue
        print(f"{name}: {len(part)} presets")
        for k in KEYS:
            o, v = np.array([r["v0.4"][k] for r in part]), np.array([r["v0.5"][k] for r in part])
            print(f"   {k:9} v0.4 median {np.median(o):+.2f} ({o.min():+.2f} to {o.max():+.2f}) | v0.5 median {np.median(v):+.2f} "
                  f"({v.min():+.2f} to {v.max():+.2f}) | change median {np.median(v - o):+.2f} ({(v - o).min():+.2f} to {(v - o).max():+.2f})")
    for k in KEYS:
        top = sorted(rows, key=lambda r: -abs(r["v0.5"][k] - r["v0.4"][k]))[:10]
        print(f"largest change of {k}: " + "; ".join(f"{r['name']} ({r['intensity']}) {r['v0.4'][k]:+.2f} -> {r['v0.5'][k]:+.2f}" for r in top))


if __name__ == "__main__":
    main()

"""Held notes with the song profile: the voices test of v04_competitors.py for ZYGOTE SPECTRAIR after LEARN SONG.

A held note looks like a resonance; a whole song tells the two apart, because notes and vowels move and the resonance of the
chain does not. Here the profile is learned from OTHER recordings of the same singer (two songs, straight and vibrato) through
the same added resonance - the clip under test is not among them, so this is the careful case of "play the song once".
Same clips, metrics and equal loudness as the comparison (held-out singers, VocalSet), Depth swept; the other products come
from its stored results. They cannot learn a song: this shows what the feature is worth, it is not the like-for-like table.

usage: v05_song_singing.py [--threads N] [--raw out.json]      (needs SPECTRAIR_VOCALSET)
"""
from __future__ import annotations

import argparse
import json
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
import v02_voices as V  # noqa: E402
import v04_competitors as C  # noqa: E402
from zsp import signals as S  # noqa: E402
from zsp.evaluate import band_levels_db  # noqa: E402
from zsp.render import render  # noqa: E402

FS = 48000.0
DEPTHS = (0.15, 0.25, 0.35, 0.5, 0.7, 1.0)
STYLES = {"sung, straight": "straight", "sung, vibrato": "vibrato", "spoken": "spoken"}


def other_songs(singer: str, group: str) -> np.ndarray:
    if group == "spoken":
        return np.concatenate([V.vocalset(singer, "straight", 25.0, i) for i in range(3)])
    return np.concatenate([V.vocalset(singer, style, 25.0, i) for style in ("straight", "vibrato") for i in (1, 2)])


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--raw")
    a = ap.parse_args()
    mat = [(g, s, x) for _, g, s, x in V.material("held") if g in STYLES]
    start = int(C.START * FS)
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(a.threads) as pool:
        def learn(job):
            i, hz = job
            g, s, x = mat[i]
            song = other_songs(s, g)
            song = S.add_resonance(song, FS, hz, 10, 12) if hz else song
            path = Path(tmp) / f"{i}_{hz}.profile"
            render(x[: int(FS)], FS, {}, song=song, dump=path)
            return path

        def change(job):
            i, hz, depth, known = job
            x = mat[i][2]
            x = S.add_resonance(x, FS, hz, 10, 12) if hz else x
            y = render(x, FS, {"depth": depth}, profile=profiles[(i, hz)] if known else None).aligned()[0]
            n = min(len(x), len(y))
            gain = C.loudness(x[start:n]) - C.loudness(y[start:n])
            return band_levels_db(y[start:n], FS, C.EDGES) - band_levels_db(x[start:n], FS, C.EDGES) + gain

        keys = [(i, hz) for i in range(len(mat)) for hz in (0, *V.FREQS)]
        profiles = dict(zip(keys, pool.map(learn, keys)))
        jobs = [(i, hz, d, k) for i, hz in keys for k, ds in ((True, DEPTHS), (False, (0.5,))) for d in ds]
        res = dict(zip(jobs, pool.map(change, jobs)))
    at = [int(np.argmin(np.abs(C.CENTRES - hz))) for hz in V.FREQS]
    low = (C.CENTRES > 200) & (C.CENTRES < 3000)
    points: dict[str, list] = {}
    for g in STYLES:
        idx = [i for i, m in enumerate(mat) if m[0] == g]
        for known, depths in ((False, (0.5,)), (True, DEPTHS)):
            for d in depths:
                harm = float(np.mean([res[(i, 0, d, known)].min() for i in idx]))
                hl = float(np.mean([res[(i, 0, d, known)][low].min() for i in idx]))
                net = float(np.mean([[res[(i, hz, d, known)][b] - res[(i, 0, d, known)][b] for hz, b in zip(V.FREQS, at)] for i in idx]))
                points.setdefault(g, []).append({"song": known, "depth": d, "catch": net, "harm": harm, "low": hl})
    if a.raw:
        Path(a.raw).write_text(json.dumps(points, indent=1) + "\n", encoding="utf-8")
    folder = ROOT / "Research" / "Reports" / "v0.4_raw" / "competitors" / "resonance"
    for g, pts in points.items():
        base = next(p for p in pts if not p["song"])
        print(f"\n{g}: default without a song: catch {base['catch']:+.2f} harm {base['harm']:+.2f} ({base['low']:+.2f})")
        for p in pts:
            if p["song"]:
                print(f"   song profile, Depth {p['depth']:.0%}: catch {p['catch']:+.2f} harm {p['harm']:+.2f} ({p['low']:+.2f})")
        curve = [(p["catch"], p["harm"]) for p in pts if p["song"]]
        for f in sorted(folder.glob("*.json")):
            if f.stem in ("spectrair", "spectrair@v04"):
                continue
            d = json.loads(f.read_text(encoding="utf-8"))
            theirs = [C.summarise(r, g) for r in d["results"]]
            target = base["catch"] if len(theirs) > 1 else theirs[0]["catch"]
            t = C.interp([(p["catch"], p["harm"]) for p in theirs], target) if len(theirs) > 1 else theirs[0]["harm"]
            mine = C.interp(curve, target)
            show = lambda v: "   -  " if v is None else f"{v:+.2f}"  # noqa: E731
            print(f"      at {target:+.2f}: {f.stem:22} {show(t)}   with the song profile {show(mine)}")


if __name__ == "__main__":
    main()

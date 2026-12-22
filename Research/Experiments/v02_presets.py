"""Objective check (and tuning) of the factory presets on material of their own family.

Every preset is rendered on clean material and on the same material with a +10 dB resonance placed where the preset
works. Measured:
  catch   change at the resonance (dB, 1-ERB band)
  clean   worst band change on the clean material (dB): what the preset costs when nothing is wrong
  lift    mean change of 10-16 kHz (air) and 4-6.3 kHz (presence) on the clean material
  LU      loudness change (BS.1770, integrated)

Windows per intensity: see WINDOWS. --tune changes depth and, where depth is not enough, sensitivity of the presets
outside their window and writes Presets/Authoring/tuned.json, which factory_presets.py applies.

  python Research/Experiments/v02_presets.py [--tune] [--report out.md]
Real voices (SPECTRAIR_VOCALSET, local copy) join the synthetic one for the vocal presets when available.
"""
from __future__ import annotations

import argparse
import json
import os
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal as sps

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Research" / "Python"))
sys.path.insert(0, str(ROOT / "Research" / "Experiments"))
sys.path.insert(0, str(ROOT / "Presets" / "Authoring"))
import factory_presets as FP  # noqa: E402
from v02_regression import drum_ring, load_voices  # noqa: E402
from zsp import signals as S  # noqa: E402
from zsp.evaluate import band_levels_db, erb_band_edges  # noqa: E402
from zsp.render import render  # noqa: E402

FS = 48000.0
EDGES = erb_band_edges(60, 16000)
CENTRES = np.sqrt(EDGES[:-1] * EDGES[1:])
TUNED = ROOT / "Presets" / "Authoring" / "tuned.json"
KEYS = {"depth": "depth", "sensitivity": "sensitivity", "detail": "detail", "selectivity": "selectivity", "attack": "attack", "release": "release",
        "maxCut": "maxcut", "lowHz": "low", "highHz": "high", "tilt": "tilt", "deEss": "deess", "midAir": "midair", "highAir": "highair",
        "density": "density", "excitation": "excitation", "ceiling": "ceiling", "dynamicEnhance": "dynamic", "budget": "budget",
        "character": "character", "transientProtection": "transient", "sibilanceProtection": "sibilance", "amount": "amount",
        "link": "link", "scAmount": "scamount", "scHp": "schp", "scLp": "sclp", "mix": "mix", "output": "output", "drive": "drive",
        "maxCutTilt": "maxcuttilt", "audible": "audible", "timbre": "timbre", "restore": "restore", "msDepth": "msdepth", "msAir": "msair",
        "midAirHz": "midairhz"}
MODES = {"Spectral Control": "control", "Spectral Enhance": "enhance", "Hybrid Intelligence": "hybrid", "Vocal Integrity": "vocal",
         "Instrument": "instrument", "Mix Bus": "mixbus", "Creative Spectral": "creative"}

# Accepted cut (dB, positive) of the test resonance and accepted worst change of clean material, by intensity:
# Gentle, Moderate, Strong, Extreme. Buses and masters work with small limits and get half of the cut.
WINDOWS = {"cut": [(0.5, 1.8), (1.5, 3.5), (3.0, 6.0), (5.0, 24.0)], "clean": [0.7, 1.4, 2.6, 99.0]}


def engine_settings(p: dict) -> dict:
    st = {KEYS[k]: v for k, v in p.items() if k in KEYS}
    st["mode"] = MODES[p.get("mode", "Hybrid Intelligence")]
    if p.get("detection") == "Hard":
        st["detection"] = "hard"
    if p.get("stereoMode") == "Mid/Side":
        st["stereo"] = "ms"
    if p.get("restoreAuto") is False:
        st["restorehz"] = p.get("restoreHz", 12000)
    for b in range(1, 7):
        if p.get(f"band{b}On"):
            for name, key in (("Hz", "hz"), ("Sens", "sens"), ("Depth", "depth"), ("Width", "width"), ("Attack", "attack"), ("Release", "release")):
                if f"band{b}{name}" in p:
                    st[f"band{b}.{key}"] = p[f"band{b}{name}"]
    return st


def melody(notes, seconds: float, slope: float, decay: float, seed: int = 1) -> np.ndarray:
    """Plucked or bowed line: a new note every 0.3 s, so that the partials visit every frequency (a held note has
    no energy between its partials, and no resonance there either)."""
    rng = np.random.default_rng(seed)
    n, step = int(seconds * FS), int(0.3 * FS)
    out = np.zeros(n + step * 4)
    for pos in range(0, n, step):
        L = step * 3
        t = np.arange(L) / FS
        f0 = float(rng.choice(notes))
        k = np.arange(1, int(16000 / f0))
        amp = 10 ** (slope * np.log2(k) / 20)
        # sum_i a_i sin(2 pi f0 i t + p_i) exp(-t (1 + 0.03 i) / decay): powers of one complex exponential (Horner).
        phasors = amp * np.exp(1j * rng.uniform(0, 6.28, len(k)))
        w, acc = np.exp((2j * np.pi * f0 - 0.03 / decay) * t), np.zeros(L, complex)
        for c in phasors[::-1]:
            acc += c
            acc *= w
        note = acc.imag * np.exp(-t / decay)
        note *= np.minimum(1, t / 0.004) * np.minimum(1, (L / FS - t) / 0.02)
        out[pos:pos + L] += note
    out = out[:n]
    return 0.3 * out / np.abs(out).max() + 10 ** (-75 / 20) * rng.standard_normal(n)


def materials(seconds: float = 9.0):
    """family -> (list of clean signals, usual resonance frequency); drums bring their own ringing version."""
    n = int(seconds * FS)
    voice = S.voice_like(seconds, FS, seed=41).audio[:n]
    kit = S.drum_loop(seconds, FS, seed=4).audio[:n]
    guitar = melody([110, 123.5, 146.8, 164.8, 174.6, 196, 220, 246.9, 293.7], seconds, -7, 0.5)
    bowed = melody([196, 220, 246.9, 261.6, 293.7, 329.6, 392, 440], seconds, -7, 3.0, seed=2)
    synth = melody([130.8, 155.6, 174.6, 207.7, 233.1, 261.6, 311.1], seconds, -5, 3.0, seed=3)
    drums = S.drum_loop(seconds, FS, seed=4).audio[:n]
    bass = melody([41.2, 49, 55, 61.7, 73.4, 82.4, 98], seconds, -6, 0.8, seed=4)
    m = min(map(len, (voice, guitar, drums)))
    mix = 0.5 * voice[:m] + 0.4 * drums[:m] + 0.5 * guitar[:m] + 0.05 * S.pink_noise(seconds, FS, seed=9)[:m]
    ringing, dry = drum_ring(seconds)
    real = [x for name, x in load_voices(seconds) if name in ("spoken male2", "sung female4", "sung male5")]
    return {"Vocal": ([voice, *real], 3300.0), "Guitar": ([guitar], 2800.0), "Keys": ([guitar], 2800.0), "Orchestral": ([bowed], 2800.0),
            "Synth": ([synth], 2800.0), "Bass": ([bass], 220.0), "Drums": ([dry], 900.0), "Bus": ([mix], 2800.0), "Design": ([synth], 2800.0),
            "Repair": ([voice], 2200.0), "ring": ringing,
            # Presets for the low end need something to work on: kick and snare, and lines that go below the range.
            "low drums": ([kit], 300.0), "low repair": ([0.6 * guitar[:n] + 0.5 * bass[:n]], 150.0)}


def test_frequency(p: dict, category: str, usual: float) -> float:
    if category in ("Cymbals", "Overheads") and p.get("highHz", 18000) > 5000:
        usual = 4500.0
    lo, hi = p.get("lowHz", 80), p.get("highHz", 18000)
    if lo * 1.15 <= usual <= hi / 1.15:
        return usual
    return float(np.sqrt(max(lo, 60) * min(hi, 9000)))


def loudness(x: np.ndarray) -> float:
    b1, a1 = [1.53512485958697, -2.69169618940638, 1.19839281085285], [1.0, -1.69065929318241, 0.73248077421585]
    b2, a2 = [1.0, -2.0, 1.0], [1.0, -1.99004745483398, 0.99007225036621]
    z = sps.lfilter(b2, a2, sps.lfilter(b1, a1, x))
    n, hop = int(0.4 * FS), int(0.1 * FS)
    e = np.array([np.mean(z[i:i + n] ** 2) for i in range(0, len(z) - n, hop)])
    e = e[e > 10 ** ((-70 + 0.691) / 10)]
    if len(e) == 0:
        return -120.0
    return float(-0.691 + 10 * np.log10(np.mean(e[e > np.mean(e) * 0.1])))


def change(x: np.ndarray, st: dict) -> tuple[np.ndarray, np.ndarray]:
    y = render(np.vstack([x, x]), FS, st).aligned()[0]
    i = int(4.0 * FS)        # the long-term evidence has had a few bars
    return band_levels_db(y[i:], FS, EDGES) - band_levels_db(x[i:], FS, EDGES), y


def measure(doc: dict, mat: dict) -> dict:
    p, st = doc["parameters"], engine_settings(doc["parameters"])
    family = doc["family"]
    if p.get("highHz", 18000) <= 900 and family in ("Drums", "Repair"):
        family = "low drums" if family == "Drums" else "low repair"
    signals, usual = mat[family]
    f = test_frequency(p, doc["category"], usual)
    b = int(np.argmin(np.abs(CENTRES - f)))
    catch, clean, air, presence, lu = [], [], [], [], []
    for x in signals:
        d, y = change(x, st)
        audible = band_levels_db(x, FS, EDGES) > band_levels_db(x, FS, EDGES).max() - 60
        cuts = d[audible & (CENTRES < (4000 if p.get("deEss", 0) > 0.1 else 9000))]  # esses are meant to be cut
        clean.append(float(-min(0.0, cuts.min())))
        air.append(float(d[(CENTRES > 10000) & (CENTRES < 16000)].mean()))
        presence.append(float(d[(CENTRES > 4000) & (CENTRES < 6300)].mean()))
        lu.append(loudness(y) - loudness(x))
        if p.get("depth", 0) > 0 and doc["name"] in ("Whistle Helper", "Steady Tonal Noise Helper"):
            tone = 10 ** (-32 / 20) * np.sin(2 * np.pi * f * np.arange(len(x)) / FS)   # a steady whistle under the programme
            y = render(np.vstack([x + tone] * 2), FS, st).aligned()[0]
            line = lambda v: 20 * np.log10(np.abs(np.mean(v[int(4 * FS):] * np.exp(-2j * np.pi * f * np.arange(len(v) - int(4 * FS)) / FS))) + 1e-12)  # noqa: E731
            catch.append(line(x + tone) - line(y))
        elif p.get("depth", 0) > 0:
            resonant = mat["ring"] if family == "Drums" and f == 900.0 else S.add_resonance(x, FS, f, 10, 10)
            dr, _ = change(resonant, st)
            catch.append(-float(dr[b]))
    return {"hz": f, "catch": float(np.mean(catch)) if catch else 0.0, "clean": float(np.mean(clean)), "air": float(np.mean(air)),
            "presence": float(np.mean(presence)), "lu": float(np.max(np.abs(lu)) * np.sign(lu[int(np.argmax(np.abs(lu)))]))}


def is_bus(doc: dict) -> bool:
    return doc["parameters"].get("mode") == "Mix Bus" or doc["category"] in ("Mastering", "Mix Bus", "Instrument Bus", "Drum Bus")


def judged(doc: dict) -> bool:
    """Presets whose purpose is to cut something in the signal itself; creative and sidechain ones follow other rules."""
    p = doc["parameters"]
    return p.get("depth", 0) >= 0.2 and p.get("mode") != "Creative Spectral" and p.get("scMode", "Off") == "Off" and p.get("detection") != "Hard"


def window(doc: dict) -> tuple[float, float, float]:
    i = FP.INTENSITY.index(doc["intensity"])
    lo, hi = WINDOWS["cut"][i]
    scale = 0.5 if is_bus(doc) else 1.0
    return lo * scale, hi * scale, WINDOWS["clean"][i]


def evaluate(docs, mat):
    with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) * 3 // 4)) as pool:
        return list(pool.map(lambda d: measure(d, mat), docs))


def tune(docs, mat, rounds: int = 5):
    tuned = {}
    original = {d["name"]: (d["parameters"]["depth"], d["parameters"].get("sensitivity", 0.5)) for d in docs if judged(d)}
    active = [d for d in docs if judged(d)]
    for r in range(rounds):
        results = evaluate(active, mat)
        nxt = []
        for d, m in zip(active, results):
            lo, hi, limit = window(d)
            p = d["parameters"]
            too_much = m["clean"] > limit
            if lo <= m["catch"] <= hi and not too_much:
                continue
            depth, sens = p["depth"], p.get("sensitivity", 0.5)
            if too_much:
                sens, depth = sens - 0.05, depth * 0.92
            elif m["catch"] < lo:
                # Not further than the clean material allows (some resonances cannot be told from the source).
                target = 0.65 * lo + 0.35 * hi
                room = limit / max(m["clean"], 0.05)
                if room < 1.08:
                    continue
                depth *= min(1.4, (target / max(m["catch"], 0.05)) ** 0.7, room)
                if depth > 0.9:
                    depth, sens = 0.9, sens + 0.07
            else:
                depth *= max(0.6, ((0.35 * lo + 0.65 * hi) / m["catch"]) ** 0.7)
            p["depth"], p["sensitivity"] = round(min(1.0, max(0.1, depth)), 2), round(min(0.9, max(0.3, sens)), 2)
            tuned[d["name"]] = {"depth": p["depth"], "sensitivity": p["sensitivity"]}
            nxt.append(d)
        print(f"round {r + 1}: {len(nxt)} of {len(docs)} presets outside their window, adjusted")
        if not nxt:
            break
        active = nxt
    # Where the test resonance hardly responds (the detector cannot tell it from the source), more depth would only
    # cost clean material: these presets keep the values they were designed with.
    given_up = []
    for d, m in zip(active, evaluate(active, mat)):
        if m["catch"] < 0.6 * window(d)[0]:
            d["parameters"]["depth"], d["parameters"]["sensitivity"] = original[d["name"]]
            tuned.pop(d["name"], None)
            given_up.append(d["name"])
    print("kept as designed:", ", ".join(given_up) or "none")
    return tuned


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tune", action="store_true")
    ap.add_argument("--report")
    a = ap.parse_args()
    t0 = time.time()
    mat = materials()
    docs = FP.build(use_tuned=not a.tune)
    if a.tune:
        tuned = tune(docs, mat)
        TUNED.write_text(json.dumps(tuned, indent=1, sort_keys=True), encoding="utf-8")
        print(f"{len(tuned)} presets tuned -> {TUNED.relative_to(ROOT)}")
    results = evaluate(docs, mat)
    outside, lines = [], []
    by = {}
    for d, m in zip(docs, results):
        note = ""
        if judged(d):
            lo, hi, limit = window(d)
            by.setdefault((d["intensity"], is_bus(d)), []).append(m)
            if not (lo <= m["catch"] <= hi and m["clean"] <= limit + 0.05):
                note = f"outside {lo:.1f}..{hi:.1f} / clean {limit:.1f}"
                outside.append((d, m, note))
        lines.append(f"| {d['category']} | {d['name']} | {d['intensity']} | {m['hz']:.0f} | {-m['catch']:+.2f} | {-m['clean']:+.2f} | {m['presence']:+.2f} | {m['air']:+.2f} | {m['lu']:+.2f} |")
    for (inten, bus), ms in sorted(by.items(), key=lambda kv: (kv[0][1], FP.INTENSITY.index(kv[0][0]))):
        c, k = [m["catch"] for m in ms], [m["clean"] for m in ms]
        print(f"{inten:9s} {'bus' if bus else '   '} n {len(ms):3d}  cut {np.median(c):5.2f} (min {np.min(c):.2f}, max {np.max(c):.2f})   clean worst {np.median(k):5.2f} (max {np.max(k):.2f})")
    print(f"outside their window: {len(outside)}")
    for d, m, note in outside:
        print(f"  {d['category'][:26]:26s} {d['name'][:32]:32s} {d['intensity']:8s} at {m['hz']:5.0f} Hz cut {m['catch']:5.2f} clean {m['clean']:5.2f}  {note}")
    lu = [(abs(m["lu"]), d["name"], m["lu"]) for d, m in zip(docs, results)]
    print("largest loudness changes:", ", ".join(f"{n} {v:+.1f} LU" for _, n, v in sorted(lu, reverse=True)[:6]))
    if a.report:
        head = "| Category | Preset | Intensity | Test (Hz) | At the resonance (dB) | Worst on clean (dB) | 4-6.3 kHz (dB) | 10-16 kHz (dB) | Loudness (LU) |\n|---|---|---|---|---|---|---|---|---|\n"
        Path(a.report).write_text(head + "\n".join(lines) + "\n", encoding="utf-8")
    print(f"{len(docs)} presets in {time.time() - t0:.0f} s")


if __name__ == "__main__":
    main()

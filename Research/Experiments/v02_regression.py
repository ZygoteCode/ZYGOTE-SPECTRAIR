"""Fast regression suite for the resonance engine (v0.2): every case in parallel, about half a minute.

Prints one line per case (dB) and, with --baseline, the difference from a saved run. Use it after every
change of the detector; the full validation report is a separate script.

  python Research/Experiments/v02_regression.py [--save run.json] [--baseline run.json] [--set key=value ...]
SPECTRAIR_VOCALSET (optional) points to a local copy of VocalSet (CC BY 4.0, not distributed).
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
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp import signals as S  # noqa: E402
from zsp.evaluate import band_levels_db, compare, erb_band_edges  # noqa: E402
from zsp.render import render  # noqa: E402
from v02_voices import SINGERS, vocalset  # noqa: E402

FS = 48000.0
STRONG = {"depth": 1, "sensitivity": 0.6}
EDGES = erb_band_edges(150, 16000)
CENTRES = np.sqrt(EDGES[:-1] * EDGES[1:])


def partial_change(x, y, freqs, start_s=1.0):
    def lv(sig):
        seg = sig[int(start_s * FS):]
        sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
        df = FS / len(seg)
        return np.array([10 * np.log10(sp[max(0, int(round(f / df)) - 3):int(round(f / df)) + 4].sum() + 1e-30) for f in freqs])
    return lv(y) - lv(x)


def band_change(x, y, start_s=1.0):
    i = int(start_s * FS)
    return band_levels_db(y[i:], FS, EDGES) - band_levels_db(x[i:], FS, EDGES)


def worst(d):
    return float(d[int(np.argmax(np.abs(d)))])


def at(d, hz):
    return float(d[int(np.argmin(np.abs(CENTRES - hz)))])


def elsewhere(d, hz):
    b = int(np.argmin(np.abs(CENTRES - hz)))
    return worst(d[np.abs(np.arange(len(d)) - b) > 1])


def drum_ring(seconds=6.0, ring_db=-10.0, ring_hz=900.0, tau=0.15, seed=1):
    """Snare hits every 0.6 s with a lightly damped mode (a real drum ring: a decaying sinusoid), and hats."""
    rng = np.random.default_rng(seed)
    n = int(seconds * FS)
    dry, ring = np.zeros(n), np.zeros(n)
    hp = sps.butter(4, 7000, btype="high", fs=FS, output="sos")
    step = int(0.15 * FS)
    for i, pos in enumerate(range(0, n - step, step)):
        if i % 4 == 0:
            L = min(int(0.6 * FS), n - pos)
            t = np.arange(L) / FS
            dry[pos:pos + L] += 0.4 * np.sin(2 * np.pi * 190 * t) * np.exp(-t / 0.05) + 0.5 * rng.standard_normal(L) * np.exp(-t / 0.07)
            ring[pos:pos + L] += 10 ** (ring_db / 20) * 0.5 * np.sin(2 * np.pi * ring_hz * t) * np.exp(-t / tau)
        L = min(int(0.05 * FS), n - pos)
        dry[pos:pos + L] += 0.25 * sps.sosfilt(hp, rng.standard_normal(L)) * np.exp(-np.arange(L) / (0.012 * FS))
    g = 0.5 / np.max(np.abs(dry + ring))
    return g * (dry + ring), g * dry


def load_voices(seconds=8.0):
    """Six people of VocalSet, each speaking and singing: [("spoken female1", x), ("sung female1", x), ...]. Straight tones
    and vibrato alternate. Until v0.2 only the spoken excerpts were read, and called singing: the detector got worse on
    held notes and nobody saw it."""
    out = []
    for i, singer in enumerate(SINGERS["dev"]):
        for kind, style in (("spoken", "spoken"), ("sung", "straight" if i % 2 == 0 else "vibrato")):
            x = vocalset(singer, style, seconds)
            if x is not None:
                out.append((f"{kind} {singer}", x))
    return out


def build_cases(extra):
    cases = []   # (name, function returning {metric: dB})

    def add(name, x, settings, measure, stereo=False):
        def job():
            y = render(np.vstack([x, x]) if stereo else x, FS, {**settings, **extra}).aligned()[0]
            return measure(y)
        cases.append((name, job))

    tone = S.harmonic_tone(200, 4.0, FS, slope_db_oct=-6, amp=0.3)
    partials = [200.0 * k for k in range(2, 60)]
    res = S.add_resonance(tone, FS, 3000, 12, 15)
    for tag, st in (("default", {}), ("strong", STRONG)):
        add(f"tone +12 dB Q15 3k, {tag}", res, {"mode": "control", **st}, lambda y: {"at": float(partial_change(res, y, [3000.0])[0])})
    add("tone clean, strong", tone, {"mode": "control", **STRONG}, lambda y: {"worst": worst(partial_change(tone, y, partials))})
    q3 = S.add_resonance(tone, FS, 5000, 8, 3)
    add("tone +8 dB Q3 5k, Detail 0", q3, {"mode": "control", **STRONG, "detail": 0}, lambda y: {"at": float(partial_change(q3, y, [5000.0])[0])})

    pink = S.pink_noise(5.0, FS, seed=3)
    pres = S.add_resonance(pink, FS, 3000, 12, 15)
    for tag, st in (("default", {}), ("strong", STRONG)):
        add(f"pink +12 dB Q15 3k, {tag}", pres, {"mode": "control", **st}, lambda y: {"at": at(band_change(pres, y), 3000), "elsewhere": elsewhere(band_change(pres, y), 3000)})
    add("pink clean, strong", pink, {"mode": "control", **STRONG}, lambda y: {"worst": worst(band_change(pink, y))})

    clean = S.voice_like(8.0, FS, seed=11)
    for mode in ("vocal", "hybrid"):
        add(f"synthetic voice clean, {mode}", clean.audio, {"mode": mode},
            lambda y: (lambda v: {"median": float(np.median(v)), "worst": worst(v)})(compare(clean, y)["vowel"]))
    base = S.voice_like(8.0, FS, seed=5)
    for hz in (1300, 2000, 3500):
        c = S.Corpus(FS, S.add_resonance(base.audio, FS, hz, 10, 12), base.segments)
        for tag, st in (("default", {}), ("strong", STRONG)):
            def m(y, c=c, hz=hz):
                r = compare(c, y, resonance_hz=hz)
                b = int(np.argmin(np.abs(r["centres"] - hz)))
                far = np.abs(np.arange(len(r["centres"])) - b) > 1
                return {"at": r["at_resonance"], "elsewhere": worst(r["vowel"][far])}
            add(f"synthetic voice +10 dB Q12 {hz}, {tag}", c.audio, {"mode": "hybrid", **st}, m)

    for name, x in load_voices():
        add(f"real voice {name} clean", x, {"mode": "vocal"},
            lambda y, x=x: (lambda d: {"median": float(np.median(d)), "worst": worst(d)})(band_change(x, y)))
        for hz in (400, 700, 1500, 3000):
            r = S.add_resonance(x, FS, hz, 10, 12)
            # Extra cut caused by the resonance: change at it, and the worst band elsewhere.
            add(f"real voice {name} +10 dB Q12 {hz}", r, {"mode": "vocal"},
                lambda y, r=r, hz=hz: (lambda d: {"at": at(d, hz), "elsewhere": elsewhere(d, hz)})(band_change(r, y)))

    bass = S.harmonic_tone(55, 4.0, FS, slope_db_oct=-6)
    boom = S.add_resonance(bass, FS, 220, 9, 8)
    mud = {"mode": "instrument", "depth": 0.6, "low": 150, "high": 600, "selectivity": 0.55, "character": 0.45}
    add("bass +9 dB Q8 220", boom, mud, lambda y: dict(zip(("at", "165 Hz", "275 Hz"), map(float, partial_change(boom, y, [220.0, 165.0, 275.0])))))
    add("bass clean", bass, mud, lambda y: {"worst": worst(partial_change(bass, y, [55.0 * k for k in range(1, 20)]))})

    # A weak resonance above a loud band that masks it (upward spread of masking), and on its own.
    rng = np.random.default_rng(7)
    n = int(4 * FS)
    sp = np.fft.rfft(rng.standard_normal(n))       # brick-wall band: a filter skirt would cover 2.7 kHz itself
    sp[(np.fft.rfftfreq(n, 1 / FS) < 1200) | (np.fft.rfftfreq(n, 1 / FS) > 1900)] = 0
    loud = np.fft.irfft(sp, n)
    loud *= 0.2 / np.sqrt(np.mean(loud ** 2))
    quiet = S.pink_noise(4.0, FS, seed=8)
    quiet = S.add_resonance(quiet * 10 ** (-62 / 20) / np.sqrt(np.mean(quiet ** 2)), FS, 2700, 12, 15)
    for tag, x in (("masked by a loud band", loud + quiet), ("alone", quiet)):
        add(f"weak resonance 2.7k, {tag}", x, {"mode": "control", **STRONG}, lambda y, x=x: {"at": at(band_change(x, y), 2700)})

    ringing, dry = drum_ring()
    ds = {"mode": "instrument", "depth": 0.6, "detail": 0.45, "selectivity": 0.8, "attack": 12, "release": 90, "maxcut": 9, "character": 0.4, "transient": 0.85}
    add("drum ring 900", ringing, ds, lambda y: {"at": at(band_change(ringing, y), 900)}, stereo=True)
    add("drums without ring", dry, ds, lambda y: {"worst": worst(band_change(dry, y))}, stereo=True)

    loop = S.drum_loop(14.0, FS, seed=2).audio     # from 6 s on: the long-term evidence has settled
    add("drum loop clean, default", loop, {"mode": "hybrid"}, lambda y: {"worst": worst(band_change(loop, y, 6.0))}, stereo=True)

    # A 180 Hz voice-like tone with a noise burst every 1.1 s: the noise fills the empty region below the
    # fundamental for moments, which must not make the fundamental look like a bump.
    bursts = S.harmonic_tone(180, 6.0, FS, slope_db_oct=-6, amp=0.12, vibrato_hz=5, vibrato_cents=7)
    t = np.arange(len(bursts)) / FS
    bursts = bursts + np.where(np.mod(t, 1.1) < 0.09, 0.08 * np.random.default_rng(7).uniform(-1, 1, len(t)), 0.0)
    add("tone with noise bursts, fundamental", bursts, {"mode": "hybrid", "depth": 0.7, "sensitivity": 0.6},
        lambda y: {"worst": worst(partial_change(bursts, y, [180.0, 360.0, 540.0]))})

    flute = S.harmonic_tone(880, 4.0, FS, slope_db_oct=-12, amp=0.3, vibrato_hz=5, vibrato_cents=15) + 10 ** (-50 / 20) * 0.3 * S.pink_noise(4.0, FS, seed=4)
    add("flute 880 clean", flute, {"mode": "hybrid"}, lambda y: {"worst": worst(partial_change(flute, y, [880.0 * k for k in range(1, 8)]))})
    breathy = S.harmonic_tone(660, 4.0, FS, slope_db_oct=-14, amp=0.3, vibrato_hz=5, vibrato_cents=15) + 10 ** (-36 / 20) * 0.3 * S.pink_noise(4.0, FS, seed=5)
    add("flute 660 with loud breath", breathy, {"mode": "hybrid"}, lambda y: {"worst": worst(partial_change(breathy, y, [660.0 * k for k in range(1, 7)]))})
    sine = S.sine(1000.0, 4.0, FS, amp=0.3) + 10 ** (-90 / 20) * np.random.default_rng(3).standard_normal(int(4 * FS))
    add("sine 1 kHz", sine, {"mode": "hybrid"}, lambda y: {"worst": worst(partial_change(sine, y, [1000.0]))})
    return cases


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--save")
    ap.add_argument("--baseline")
    ap.add_argument("--set", action="append", default=[])
    ap.add_argument("--workers", type=int, default=max(2, (os.cpu_count() or 4) // 2))
    a = ap.parse_args()
    t0 = time.time()
    cases = build_cases(dict(kv.split("=", 1) for kv in a.set))
    with ThreadPoolExecutor(a.workers) as pool:
        results = {name: r for (name, _), r in zip(cases, pool.map(lambda c: c[1](), cases))}
    ref = json.loads(Path(a.baseline).read_text(encoding="utf-8")) if a.baseline else {}
    for name, r in results.items():
        cells = []
        for k, v in r.items():
            d = v - ref[name][k] if name in ref and k in ref[name] else None
            cells.append(f"{k} {v:+.2f}" + (f" ({d:+.2f})" if d is not None and abs(d) >= 0.005 else ""))
        print(f"{name:44s} " + "   ".join(cells))
    for kind in ("spoken", "sung"):
        voices = [r for n, r in results.items() if n.startswith(f"real voice {kind}") and "+10" in n]
        if voices:
            cleanv = [r for n, r in results.items() if n.startswith(f"real voice {kind}") and n.endswith("clean")]
            print(f"{f'{kind} voices, resonance: mean':44s} at {np.mean([r['at'] for r in voices]):+.2f}   elsewhere {np.mean([r['elsewhere'] for r in voices]):+.2f}")
            print(f"{f'{kind} voices, clean: mean':44s} median {np.mean([r['median'] for r in cleanv]):+.2f}   worst {np.mean([r['worst'] for r in cleanv]):+.2f}")
    if a.save:
        Path(a.save).write_text(json.dumps(results, indent=1), encoding="utf-8")
    print(f"{len(cases)} cases in {time.time() - t0:.0f} s")


if __name__ == "__main__":
    main()

"""How soon the Zero Latency mode reacts, and what that costs.

  new      a partial of a steady harmonic tone rises by 8 to 15 dB at once: time until half and 90 % of the final cut
  known    notes separated by pauses, a fixed resonance on all of them: share of the settled cut in the first 5, 20 and
           50 ms of each note once the resonance is known
  fresh    one note after silence with a resonance never heard before: the cut 10 to 150 ms after its onset
  noise    white, pink and band noise, noise bursts, a swept voice-like tone: what is cut although nothing resonates,
           and how much the cut moves (standard deviation in time)
  voices   clean recordings (VocalSet, PTDB-TUG): worst ERB band and net catch, as in v02_voices.py

usage: v03_zero_latency.py [new] [known] [fresh] [noise] [voices [dev|held]] [key=value ...]     (settings on top of the mode's)
"""
from __future__ import annotations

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
import v02_voices as V  # noqa: E402

FS = 48000.0
STRONG = {"mode": "control", "depth": 1, "sensitivity": 0.6, "selectivity": 0.3}
RISES = (8, 10, 12, 15)
PLACES = (300, 600, 1200, 3000, 6000)


def track(x: np.ndarray, hz: float, seconds: float = 0.012) -> np.ndarray:
    """Level of one partial over time (complex demodulation, Hann window)."""
    z = x * np.exp(-2j * np.pi * hz * np.arange(len(x)) / FS)
    w = sps.get_window("hann", int(seconds * FS))
    return 20 * np.log10(np.abs(sps.oaconvolve(z, w / w.sum(), "same")) + 1e-9)


def rising(hz: float, rise: float, f0: float = 150.0) -> tuple[np.ndarray, int]:
    n, t0 = int(4 * FS), int(2 * FS)
    x = S.harmonic_tone(f0, 4.0, FS, slope_db_oct=-6, amp=0.3)[:n].copy()
    t = np.arange(n) / FS
    h = int(round(hz / f0))
    # The partial itself, found in the tone, so that the added part is in phase with it.
    part = 2 * np.mean(x[:t0] * np.exp(-2j * np.pi * h * f0 * t[:t0]))
    x[t0:] += (10 ** (rise / 20) - 1) * np.real(part * np.exp(2j * np.pi * h * f0 * t[t0:]))
    return x, t0


def reaction(hz: float, rise: float, settings: dict) -> tuple[float, float, float]:
    x, t0 = rising(hz, rise)
    d = track(render(x, FS, settings).aligned()[0], hz) - track(x, hz)
    final = float(np.median(d[t0 + int(1.2 * FS): t0 + int(1.8 * FS)]))
    before = float(np.median(d[t0 - int(0.5 * FS): t0 - int(0.1 * FS)]))
    after = d[t0:] - before
    times = [1000 * int(np.argmax(after < k * (final - before))) / FS for k in (0.5, 0.9)]
    return times[0], times[1], final


def section_new(settings: dict, pool) -> None:
    jobs = [(hz, r) for hz in PLACES for r in RISES]
    got = dict(zip(jobs, pool.map(lambda j: reaction(*j, STRONG | settings), jobs)))
    print("new: ms to half / 90 % of the final cut (final cut, dB)")
    print("   Hz   " + "".join(f"{'+' + str(r) + ' dB':>22}" for r in RISES))
    for hz in PLACES:
        print(f"{hz:6d}  " + "".join(f"{got[(hz, r)][0]:8.0f} /{got[(hz, r)][1]:4.0f} ({got[(hz, r)][2]:5.1f})" for r in RISES))


def notes(hz: float, pause: float, notes: int = 24, seed: int = 3) -> tuple[np.ndarray, list[int]]:
    """Plucked-like harmonic notes of 0.35 s, a pause after each, different pitches, hiss at -75 dBFS; onsets returned."""
    rng = np.random.default_rng(seed)
    step = int((0.35 + pause) * FS)
    n = int(0.2 * FS) + notes * step
    x, starts, at = np.zeros(n), [], int(0.1 * FS)
    while at + step < n:
        f0 = 110.0 * 2 ** (rng.integers(0, 13) / 12)
        t = np.arange(int(0.35 * FS)) / FS
        h = np.arange(1, int(16000 / f0) + 1)
        env = np.minimum(1, t / 0.003) * np.exp(-t / 0.5) * np.minimum(1, (0.35 - t) / 0.02)
        x[at: at + len(t)] += env * (np.sin(2 * np.pi * np.outer(t, h * f0) + rng.uniform(0, 6.28, len(h))) @ (1 / h))
        starts.append(at)
        at += step
    x = 0.25 * x / np.abs(x).max()
    return S.add_resonance(x, FS, hz, 12, 12) + 10 ** (-75 / 20) * rng.standard_normal(n), starts


def section_known(settings: dict, pool) -> None:
    def one(job):
        hz, pause, extra = job
        x, starts = notes(hz, pause)
        y = render(x, FS, settings | extra).aligned()[0]
        sos = sps.butter(2, [hz * 0.94, hz * 1.06], btype="band", fs=FS, output="sos")
        a, b = sps.sosfiltfilt(sos, x) ** 2, sps.sosfiltfilt(sos, y) ** 2
        late = starts[len(starts) // 2:]
        def change(lo, hi):
            return 10 * np.log10(sum(b[s + int(lo * FS): s + int(hi * FS)].sum() for s in late) / sum(a[s + int(lo * FS): s + int(hi * FS)].sum() for s in late))
        return [change(0, 0.01), change(0.01, 0.03), change(0.03, 0.06), change(0.2, 0.33)]
    print("known: change at the resonance (dB) 0-10, 10-30, 30-60 ms after the onset of a note; settled (200-330 ms). Second block: Balanced")
    for pause in (0.25, 1.2):
        print(f"  pauses of {pause} s")
        jobs = [(hz, pause, extra) for extra in ({}, {"quality": "balanced"}) for hz in PLACES]
        got = list(pool.map(one, jobs))
        for i, hz in enumerate(PLACES):
            print(f"{hz:6d}  " + "  ".join(f"{v:6.2f}" for v in got[i]) + "   |  " + "  ".join(f"{v:6.2f}" for v in got[i + len(PLACES)]))


def section_fresh(settings: dict, pool) -> None:
    """One note after a second of silence, with a resonance never heard before: the cut 10 to 150 ms after its onset."""
    times = (0.010, 0.015, 0.020, 0.030, 0.040, 0.060, 0.100, 0.150)
    pitches = (98.0, 131.0, 165.0, 220.0, 294.0, 392.0)

    def one(job):
        hz, f0, extra = job
        rng = np.random.default_rng(int(f0))
        n, on = int(2.0 * FS), int(1.0 * FS)
        t = np.arange(n - on) / FS
        h = np.arange(1, int(16000 / f0) + 1)
        x = np.zeros(n)
        x[on:] = np.minimum(1, t / 0.003) * (np.sin(2 * np.pi * np.outer(t, h * f0) + rng.uniform(0, 6.28, len(h))) @ (1 / h))
        x = S.add_resonance(0.25 * x / np.abs(x).max(), FS, hz, 12, 12) + 10 ** (-80 / 20) * rng.standard_normal(n)
        near = h[np.argmin(np.abs(h * f0 - hz))] * f0
        d = track(render(x, FS, STRONG | settings | extra).aligned()[0], near, 0.008) - track(x, near, 0.008)
        return [d[on + int(v * FS)] for v in times]
    jobs = [(hz, f0, extra) for extra in ({}, {"quality": "balanced"}) for hz in PLACES for f0 in pitches]
    got = np.array(list(pool.map(one, jobs))).reshape(2, len(PLACES), len(pitches), len(times)).mean(axis=2)
    print("fresh: mean cut (dB) at " + ", ".join(f"{1000 * v:.0f}" for v in times) + " ms after the onset. Second block: Balanced")
    for i, hz in enumerate(PLACES):
        print(f"{hz:6d}  " + " ".join(f"{v:5.1f}" for v in got[0, i]) + "   | " + " ".join(f"{v:5.1f}" for v in got[1, i]))


def section_noise(settings: dict, pool) -> None:
    n = int(8 * FS)
    rng = np.random.default_rng(5)
    white = 0.1 * rng.standard_normal(n)
    pink = S.pink_noise(8.0, FS, seed=6)[:n]
    bursts = sps.sosfilt(sps.butter(2, [4000, 10000], btype="band", fs=FS, output="sos"), white) * (np.sin(2 * np.pi * 3 * np.arange(n) / FS) > 0.3)
    drums = S.drum_loop(8.0, FS, seed=8).audio[:n]
    voice = S.voice_like(8.0, FS, seed=8).audio[:n]
    jobs = {"white noise": white, "pink noise": pink, "sibilant bursts": bursts, "drum loop": drums, "voice-like": voice}
    def one(item):
        name, x = item
        r = render(x, FS, settings, curves=True, block=256)
        bins = r.curves.shape[1] // 2
        cut = r.curves[int(3 * FS / r.hop):, :bins]
        k0, k1 = int(200 * r.fft_size / FS), int(14000 * r.fft_size / FS)
        c = cut[:, k0:k1]
        step = np.abs(np.diff(c[:: max(1, 512 // r.hop)], axis=0))
        return name, c.mean(), c.max(), c.std(axis=0).mean(), np.percentile(step, 99)
    print("noise: mean cut, largest cut, mean standard deviation in time, 99th percentile of the step in 10.7 ms (dB)")
    for name, *v in pool.map(one, jobs.items()):
        print(f"  {name:16s} " + "  ".join(f"{q:6.3f}" for q in v))


def section_voices(settings: dict, pool, which: str) -> None:
    mat = V.material(which)
    for mode in ("vocal", "hybrid"):
        rows = V.measure(mat, {"mode": mode, "midair": 0, "highair": 0, "density": 0} | settings, pool)
        print(f"voices ({which}, {mode}): worst band, worst 200-3000 Hz | net catch")
        for g in V.GROUPS:
            s = V.summary(mat, rows, g)
            print(f"  {g:16s} {s['harm']:6.2f} {s['low']:6.2f} | " + " ".join(f"{v:6.2f}" for v in s["net"]) + f"   mean {np.mean(s['net']):6.2f}")


def main():
    args = sys.argv[1:]
    settings = {"quality": "zero"} | dict(a.split("=", 1) for a in args if "=" in a)
    names = [a for a in args if "=" not in a] or ["new", "known", "noise"]
    with ThreadPoolExecutor(10) as pool:
        for i, name in enumerate(names):
            if name == "voices":
                section_voices(settings, pool, names[i + 1] if i + 1 < len(names) and names[i + 1] in ("dev", "held") else "dev")
            elif name in ("new", "known", "fresh", "noise"):
                globals()["section_" + name](settings, pool)


if __name__ == "__main__":
    main()

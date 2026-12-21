"""Match with a reference recording: how close the result comes to the reference's tonal balance, and what it costs.

  distance   RMS over third-octave bands (100 Hz - 10 kHz, levels smoothed over an octave: the balance, not the notes) of
             output minus reference, mean difference removed, before and after; amount 50 % and 100 %, range 6 dB
  loudness   change of the integrated loudness (BS.1770, K-weighted) caused by the match
  hiss       a voice with pauses that hold hiss: change of the hiss in the pauses, against the change of the voice there
Material: synthetic signals; VocalSet (CC BY 4.0, local copy, SPECTRAIR_VOCALSET), never distributed.

usage: v03_reference.py [key=value ...]   (engine settings; default: resonance control off, to see the match alone)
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
CENTRES = 1000 * 2 ** (np.arange(-10, 11) / 3)   # 100 Hz .. 10 kHz


def thirds(x: np.ndarray) -> np.ndarray:
    f, p = sps.welch(x, FS, nperseg=8192)
    out = []
    for c in CENTRES:
        m = (f >= c * 2 ** (-1 / 6)) & (f < c * 2 ** (1 / 6))
        out.append(10 * np.log10(p[m].sum() + 1e-30))
    return np.array(out)


def balance(x: np.ndarray) -> np.ndarray:
    """Third-octave levels smoothed over an octave: the tonal balance, without the notes."""
    t = thirds(x)
    i = np.arange(len(t))
    w = np.exp(-0.5 * ((i[:, None] - i[None, :]) / (3 / 2.355)) ** 2)
    return (w @ t) / w.sum(axis=1)


def distance(a: np.ndarray, b: np.ndarray) -> float:
    d = balance(a) - balance(b)
    return float(np.sqrt(np.mean((d - d.mean()) ** 2)))


def loudness(x: np.ndarray) -> float:
    """Integrated loudness without gating (the material has no silence where it matters), dB."""
    b1, a1 = [1.53512485958697, -2.69169618940638, 1.19839281085285], [1.0, -1.69065929318241, 0.73248077421585]
    b2, a2 = [1.0, -2.0, 1.0], [1.0, -1.99004745483398, 0.99007225036621]
    y = sps.lfilter(b2, a2, sps.lfilter(b1, a1, x))
    return float(10 * np.log10(np.mean(y ** 2) + 1e-30))


def eq(x: np.ndarray, shelf_db: float = 4.0, bell_db: float = -3.0) -> np.ndarray:
    """A known change of balance: high shelf at 4 kHz, bell at 300 Hz (one octave)."""
    y = S.add_resonance(x, FS, 300, bell_db, 1.4)
    b, a = high_shelf(4000, shelf_db)
    return sps.lfilter(b, a, y)


def high_shelf(f0: float, gain_db: float):
    A, w = 10 ** (gain_db / 40), 2 * np.pi * f0 / FS
    alpha = np.sin(w) / 2 * np.sqrt(2)
    cw, sa = np.cos(w), 2 * np.sqrt(A) * alpha
    b = [A * ((A + 1) + (A - 1) * cw + sa), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sa)]
    a = [(A + 1) - (A - 1) * cw + sa, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sa]
    return np.array(b) / a[0], np.array(a) / a[0]


def cases():
    out = []
    pink = S.pink_noise(20.0, FS, seed=1)
    out.append(("pink noise -> tilted pink noise", pink, eq(S.pink_noise(20.0, FS, seed=2))))
    singers = V.SINGERS["dev"] + V.SINGERS["held"]
    # One song of a singer against another song of the same singer with a known change of balance, and against
    # another singer (no known answer: how far it moves).
    for a, b, style, index in ((singers[0], singers[0], "straight", 0), (singers[3], singers[3], "spoken", 0), (singers[8], singers[8], "vibrato", 0),
                               (singers[0], singers[0], "straight", 1), (singers[3], singers[3], "straight", 1), (singers[8], singers[8], "vibrato", 1),
                               (singers[1], singers[7], "straight", 1), (singers[6], singers[2], "vibrato", 1)):
        x, r = V.vocalset(a, style, 20.0, 0), V.vocalset(b, style, 20.0, index)
        if x is None or r is None:
            continue
        name = f"{style} {a} -> " + ((("same song" if index == 0 else "other song") + ", EQ") if a == b else b)
        out.append((name, V.tile(x, 20.0), eq(V.tile(r, 20.0)) if a == b else V.tile(r, 20.0)))
    drums = S.drum_loop(20.0, FS, seed=4).audio
    if len(out) > 1:
        out.append(("sung voice -> drum loop (unsuited)", out[1][1], drums[: int(20 * FS)]))
    return out


def main():
    settings = {"depth": 0, "midair": 0, "highair": 0, "density": 0} | dict(a.split("=", 1) for a in sys.argv[1:] if "=" in a)
    mat = cases()

    def one(job):
        name, x, r = job
        rows = [distance(x, r)]
        for amount in (0.5, 1.0):
            y = render(x, FS, settings, reference=r, match=(amount, 6.0)).aligned()[0]
            rows += [distance(y, r), loudness(y) - loudness(x)]
        return name, rows
    with ThreadPoolExecutor(6) as pool:
        got = list(pool.map(one, mat))
    print("distance from the reference's balance (dB RMS, third octaves 100 Hz-10 kHz) | loudness change (dB)")
    print(f"{'':44s} before   50 %  (loud)   100 % (loud)")
    for name, r in got:
        print(f"  {name:42s} {r[0]:5.2f}  {r[1]:5.2f} ({r[2]:+.2f})  {r[3]:5.2f} ({r[4]:+.2f})")

    # Hiss in the pauses of a voice, reference brighter than the voice.
    v = V.vocalset(V.SINGERS["dev"][2], "spoken", 20.0)
    if v is not None:
        n = int(20 * FS)
        gate = np.zeros(n)
        voice = V.tile(v, 10.0)
        gate[: len(voice)] = 1
        x = np.zeros(n)
        x[: len(voice)] = voice
        rng = np.random.default_rng(3)
        hiss = 10 ** (-62 / 20) * rng.standard_normal(n)
        x = x + hiss
        y = render(x, FS, settings, reference=eq(V.tile(v, 20.0), 8.0, 0.0), match=(1.0, 6.0)).aligned()[0]
        band = sps.butter(4, [5000, 12000], btype="band", fs=FS, output="sos")
        hx, hy = sps.sosfilt(band, x), sps.sosfilt(band, y)
        pause, sung = slice(int(12 * FS), n), slice(int(1 * FS), int(9 * FS))
        print(f"hiss: 5-12 kHz in the pauses {10 * np.log10(np.mean(hy[pause] ** 2) / np.mean(hx[pause] ** 2)):+.2f} dB, "
              f"with the voice {10 * np.log10(np.mean(hy[sung] ** 2) / np.mean(hx[sung] ** 2)):+.2f} dB (reference: +8 dB above 4 kHz)")


if __name__ == "__main__":
    main()

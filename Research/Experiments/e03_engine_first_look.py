"""E03 - First measurements of the C++ engine (resonance control only).

Signals: 200 Hz harmonic tone with a +12 dB Q15 resonance at 3 kHz (and the same tone clean), pink
noise with the same resonance, synthetic voice with a +10 dB Q12 resonance at 3.5 kHz.
Measures (level-aligned, from 0.5 s): change of each harmonic (dB), mean reduction telemetry,
null test at depth 0.
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Python"))
from zsp import signals as S, metrics as M  # noqa: E402
from zsp.render import render  # noqa: E402

FS = 48000.0


def harmonic_levels(x, f0, freqs):
    seg = x[int(0.5 * FS):]
    w = np.hanning(len(seg))
    spec = np.abs(np.fft.rfft(seg * w)) ** 2
    df = FS / len(seg)
    return np.array([10 * np.log10(np.sum(spec[int(round(f / df)) - 3:int(round(f / df)) + 4]) + 1e-30) for f in freqs])


def run(settings):
    tone = S.harmonic_tone(200, 3.0, FS, slope_db_oct=-6, amp=0.3)
    res = S.add_resonance(tone, FS, 3000, 12, 15)
    freqs = [400, 1000, 2000, 2800, 3000, 3200, 5000, 8000]
    out = {}
    for name, x in (("tone+res", res), ("clean tone", tone)):
        r = render(x, FS, settings)
        y = r.aligned()[0]
        d = harmonic_levels(y, 200, freqs) - harmonic_levels(x, 200, freqs)
        out[name] = (d, float(np.mean(r.column("mean_reduction_db")[20:])), r.latency)
    return freqs, out


if __name__ == "__main__":
    base = {"depth": 1.0, "sensitivity": 0.6, "mode": "control"}
    freqs, out = run(base)
    print("harmonic change (dB) at", freqs)
    for k, (d, mr, lat) in out.items():
        print(f"  {k:12s}", " ".join(f"{v:+6.2f}" for v in d), f"| mean reduction {mr:.2f} dB | latency {lat}")
    # Null test at depth 0
    x = S.voice_like(3.0, FS, seed=2).audio
    r = render(x, FS, {"depth": 0.0, "midair": 0.0, "highair": 0.0, "density": 0.0})
    y = r.aligned()[0]
    err = np.max(np.abs(y[:len(x) - r.latency] - x[:len(x) - r.latency]))
    print(f"null test depth 0: max |error| = {err:.2e} ({20*np.log10(err/np.max(np.abs(x))+1e-30):.1f} dB re peak)")
    # Pink noise and voice with resonance: reduction at the resonance vs elsewhere (LTAS difference)
    for name, x, fr in (("pink noise + res 3k", S.add_resonance(S.pink_noise(4.0, FS, seed=3), FS, 3000, 12, 15), 3000),
                        ("voice + res 3.5k", S.add_resonance(S.voice_like(6.0, FS, seed=5).audio, FS, 3500, 10, 12), 3500),
                        ("clean voice", S.voice_like(6.0, FS, seed=5).audio, 3500)):
        r = render(x, FS, base)
        y = r.aligned()[0]
        f, lx = M.ltas_db(x[int(0.5*FS):], FS)
        _, ly = M.ltas_db(y[int(0.5*FS):], FS)
        d = ly - lx
        at = float(np.mean(d[(f > fr * 0.97) & (f < fr * 1.03)]))
        away = (f > 200) & (f < 16000) & (np.abs(f - fr) > 600)
        print(f"{name:20s}: change at resonance {at:+.2f} dB, elsewhere median {np.median(d[away]):+.2f} / p5 {np.percentile(d[away], 5):+.2f} dB,"
              f" mean reduction {np.mean(r.column('mean_reduction_db')[20:]):.2f} dB")

"""Restore on real lossy files: is the end of the band found, how soon, and how close do the new highs come?

The "dev" (or "held") recordings go through ffmpeg's encoders and back to 48 kHz; Restore works in Auto. Untouched
recordings must stay untouched: any cutoff found there is a false alarm.

usage: v06_codecs.py [--set dev|held] [--each 6] [--alarms]
"""
from __future__ import annotations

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
import v06_material as M  # noqa: E402
import v06_restore as R  # noqa: E402

FS = 48000
CODECS = {"MP3 64k": ("mp3", ["-c:a", "libmp3lame", "-b:a", "64k", "-ar", "44100"]), "MP3 32k": ("mp3", ["-c:a", "libmp3lame", "-b:a", "32k", "-ar", "44100"]),
          "MP3 24k": ("mp3", ["-c:a", "libmp3lame", "-b:a", "24k"]), "AAC 48k": ("m4a", ["-c:a", "aac", "-b:a", "48k"]),
          "Opus 24k": ("opus", ["-c:a", "libopus", "-b:a", "24k", "-application", "audio"]), "Opus 16k": ("opus", ["-c:a", "libopus", "-b:a", "16k", "-application", "voip"]),
          "16 kHz file": ("wav", ["-ar", "16000"]), "telephone": ("wav", ["-af", "highpass=f=300,lowpass=f=3400:p=2,aresample=8000", "-c:a", "pcm_mulaw"])}


def through(x: np.ndarray, ext: str, options: list[str]) -> np.ndarray:
    with tempfile.TemporaryDirectory() as d:
        a, b = str(Path(d) / "a.wav"), str(Path(d) / ("b." + ext))
        wavfile.write(a, FS, x.astype(np.float32))
        subprocess.run(["ffmpeg", "-v", "error", "-i", a, "-ac", "1", *options, b], check=True, capture_output=True)
        r = subprocess.run(["ffmpeg", "-v", "error", "-i", b, "-ac", "1", "-ar", str(FS), "-f", "f32le", "-"], check=True, capture_output=True)
        y = np.frombuffer(r.stdout, np.float32).astype(float)
    # line the two up (encoder delay)
    n = 1 << 18
    m = min(len(x), len(y), n)
    c = np.fft.irfft(np.fft.rfft(y[:m], 2 * n) * np.conj(np.fft.rfft(x[:m], 2 * n)))
    lag = int(np.argmax(c))
    lag -= 2 * n if lag > n else 0
    y = y[lag:] if lag >= 0 else np.concatenate([np.zeros(-lag), y])
    return np.pad(y, (0, max(0, len(x) - len(y))))[: len(x)]


def engine(x: np.ndarray, algorithm: int) -> tuple[np.ndarray, float, float]:
    """Output in line with the input, cutoff at the end, seconds until it was found."""
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        wavfile.write(d / "in.wav", FS, np.pad(x, (0, 8192)).astype(np.float32))
        cmd = [str(exe()), "--in", str(d / "in.wav"), "--out", str(d / "out.wav"), "--restore-dump", str(d / "r.npy")]
        for kv in ("restore=1", "mode=enhance", f"algorithm={algorithm}"):
            cmd += ["--set", kv]
        out = subprocess.run(cmd, check=True, capture_output=True, text=True).stdout
        latency = int(out.split()[-1])
        y = wavfile.read(d / "out.wav")[1].astype(float)[latency: latency + len(x)]
        cut = np.load(d / "r.npy")[: len(x) // 512, -1]
    found = float(np.argmax(cut > 0) * 512 / FS) if cut.max() > 0 else np.nan
    return y, float(cut[-1]), found


def end_of_band(x: np.ndarray) -> float:
    """Highest frequency within 30 dB of the kilohertz below it (long-term spectrum, 250 Hz bands)."""
    e = [M.level_db(x, f, f + 250) for f in np.arange(1000, 20000, 250)]
    for i in range(len(e) - 1, 4, -1):
        if e[i] > max(e[i - 4: i]) - 30 and e[i] > max(e) - 95:
            return 1250.0 + 250 * i
    return 0.0


def main():
    args, part, each, alarms = sys.argv[1:], "dev", 6, False
    while args:
        if args[0] == "--alarms":
            alarms, args = True, args[1:]
        else:
            part, each = (args[1], each) if args[0] == "--set" else (part, int(args[1]))
            args = args[2:]
    clips = M.load(part)
    with ThreadPoolExecutor(R.WORKERS) as pool:
        if alarms:
            jobs = [(c, a) for c in clips for a in (5, 6)]
            cuts = list(pool.map(lambda j: engine(j[0][2].astype(float), j[1])[1:], jobs))
            for a in (5, 6):
                bad = [(j[0][1], round(c[0])) for j, c in zip(jobs, cuts) if j[1] == a and (c[0] > 0 or not np.isnan(c[1]))]
                print(f"untouched recordings, algorithm {a}: {len(bad)} false alarms in {len(clips)}  {bad}")
            return
        chosen = [c for g in M.GROUPS for c in [q for q in clips if q[0] == g][:each] if g != "guitar"]
        labels = list(pool.map(lambda c: R.kinds(c[2].astype(float)), chosen))
        print(f"{part}, {len(chosen)} recordings: found at (median Hz, end of the band in brackets), after s | RMS error above it, voiced / unvoiced (dB)")
        for name, (ext, options) in CODECS.items():
            files = list(pool.map(lambda c: through(c[2].astype(float), ext, options), chosen))
            ends = list(pool.map(end_of_band, files))
            line = f"{name:12s}"
            for a in (5, 6):
                r = list(pool.map(lambda x: engine(x, a), files))
                good = [i for i in range(len(r)) if r[i][1] > 0]
                es = [R.errors(chosen[i][2].astype(float), r[i][0], ends[i], labels[i]) for i in range(len(r)) if ends[i] > 0]
                rms = [np.mean([np.sqrt((e[k] ** 2).mean()) for e in es if e[k].size]) if any(e[k].size for e in es) else np.nan for k in ("voiced", "unvoiced")]
                line += f"   v0.{a}: {len(good):2d}/{len(r)} at {np.median([r[i][1] for i in good]) if good else np.nan:6.0f} ({np.median(ends):6.0f}), {np.nanmedian([r[i][2] for i in range(len(r))]):4.1f} s | {rms[0]:5.1f} / {rms[1]:5.1f}"
            print(line, flush=True)


if __name__ == "__main__":
    import warnings
    warnings.simplefilter("ignore")
    main()

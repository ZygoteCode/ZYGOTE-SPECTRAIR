"""Full-band material for v0.6 (Restore, LEARN): voices split by person into three sets, and instruments.

  fit    statistics may be computed from it
  dev    decisions may be taken on it
  held   looked at once, for the report

Local copies only, never distributed; the paths come from environment variables:
  SPECTRAIR_VCTK       CSTR VCTK Corpus 0.92 (CC BY 4.0), read sentences, 48 kHz, one folder per speaker
  SPECTRAIR_TSP        TSP Speech Database (BSD style), 48 kHz, one folder per speaker (held only)
  SPECTRAIR_URSING     URSing, voices only (CC BY 4.0), 44.1 kHz, one file per song
  SPECTRAIR_VOCALSET   VocalSet 1.1 (CC BY 4.0), 44.1 kHz
  SPECTRAIR_PTDB       PTDB-TUG, folder "SPEECH DATA" (ODbL 1.0), 48 kHz
  SPECTRAIR_GUITARSET  GuitarSet, microphone recordings (CC BY 4.0), 44.1 kHz
  SPECTRAIR_FMA        songs of the Free Music Archive under CC0 or CC BY only (MP3 files; those that reach 19 kHz are used)
None of VCTK, TSP, URSing, GuitarSet and FMA had been used by this project before v0.6.

A clip is (group, person, signal): mono, 48 kHz, silences longer than 0.3 s shortened, peak at 0.5. Clips are cached in
build/v06 (not in the repository).
"""
from __future__ import annotations

import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
CACHE = ROOT / "build" / "v06"
FS = 48000
SECONDS = 12.0
VOCALSET = {"fit": ("female3", "female6", "female9", "male3", "male6", "male7", "male10", "male11"),
            "dev": ("female1", "female4", "female7", "male2", "male5", "male9"),
            "held": ("female2", "female5", "female8", "male1", "male4", "male8")}
PTDB = {"fit": (), "dev": ("F01", "F03", "M01", "M03"), "held": ("F05", "F08", "M06", "M09")}
VCTK_COUNT = {"fit": 28, "dev": 10, "held": 12}
URSING_COUNT = {"fit": 20, "dev": 8, "held": 12}
GUITAR_COUNT = {"fit": 16, "dev": 8, "held": 10}
MUSIC_COUNT = {"fit": 36, "dev": 14, "held": 20}


def folder(variable: str) -> Path | None:
    root = os.environ.get(variable)
    return Path(root) if root and Path(root).exists() else None


def decode(path: Path, start: float = 0.0, seconds: float | None = None) -> np.ndarray:
    """Any audio file as mono float at 48 kHz."""
    cmd = ["ffmpeg", "-v", "error"]
    if start > 0.0:
        cmd += ["-ss", str(start)]
    if seconds is not None:
        cmd += ["-t", str(seconds)]
    cmd += ["-i", str(path), "-ac", "1", "-af", f"aresample={FS}:filter_size=64:cutoff=0.97", "-f", "f32le", "-"]
    return np.frombuffer(subprocess.run(cmd, capture_output=True, check=True).stdout, dtype=np.float32).astype(np.float64)


def tighten(x: np.ndarray, seconds: float = SECONDS) -> np.ndarray:
    """Pauses longer than 0.3 s shortened to that, cut to length, peak at 0.5."""
    hop = 480
    n = len(x) // hop
    level = np.sqrt((x[: n * hop].reshape(n, hop) ** 2).mean(axis=1))
    active = level > 0.01 * np.quantile(level, 0.95)
    keep = np.zeros(n, bool)
    last = -10 ** 9
    for i in range(n):
        if active[i]:
            last = i
        keep[i] = i - last <= 30
    y = x[: n * hop].reshape(n, hop)[keep].reshape(-1)[: int(seconds * FS)]
    return (0.5 * y / max(1e-9, np.abs(y).max())).astype(np.float32)


def full_band(x: np.ndarray) -> bool:
    """No step of more than 25 dB between neighbouring 1.5 kHz bands from 5 to 18.8 kHz: nothing has cut this recording."""
    steps = [level_db(x, lo, lo + 800.0) for lo in np.arange(5000.0, 18001.0, 1500.0)] + [level_db(x, 18000, 18800)]
    return min(b - a for a, b in zip(steps[:-1], steps[1:])) > -25.0


def split(names: list[str], count: dict[str, int], seed: int) -> dict[str, list[str]]:
    order = list(np.random.default_rng(seed).permutation(sorted(names)))
    out, at = {}, 0
    for part in ("fit", "dev", "held"):
        out[part] = sorted(order[at: at + count[part]])
        at += count[part]
    return out


GROUPS = ("read", "sung", "guitar", "music")


def build(part: str, group: str, take: int = 1) -> list[tuple[str, str, np.ndarray]]:
    """take 2: the same people, guitars and songs in another recording (another passage), in the same order."""
    second = take == 2
    out = []
    read, sung = group == "read", group == "sung"
    if read and (root := folder("SPECTRAIR_VCTK")):
        people = [p.name for p in root.iterdir() if p.is_dir()]
        for name in split(people, VCTK_COUNT, 6)[part]:
            files = sorted((root / name).glob("*_mic1.flac"))[12:20] if second else sorted((root / name).glob("*_mic1.flac"))[4:12]
            out.append(("read", "vctk-" + name, tighten(np.concatenate([decode(f) for f in files]))))
    if read and part == "held" and (root := folder("SPECTRAIR_TSP")):
        for name in ("FA", "FC", "FE", "FG", "FI", "FK", "MA", "MC", "ME", "MG", "MI", "MK"):
            files = sorted((root / name).glob("*.wav"))[7:14] if second else sorted((root / name).glob("*.wav"))[:7]
            if files:
                out.append(("read", "tsp-" + name, tighten(np.concatenate([decode(f) for f in files]))))
    if read and (root := folder("SPECTRAIR_PTDB")):
        for name in PTDB[part]:
            files = sorted((root / ("FEMALE" if name[0] == "F" else "MALE") / "MIC" / name).glob("*.wav"))[slice(6, 10) if second else slice(2, 6)]
            out.append(("read", "ptdb-" + name, tighten(np.concatenate([decode(f) for f in files]))))
    if sung and (root := folder("SPECTRAIR_VOCALSET")):
        for name in VOCALSET[part]:
            for style in ("straight", "vibrato"):
                files = sorted((root / name / "excerpts" / style).glob("*.wav"))
                if files:
                    out.append(("sung", f"vocalset-{name}-{style}", tighten(decode(files[min(1, len(files) - 1)] if second else files[0], 0.0, 40.0))))
    if sung and (root := folder("SPECTRAIR_URSING")):
        for name in split([p.stem for p in root.glob("*.flac")], URSING_COUNT, 7)[part]:
            out.append(("sung", "ursing-" + name, tighten(decode(root / (name + ".flac"), 100.0 if second else 20.0, 80.0))))
    if group == "guitar" and (root := folder("SPECTRAIR_GUITARSET")):
        for name in split([p.stem for p in root.glob("*.wav")], GUITAR_COUNT, 8)[part]:
            # the other part of the same piece, on the same guitar and microphone
            other = name.replace("_solo_", "_COMP_").replace("_comp_", "_solo_").replace("_COMP_", "_comp_")
            out.append(("guitar", "guitar-" + name, tighten(decode(root / ((other if second else name) + ".wav"), 0.0, 20.0))))
    if group == "music" and (root := folder("SPECTRAIR_FMA")):
        # Two hundred songs in a fixed order; the first ones that reach 19 kHz: 36 to fit, 14 to develop, 20 to judge.
        wanted = sum(MUSIC_COUNT.values())
        first = sum(MUSIC_COUNT[p] for p in ("fit", "dev", "held")[: ("fit", "dev", "held").index(part)])
        found = 0

        def song(name):
            try:
                x = tighten(decode(root / name, 4.0, SECONDS + 1.0))
            except subprocess.CalledProcessError:  # shorter than that
                return None
            return x if len(x) >= 0.9 * SECONDS * FS and full_band(x) else None

        names = np.random.default_rng(9).permutation(sorted(p.name for p in root.glob("*.mp3")))[:300]
        with ThreadPoolExecutor(6) as pool:
            songs = pool.map(song, names)
        for name, x in zip(names, songs):
            if x is None:
                continue
            if first <= found < first + MUSIC_COUNT[part]:
                out.append(("music", "fma-" + name[:-4], tighten(decode(root / name, 4.0 + SECONDS + 1.0, SECONDS + 1.0)) if second else x))
            found += 1
            if found >= wanted:
                break
    return out


def load(part: str, groups: tuple[str, ...] = GROUPS, take: int = 1) -> list[tuple[str, str, np.ndarray]]:
    CACHE.mkdir(parents=True, exist_ok=True)
    out = []
    for group in groups:
        path = CACHE / f"material_{part}_{group}{'_2' if take == 2 else ''}.npz"
        if not path.exists():
            clips = build(part, group, take)
            np.savez(path, names=np.array([f"{g}|{p}" for g, p, _ in clips]), **{f"x{i}": x for i, (_, _, x) in enumerate(clips)})
        data = np.load(path)
        out += [(*name.split("|"), data[f"x{i}"]) for i, name in enumerate(data["names"])]
    if not out:
        sys.exit("no dataset found: see the environment variables in " + __file__)
    if take == 2:                   # the same choice as the first take
        names = {c[1] for c in load(part, groups)}
        return [c for c in out if c[1] in names]
    return [c for c in out if c[0] != "music" or full_band(c[2])]


def level_db(x: np.ndarray, lo: float, hi: float, n: int = 4096) -> float:
    """Mean power between two frequencies, dB."""
    frames = np.lib.stride_tricks.sliding_window_view(x, n)[:: n // 2] * np.hanning(n)
    p = (np.abs(np.fft.rfft(frames, axis=1)) ** 2).mean(axis=0)
    f = np.fft.rfftfreq(n, 1 / FS)
    return float(10 * np.log10(p[(f >= lo) & (f < hi)].mean() + 1e-30))


if __name__ == "__main__":
    for part in sys.argv[1:] or ("fit", "dev"):
        clips = load(part)
        print(f"{part}: {len(clips)} clips, {sum(len(x) for _, _, x in clips) / FS:.0f} s")
        for group, person, x in clips:
            bands = [level_db(x, a, b) for a, b in ((2000, 4000), (4000, 8000), (8000, 12000), (12000, 15000), (15000, 17500), (17500, 20000), (20000, 21500))]
            print(f"  {group:7s}{person:34s}{len(x) / FS:5.1f} s  " + " ".join(f"{b - bands[0]:6.1f}" for b in bands[1:]))

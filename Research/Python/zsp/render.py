"""Runs the production DSP (spectrair_render) on arrays and returns output, telemetry and curves."""
from __future__ import annotations

import json
import os
import subprocess
import tempfile
from dataclasses import dataclass
from pathlib import Path

import numpy as np
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[3]
DEFAULT_EXE = ROOT / "build" / "release" / "Tools" / "spectrair_render.exe"


# Silence appended to every render so that the latency-compensated output covers the whole input:
# cutting the aligned output short (or padding it with zeros) puts a step into the last analysis
# frames, whose leakage fills deep spectral valleys and reads as a processing artefact.
TAIL_SAMPLES = 4 * 4096 + 64   # longer than the largest latency (Ultra at 176.4/192 kHz)


@dataclass
class RenderResult:
    output: np.ndarray            # (channels, input samples + TAIL_SAMPLES), as rendered
    latency: int
    telemetry: np.ndarray | None  # (frames, columns), frames of the original input only
    columns: list[str]
    curves: np.ndarray | None     # (frames, 2 * bins): reduction then lift, channel 0
    fft_size: int
    hop: int
    n_input: int                  # length of the input before the appended silence

    def column(self, name: str) -> np.ndarray:
        return self.telemetry[:, self.columns.index(name)]

    def aligned(self) -> np.ndarray:
        """Output shifted back by the reported latency: complete and as long as the input."""
        return self.output[:, self.latency:self.latency + self.n_input]


def exe() -> Path:
    p = Path(os.environ.get("SPECTRAIR_RENDER", DEFAULT_EXE))
    if not p.exists():
        raise FileNotFoundError(f"spectrair_render not found at {p}; build it with scripts/build.ps1")
    return p


def render(x: np.ndarray, fs: float, settings: dict | None = None, sidechain: np.ndarray | None = None,
           curves: bool = False, block: int = 512, song: np.ndarray | None = None,
           profile: Path | str | None = None, dump: Path | str | None = None, reference: np.ndarray | None = None,
           match: tuple[float, float] = (0.5, 6.0), match_dump: Path | str | None = None,
           renderer: Path | str | None = None) -> RenderResult:
    """song: the song profile is learned from it first, with the same settings (dump: and written to this file);
    profile: use one written before. reference: match the tonal balance of this recording (match: amount, range dB;
    match_dump: rows written by spectrair_render --match-dump). renderer: this executable instead of SPECTRAIR_RENDER (safe
    with threads)."""
    x = np.atleast_2d(x).astype(np.float32)
    n_input = x.shape[1]
    x = np.pad(x, ((0, 0), (0, TAIL_SAMPLES)))
    if sidechain is not None:
        sidechain = np.pad(np.atleast_2d(sidechain).astype(np.float32), ((0, 0), (0, TAIL_SAMPLES)))
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        wavfile.write(d / "in.wav", int(fs), x.T)
        cmd = [str((Path(renderer) if renderer else exe())), "--in", str(d / "in.wav"), "--out", str(d / "out.wav"), "--telemetry", str(d / "tel.npy"), "--block", str(block)]
        if sidechain is not None:
            wavfile.write(d / "sc.wav", int(fs), np.atleast_2d(sidechain).astype(np.float32).T)
            cmd += ["--sc", str(d / "sc.wav")]
        if curves:
            cmd += ["--curves", str(d / "curves.npy")]
        if song is not None:
            wavfile.write(d / "song.wav", int(fs), np.atleast_2d(song).astype(np.float32).T)
            cmd += ["--song", str(d / "song.wav")]
            if dump is not None:
                cmd += ["--song-dump", str(dump)]
        elif profile is not None:
            cmd += ["--song-load", str(profile)]
        if reference is not None:
            wavfile.write(d / "ref.wav", int(fs), np.atleast_2d(reference).astype(np.float32).T)
            cmd += ["--reference", str(d / "ref.wav"), "--match", f"{match[0]},{match[1]}"]
            if match_dump is not None:
                cmd += ["--match-dump", str(match_dump)]
        for k, v in (settings or {}).items():
            cmd += ["--set", f"{k}={v}"]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            raise RuntimeError(r.stderr)
        _, y = wavfile.read(d / "out.wav")
        meta = json.loads((d / "tel.npy.json").read_text())
        tel = np.load(d / "tel.npy")
        cur = np.load(d / "curves.npy") if curves else None
    y = np.atleast_2d(y.T.astype(np.float64))
    frames = -(-n_input // int(meta["hop"]))   # frames that start inside the original input
    tel = tel[:frames]
    if cur is not None:
        cur = cur[:frames]
    return RenderResult(y, meta["latency_samples"], tel, meta["columns"], cur, meta["fft_size"], meta["hop"], n_input)

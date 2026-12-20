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


@dataclass
class RenderResult:
    output: np.ndarray            # (channels, samples)
    latency: int
    telemetry: np.ndarray | None  # (frames, columns)
    columns: list[str]
    curves: np.ndarray | None     # (frames, 2 * bins): reduction then lift, channel 0
    fft_size: int
    hop: int

    def column(self, name: str) -> np.ndarray:
        return self.telemetry[:, self.columns.index(name)]

    def aligned(self) -> np.ndarray:
        """Output shifted back by the reported latency (same length, zero padded)."""
        y = np.zeros_like(self.output)
        y[:, : self.output.shape[1] - self.latency] = self.output[:, self.latency:]
        return y


def exe() -> Path:
    p = Path(os.environ.get("SPECTRAIR_RENDER", DEFAULT_EXE))
    if not p.exists():
        raise FileNotFoundError(f"spectrair_render not found at {p}; build it with scripts/build.ps1")
    return p


def render(x: np.ndarray, fs: float, settings: dict | None = None, sidechain: np.ndarray | None = None,
           curves: bool = False, block: int = 512) -> RenderResult:
    x = np.atleast_2d(x).astype(np.float32)
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        wavfile.write(d / "in.wav", int(fs), x.T)
        cmd = [str(exe()), "--in", str(d / "in.wav"), "--out", str(d / "out.wav"), "--telemetry", str(d / "tel.npy"), "--block", str(block)]
        if sidechain is not None:
            wavfile.write(d / "sc.wav", int(fs), np.atleast_2d(sidechain).astype(np.float32).T)
            cmd += ["--sc", str(d / "sc.wav")]
        if curves:
            cmd += ["--curves", str(d / "curves.npy")]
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
    return RenderResult(y, meta["latency_samples"], tel, meta["columns"], cur, meta["fft_size"], meta["hop"])

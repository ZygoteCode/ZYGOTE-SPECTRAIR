"""Comparison with other products at equal reduction and equal loudness (v0.4).

Every product, ZYGOTE SPECTRAIR included, is played through spectrair_bench_host (Tools/BenchHost): the same files, the
same host, 48 kHz, blocks of 512, offline (non-real-time flag set), output aligned by the latency each product reports and
checked by cross-correlation. The other products are those installed and licensed on the development machine; their
versions are written in the raw results. Only their audio output is measured: nothing of their algorithms is copied.

Material: the held-out people of v02_voices.py (VocalSet CC BY 4.0 and PTDB-TUG ODbL 1.0, local copies only, never
distributed), 16 s each, measured from 6 s on (every product has settled), and synthetic signals.

resonance  catch: change at an added +10 dB Q12 resonance MINUS the change of the untouched file in the same band (cutting
           the clean voice there is no merit), mean over 400, 700, 1500, 3000 and 6000 Hz; harm: worst ERB band of the
           untouched recording (150 Hz-16 kHz); low: the same from 200 to 3000 Hz; flutter: standard deviation over frames
           (85 ms, hop 21 ms) of the change of each ERB band, mean over the bands from 200 Hz to 8 kHz (a static EQ scores
           0). All after matching the integrated loudness (BS.1770 K-weighting, no gate) of each output to its input.
           Every product is swept over its own amount; "equal reduction" interpolates each sweep at the catch of
           SPECTRAIR's defaults.
air        lift: change of 8-16 kHz on vowels; side effects at equal lift: sibilants (change of 5-11 kHz on fricatives
           minus that on vowels), noise floor (change of 6-16 kHz in the pauses), harsh band (2-5 kHz on vowels).
deess      reduction of 5-11 kHz on fricatives against the change of 5-11 kHz on vowels and the worst band below 4 kHz.
           Vowels and fricatives of air and deess were told apart in v0.4 by the share of 4-11 kHz in the frame. The v0.5
           detector of SPECTRAIR decides on the same quantity, so that rule favours it: since v0.5 every measure is also
           taken ("..._blind") on classes that never look at it - the laryngograph of PTDB-TUG for the read clips, the
           periodicity below 1.2 kHz (calibrated on the laryngograph of the dev readers) for the others.
rings      ring: change of the energy at an added ring (1.2 kHz, Q 30, +14 dB) 60-250 ms after each hit, minus the change of
           the drum loop without it; attack: change of the 0-15 ms peak level of each hit.

usage: v04_competitors.py material
       v04_competitors.py run TEST [PRODUCT ...] [--quick] [--parallel N]
       v04_competitors.py labels         (how well the periodicity rule finds the laryngograph's voicing)
       v04_competitors.py report [TAG]   (Markdown tables at equal reduction; TAG: the build of this plug-in, default @v04)
Results: Research/Reports/v0.4_raw/competitors/TEST/PRODUCT.json (one entry per amount); audio is deleted after measuring.
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal as sps
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp import signals as S  # noqa: E402
from zsp.evaluate import band_levels_db, erb_band_edges  # noqa: E402
from zsp import vst3state  # noqa: E402
import v02_voices as V  # noqa: E402

FS = 48000
START = 6.0
FREQS = (400, 700, 1500, 3000, 6000)
EDGES = erb_band_edges(150, 16000)
CENTRES = np.sqrt(EDGES[:-1] * EDGES[1:])
HOST = Path(os.environ.get("SPECTRAIR_BENCH_HOST", ROOT / "build" / "release" / "Tools" / "spectrair_bench_host.exe"))
WORK = Path(os.environ.get("SPECTRAIR_BENCH_DIR", ROOT / "build" / "bench"))
RAW = ROOT / "Research" / "Reports" / "v0.4_raw" / "competitors"
VST3 = Path(os.environ.get("COMMONPROGRAMFILES", r"C:\Program Files\Common Files")) / "VST3"
OWN = Path(os.environ.get("SPECTRAIR_BENCH_VST3", ROOT / "build" / "release" / "Source" / "Plugin" /
                          "ZygoteSpectrair_artefacts" / "Release" / "VST3" / "ZYGOTE SPECTRAIR.vst3"))
STATES = Path(os.environ.get("SPECTRAIR_BENCH_STATES", WORK / "states"))


def pct(*values: float) -> list[float]:
    return [v / 100.0 for v in values]


def lin(lo: float, hi: float, *values: float) -> list[float]:
    return [(v - lo) / (hi - lo) for v in values]


# Each product: plug-in, label, fixed settings ("set" normalised, "text" the product's own words, "state" a saved state),
# the amount swept (parameter, normalised values, labels) and the default amount if the product has one.
PRODUCTS = {
    "resonance": {
        "spectrair": dict(plugin=OWN, label="ZYGOTE SPECTRAIR, Balanced", amount=("Depth", pct(25, 50, 75, 100)),
                          labels=["25 %", "50 %", "75 %", "100 %"], default=1),
        "spectrair_deep": dict(plugin=OWN, label="ZYGOTE SPECTRAIR, Balanced, Deep Range", set={"Deep Range": 1.0},
                               amount=("Depth", pct(25, 50, 75, 100)), labels=["25 %", "50 %", "75 %", "100 %"], default=None),
        "soothe2": dict(plugin=VST3 / "oeksound" / "soothe2_x64.vst3", label="oeksound soothe2, soft",
                        amount=("depth", lin(-18, 18, -6, 0, 3, 8, 14)), labels=["-6", "0", "3", "8", "14"], default=2),
        "proq4": dict(plugin=VST3 / "FabFilter" / "FabFilter Pro-Q 4.vst3", label="FabFilter Pro-Q 4, spectral dynamics",
                      text={"Band 1 Used": "Used", "Band 1 Shape": "Bell", "Band 1 Spectral Enabled": "Enabled",
                            "Band 1 Dynamics Auto": "Dynamics Auto", "Band 1 Dynamics Enabled": "Dynamics Enabled"},
                      set={"Band 1 Frequency": None, "Band 1 Q": None, "Band 1 Threshold": 1.0},
                      freq_hz=2000.0, q=0.15,
                      amount=("Band 1 Dynamic Range", lin(-30, 30, -3, -6, -9, -12, -18)),
                      labels=["-3 dB", "-6 dB", "-9 dB", "-12 dB", "-18 dB"], default=None),
        "proq4_tilt": dict(plugin=VST3 / "FabFilter" / "FabFilter Pro-Q 4.vst3",
                           label="FabFilter Pro-Q 4, spectral dynamics with spectral tilt",
                           text={"Band 1 Used": "Used", "Band 1 Shape": "Bell", "Band 1 Spectral Enabled": "Enabled",
                                 "Band 1 Dynamics Auto": "Dynamics Auto", "Band 1 Dynamics Enabled": "Dynamics Enabled",
                                 "Band 1 Spectral Tilt": "On"},
                           set={"Band 1 Frequency": None, "Band 1 Q": None, "Band 1 Threshold": 1.0},
                           freq_hz=1500.0, q=0.1,
                           amount=("Band 1 Dynamic Range", lin(-30, 30, -3, -6, -9, -12, -18)),
                           labels=["-3 dB", "-6 dB", "-9 dB", "-12 dB", "-18 dB"], default=None),
        "stabilizer_cut": dict(plugin=VST3 / "iZotope" / "Ozone 12 Stabilizer.vst3", label="Ozone 12 Stabilizer, mode 1",
                               state="stabilizer_mode1.bin", amount=("STBL: Stereo/Main Amount", pct(25, 50, 75, 100)),
                               labels=["25", "50", "75", "100"], default=None),
        "stabilizer_shape": dict(plugin=VST3 / "iZotope" / "Ozone 12 Stabilizer.vst3", label="Ozone 12 Stabilizer, mode 0",
                                 state="stabilizer_mode0.bin", amount=("STBL: Stereo/Main Amount", pct(25, 50, 75, 100)),
                                 labels=["25", "50", "75", "100"], default=None),
        # smart:EQ 4 learns only in real time (v0.5 bench host: audio at the real pace on its own thread, message loop
        # running, editor open off screen); 16 s of the clip, then the learned curve is rendered offline. No amount
        # parameter is exposed to the host: one point.
        "smarteq4": dict(plugin=VST3 / "Sonible" / "smartEQ4.vst3", label="sonible smart:EQ 4, Universal, learned on the clip",
                         text={"Learn On/Off": "On", "Profile": "Universal"}, learn_seconds=16.0, editor=True, fresh=True,
                         amount=None, labels=["learned"], default=None, chunks=4),
        "sculptor": dict(plugin=VST3 / "iZotope" / "Neutron 5 Sculptor.vst3", label="Neutron 5 Sculptor, Vocals/Dialogue",
                         text_by_group={"sung, straight": {"SC Target": "Vocals"}, "sung, vibrato": {"SC Target": "Vocals"},
                                        "spoken": {"SC Target": "Dialogue"}, "read": {"SC Target": "Dialogue"}},
                         amount=("SC Amount", pct(25, 50, 75, 100)), labels=["25", "50", "75", "100"], default=None),
    },
    "air": {
        # Mid Air and High Air moved together (as Fresh Air's two knobs).
        # Mode Spectral Enhance: no resonance control, as the other products here.
        "spectrair": dict(plugin=OWN, label="ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air", text={"Mode": "Spectral Enhance"},
                          amount=(("Mid Air", "High Air"), pct(25, 50, 75, 100)), labels=["25 %", "50 %", "75 %", "100 %"], default=1),
        "spectrair_harmonics": dict(plugin=OWN, label="ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air + Harmonic Density",
                                    text={"Mode": "Spectral Enhance"},
                                    amount=(("Mid Air", "High Air", "Harmonic Density"), pct(25, 50, 75, 100)),
                                    labels=["25 %", "50 %", "75 %", "100 %"], default=None),
        "spectrair_ceiling12": dict(plugin=OWN, label="ZYGOTE SPECTRAIR, Spectral Enhance, Mid + High Air, Ceiling 12 dB",
                                    text={"Mode": "Spectral Enhance"}, set={"Enhancement Ceiling": 1.0},
                                    amount=(("Mid Air", "High Air"), pct(25, 50, 75, 100)), labels=["25 %", "50 %", "75 %", "100 %"],
                                    default=None),
        "freshair": dict(plugin=VST3 / "Slate Digital" / "Fresh Air.vst3", label="Slate Digital Fresh Air, Mid + High Air",
                         amount=(("Mid Air", "High Air"), pct(25, 50, 75, 100)), labels=["25 %", "50 %", "75 %", "100 %"], default=None),
        "clarity": dict(plugin=VST3 / "iZotope" / "Ozone 12 Clarity.vst3", label="Ozone 12 Clarity",
                        amount=("CLA: Stereo/Main Amount", pct(25, 50, 75, 100)), labels=["25", "50", "75", "100"], default=None),
        "ozone_exciter": dict(plugin=VST3 / "iZotope" / "Ozone 12 Exciter.vst3", label="Ozone 12 Exciter, band 1",
                              amount=("EXC: Stereo/Main Band 1 Amount", pct(25, 50, 75, 100)), labels=["25", "50", "75", "100"], default=None),
        "neutron_exciter": dict(plugin=VST3 / "iZotope" / "Neutron 5 Exciter.vst3", label="Neutron 5 Exciter, band 1 drive",
                                amount=("EXC B1 Drive", pct(25, 50, 75, 100)), labels=["25", "50", "75", "100"], default=None),
    },
    "deess": {
        # Depth at 1 %: the resonance control (which De-Ess belongs to) is on but cuts next to nothing.
        "spectrair": dict(plugin=OWN, label="ZYGOTE SPECTRAIR, De-Ess, Depth 1 %", set={"Depth": 0.01}, amount=("De-Ess", pct(25, 50, 75, 100)),
                          labels=["25 %", "50 %", "75 %", "100 %"], default=None),
        # Wide Band is the product's default and turns the whole signal down on a sibilant; Split Band only the high band.
        "prods": dict(plugin=VST3 / "FabFilter" / "FabFilter Pro-DS.vst3", label="FabFilter Pro-DS, Single Vocal, threshold -inf, Wide Band",
                      set={"Threshold": 0.0}, amount=("Range", lin(0, 24, 2, 4, 6, 9, 12)),
                      labels=["2 dB", "4 dB", "6 dB", "9 dB", "12 dB"], default=None),
        "prods_split": dict(plugin=VST3 / "FabFilter" / "FabFilter Pro-DS.vst3", label="FabFilter Pro-DS, Single Vocal, threshold -inf, Split Band",
                            set={"Threshold": 0.0}, text={"Band Processing": "Split Band"}, amount=("Range", lin(0, 24, 2, 4, 6, 9, 12)),
                            labels=["2 dB", "4 dB", "6 dB", "9 dB", "12 dB"], default=None),
        "soothe2": dict(plugin=VST3 / "oeksound" / "soothe2_x64.vst3", label="oeksound soothe2, soft, low cut 4.5 kHz",
                        text={"low cut freq": "4.5k"}, amount=("depth", lin(-18, 18, 0, 3, 8, 14)), labels=["0", "3", "8", "14"], default=None),
    },
    "rings": {
        "spectrair": dict(plugin=OWN, label="ZYGOTE SPECTRAIR, Selectivity 80 %", set={"Selectivity": 0.8},
                          amount=("Depth", pct(25, 50, 75, 100)), labels=["25 %", "50 %", "75 %", "100 %"], default=1),
        "spectrair_tonal": dict(plugin=OWN, label="ZYGOTE SPECTRAIR, Selectivity 80 %, Tonal Focus 100 %",
                                set={"Selectivity": 0.8, "Tonal Focus": 1.0}, amount=("Depth", pct(25, 50, 75, 100)),
                                labels=["25 %", "50 %", "75 %", "100 %"], default=None),
        "spiff": dict(plugin=VST3 / "oeksound" / "spiff_x64.vst3", label="oeksound spiff, cut",
                      text={"gain mode": "cut"}, amount=("cut depth", pct(20, 40, 60, 80, 100)),
                      labels=["2", "4", "6", "8", "10"], default=None),
        "soothe2": dict(plugin=VST3 / "oeksound" / "soothe2_x64.vst3", label="oeksound soothe2, soft",
                        amount=("depth", lin(-18, 18, 0, 3, 8, 14)), labels=["0", "3", "8", "14"], default=None),
        "stabilizer_cut": dict(plugin=VST3 / "iZotope" / "Ozone 12 Stabilizer.vst3", label="Ozone 12 Stabilizer, mode 1",
                               state="stabilizer_mode1.bin", amount=("STBL: Stereo/Main Amount", pct(25, 50, 75, 100)),
                               labels=["25", "50", "75", "100"], default=None),
    },
}


# --------------------------------------------------------------------------------------------------------------- audio
def write(path: Path, x: np.ndarray) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    wavfile.write(path, FS, np.asarray(x, np.float32))


def read(path: Path) -> np.ndarray:
    fs, d = wavfile.read(path)
    assert fs == FS
    return (d[:, 0] if d.ndim > 1 else d).astype(np.float64)


def loudness(x: np.ndarray) -> float:
    """Integrated loudness without gating, dB (BS.1770 K-weighting at 48 kHz)."""
    b1, a1 = [1.53512485958697, -2.69169618940638, 1.19839281085285], [1.0, -1.69065929318241, 0.73248077421585]
    b2, a2 = [1.0, -2.0, 1.0], [1.0, -1.99004745483398, 0.99007225036621]
    y = sps.lfilter(b2, a2, sps.lfilter(b1, a1, x))
    return float(10 * np.log10(np.mean(y ** 2) + 1e-30))


def lag(x: np.ndarray, y: np.ndarray, span: int = 4096) -> int:
    """Delay of y against x (samples) by cross-correlation over the measured part."""
    a = int(START * FS)
    seg_x, seg_y = x[a:a + 4 * FS], y[a:a + 4 * FS]
    c = sps.correlate(seg_y, seg_x, mode="full", method="fft")
    mid = len(seg_x) - 1
    window = c[mid - span: mid + span + 1]
    return int(np.argmax(window) - span)


def frame_bands(x: np.ndarray, n: int = 4096, hop: int = 1024) -> np.ndarray:
    """Power per ERB band and frame (frames, bands)."""
    w = np.hanning(n)
    starts = np.arange(1 + (len(x) - n) // hop) * hop
    f = np.fft.rfftfreq(n, 1 / FS)
    first = np.searchsorted(f, EDGES[:-1], side="left")
    last = np.searchsorted(f, EDGES[1:], side="left")
    out = np.empty((len(starts), len(EDGES) - 1))
    for i in range(0, len(starts), 256):
        block = np.stack([x[s:s + n] for s in starts[i:i + 256]]) * w
        p = np.abs(np.fft.rfft(block, axis=1)) ** 2
        cs = np.concatenate([np.zeros((len(block), 1)), np.cumsum(p, axis=1)], axis=1)
        out[i:i + len(block)] = cs[:, last] - cs[:, first]
    return out


# ------------------------------------------------------------------------------------------------------------ material
def clips(quick: bool = False, test: str = "resonance") -> list[dict]:
    """The clips of a test, each with its files (resonance: untouched and one per added resonance)."""
    index = WORK / "material" / test / "index.json"
    if not index.exists():
        raise SystemExit("run 'v04_competitors.py material' first")
    items = json.loads(index.read_text())
    if quick:
        seen, out = set(), []
        for it in items:
            if it["group"] not in seen:
                seen.add(it["group"])
                out.append(it)
        return out
    return items


def make_states() -> None:
    """States for the modes that are not parameters: Ozone 12 Stabilizer Mode 0 and 1, from the product's own default."""
    STATES.mkdir(parents=True, exist_ok=True)
    plugin = VST3 / "iZotope" / "Ozone 12 Stabilizer.vst3"
    dump = STATES / "stabilizer_default.bin"
    subprocess.run([str(HOST), "--plugin", str(plugin), "--params", "--state-out", str(dump)], capture_output=True, check=True)
    st = vst3state.load(dump)
    stab = st["doc"]["DSP State"]["Value"]["DSP Elements"]["Value"]["Stabilizer"]["Value"]
    for mode in (0, 1):
        stab["Mode"]["Value"] = mode
        vst3state.save(st, STATES / f"stabilizer_mode{mode}.bin")
    print(f"states written to {STATES}")


def frame_classes(x: np.ndarray, n: int = 2048, hop: int = 512) -> tuple[np.ndarray, np.ndarray]:
    """Per frame of the clean input: 0 vowel / voiced, 1 fricative (4-11 kHz carries more than below 4 kHz), 2 pause
    (45 dB below the loudest frames); and the frame starts."""
    w = np.hanning(n)
    starts = np.arange(1 + (len(x) - n) // hop) * hop
    f = np.fft.rfftfreq(n, 1 / FS)
    p = np.abs(np.fft.rfft(np.stack([x[s:s + n] for s in starts]) * w, axis=1)) ** 2
    total = p[:, (f > 60) & (f < 16000)].sum(axis=1)
    low = p[:, (f > 60) & (f < 4000)].sum(axis=1)
    high = p[:, (f >= 4000) & (f < 11000)].sum(axis=1)
    cls = np.zeros(len(starts), int)
    cls[high > low] = 1
    cls[total < total.max() * 10 ** (-4.5)] = 2
    return cls, starts


def periodicity(x: np.ndarray, starts: np.ndarray, n: int = 2048) -> np.ndarray:
    """Per frame, the highest normalised autocorrelation of the signal below 1.2 kHz at lags of 2-16 ms (62-500 Hz): near 1
    where the voice is voiced, whatever the high band does."""
    low = sps.sosfiltfilt(sps.butter(4, [60, 1200], "bandpass", fs=FS, output="sos"), x)[::8]   # 6 kHz is enough
    m, l0, l1 = n // 8, int(0.002 * FS / 8), int(0.016 * FS / 8)
    pad = np.concatenate([np.zeros(l1 // 2), low, np.zeros(m + 2 * l1)])
    seg = np.lib.stride_tricks.sliding_window_view(pad, m + l1 // 2 + l1)[starts // 8]   # starts l1/2 before the frame
    width = m + l1 // 2
    a = seg[:, :width]
    ea = np.einsum("ij,ij->i", a, a)
    cs = np.concatenate([np.zeros((len(seg), 1)), np.cumsum(seg ** 2, axis=1)], axis=1)
    best = np.zeros(len(starts))
    for k in range(l0, l1):
        r = np.einsum("ij,ij->i", a, seg[:, k: k + width]) / np.sqrt(ea * (cs[:, k + width] - cs[:, k]) + 1e-30)
        best = np.maximum(best, r)
    best[ea <= 1e-8 * np.max(np.abs(low)) ** 2 * m] = 0.0
    return best


def laryngograph(reader: str, length: int, starts: np.ndarray, n: int = 2048) -> tuple[np.ndarray, np.ndarray] | None:
    """Voiced / unvoiced per frame of a "read" clip from the reference pitch of PTDB-TUG (measured on the laryngograph, 10 ms
    steps, 32 ms windows), cut and joined exactly as v02_voices.material cuts the microphone files."""
    root = V.folder("SPECTRAIR_PTDB")
    if not root:
        return None
    base = root / ("FEMALE" if reader[0] == "F" else "MALE")
    track = []
    for f in sorted((base / "MIC" / reader).glob("*.wav"))[2:5]:
        fs, d = wavfile.read(f)
        assert fs == FS
        x = d.astype(np.float64)
        i = np.flatnonzero(np.abs(x) > 0.02 * np.abs(x).max())
        a, b = max(0, i[0] - 2400), min(len(x), i[-1] + 4800)
        b = min(b, a + 8 * FS)
        f0 = np.loadtxt(base / "REF" / reader / f"{f.stem.replace('mic', 'ref')}.f0")[:, 0]
        k = np.clip(np.round((np.arange(a, b) / FS - 0.016) / 0.010).astype(int), 0, len(f0) - 1)
        track.append(f0[k] > 0)
    voiced = np.concatenate(track)
    voiced = np.tile(voiced, int(np.ceil(length / len(voiced))))[:length]
    cs = np.concatenate([[0], np.cumsum(voiced)])
    share = (cs[np.minimum(starts + n, length)] - cs[starts]) / n
    return share >= 1.0, share <= 0.0


# Calibrated on the laryngograph of the four "dev" readers (v04_competitors.py labels): see labels_check().
VOICED, UNVOICED = 0.80, 0.50


_BLIND: dict[str, tuple] = {}


def frame_classes_blind(x: np.ndarray, clip: dict) -> tuple[np.ndarray, np.ndarray, str]:
    """classify_blind of a clip, computed once (the classes depend on the input only)."""
    key = clip["files"]["0"]
    if key not in _BLIND:
        _BLIND[key] = classify_blind(x, clip)
    return _BLIND[key]


def classify_blind(x: np.ndarray, clip: dict, n: int = 2048, hop: int = 512) -> tuple[np.ndarray, np.ndarray, str]:
    """The same classes from rules that never look at the balance of high and low band (on which SPECTRAIR's own detector and
    frame_classes both decide): 0 voiced (laryngograph for the PTDB-TUG clips, periodicity below 1.2 kHz for the others),
    1 sibilant (unvoiced, 4-11 kHz within 15 dB of its loudest frame), 2 pause, 3 neither (edges, weak consonants)."""
    w = np.hanning(n)
    starts = np.arange(1 + (len(x) - n) // hop) * hop
    f = np.fft.rfftfreq(n, 1 / FS)
    p = np.abs(np.fft.rfft(np.stack([x[s:s + n] for s in starts]) * w, axis=1)) ** 2
    total, high = p[:, (f > 60) & (f < 16000)].sum(axis=1), p[:, (f >= 4000) & (f < 11000)].sum(axis=1)
    lar = laryngograph(clip["name"], len(x), starts, n) if clip["group"] == "read" else None
    if lar is not None:
        voiced, unvoiced, how = *lar, "laryngograph"
    else:
        r = periodicity(x, starts, n)
        voiced, unvoiced, how = r >= VOICED, r <= UNVOICED, "periodicity"
    cls = np.full(len(starts), 3)
    cls[voiced] = 0
    cls[unvoiced & (high > high.max() * 10 ** -1.5)] = 1
    cls[total < total.max() * 10 ** (-4.5)] = 2
    return cls, starts, how


def frame_mean_change(x: np.ndarray, y: np.ndarray, starts: np.ndarray, sel: np.ndarray, lo: float, hi: float, n: int = 2048) -> float:
    """Mean over the frames selected of the change in dB of the lo-hi band (every frame counts the same)."""
    if sel.sum() < 4:
        return float("nan")
    w = np.hanning(n)
    f = np.fft.rfftfreq(n, 1 / FS)
    band = (f >= lo) & (f < hi)
    def level(sig):
        return (np.abs(np.fft.rfft(np.stack([sig[s:s + n] for s in starts[sel]]) * w, axis=1)) ** 2)[:, band].sum(axis=1)
    return float(np.mean(10 * np.log10((level(y) + 1e-30) / (level(x) + 1e-30))))


def labels_check() -> None:
    """How well the periodicity rule finds the laryngograph's voicing on the four "dev" readers, for several thresholds, and
    how much the two sets of classes agree on the clips of the de-ess test."""
    rs, vs, us = [], [], []
    for part, group, name, x in V.material("dev"):
        if group != "read":
            continue
        starts = np.arange(1 + (len(x) - 2048) // 512) * 512
        voiced, unvoiced = laryngograph(name, len(x), starts)
        rs.append(periodicity(x, starts)); vs.append(voiced); us.append(unvoiced)
    r, v, u = np.concatenate(rs), np.concatenate(vs), np.concatenate(us)
    print(f"dev readers: {v.sum()} voiced, {u.sum()} unvoiced frames")
    for t in (0.5, 0.6, 0.7, 0.75, 0.8, 0.85, 0.9):
        print(f"  periodicity >= {t:.2f}: {np.mean(r[v] >= t):.1%} of the voiced, {np.mean(r[u] >= t):.1%} of the unvoiced frames")
    for clip in clips(False, "deess"):
        x = read(Path(clip["files"]["0"]))
        a, starts = frame_classes(x)
        b, _, how = frame_classes_blind(x, clip)
        keep = starts >= START * FS
        print(f"  {clip['key']:18} {how:12} voiced {np.sum(keep & (b == 0)):4d} sibilant {np.sum(keep & (b == 1)):4d} | band rule: vowel "
              f"{np.sum(keep & (a == 0)):4d} fricative {np.sum(keep & (a == 1)):4d} | voiced frames the band rule calls fricative "
              f"{np.sum(keep & (b == 0) & (a == 1)):3d}, sibilants it calls vowel {np.sum(keep & (b == 1) & (a == 0)):3d}")


def band_change(x: np.ndarray, y: np.ndarray, starts: np.ndarray, sel: np.ndarray, lo: float, hi: float, n: int = 2048) -> float:
    """Level change (dB) of the lo-hi band over the frames selected."""
    if sel.sum() < 4:
        return float("nan")
    w = np.hanning(n)
    f = np.fft.rfftfreq(n, 1 / FS)
    band = (f >= lo) & (f < hi)
    def energy(sig):
        p = np.abs(np.fft.rfft(np.stack([sig[s:s + n] for s in starts[sel]]) * w, axis=1)) ** 2
        return p[:, band].sum()
    return float(10 * np.log10((energy(y) + 1e-30) / (energy(x) + 1e-30)))


def make_material_other() -> None:
    """air and deess: the held-out voices with pauses of 0.6 s every 3 s and a pink noise floor at -66 dBFS (air), or as they
    are (deess); rings: drum loops with and without a ring (1.2 kHz, Q 30, +14 dB)."""
    mat = V.material("held")
    rng_noise = S.pink_noise(16.0, FS, seed=21, rms_db=-66)
    for test in ("air", "deess"):
        folder = WORK / "material" / test
        items = []
        for part, group, name, x in mat:
            if test == "deess" and group not in ("spoken", "read"):
                continue
            y = x.copy()
            if test == "air":
                fade = int(0.01 * FS)
                for t0 in np.arange(2.4, 16.0, 3.0):
                    a, b = int(t0 * FS), min(len(y), int((t0 + 0.6) * FS))
                    env = np.ones(b - a)
                    env[:fade] = np.linspace(1, 0, fade)
                    env[-fade:] = np.linspace(0, 1, fade)
                    env[fade:-fade] = 0.0
                    y[a:b] *= env
                y = y + rng_noise[: len(y)]
            key = f"{group.replace(', ', '_').replace(' ', '_')}_{name}"
            path = folder / f"{key}_0.wav"
            write(path, y)
            items.append({"key": key, "group": group, "name": name, "files": {"0": str(path)}})
        (folder / "index.json").write_text(json.dumps(items, indent=1))
        print(f"{test}: {len(items)} clips")
    folder = WORK / "material" / "rings"
    items = []
    for seed in range(1, 7):
        c = S.drum_loop(16.0, FS, seed=seed, bpm=96 + 4 * seed)
        clean = c.audio
        ring = S.add_resonance(clean, FS, 1200.0, 14.0, 30.0)
        onsets = [sg.start for sg in c.segments]
        files = {"clean": str(folder / f"drums{seed}_clean.wav"), "ring": str(folder / f"drums{seed}_ring.wav")}
        write(Path(files["clean"]), clean)
        write(Path(files["ring"]), ring)
        items.append({"key": f"drums{seed}", "group": "drums", "name": f"loop {seed}", "files": files, "onsets": onsets})
    (folder / "index.json").write_text(json.dumps(items, indent=1))
    print(f"rings: {len(items)} clips")


def make_material() -> None:
    mat = V.material("held")
    if not mat:
        raise SystemExit("datasets not found: set SPECTRAIR_VOCALSET and SPECTRAIR_PTDB")
    folder = WORK / "material" / "resonance"
    items = []
    for part, group, name, x in mat:
        key = f"{group.replace(', ', '_').replace(' ', '_')}_{name}"
        files = {}
        for hz in (0, *FREQS):
            y = S.add_resonance(x, FS, hz, 10, 12) if hz else x
            path = folder / f"{key}_{hz}.wav"
            write(path, y)
            files[str(hz)] = str(path)
        items.append({"key": key, "group": group, "name": name, "files": files})
    (folder / "index.json").write_text(json.dumps(items, indent=1))
    print(f"{len(items)} voices written to {folder}")


# ------------------------------------------------------------------------------------------------------------- running
def settings_for(p: dict, clip: dict, amount: float | None) -> tuple[dict, dict]:
    set_ = {k: v for k, v in p.get("set", {}).items() if v is not None}
    if "freq_hz" in p:   # Pro-Q 4: log frequency 10 Hz-30 kHz, Q 0.025-40 (log)
        set_["Band 1 Frequency"] = float(np.log(p["freq_hz"] / 10.0) / np.log(30000.0 / 10.0))
        set_["Band 1 Q"] = float(np.log(p["q"] / 0.025) / np.log(40.0 / 0.025))
    text = dict(p.get("text", {}))
    text.update(p.get("text_by_group", {}).get(clip["group"], {}))
    if p.get("amount") and amount is not None:
        for parameter in (p["amount"][0] if isinstance(p["amount"][0], tuple) else (p["amount"][0],)):
            set_[parameter] = amount
    return set_, text


def measure_other(test: str, clip: dict, outs: dict, latency: int, rtf: float) -> dict:
    """One row of air, deess or rings (outs: variant -> output path)."""
    a = int(START * FS)
    if test in ("air", "deess"):
        x = read(Path(clip["files"]["0"]))
        y = read(Path(outs["0"]))
        d = lag(x, y)
        if d:
            y = np.roll(y, -d)
        g = loudness(x[a:]) - loudness(y[a:])
        y = y * 10 ** (g / 20)
        cls, starts = frame_classes(x)
        keep = starts >= a
        vowel, fric, pause = keep & (cls == 0), keep & (cls == 1), keep & (cls == 2)
        row = {"key": clip["key"], "group": clip["group"], "lag": d, "gain": g, "latency": latency, "rtf": rtf}
        # The same measures on classes that share no rule with SPECTRAIR's detector ("blind" keys).
        cls_b, _, row["labels"] = frame_classes_blind(x, clip)
        voiced_b, sib_b, pause_b = keep & (cls_b == 0), keep & (cls_b == 1), keep & (cls_b == 2)
        if test == "air":
            row.update(lift=band_change(x, y, starts, vowel, 8000, 16000), harsh=band_change(x, y, starts, vowel, 2000, 5000),
                       sib=band_change(x, y, starts, fric, 5000, 11000) - band_change(x, y, starts, vowel, 5000, 11000),
                       noise=band_change(x, y, starts, pause, 6000, 16000))
            row.update(lift_blind=band_change(x, y, starts, voiced_b, 8000, 16000), harsh_blind=band_change(x, y, starts, voiced_b, 2000, 5000),
                       sib_blind=band_change(x, y, starts, sib_b, 5000, 11000) - band_change(x, y, starts, voiced_b, 5000, 11000),
                       noise_blind=band_change(x, y, starts, pause_b, 6000, 16000))
        else:
            change = band_levels_db(y[a:], FS, EDGES) - band_levels_db(x[a:], FS, EDGES)
            row.update(sib=band_change(x, y, starts, fric, 5000, 11000), vowel=band_change(x, y, starts, vowel, 5000, 11000),
                       low=float(change[CENTRES < 4000].min()))
            row.update(sib_blind=band_change(x, y, starts, sib_b, 5000, 11000), vowel_blind=band_change(x, y, starts, voiced_b, 5000, 11000),
                       vowel_frames=frame_mean_change(x, y, starts, voiced_b, 5000, 11000))
        return row
    # rings: ring removal at the ring, attack of the hits
    row = {"key": clip["key"], "group": clip["group"], "latency": latency, "rtf": rtf}
    onsets = [o for o in clip["onsets"] if o > a and o + int(0.3 * FS) < 16 * FS]
    def ring_energy(sig):
        e = 0.0
        for o in onsets:
            seg = sig[o + int(0.06 * FS): o + int(0.25 * FS)]
            sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
            f = np.fft.rfftfreq(len(seg), 1 / FS)
            e += sp[(f > 1140) & (f < 1260)].sum()
        return 10 * np.log10(e + 1e-30)
    def attack(sig):
        return 20 * np.log10(np.mean([np.max(np.abs(sig[o: o + int(0.015 * FS)])) for o in onsets]) + 1e-30)
    xs = {v: read(Path(p)) for v, p in clip["files"].items()}
    ys = {v: read(Path(outs[v])) for v in clip["files"]}
    d = lag(xs["clean"], ys["clean"])
    if d:
        ys = {v: np.roll(y, -d) for v, y in ys.items()}
    row["lag"] = d
    row["ring"] = (ring_energy(ys["ring"]) - ring_energy(xs["ring"])) - (ring_energy(ys["clean"]) - ring_energy(xs["clean"]))
    row["attack"] = attack(ys["clean"]) - attack(xs["clean"])
    change = band_levels_db(ys["clean"][a:], FS, EDGES) - band_levels_db(xs["clean"][a:], FS, EDGES)
    row["harm"] = float(change.min())
    return row


def run_batch(test: str, name: str, step: int, items: list[dict], keep: bool = False, part: int = 0) -> dict:
    p = PRODUCTS[test][name]
    amount = p["amount"][1][step] if p.get("amount") else None
    label = p["labels"][step]
    out_dir = WORK / "out" / test / name / f"a{step}" / f"p{part}"
    out_dir.mkdir(parents=True, exist_ok=True)
    jobs = []
    for clip in items:
        set_, text = settings_for(p, clip, amount)
        for hz, path in clip["files"].items():
            job = {"in": path, "out": str(out_dir / f"{clip['key']}_{hz}.wav"), "set": set_, "text": text,
                   "passes": p.get("passes", 1), "reuse": not p.get("fresh", False)}
            if p.get("learn_seconds"):
                job.update(learnSeconds=p["learn_seconds"], editor=bool(p.get("editor")))
            if p.get("state"):
                job["state"] = str(STATES / p["state"])
            jobs.append(job)
    spec = out_dir / "jobs.json"
    report = out_dir / "report.json"
    spec.write_text(json.dumps({"sampleRate": FS, "block": 512, "warmup": 0.5, "jobs": jobs}, indent=1))
    proc = subprocess.run([str(HOST), "--plugin", str(p["plugin"]), "--jobs", str(spec), "--report", str(report)],
                          capture_output=True, text=True)
    rep = json.loads(report.read_text(encoding="utf-8")) if report.exists() else {"jobs": []}
    by_out = {j["out"]: j for j in rep["jobs"]}
    rows = []
    if test != "resonance":
        for clip in items:
            outs = {v: str(out_dir / f"{clip['key']}_{v}.wav") for v in clip["files"]}
            results = [by_out.get(o) for o in outs.values()]
            if not all(r and r["ok"] for r in results):
                bad = next((r for r in results if not (r and r["ok"])), None)
                rows.append({"key": clip["key"], "group": clip["group"], "error": (bad or {}).get("error", proc.stderr[-400:])})
                continue
            rows.append(measure_other(test, clip, outs, results[0]["latency"], results[0]["seconds"] / max(results[0]["audioSeconds"], 1e-9)))
        items_iter = []
    else:
        items_iter = items
    for clip in items_iter:
        x0 = read(Path(clip["files"]["0"]))
        r0 = by_out.get(str(out_dir / f"{clip['key']}_0.wav"))
        if not r0 or not r0["ok"]:
            rows.append({"key": clip["key"], "group": clip["group"], "error": (r0 or {}).get("error", proc.stderr[-400:])})
            continue
        y0 = read(Path(r0["out"]))
        d = lag(x0, y0)
        if d:
            y0 = np.roll(y0, -d)
        a = int(START * FS)
        g0 = loudness(x0[a:]) - loudness(y0[a:])
        change0 = band_levels_db(y0[a:], FS, EDGES) - band_levels_db(x0[a:], FS, EDGES) + g0
        fx, fy = frame_bands(x0[a:]), frame_bands(y0[a:] * 10 ** (g0 / 20))
        active = fx > 1e-9 * fx.max()
        dd = 10 * np.log10((fy + 1e-30) / (fx + 1e-30))
        sel = (CENTRES > 200) & (CENTRES < 8000)
        flutter = float(np.mean([np.std(dd[active[:, b], b]) for b in np.flatnonzero(sel) if active[:, b].sum() > 8]))
        net = []
        for hz in FREQS:
            r = by_out.get(str(out_dir / f"{clip['key']}_{hz}.wav"))
            if not r or not r["ok"]:
                net.append(float("nan"))
                continue
            x = read(Path(clip["files"][str(hz)]))
            y = read(Path(r["out"]))
            if d:
                y = np.roll(y, -d)
            g = loudness(x[a:]) - loudness(y[a:])
            change = band_levels_db(y[a:], FS, EDGES) - band_levels_db(x[a:], FS, EDGES) + g
            b = int(np.argmin(np.abs(CENTRES - hz)))
            net.append(float(change[b] - change0[b]))
        rows.append({"key": clip["key"], "group": clip["group"], "lag": d, "gain": g0, "harm": float(change0.min()),
                     "where": float(CENTRES[int(np.argmin(change0))]),
                     "low": float(change0[(CENTRES > 200) & (CENTRES < 3000)].min()),
                     "median": float(np.median(change0)), "flutter": flutter, "net": net,
                     "latency": r0["latency"], "rtf": r0["seconds"] / max(r0["audioSeconds"], 1e-9)})
    if not keep:
        shutil.rmtree(out_dir, ignore_errors=True)
    params = rep["jobs"][0]["parameters"] if rep["jobs"] else []
    shown = {q["name"]: q["text"] for q in params
             if q["name"] in set(settings_for(p, items[0], amount)[0]) | set(settings_for(p, items[0], amount)[1])}
    return {"step": step, "label": label, "amount": amount, "version": rep.get("version"), "vendor": rep.get("vendor"),
            "name": rep.get("name"), "shown": shown, "rows": rows, "stderr": proc.stderr[-2000:] if proc.returncode else ""}


def run(test: str, names: list[str], quick: bool, parallel: int) -> None:
    items = clips(quick, test)
    names = names or list(PRODUCTS[test])
    # Products that learn in real time are split into several host processes (each clip takes its own duration).
    batches = [(n, s, c, PRODUCTS[test][n].get("chunks", 1)) for n in names for s in range(len(PRODUCTS[test][n]["labels"]))
               for c in range(PRODUCTS[test][n].get("chunks", 1))]
    results: dict[str, list] = {n: [] for n in names}

    def one(b):
        n, s, c, chunks = b
        r = run_batch(test, n, s, items[c::chunks], part=c)
        ok = sum(1 for row in r["rows"] if "error" not in row)
        print(f"{n} {r['label']} part {c + 1}/{chunks}: {ok}/{len(r['rows'])} ok", flush=True)
        return n, r

    with ThreadPoolExecutor(parallel) as pool:
        for n, r in pool.map(one, batches):
            same = next((x for x in results[n] if x["step"] == r["step"]), None)
            if same is None:
                results[n].append(r)
            else:  # parts of one step: one result
                same["rows"] += r["rows"]
    folder = RAW / test
    folder.mkdir(parents=True, exist_ok=True)
    for n in names:
        res = sorted(results[n], key=lambda r: r["step"])
        tag = os.environ.get("SPECTRAIR_BENCH_TAG", "")   # e.g. "@v04": results of another build next to the first ones
        (folder / f"{n}{tag}{'_quick' if quick else ''}.json").write_text(json.dumps(
            {"product": n, "label": PRODUCTS[test][n]["label"], "default": PRODUCTS[test][n].get("default"),
             "results": res}, indent=1))


# -------------------------------------------------------------------------------------------------------------- report
def summarise(res: dict, group: str | None = None) -> dict:
    rows = [r for r in res["rows"] if "error" not in r and (group is None or r["group"] == group)]
    if not rows:
        return {"label": res["label"], "n": 0}
    net = np.array([r["net"] for r in rows])
    return {"label": res["label"], "n": len(rows), "catch": float(np.nanmean(net)),
            "catch_by_hz": [float(v) for v in np.nanmean(net, axis=0)],
            "harm": float(np.mean([r["harm"] for r in rows])), "low": float(np.mean([r["low"] for r in rows])),
            "median": float(np.mean([r["median"] for r in rows])), "flutter": float(np.mean([r["flutter"] for r in rows])),
            "latency": int(rows[0]["latency"]), "rtf": float(np.median([r["rtf"] for r in rows])),
            "lag": sorted({r["lag"] for r in rows})}


def at_catch(points: list[dict], target: float, key: str) -> float | None:
    """Linear interpolation of `key` at a catch value along a sweep (None outside the sweep)."""
    pts = sorted((p["catch"], p[key]) for p in points if p["n"])
    if not pts or target < pts[0][0] - 1e-9 or target > pts[-1][0] + 1e-9:
        return None
    xs, ys = zip(*pts)
    return float(np.interp(target, xs, ys))


def means(res: dict, keys: tuple[str, ...]) -> dict:
    """Mean of each key over the rows of one amount (air, deess, rings)."""
    rows = [r for r in res["rows"] if "error" not in r]
    return {"label": res["label"], "n": len(rows), **{k: float(np.nanmean([r[k] for r in rows])) for k in keys},
            "latency": int(rows[0]["latency"]) if rows else 0}


def interp(points: list[tuple[float, float]], at: float) -> float | None:
    """Linear interpolation along a sweep given as (x, y) pairs; None outside the measured range."""
    pts = sorted(points)
    if not pts or at < pts[0][0] - 1e-9 or at > pts[-1][0] + 1e-9:
        return None
    return float(np.interp(at, [p[0] for p in pts], [p[1] for p in pts]))


def fmt(v: float | None, plus: bool = False) -> str:
    if v is None:
        return "—"
    if abs(v) < 0.005:
        return "0.00"
    return (f"{v:+.2f}" if plus else f"{v:.2f}").replace("-", "−")


def report(tag: str = "@v04") -> None:
    """Markdown tables at equal reduction (COMPETITORS_v0.4.md): every product interpolated along its own sweep at the
    value that ZYGOTE SPECTRAIR (the build with `tag`) reaches at its reference setting."""
    def load(test: str) -> dict:
        out = {}
        for f in sorted((RAW / test).glob("*.json")):
            name = f.stem
            if name.startswith("spectrair") and not name.endswith(tag) and (RAW / test / f"{name}{tag}.json").exists():
                continue   # an older build of this plug-in, replaced by the tagged one
            if "@" in name and not name.endswith(tag):
                continue
            out[name.replace(tag, "")] = json.loads(f.read_text())
        return out

    def who(d: dict) -> str:
        r = next((r for r in d["results"] if r.get("version")), d["results"][0])
        return f"{d['label']} ({r.get('version', '?')})"

    # resonance: equal catch
    res = load("resonance")
    own = res["spectrair"]
    groups = [None, "sung, straight", "sung, vibrato", "spoken", "read"]
    print("## Resonance control: at the catch of ZYGOTE SPECTRAIR's default (Depth 50 %)\n")
    for g in groups:
        target = summarise(own["results"][own["default"]], g)["catch"]
        print(f"### {g or 'all 22 voices'}: catch {fmt(target, True)} dB\n")
        print("| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) | strongest catch in the sweep (dB) | latency (ms) |")
        print("|---|---|---|---|---|---|")
        single = []
        for name, d in res.items():
            pts = [summarise(r, g) for r in d["results"]]
            pts = [p for p in pts if p["n"]]
            if not pts:
                continue
            if len(pts) == 1:
                single.append((who(d), pts[0]))
                continue
            line = [interp([(p["catch"], p[k]) for p in pts], target) for k in ("harm", "low", "flutter")]
            strongest = min(p["catch"] for p in pts)
            print(f"| {who(d)} | {fmt(line[0], True)} | {fmt(line[1], True)} | {fmt(line[2])} | {fmt(strongest, True)} | "
                  f"{pts[0]['latency'] / FS * 1000:.1f} |")
        for label, p in single:  # no amount to sweep: its own point
            print(f"| {label}, at its own catch {fmt(p['catch'], True)} dB | {fmt(p['harm'], True)} | {fmt(p['low'], True)} | "
                  f"{fmt(p['flutter'])} | {fmt(p['catch'], True)} | {p['latency'] / FS * 1000:.1f} |")
        print()
    # the same at two other catches, all voices: where a product with a single point works, and the strongest of Deep Range
    extra = [(f"the catch of {who(d)}", summarise(d["results"][0])["catch"], name) for name, d in res.items() if len(d["results"]) == 1]
    if "spectrair_deep" in res:
        extra.append(("the strongest catch of ZYGOTE SPECTRAIR with Deep Range (Depth 100 %)",
                      min(summarise(r)["catch"] for r in res["spectrair_deep"]["results"]), None))
    for what, target, single_name in extra:
        print(f"### all 22 voices, at {what}: {fmt(target, True)} dB\n")
        print("| Product (version) | worst band of the clean voice (dB) | worst band 200–3000 Hz (dB) | flutter (dB) |")
        print("|---|---|---|---|")
        for name, d in res.items():
            pts = [summarise(r) for r in d["results"]]
            if name == single_name:
                line = [pts[0][k] for k in ("harm", "low", "flutter")]
            elif len(pts) == 1:
                continue
            else:
                line = [interp([(p["catch"], p[k]) for p in pts], target) for k in ("harm", "low", "flutter")]
            if line[0] is not None:
                print(f"| {who(d)} | {fmt(line[0], True)} | {fmt(line[1], True)} | {fmt(line[2])} |")
        print("\nProducts not listed do not reach this catch.\n")
    # de-ess: equal reduction of the sibilants, first with the classes that share no rule with SPECTRAIR's detector
    de = load("deess")
    keys = ("sib", "vowel", "low", "sib_blind", "vowel_blind", "vowel_frames")
    blind = all("sib_blind" in r for d in de.values() for q in d["results"] for r in q["rows"] if "error" not in r)
    for sib, cols, title, head in (
            ("sib_blind", ("vowel_blind", "vowel_frames", "low"), "voiced frames and sibilants told apart by laryngograph or periodicity",
             "voiced frames 5–11 kHz, energy (dB) | the same, mean of the frames (dB) | worst band below 4 kHz (dB)"),
            ("sib", ("vowel", "low"), "frames told apart by the share of 4–11 kHz, the quantity SPECTRAIR's v0.5 detector decides on: favours it",
             "vowels 5–11 kHz (dB) | worst band below 4 kHz (dB)")):
        if sib == "sib_blind" and not blind:
            continue
        ks = keys if blind else keys[:3]
        pts_own = [means(r, ks) for r in de["spectrair"]["results"]]
        target = next(p for p in pts_own if p["label"] == "50 %")[sib]
        print(f"## De-essing, {title}: at the reduction of ZYGOTE SPECTRAIR's De-Ess 50 % on the sibilants ({fmt(target, True)} dB)\n")
        print(f"| Product (version) | {head} | strongest reduction in the sweep (dB) |")
        print("|---|" + "---|" * (len(cols) + 1))
        for name, d in de.items():
            pts = [means(r, ks) for r in d["results"]]
            print(f"| {who(d)} | " + " | ".join(fmt(interp([(p[sib], p[c]) for p in pts], target), True) for c in cols)
                  + f" | {fmt(min(p[sib] for p in pts), True)} |")
        print()
    # air: side effects per dB of lift, and at equal lift where the sweeps overlap; the same two sets of classes
    air = load("air")
    blind = all("lift_blind" in r for d in air.values() for q in d["results"] for r in q["rows"] if "error" not in r)
    for tail, title in (("_blind", "voiced frames and sibilants told apart by laryngograph or periodicity"),
                        ("", "frames told apart by the share of 4–11 kHz, as SPECTRAIR's v0.5 detector does")):
        if tail and not blind:
            continue
        lift, ks = "lift" + tail, tuple(k + tail for k in ("lift", "harsh", "sib", "noise"))
        pts_own = [means(r, ks) for r in air["spectrair"]["results"]]
        target = next(p for p in pts_own if p["label"] == "50 %")[lift]
        print(f"## Air, {title}: side effects at the lift of ZYGOTE SPECTRAIR's Mid + High Air 50 % ({fmt(target, True)} dB on voiced frames, "
              "8–16 kHz), and per dB of lift over each sweep\n")
        print("| Product (version) | lift range in the sweep (dB) | at equal lift: harsh 2–5 kHz / sibilants / noise floor (dB) | per dB of lift: harsh / sibilants / noise floor |")
        print("|---|---|---|---|")
        for name, d in air.items():
            if any(lift not in r for q in d["results"] for r in q["rows"] if "error" not in r):
                continue
            pts = [means(r, ks) for r in d["results"]]
            at = [interp([(p[lift], p[k]) for p in pts], target) for k in ks[1:]]
            up = [p for p in pts if p[lift] > 0.3]
            slope = [float(np.polyfit([0.0] + [p[lift] for p in up], [0.0] + [p[k] for p in up], 1)[0]) if len(up) >= 2 else None
                     for k in ks[1:]]
            at_text = " / ".join(fmt(v, True) for v in at) if at[0] is not None else "outside the sweep"
            print(f"| {who(d)} | {fmt(min(p[lift] for p in pts), True)} to {fmt(max(p[lift] for p in pts), True)} | {at_text} | "
                  f"{' / '.join(fmt(v, True) for v in slope)} |")
        print()
    # rings: equal reduction of the ring
    ri = load("rings")
    pts_own = [means(r, ("ring", "attack", "harm")) for r in ri["spectrair"]["results"]]
    for target, what in ((next(p for p in pts_own if p["label"] == "50 %")["ring"], "of ZYGOTE SPECTRAIR's Depth 50 %"),
                         (-1.0, "of 1 dB, which oeksound soothe2 also reaches")):
        print(f"## Drum rings: at a reduction of the ring {what} ({fmt(target, True)} dB)\n")
        print("| Product (version) | attacks (dB) | worst band of the loop without the ring (dB) | strongest reduction of the ring in the sweep (dB) |")
        print("|---|---|---|---|")
        for name, d in ri.items():
            pts = [means(r, ("ring", "attack", "harm")) for r in d["results"]]
            print(f"| {who(d)} | {fmt(interp([(p['ring'], p['attack']) for p in pts], target), True)} | "
                  f"{fmt(interp([(p['ring'], p['harm']) for p in pts], target), True)} | {fmt(min(p['ring'] for p in pts), True)} |")
        print()


def main() -> None:
    args = sys.argv[1:]
    if not args:
        raise SystemExit(__doc__)
    if args[0] == "material":
        make_material()
        make_material_other()
        make_states()
    elif args[0] == "run":
        quick = "--quick" in args
        parallel = int(args[args.index("--parallel") + 1]) if "--parallel" in args else 3
        names = [a for a in args[2:] if not a.startswith("--") and not a.isdigit()]
        run(args[1], names, quick, parallel)
    elif args[0] == "labels":
        labels_check()
    elif args[0] == "report":
        sys.stdout.reconfigure(encoding="utf-8")
        report(args[1] if len(args) > 1 else "@v04")
    elif args[0] == "summary" and len(args) > 1 and args[1] != "resonance":
        test = args[1]
        for f in sorted((RAW / test).glob("*.json")):
            d = json.loads(f.read_text())
            print(f"== {f.stem}: {d['label']}")
            for res in d["results"]:
                rows = [r for r in res["rows"] if "error" not in r]
                if not rows:
                    print(f"  {res['label']}: no result {res['rows'][0].get('error', '')[:200] if res['rows'] else ''}")
                    continue
                keys = [k for k in rows[0] if k not in ("key", "group", "lag", "gain", "latency", "rtf", "labels")]
                print(f"  {res['label']:>8}: " + " ".join(f"{k} {np.nanmean([r[k] for r in rows]):+.2f}" for k in keys)
                      + f" lat {rows[0]['latency']} rtf {np.median([r['rtf'] for r in rows]):.3f} lag {sorted({r['lag'] for r in rows})} n {len(rows)}")
    elif args[0] == "summary":
        test = args[1] if len(args) > 1 else "resonance"
        for f in sorted((RAW / test).glob("*.json")):
            d = json.loads(f.read_text())
            print(f"== {f.stem}: {d['label']}")
            for res in d["results"]:
                s = summarise(res)
                if not s["n"]:
                    print(f"  {s['label']}: no result {res.get('stderr', '')[:300]}")
                    continue
                print(f"  {s['label']:>8}: catch {s['catch']:+.2f} dB {['%+.1f' % v for v in s['catch_by_hz']]} harm {s['harm']:+.2f} "
                      f"low {s['low']:+.2f} median {s['median']:+.2f} flutter {s['flutter']:.2f} lat {s['latency']} "
                      f"rtf {s['rtf']:.3f} lag {s['lag']} n {s['n']}")
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()

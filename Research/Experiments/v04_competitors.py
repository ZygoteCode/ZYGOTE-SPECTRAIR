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
rings      ring: change of the energy at an added ring (1.2 kHz, Q 30, +14 dB) 60-250 ms after each hit, minus the change of
           the drum loop without it; attack: change of the 0-15 ms peak level of each hit.

usage: v04_competitors.py material
       v04_competitors.py run TEST [PRODUCT ...] [--quick] [--parallel N]
       v04_competitors.py report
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
        "smarteq4": dict(plugin=VST3 / "Sonible" / "smartEQ4.vst3", label="sonible smart:EQ 4, learned (2 passes)",
                         text={"Learn On/Off": "On"}, passes=2, fresh=True, amount=None, labels=["learned"], default=None),
        "sculptor": dict(plugin=VST3 / "iZotope" / "Neutron 5 Sculptor.vst3", label="Neutron 5 Sculptor, Vocals/Dialogue",
                         text_by_group={"sung, straight": {"SC Target": "Vocals"}, "sung, vibrato": {"SC Target": "Vocals"},
                                        "spoken": {"SC Target": "Dialogue"}, "read": {"SC Target": "Dialogue"}},
                         amount=("SC Amount", pct(25, 50, 75, 100)), labels=["25", "50", "75", "100"], default=None),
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
def clips(quick: bool = False) -> list[dict]:
    """The held-out voices, each with its untouched file and one file per added resonance."""
    index = WORK / "material" / "resonance" / "index.json"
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
        set_[p["amount"][0]] = amount
    return set_, text


def run_batch(test: str, name: str, step: int, items: list[dict], keep: bool = False) -> dict:
    p = PRODUCTS[test][name]
    amount = p["amount"][1][step] if p.get("amount") else None
    label = p["labels"][step]
    out_dir = WORK / "out" / test / name / f"a{step}"
    out_dir.mkdir(parents=True, exist_ok=True)
    jobs = []
    for clip in items:
        set_, text = settings_for(p, clip, amount)
        for hz, path in clip["files"].items():
            job = {"in": path, "out": str(out_dir / f"{clip['key']}_{hz}.wav"), "set": set_, "text": text,
                   "passes": p.get("passes", 1), "reuse": not p.get("fresh", False)}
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
    for clip in items:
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
    items = clips(quick)
    names = names or list(PRODUCTS[test])
    batches = [(n, s) for n in names for s in range(len(PRODUCTS[test][n]["labels"]))]
    results: dict[str, list] = {n: [] for n in names}

    def one(b):
        n, s = b
        r = run_batch(test, n, s, items)
        ok = sum(1 for row in r["rows"] if "error" not in row)
        print(f"{n} {r['label']}: {ok}/{len(r['rows'])} ok", flush=True)
        return n, r

    with ThreadPoolExecutor(parallel) as pool:
        for n, r in pool.map(one, batches):
            results[n].append(r)
    folder = RAW / test
    folder.mkdir(parents=True, exist_ok=True)
    for n in names:
        res = sorted(results[n], key=lambda r: r["step"])
        (folder / f"{n}{'_quick' if quick else ''}.json").write_text(json.dumps(
            {"product": n, "label": PRODUCTS[test][n]["label"], "default": PRODUCTS[test][n].get("default"),
             "results": res}, indent=1))


# -------------------------------------------------------------------------------------------------------------- report
def summarise(res: dict) -> dict:
    rows = [r for r in res["rows"] if "error" not in r]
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


def main() -> None:
    args = sys.argv[1:]
    if not args:
        raise SystemExit(__doc__)
    if args[0] == "material":
        make_material()
        make_states()
    elif args[0] == "run":
        quick = "--quick" in args
        parallel = int(args[args.index("--parallel") + 1]) if "--parallel" in args else 3
        names = [a for a in args[2:] if not a.startswith("--") and not a.isdigit()]
        run(args[1], names, quick, parallel)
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

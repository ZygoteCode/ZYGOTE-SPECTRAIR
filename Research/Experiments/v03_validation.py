"""Validation of v0.3 against v0.2.0: writes Research/Reports/VALIDATION_v0.3.md from its sections.

  zero        Zero Latency: notes after a pause, share of the cut missed against Balanced, harm and catch on real voices,
              noise - v0.2.0 (SPECTRAIR_RENDER_V02) and v0.3 side by side
  regression  the 86 cases of v02_regression.py in Balanced: v0.3 against v0.2.0
  song        v03_song_profile.py (first notes, start independence, voices of both sets)
  reference   v03_reference.py
  learn       v03_learn.py (minutes)
Each section saves its result in Research/Reports/v0.3_raw; "report" composes the Markdown from what is there. Run the
sections in parallel and "report" at the end.

usage: v03_validation.py section ... | report
Material: VocalSet (CC BY 4.0) and PTDB-TUG (ODbL 1.0), local copies, never distributed.
"""
from __future__ import annotations

import json
import re
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal as sps

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
RAW = ROOT / "Research" / "Reports" / "v0.3_raw"
REPORT = ROOT / "Research" / "Reports" / "VALIDATION_v0.3.md"
GROUPS = ("spoken", "read", "sung, straight", "sung, vibrato")
NAMES = {"spoken": "parlato", "read": "letto", "sung, straight": "cantato, dritto", "sung, vibrato": "cantato, vibrato"}


def save(name: str, data) -> None:
    RAW.mkdir(parents=True, exist_ok=True)
    (RAW / f"{name}.json").write_text(json.dumps(data, indent=1), encoding="utf-8")


def load(name: str):
    p = RAW / f"{name}.json"
    return json.loads(p.read_text(encoding="utf-8")) if p.exists() else None


def section_zero() -> None:
    import v02_voices as V
    import v03_zero_latency as Z
    from zsp.render import render
    old = os.environ["SPECTRAIR_RENDER_V02"]
    out = {}
    pool = ThreadPoolExecutor(10)

    def onset(job):
        hz, extra, exe = job
        x, starts = Z.notes(hz, 1.2)
        if exe:
            os.environ["SPECTRAIR_RENDER"] = exe
        y = render(x, Z.FS, {"quality": "zero", "depth": 0.8} | extra).aligned()[0]
        sos = sps.butter(2, [hz * 0.94, hz * 1.06], btype="band", fs=Z.FS, output="sos")
        a, b = sps.sosfiltfilt(sos, x) ** 2, sps.sosfiltfilt(sos, y) ** 2
        late = starts[len(starts) // 2:]
        def change(lo, hi):
            return float(10 * np.log10(sum(b[s + int(lo * Z.FS): s + int(hi * Z.FS)].sum() for s in late) / sum(a[s + int(lo * Z.FS): s + int(hi * Z.FS)].sum() for s in late)))
        return [change(0, 0.01), change(0.01, 0.03), change(0.03, 0.06), change(0.2, 0.33)]

    # One version at a time: the renderer is chosen through the environment.
    for version, exe in (("v0.2.0", old), ("v0.3", None)):
        before = os.environ.get("SPECTRAIR_RENDER")
        if exe:
            os.environ["SPECTRAIR_RENDER"] = exe
        out[f"onset {version}"] = {str(hz): r for hz, r in zip(Z.PLACES, pool.map(lambda hz: onset((hz, {}, None)), Z.PLACES))}
        for part in ("dev", "held"):
            mat = V.material(part)
            rows = V.measure(mat, {"mode": "vocal", "quality": "zero", "midair": 0, "highair": 0, "density": 0}, pool)
            out[f"voices {version} {part}"] = {g: V.summary(mat, rows, g) for g in GROUPS if any(m[1] == g for m in mat)}
        n = int(8 * Z.FS)
        rng = np.random.default_rng(5)
        noise = {"white": 0.1 * rng.standard_normal(n), "pink": Z.S.pink_noise(8.0, Z.FS, seed=6)[:n], "drums": Z.S.drum_loop(8.0, Z.FS, seed=8).audio[:n]}
        res = {}
        for name, x in noise.items():
            r = render(x, Z.FS, {"quality": "zero", "depth": 0.8}, curves=True, block=256)
            cut = r.curves[int(3 * Z.FS / r.hop):, : r.curves.shape[1] // 2]
            res[name] = [float(cut.mean()), float(cut.max())]
        out[f"noise {version}"] = res
        if before is None:
            os.environ.pop("SPECTRAIR_RENDER", None)
        else:
            os.environ["SPECTRAIR_RENDER"] = before

    # Share of the cut of Balanced that Zero Latency misses, on voices with an added resonance (the reference: Balanced of v0.3).
    mat = V.material("held")
    HZ = (700, 1500, 3000, 6000)
    grid = np.arange(4.0, 15.5, 0.001)

    def curve(job):
        i, hz, quality = job
        r = render(Z.S.add_resonance(mat[i][3], Z.FS, hz, 10, 12), Z.FS, {"mode": "vocal", "quality": quality, "midair": 0, "highair": 0, "density": 0}, curves=True, block=256)
        k0, k1 = int(hz * 0.97 * r.fft_size / Z.FS), int(np.ceil(hz * 1.03 * r.fft_size / Z.FS))
        cut = r.curves[:, k0:k1 + 1].max(axis=1)
        m = (np.arange(len(cut)) + 1) * r.hop
        t = (m + r.hop / 2 if quality == "zero" else m - r.fft_size / 2) / Z.FS
        return np.interp(grid, t, cut)
    jobs = [(i, hz) for i in range(len(mat)) for hz in HZ]
    ref = np.array(list(pool.map(lambda j: curve((*j, "balanced")), jobs)))
    for version, exe in (("v0.2.0", old), ("v0.3", None)):
        before = os.environ.get("SPECTRAIR_RENDER")
        if exe:
            os.environ["SPECTRAIR_RENDER"] = exe
        got = np.array(list(pool.map(lambda j: curve((*j, "zero")), jobs)))
        if exe:
            os.environ.pop("SPECTRAIR_RENDER", None) if before is None else os.environ.__setitem__("SPECTRAIR_RENDER", before)
        miss = {}
        for g in GROUPS:
            idx = [k for k, (i, _) in enumerate(jobs) if mat[i][1] == g]
            if idx:
                miss[g] = 100 * float(np.maximum(0, ref[idx] - got[idx]).mean() / ref[idx].mean())
        out[f"missed {version}"] = miss
    save("zero", out)


def section_regression() -> None:
    base = os.environ.get("SPECTRAIR_REGRESSION_V02")
    env = dict(os.environ)
    if not base:
        old = RAW / "regression_v02.json"
        RAW.mkdir(parents=True, exist_ok=True)
        subprocess.run([sys.executable, str(ROOT / "Research/Experiments/v02_regression.py"), "--save", str(old)], env=env | {"SPECTRAIR_RENDER": os.environ["SPECTRAIR_RENDER_V02"]}, check=True, stdout=subprocess.DEVNULL)
        base = str(old)
    new = RAW / "regression_v03.json"
    subprocess.run([sys.executable, str(ROOT / "Research/Experiments/v02_regression.py"), "--save", str(new)], env=env, check=True, stdout=subprocess.DEVNULL)
    a, b = json.loads(Path(base).read_text(encoding="utf-8")), json.loads(new.read_text(encoding="utf-8"))
    changes = []
    for case, values in b.items():
        for key, v in values.items():
            before = a.get(case, {}).get(key)
            if before is not None and isinstance(v, (int, float)) and abs(v - before) >= 0.05:
                changes.append([case, key, before, v])
    save("regression", {"cases": len(b), "changes": changes})


def section_script(name: str, script: str, args: list[str]) -> None:
    r = subprocess.run([sys.executable, str(ROOT / "Research/Experiments" / script), *args], capture_output=True, text=True, encoding="utf-8")
    if r.returncode != 0:
        sys.exit(r.stderr[-2000:])
    save(name, {"text": r.stdout})


def fmt(v: float, digits: int = 2) -> str:
    return f"{v:.{digits}f}".replace(".", ",")


def summary(z, ref, learn) -> list[str]:
    """Key numbers, computed from the raw data."""
    out = ["## In breve", ""]
    if z:
        a, b = z["onset v0.2.0"]["3000"], z["onset v0.3"]["3000"]
        ma, mb = list(z["missed v0.2.0"].values()), list(z["missed v0.3"].values())
        pairs = [(z[f"voices v0.2.0 {p}"][g], z[f"voices v0.3 {p}"][g]) for p in ("dev", "held") for g in GROUPS if g in z[f"voices v0.3 {p}"]]
        catch = [100 * (np.mean(y["net"]) / np.mean(x["net"]) - 1) for x, y in pairs]
        harm = [x["harm"] - y["harm"] for x, y in pairs]
        low = [x["low"] - y["low"] for x, y in pairs]
        out.append(f"- **Zero Latency**: una nota dopo una pausa, risonanza nota a 3 kHz, nei primi 10 ms {fmt(a[0])} → {fmt(b[0])} dB (a regime {fmt(b[3])}). "
                   f"Quota del taglio persa rispetto a Balanced su voci mai usate {fmt(min(ma), 1)}–{fmt(max(ma), 1)} % → {fmt(min(mb), 1)}–{fmt(max(mb), 1)} %. "
                   f"Sulle voci la presa sale del {fmt(min(catch), 0)}–{fmt(max(catch), 0)} %, il danno di {fmt(min(harm))}–{fmt(max(harm))} dB nella banda peggiore "
                   f"(al più {fmt(max(low))} dB fra 200 e 3000 Hz).")
    if ref:
        rows = [l for l in ref["text"].splitlines() if "same song, EQ" in l or "other song, EQ" in l]
        def cells(l): return [float(x) for x in re.findall(r"-?\d+\.\d+", l.split("EQ", 1)[1])]
        same = [cells(l) for l in rows if "same song" in l]
        other = [cells(l) for l in rows if "other song" in l]
        out.append(f"- **Riferimento** al 100 %: distanza dal bilanciamento dello stesso brano con un EQ noto {fmt(min(c[0] for c in same))}–{fmt(max(c[0] for c in same))} → "
                   f"{fmt(min(c[3] for c in same))}–{fmt(max(c[3] for c in same))} dB; di un altro brano {fmt(min(c[0] for c in other))}–{fmt(max(c[0] for c in other))} → "
                   f"{fmt(min(c[3] for c in other))}–{fmt(max(c[3] for c in other))} dB.")
    if learn:
        blocks = re.split(r"\n  (?=\w+ / )", learn["text"])
        for b in blocks[1:]:
            head = b.splitlines()[0]
            rows = {l.split()[0]: [float(x) for x in re.findall(r"-?\d+\.\d+", l)] for l in b.splitlines()[1:] if l.split()}
            if "current" in rows and "light" in rows:
                c, l = rows["current"], rows["light"]
                out.append(f"- **LEARN, proposta leggera**, {head.strip()}: presa {fmt(c[2])} → {fmt(l[2])} dB, danno {fmt(c[0])} ({fmt(c[1])}) → {fmt(l[0])} ({fmt(l[1])}) dB "
                           "(tra parentesi 200–3000 Hz).")
    return out + [""]


def report() -> None:
    lines = ["# Validazione della v0.3 (21/12/2026)", "",
             "Confronti con la v0.2.0 (renderer costruito dal tag). Materiale sintetico generato dagli script; voci: VocalSet (CC BY 4.0) e",
             "PTDB-TUG (ODbL 1.0), copie locali, mai distribuite; *mai usate* = persone mai usate per tarare. Decibel di cambiamento, negativi",
             "= tolto. Script: `Research/Experiments/v03_*.py`; dati grezzi: `Research/Reports/v0.3_raw/`.", ""]
    z = load("zero")
    lines += summary(z, load("reference"), load("learn"))
    if z:
        lines += ["## 1. Zero Latency", "", "**Note dopo una pausa di 1,2 s** (risonanza fissa di +12 dB, pizzicate di altezza diversa, Depth 80 %): cambiamento alla risonanza nei primi istanti della nota.", "",
                  "| Risonanza | Versione | 0–10 ms | 10–30 ms | 30–60 ms | a regime |", "|---|---|---|---|---|---|"]
        for hz in ("600", "1200", "3000", "6000"):
            for v in ("v0.2.0", "v0.3"):
                r = z[f"onset {v}"][hz]
                lines.append(f"| {hz} Hz | {v} | {fmt(r[0])} | {fmt(r[1])} | {fmt(r[2])} | {fmt(r[3])} |")
        lines += ["", "**Quota del taglio persa rispetto a Balanced** (voci mai usate, risonanza aggiunta di +10 dB a 700, 1500, 3000 o 6000 Hz):", "",
                  "| | " + " | ".join(NAMES[g] for g in GROUPS if g in z["missed v0.3"]) + " |", "|---|" + "---|" * len([g for g in GROUPS if g in z["missed v0.3"]])]
        for v in ("v0.2.0", "v0.3"):
            lines.append(f"| {v} | " + " | ".join(f"{fmt(z[f'missed {v}'][g], 1)} %" for g in GROUPS if g in z[f"missed {v}"]) + " |")
        lines += ["", "**Danno e presa sulle voci** (Vocal Integrity, Zero Latency; danno: banda peggiore della registrazione pulita, tra parentesi 200–3000 Hz; presa: cambiamento netto a una risonanza aggiunta di +10 dB, media 400–6000 Hz):", "",
                  "| Persone | Materiale | v0.2.0 danno | v0.2.0 presa | v0.3 danno | v0.3 presa |", "|---|---|---|---|---|---|"]
        for part, label in (("dev", "tarate"), ("held", "mai usate")):
            for g in GROUPS:
                a, b = z.get(f"voices v0.2.0 {part}", {}).get(g), z.get(f"voices v0.3 {part}", {}).get(g)
                if a and b:
                    lines.append(f"| {label} | {NAMES[g]} | {fmt(a['harm'])} ({fmt(a['low'])}) | {fmt(np.mean(a['net']))} | {fmt(b['harm'])} ({fmt(b['low'])}) | {fmt(np.mean(b['net']))} |")
        n0, n1 = z["noise v0.2.0"], z["noise v0.3"]
        lines += ["", f"Rumore bianco e rosa: taglio medio {fmt(n0['white'][0], 3)} / {fmt(n0['pink'][0], 3)} dB prima, {fmt(n1['white'][0], 3)} / {fmt(n1['pink'][0], 3)} dB ora. "
                  f"Loop di batteria: medio {fmt(n0['drums'][0], 3)} → {fmt(n1['drums'][0], 3)} dB, massimo {fmt(n0['drums'][1])} → {fmt(n1['drums'][1])} dB.", ""]
    r = load("regression")
    if r:
        lines += ["## 2. Controllo delle risonanze in Balanced: nulla di cambiato", "",
                  f"Gli {r['cases']} casi di `v02_regression.py` (toni, rumore, voci sintetiche e vere, chitarra, basso, batteria, archi): "
                  + ("nessun valore cambia di 0,05 dB o più rispetto alla v0.2.0." if not r["changes"] else "valori cambiati di 0,05 dB o più: " + "; ".join(f"{c[0]} {c[1]} {fmt(c[2])} → {fmt(c[3])}" for c in r["changes"]) + "."),
                  "Le quattro novità agiscono solo quando sono in uso (profilo, riferimento, LEARN) o in Zero Latency.", ""]
    for name, title, text in (("song", "## 3. Profilo del brano", "Imparato dalle altre registrazioni della stessa persona con la stessa risonanza aggiunta (voci) o dallo stesso materiale. "
                               "`v0.2 way`: l'evidenza raccolta al momento, come nella v0.2; `profile`: con il profilo."),
                              ("reference", "## 4. Brano di riferimento", "Distanza dal bilanciamento del riferimento (terzi d'ottava 100 Hz–10 kHz lisciati a un'ottava, livelli allineati), prima e dopo."),
                              ("learn", "## 5. LEARN: imparato su una registrazione, giudicato su un'altra", "Per ogni persona LEARN lavora su 8 s della prima registrazione; "
                               "le impostazioni di partenza (`current`) e le tre proposte si misurano sulla seconda. Presa e danno come sopra.")):
        d = load(name)
        if d:
            text_out = "\n".join(l for l in d["text"].strip("\n").splitlines() if not re.fullmatch(r"\d+ s", l.strip()))
            lines += [title, "", text, "", "```text", text_out, "```", ""]
    lines += ["## Limiti", "",
              "- Nessuna prova d'ascolto con persone, nessuna prova in un DAW reale, nessun `pluginval`.",
              "- Le voci VocalSet hanno gobbe a circa 7 e 11 kHz in quasi tutte le registrazioni (la catena di ripresa): parte del danno misurato sul canto è un taglio giusto.",
              "- Il riferimento è misurato con voci e rumore; per brani interi e mix non ci sono dati propri.",
              "- Le proposte di LEARN sono giudicate con le stesse misure con cui l'algoritmo è stato costruito, su registrazioni diverse da quelle imparate.", ""]
    REPORT.write_text("\n".join(lines), encoding="utf-8")
    print(f"wrote {REPORT}")


def main():
    args = sys.argv[1:] or sys.exit(__doc__)
    if "report" in args:
        report()
        return
    for name in args:
        if name == "zero": section_zero()
        elif name == "regression": section_regression()
        elif name == "song": section_script("song", "v03_song_profile.py", ["first", "start", "voices", "--set", "all"])
        elif name == "reference": section_script("reference", "v03_reference.py", [])
        elif name == "learn": section_script("learn", "v03_learn.py", ["vocal"])
        else: sys.exit(__doc__)


if __name__ == "__main__":
    main()

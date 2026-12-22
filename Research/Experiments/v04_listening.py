"""Blind listening test (MUSHRA-like, ITU-R BS.1534-3) against the other products, built from the contest's settings.

Six held-out voices (VocalSet / PTDB-TUG, local copies only: the page and its audio stay on this machine, never in the
repository) with two resonances added on purpose; the clean recording is the reference. Each trial holds the hidden
reference, the two anchors of BS.1534-3 (low-passed at 3.5 and 7 kHz), the voice with its resonances untouched, ZYGOTE
SPECTRAIR (defaults) and the
other products at the amount of their sweep whose catch is closest to SPECTRAIR's (Research/Reports/v0.4_raw/competitors/
resonance). Everything is matched in integrated loudness (BS.1770) to the reference, 10 s from the settled part, 5 ms fades.
The order of the stimuli is random in every trial; the page keeps the key and shows it only after the ratings.

usage: v04_listening.py    -> build/listening/index.html (open it in a browser, rate, download the results)
"""
from __future__ import annotations

import json
import os
import random
import shutil
import subprocess
import sys
from pathlib import Path

import numpy as np
from scipy import signal as sps
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments"):
    sys.path.insert(0, str(ROOT / sub))
from zsp import signals as S  # noqa: E402
import v02_voices as V  # noqa: E402
import v04_competitors as C  # noqa: E402

FS = 48000
OUT = ROOT / "build" / "listening"
PICKS = [("sung, straight", "female2"), ("sung, straight", "male4"), ("sung, vibrato", "female5"), ("sung, vibrato", "male8"),
         ("spoken", "female8"), ("read", "M06")]
RESONANCES = [((2800.0, 10.0, 9.0), (520.0, 8.0, 8.0)), ((3600.0, 12.0, 10.0), (900.0, 6.0, 7.0)), ((2200.0, 9.0, 9.0), (6200.0, 10.0, 9.0)),
              ((1500.0, 10.0, 8.0), (4300.0, 12.0, 10.0)), ((3100.0, 10.0, 9.0), (700.0, 8.0, 8.0)), ((2500.0, 12.0, 10.0), (5200.0, 8.0, 8.0))]
SYSTEMS = ["spectrair", "soothe2", "proq4_tilt", "stabilizer_cut", "stabilizer_shape"]


def matched_amounts() -> tuple[dict, float]:
    """Per product: the sweep step whose mean catch is closest to SPECTRAIR's at its default (raw contest results)."""
    raw = C.RAW / "resonance"
    own = json.loads((raw / "spectrair@v04.json").read_text())
    target = C.summarise(own["results"][own["default"]])["catch"]
    out = {"spectrair": (own["default"], own["results"][own["default"]]["label"])}
    for name in SYSTEMS[1:]:
        d = json.loads((raw / f"{name}.json").read_text())
        best = min(d["results"], key=lambda r: abs(C.summarise(r)["catch"] - target))
        out[name] = (best["step"], best["label"])
    return out, target


def pcm16(x: np.ndarray, rng: np.random.Generator) -> np.ndarray:
    """16-bit PCM with TPDF dither (every browser plays it)."""
    y = x * 32767.0 + rng.uniform(-0.5, 0.5, len(x)) + rng.uniform(-0.5, 0.5, len(x))
    return np.clip(np.round(y), -32768, 32767).astype(np.int16)


def fade(x: np.ndarray) -> np.ndarray:
    n = int(0.005 * FS)
    y = x.copy()
    y[:n] *= np.linspace(0, 1, n)
    y[-n:] *= np.linspace(1, 0, n)
    return y


def main() -> None:
    amounts, target = matched_amounts()
    print(f"SPECTRAIR's catch at its default: {target:+.2f} dB; amounts: {amounts}")
    mat = {(g, n): x for part, g, n, x in V.material("held")}
    if OUT.exists():
        shutil.rmtree(OUT)
    (OUT / "audio").mkdir(parents=True)
    work = OUT / "work"
    work.mkdir()
    rng = random.Random(2026)
    trials = []
    for t, ((group, name), res) in enumerate(zip(PICKS, RESONANCES)):
        clean = mat[(group, name)]
        bad = clean
        for f0, q, g in res:
            bad = S.add_resonance(bad, FS, f0, g, q)
        wavfile.write(work / f"t{t}.wav", FS, bad.astype(np.float32))
        stimuli = {"reference": clean, "anchor": sps.sosfiltfilt(sps.butter(8, 3500, fs=FS, output="sos"), clean),
                   "anchor7": sps.sosfiltfilt(sps.butter(8, 7000, fs=FS, output="sos"), clean), "untreated": bad}
        for system in SYSTEMS:
            p = C.PRODUCTS["resonance"][system]
            step = amounts[system][0]
            amount = p["amount"][1][step]
            set_, text = C.settings_for(p, {"group": group}, amount)
            job = {"in": str(work / f"t{t}.wav"), "out": str(work / f"t{t}_{system}.wav"), "set": set_, "text": text,
                   "passes": p.get("passes", 1), "reuse": False}
            if p.get("state"):
                job["state"] = str(C.STATES / p["state"])
            spec = work / f"t{t}_{system}.json"
            spec.write_text(json.dumps({"sampleRate": FS, "block": 512, "warmup": 0.5, "jobs": [job]}))
            subprocess.run([str(C.HOST), "--plugin", str(p["plugin"]), "--jobs", str(spec), "--report", str(work / f"t{t}_{system}_r.json")],
                           capture_output=True, check=True)
            y = C.read(Path(job["out"]))
            d = C.lag(bad, y)
            stimuli[system] = np.roll(y, -d) if d else y
        a, b = int(6.0 * FS), int(16.0 * FS)
        ref_loud = C.loudness(clean[a:b])
        segs = {key: fade(x[a:b] * 10 ** ((ref_loud - C.loudness(x[a:b])) / 20)) for key, x in stimuli.items()}
        peak = max(float(np.max(np.abs(v))) for v in segs.values())
        scale = min(1.0, 0.89 / peak)   # one gain for the whole trial: the loudness match stays
        dither = np.random.default_rng(t)
        files = {}
        for key, seg in segs.items():
            fname = f"t{t}_{key}.wav"
            wavfile.write(OUT / "audio" / fname, int(FS), pcm16(seg * scale, dither))
            files[key] = f"audio/{fname}"
        order = [k for k in files if k != "reference"] + ["reference"]   # the hidden reference is one of the stimuli
        shown = order[:]
        rng.shuffle(shown)
        trials.append({"title": f"{group}, {name}", "reference": files["reference"], "stimuli": [{"key": k, "file": files[k]} for k in shown]})
        print(f"trial {t + 1}: {group} {name}")
    shutil.rmtree(work)
    labels = {"reference": "hidden reference", "anchor": "anchor (low-pass 3.5 kHz)", "anchor7": "anchor (low-pass 7 kHz)",
              "untreated": "resonances untouched"}
    labels.update({s: f"{C.PRODUCTS['resonance'][s]['label']} ({amounts[s][1]})" for s in SYSTEMS})
    (OUT / "index.html").write_text(PAGE.replace("__TRIALS__", json.dumps(trials)).replace("__LABELS__", json.dumps(labels)), encoding="utf-8")
    print(f"page: {OUT / 'index.html'}")


PAGE = """<!DOCTYPE html>
<html lang="it"><head><meta charset="utf-8"><title>ZYGOTE SPECTRAIR - ascolto alla cieca</title>
<style>
body{font-family:Segoe UI,Arial,sans-serif;background:#16181d;color:#e6e6e6;max-width:980px;margin:24px auto;padding:0 16px}
h1{font-size:20px} .trial{background:#1f232b;border-radius:8px;padding:16px;margin:16px 0}
.row{display:flex;align-items:center;gap:12px;margin:8px 0} button{background:#2e7d6b;color:#fff;border:0;border-radius:5px;padding:7px 14px;cursor:pointer}
button.ref{background:#5a6c8a} input[type=range]{width:420px} .v{width:36px;text-align:right} .hidden{display:none}
table{border-collapse:collapse;margin-top:12px} td,th{border-bottom:1px solid #333;padding:6px 10px;text-align:left}
.note{color:#9aa3ad;font-size:13px}
</style></head><body>
<h1>ZYGOTE SPECTRAIR &mdash; ascolto alla cieca</h1>
<p class="note">Ogni prova ha un riferimento (la voce pulita, senza risonanze) e nove versioni in ordine casuale: fra queste il
riferimento nascosto, due ancore peggiorate di proposito (passa-basso a 3,5 e a 7 kHz), la voce con le risonanze e cinque
elaborazioni alla stessa riduzione e allo stesso volume. Dai a ciascuna un voto da 0 a 100 per quanto somiglia al riferimento
(100 = identica). Ascolta in cuffia o con buoni monitor, a volume costante. Il riferimento nascosto merita 100: se gli dai
meno di 90 anche in una sola prova (più del 15 % delle prove), i tuoi voti non contano (regola ITU-R BS.1534-3). Alla fine
scarica i risultati.</p>
<div id="trials"></div>
<button id="done">Fine: mostra e scarica i risultati</button>
<div id="results" class="hidden"></div>
<script>
const trials = __TRIALS__, labels = __LABELS__;
const audio = new Audio();
function play(f){ audio.pause(); audio.src = f; audio.currentTime = 0; audio.play(); }
const box = document.getElementById('trials');
trials.forEach((t, i) => {
  const d = document.createElement('div'); d.className = 'trial';
  d.innerHTML = `<b>Prova ${i + 1} di ${trials.length}</b><div class="row"><button class="ref" onclick="play('${t.reference}')">Riferimento</button>
  <button onclick="audio.pause()">Stop</button></div>` + t.stimuli.map((s, j) => `<div class="row"><button onclick="play('${s.file}')">${String.fromCharCode(65 + j)}</button>
  <input type="range" min="0" max="100" value="50" id="r${i}_${j}" oninput="document.getElementById('v${i}_${j}').textContent=this.value">
  <span class="v" id="v${i}_${j}">50</span></div>`).join('');
  box.appendChild(d);
});
document.getElementById('done').onclick = () => {
  const scores = {};
  const raw = trials.map((t, i) => t.stimuli.map((s, j) => { const v = +document.getElementById(`r${i}_${j}`).value; (scores[s.key] ||= []).push(v); return {trial: t.title, key: s.key, score: v}; }));
  const hidden = scores['reference'] || [], valid = hidden.filter(v => v < 90).length <= Math.floor(0.15 * hidden.length);
  const rows = Object.entries(scores).map(([k, v]) => [k, v.reduce((a, b) => a + b, 0) / v.length]).sort((a, b) => b[1] - a[1]);
  const r = document.getElementById('results'); r.className = '';
  r.innerHTML = `<h2>Risultati</h2><p class="note">${valid ? 'Riferimento nascosto riconosciuto: voti validi.' : 'Riferimento nascosto sotto 90 in troppe prove: per la regola ITU questi voti non contano.'}</p>
  <table><tr><th>Versione</th><th>Voto medio</th></tr>${rows.map(([k, m]) => `<tr><td>${labels[k] || k}</td><td>${m.toFixed(1)}</td></tr>`).join('')}</table>`;
  const blob = new Blob([JSON.stringify({valid, ratings: raw.flat(), labels}, null, 1)], {type: 'application/json'});
  const a = document.createElement('a'); a.href = URL.createObjectURL(blob); a.download = 'spectrair_ascolto_risultati.json'; a.click();
};
</script></body></html>
"""

if __name__ == "__main__":
    main()

"""ZYGOTE SPECTRAIR v0.1 validation (docs/validation/benchmark_strategy.md) -> Research/Reports/VALIDATION_v0.1.md

Synthetic, labelled material (seeded) plus, when SPECTRAIR_VOCALSET points to a local copy of VocalSet
(CC BY 4.0, not distributed with the project), real sung vocals. Every number comes from the production
engine through spectrair_render; outputs are aligned by the reported latency.
Run: .venv/Scripts/python.exe Research/Experiments/v01_validation.py
"""
from __future__ import annotations

import datetime
import json
import os
import sys
from pathlib import Path

import numpy as np
from scipy import signal as sps
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Research" / "Python"))
from zsp import metrics as M  # noqa: E402
from zsp import signals as S  # noqa: E402
from zsp.evaluate import compare, erb_band_edges, band_levels_db, segment_mask  # noqa: E402
from zsp.render import render  # noqa: E402

FS = 48000.0
REPORT = ROOT / "Research" / "Reports" / "VALIDATION_v0.1.md"
L: list[str] = []


def fmt(v, d=2):
    return f"{v:+.{d}f}" if isinstance(v, (float, np.floating)) else str(v)


def harmonic_change(x, y, freqs, start_s=1.0):
    def lv(sig, f):
        seg = sig[int(start_s * FS):]
        sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
        df = FS / len(seg)
        k = int(round(f / df))
        return 10 * np.log10(sp[max(0, k - 3):k + 4].sum() + 1e-30)
    return np.array([lv(y, f) - lv(x, f) for f in freqs])


def ltas_change(x, y, f_lo=150, f_hi=16000, start_s=1.0):
    edges = erb_band_edges(f_lo, f_hi)
    cx = band_levels_db(x[int(start_s * FS):], FS, edges)
    cy = band_levels_db(y[int(start_s * FS):], FS, edges)
    return np.sqrt(edges[:-1] * edges[1:]), cy - cx


def moving_resonance(x, f0, f1, gain_db, q):
    """Peaking resonance whose centre moves log-linearly from f0 to f1 (coefficients every 256 samples)."""
    y = np.zeros_like(x)
    zi = np.zeros(2)
    n = len(x)
    for start in range(0, n, 256):
        f = f0 * (f1 / f0) ** (start / n)
        b, a = S.rbj_peak(f, q, gain_db, FS)
        seg, zi = sps.lfilter(b, a, x[start:start + 256], zi=zi)
        y[start:start + 256] = seg
    return y


# ----------------------------------------------------------------------------------------------
def section_resonance():
    L.append("## 1. Risonanze (spec. 11.2)\n")
    L.append("Modo Spectral Control. *Alla risonanza* = variazione del livello alla frequenza della risonanza; "
             "*altrove* = variazione massima (in valore assoluto) delle armoniche o bande ERB lontane più di 1,5 ERB; "
             "*pulito* = stesso segnale senza risonanza (quanto il processore tocca ciò che non deve).\n")
    L.append("| Segnale | Impostazioni | Alla risonanza (dB) | Altrove, peggior caso (dB) | Pulito, peggior caso (dB) |")
    L.append("|---|---|---|---|---|")
    tone = S.harmonic_tone(200, 4.0, FS, slope_db_oct=-6, amp=0.3)
    cases = [
        ("tono 200 Hz, +12 dB Q15 a 3 kHz", tone, 3000, 12, 15),
        ("tono 200 Hz, +8 dB Q3 a 2 kHz (larga)", tone, 2000, 8, 3),
    ]
    for label, base, fr, g, q in cases:
        xr = S.add_resonance(base, FS, fr, g, q)
        for st_label, st in (("Depth 50 % (default)", {"mode": "control"}), ("Depth 100 %, Sens 60 %", {"mode": "control", "depth": 1, "sensitivity": 0.6})):
            y = render(xr, FS, st).aligned()[0]
            yc = render(base, FS, st).aligned()[0]
            freqs = [k * 200 for k in range(2, 60)]
            far = [f for f in freqs if abs(21.4 * np.log10(4.37 * f / 1000 + 1) - 21.4 * np.log10(4.37 * fr / 1000 + 1)) > 1.5]
            d = harmonic_change(xr, y, [fr])[0]
            dfar = harmonic_change(xr, y, far)
            dclean = harmonic_change(base, yc, freqs)
            L.append(f"| {label} | {st_label} | {fmt(d)} | {fmt(float(dfar[np.argmax(np.abs(dfar))]))} | {fmt(float(dclean[np.argmax(np.abs(dclean))]))} |")
    pn = S.pink_noise(5.0, FS, seed=3)
    xr = S.add_resonance(pn, FS, 3000, 12, 15)
    for st_label, st in (("Depth 50 % (default)", {"mode": "control"}), ("Depth 100 %, Sens 60 %", {"mode": "control", "depth": 1, "sensitivity": 0.6})):
        f, d = ltas_change(xr, render(xr, FS, st).aligned()[0])
        _, dc = ltas_change(pn, render(pn, FS, st).aligned()[0])
        b = int(np.argmin(np.abs(f - 3000)))
        far = np.abs(np.arange(len(f)) - b) > 1
        L.append(f"| rumore rosa, +12 dB Q15 a 3 kHz | {st_label} | {fmt(float(d[b]))} | {fmt(float(d[far][np.argmax(np.abs(d[far]))]))} | {fmt(float(dc[np.argmax(np.abs(dc))]))} |")
    c = S.voice_like(10.0, FS, seed=5)
    cres = S.Corpus(FS, S.add_resonance(c.audio, FS, 3500, 10, 12), c.segments)
    for st_label, st in (("Depth 50 % (default)", {"mode": "control"}), ("Depth 100 %, Sens 60 %", {"mode": "control", "depth": 1, "sensitivity": 0.6})):
        r = compare(cres, render(cres.audio, FS, st).aligned()[0], resonance_hz=3500)
        rc = compare(c, render(c.audio, FS, st).aligned()[0])
        far_worst = float(r["vowel"][np.argmax(np.abs(r["vowel"] - 0))]) if False else None
        cen = r["centres"]
        b = int(np.argmin(np.abs(cen - 3500)))
        far = np.abs(np.arange(len(cen)) - b) > 1
        L.append(f"| voce sintetica (vocali), +10 dB Q12 a 3,5 kHz | {st_label} | {fmt(r['at_resonance'])} | "
                 f"{fmt(float(r['vowel'][far][np.argmax(np.abs(r['vowel'][far]))]))} | {fmt(float(rc['vowel'][np.argmax(np.abs(rc['vowel']))]))} |")
    # Moving resonance and stability
    moving = moving_resonance(tone, 2000, 4000, 12, 12)
    def along_track(st):
        r = render(moving, FS, st, curves=True)
        nb = r.curves.shape[1] // 2
        red = r.curves[:, :nb]
        df = FS / r.fft_size
        track = []
        for m in range(int(red.shape[0] * 0.25), red.shape[0]):
            f = 2000 * 2 ** ((m * r.hop) / FS / 4.0)
            k = int(round(f / df))
            track.append(red[m, max(0, k - 4):k + 5].max())
        return float(np.mean(track)), r, nb, df
    strong = {"mode": "control", "depth": 1, "sensitivity": 0.6}
    tr_default, r, nb, df = along_track(strong)
    tr_chase, *_ = along_track(dict(strong, selectivity=0.0, character=0.0))
    static = render(S.add_resonance(tone, FS, 3000, 12, 12), FS, strong, curves=True)
    sred = static.curves[:, :nb]
    ks = int(round(3000 / df))
    srow = sred[int(sred.shape[0] * 0.25):, ks - 4:ks + 5].max(axis=1)
    L.append("")
    L.append(f"Risonanza in movimento (centro da 2 a 4 kHz in 4 s, +12 dB Q12, tono 200 Hz, Depth 100 %): riduzione media "
             f"lungo la traiettoria **{tr_default:.2f} dB** con Selectivity e Character Preservation al 50 % (statica a 3 kHz: "
             f"{np.mean(srow):.2f} dB) e **{tr_chase:.2f} dB** con entrambi a 0. Per progetto un picco che si muove viene "
             f"trattato come carattere (formanti) e protetto: per inseguire risonanze mobili si abbassano i due controlli. "
             f"Stabilità sulla risonanza statica: deviazione standard della riduzione nel tempo **{np.std(srow):.2f} dB**.\n")
    L.append("Risonanza larga (Q3, circa 2,5 ERB): nessuna riduzione. Il rilevatore confronta ogni picco con i vicini entro "
             "±1,5 ERB; una risonanza più larga alza anche i vicini e non risulta in eccesso. È un limite noto della v0.1 "
             "(per queste serve un EQ o il controllo Tilt); un rilevatore multi-scala è nel piano di sviluppo.\n")


def section_character(vocalset: Path | None):
    L.append("## 2. Preservazione del carattere (11.3)\n")
    L.append("Segnali **senza** risonanze aggiunte, impostazioni di default del modo indicato. Bande ERB (150 Hz-16 kHz).\n")
    L.append("| Materiale | Modo | Mediana bande (dB) | Peggior banda (dB) | Crest factor (dB, in → out) | Riduzione media (telemetria, dB) |")
    L.append("|---|---|---|---|---|---|")
    c = S.voice_like(10.0, FS, seed=11)
    for mode in ("vocal", "hybrid"):
        r = render(c.audio, FS, {"mode": mode})
        y = r.aligned()[0]
        cmp_ = compare(c, y)
        v = cmp_["vowel"]
        L.append(f"| voce sintetica, vocali | {mode} | {fmt(float(np.median(v)))} | {fmt(float(v[np.argmax(np.abs(v))]))} | "
                 f"{M.crest_factor_db(c.audio):.1f} → {M.crest_factor_db(y):.1f} | {np.mean(r.column('mean_reduction_db')[20:]):.2f} |")
    d = S.drum_loop(8.0, FS, seed=2)
    r = render(d.audio, FS, {"mode": "instrument"})
    y = r.aligned()[0]
    f, ch = ltas_change(d.audio, y)
    L.append(f"| batteria sintetica | instrument | {fmt(float(np.median(ch)))} | {fmt(float(ch[np.argmax(np.abs(ch))]))} | "
             f"{M.crest_factor_db(d.audio):.1f} → {M.crest_factor_db(y):.1f} | {np.mean(r.column('mean_reduction_db')[20:]):.2f} |")
    tone = S.harmonic_tone(150, 5.0, FS, slope_db_oct=-8, vibrato_hz=5, vibrato_cents=30)
    r = render(tone, FS, {"mode": "instrument"})
    y = r.aligned()[0]
    f, ch = ltas_change(tone, y)
    L.append(f"| tono armonico con vibrato | instrument | {fmt(float(np.median(ch)))} | {fmt(float(ch[np.argmax(np.abs(ch))]))} | "
             f"{M.crest_factor_db(tone):.1f} → {M.crest_factor_db(y):.1f} | {np.mean(r.column('mean_reduction_db')[20:]):.2f} |")
    if vocalset is not None:
        files = []
        for singer in ("female1", "female4", "female7", "male2", "male5", "male9"):
            cand = sorted((vocalset / singer / "excerpts").rglob("*.wav"))
            if cand:
                files.append(cand[0])
        for fpath in files:
            fs, data = wavfile.read(fpath)
            x = data.astype(np.float64)
            if x.ndim > 1:
                x = x.mean(axis=1)
            x /= max(np.max(np.abs(x)), 1e-9) / 0.5
            if fs != FS:
                x = sps.resample_poly(x, int(FS), int(fs))
            x = x[: int(12 * FS)]
            r = render(x, FS, {"mode": "vocal"})
            y = r.aligned()[0]
            f, ch = ltas_change(x, y)
            L.append(f"| VocalSet `{fpath.parent.name}/{fpath.name}` | vocal | {fmt(float(np.median(ch)))} | {fmt(float(ch[np.argmax(np.abs(ch))]))} | "
                     f"{M.crest_factor_db(x):.1f} → {M.crest_factor_db(y):.1f} | {np.mean(r.column('mean_reduction_db')[20:]):.2f} |")
        L.append("")
        L.append("VocalSet: Wilkins, Seetharaman, Wahl, Pardo, *VocalSet: A Singing Voice Dataset*, ISMIR 2018 (Zenodo 1442513), "
                 "licenza CC BY 4.0; file letti da una copia locale, non distribuiti.\n")
    else:
        L.append("")
        L.append("VocalSet non disponibile in questa esecuzione (variabile `SPECTRAIR_VOCALSET` non impostata).\n")


def section_enhancement():
    L.append("## 3. Enhancement (11.4)\n")
    L.append("Modo Spectral Enhance, Harmonic Density 100 %, Excitation 70 %, aria spenta (solo generatore armonico).\n")
    L.append("| Segnale | Armoniche generate (dB rispetto al segnale) | Non armoniche 20 Hz-20 kHz (dB) | Non armoniche 20-24 kHz (dB) | Variazione alla fondamentale (dB) |")
    L.append("|---|---|---|---|---|")
    for f0 in (1000.0, 3500.0, 6000.0, 12000.0):
        x = S.sine(f0, 3.0, FS, amp=0.3)
        r = render(x, FS, {"mode": "enhance", "density": 1.0, "excitation": 0.7})
        y = r.aligned()[0]
        fund = harmonic_change(x, y, [f0])[0]
        L.append(f"| seno {f0/1000:g} kHz | {np.mean(r.column('exciter_level_db')[20:]):.1f} | "
                 f"{M.nonharmonic_ratio_db(y, FS, f0, f_lo=20.0, f_hi=20000.0):.1f} | "
                 f"{M.nonharmonic_ratio_db(y, FS, f0, f_lo=20000.0):.1f} | {fmt(fund)} |")
    L.append("")
    L.append("Le componenti fra 20 e 24 kHz vengono dalla banda di transizione del filtro halfband (le armoniche appena sopra "
             "la Nyquist di base si ripiegano poco sotto); restano sopra la banda udibile. La variazione alla fondamentale "
             "verifica che il generatore aggiunga solo armoniche (prima della correzione: −4,1 dB a 12 kHz).\n")
    x = S.twin_tone(60, 7000, 3.0, FS, 0.4, 0.1)
    y = render(x, FS, {"mode": "enhance", "density": 1.0, "excitation": 0.7}).aligned()[0]
    imd_in = M.smpte_imd_percent(x, FS)
    imd_out = M.smpte_imd_percent(y, FS)
    x2 = S.twin_tone(7000, 8000, 3.0, FS, 0.2, 0.2)
    y2 = render(x2, FS, {"mode": "enhance", "density": 1.0, "excitation": 0.7}).aligned()[0]
    def lvl(sig, f):
        seg = sig[int(FS):]
        sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
        k = int(round(f / (FS / len(seg))))
        return 10 * np.log10(sp[k - 3:k + 4].sum() + 1e-30)
    diff1k = lvl(y2, 1000) - lvl(y2, 7000)
    L.append("")
    L.append(f"IMD SMPTE (60 Hz + 7 kHz): {imd_in:.4f} % → {imd_out:.4f} %. Coppia acuta 7 + 8 kHz: tono differenza a 1 kHz "
             f"{diff1k:.1f} dB rispetto alle componenti (il generatore lavora sopra 3 kHz con un passa-alto, i prodotti in basso restano trascurabili).\n")

    c = S.voice_like(10.0, FS, seed=21)
    L.append("Sibilanti e aria (voce sintetica, Mid Air 60 %, High Air 60 %, Density 30 %, modo Spectral Enhance):\n")
    L.append("| Sibilance Protection | Vocali, banda 6-12 kHz (dB) | Fricative, banda 4-11 kHz (dB) |")
    L.append("|---|---|---|")
    for sp in (0.0, 0.6, 1.0):
        y = render(c.audio, FS, {"mode": "enhance", "midair": 0.6, "highair": 0.6, "density": 0.3, "sibilance": sp}).aligned()[0]
        def seg_band(sig, kinds, lo, hi):
            m = segment_mask(c, kinds, len(sig))
            return M.band_energy_db(sig[m], FS, lo, hi)
        dv = seg_band(y, ("vowel",), 6000, 12000) - seg_band(c.audio, ("vowel",), 6000, 12000)
        dfr = seg_band(y, ("fricative",), 4000, 11000) - seg_band(c.audio, ("fricative",), 4000, 11000)
        L.append(f"| {int(sp*100)} % | {fmt(dv)} | {fmt(dfr)} |")
    L.append("")
    pn = S.pink_noise(5.0, FS, seed=9, rms_db=-70.0)
    y = render(pn, FS, {"mode": "enhance", "highair": 1.0, "midair": 1.0, "ceiling": 12}).aligned()[0]
    L.append(f"Fondo di rumore rosa a −70 dBFS con aria al massimo: banda 4-16 kHz {fmt(M.band_energy_db(y[int(FS):], FS, 4000, 16000) - M.band_energy_db(pn[int(FS):], FS, 4000, 16000))} dB "
             f"(la presenza tratta il fruscio stazionario come fondo e non lo alza).\n")


def section_coordination():
    L.append("## 4. Coordinamento (11.5): A/B/C/D\n")
    L.append("Voce sintetica con una risonanza nella regione dell'aria (+10 dB Q8 a 6 kHz) e fricative. Impostazioni comuni: "
             "Depth 80 %, Sensitivity 60 %, Mid Air 50 %, High Air 60 %, Harmonic Density 50 %. "
             "A = solo soppressione; B = solo enhancement; C = entrambi **senza** coordinamento (regole ZSCI e budget ZSB spenti); "
             "D = Z-SPECTRA completo.\n")
    c = S.voice_like(12.0, FS, seed=31)
    x = S.add_resonance(c.audio, FS, 6000, 10, 8)
    cres = S.Corpus(FS, x, c.segments)
    common = {"depth": 0.8, "sensitivity": 0.6, "midair": 0.5, "highair": 0.6, "density": 0.5}
    configs = [("A solo soppressione", dict(common, mode="control")), ("B solo enhancement", dict(common, mode="enhance")),
               ("C serie non coordinata", dict(common, mode="hybrid", coordination=0)), ("D Z-SPECTRA", dict(common, mode="hybrid"))]
    L.append("| Configurazione | Vocali alla risonanza 6 kHz (dB) | Vocali, aria 9-14 kHz (dB) | Fricative 4-11 kHz (dB) | Livello complessivo (dB) |")
    L.append("|---|---|---|---|---|")
    edges = erb_band_edges(150, 16000)
    cen = np.sqrt(edges[:-1] * edges[1:])
    vm = segment_mask(cres, ("vowel",), len(x))
    fm = segment_mask(cres, ("fricative",), len(x))
    bx = band_levels_db(x, FS, edges, vm)
    for label, st in configs:
        y = render(x, FS, st).aligned()[0]
        by = band_levels_db(y, FS, edges, vm)
        d = by - bx
        b = int(np.argmin(np.abs(cen - 6000)))
        air = (cen > 9000) & (cen < 14000)
        dfr = M.band_energy_db(y[fm], FS, 4000, 11000) - M.band_energy_db(x[fm], FS, 4000, 11000)
        lev = 10 * np.log10(np.mean(y ** 2) / np.mean(x ** 2))
        L.append(f"| {label} | {fmt(float(d[b]))} | {fmt(float(np.mean(d[air])))} | {fmt(dfr)} | {fmt(lev)} |")
    L.append("")
    L.append("Lettura: in C l'aria e le armoniche ricostruiscono energia proprio dove la soppressione toglie la risonanza; in D le regole ZSCI "
             "(niente lift dove si riduce, niente armoniche sopra regioni soppresse) e il budget evitano di farlo. Valori misurati su "
             "materiale sintetico: la verifica percettiva richiede i test d'ascolto (non ancora eseguiti).\n")


def section_presets():
    L.append("## 5. Verifica oggettiva dei preset di fabbrica\n")
    L.append("Ogni preset è reso su materiale sintetico della sua famiglia **con una risonanza tipica di quella famiglia** "
             "(voce + 3,5 kHz +8 dB Q10; batteria + squillo 900 Hz +10 dB Q15 e asprezza 4,5 kHz +8 dB Q8, misurata a 4,5 kHz "
             "per Cymbals e Overheads e a 900 Hz per le altre; basso 55 Hz + rimbombo 220 Hz +9 dB Q8; mix voce + batteria + "
             "tono + 2,5 kHz +6 dB Q8 per bus e mastering; tono armonico 165 Hz + 2,8 kHz +9 dB Q10 per gli strumenti e il "
             "sound design). Si misurano la variazione nella banda ERB della risonanza, il lift massimo fra le bande "
             "(150 Hz-16 kHz), la variazione 4-16 kHz e il livello complessivo. *Bandiera*: livello oltre ±3 dB o uscita non "
             "finita. I preset Sidechain sono resi senza segnale di chiave; i preset che lavorano fuori dalla risonanza del "
             "materiale (per esempio solo sulle basse o solo sull'aria) mostrano giustamente ~0 alla risonanza.\n")
    voice = S.voice_like(4.0, FS, seed=41).audio
    tone = S.harmonic_tone(165, 4.0, FS, slope_db_oct=-7)
    drums = S.drum_loop(4.0, FS, seed=4).audio
    bass = S.harmonic_tone(55, 4.0, FS, slope_db_oct=-6)
    n = min(len(voice), len(drums), len(tone))
    mix = 0.5 * voice[:n] + 0.4 * drums[:n] + 0.3 * tone[:n]
    drum_res = S.add_resonance(S.add_resonance(drums, FS, 900, 10, 15), FS, 4500, 8, 8)
    material = {
        "Vocal": (S.add_resonance(voice, FS, 3500, 8, 10), 3500.0),
        "Drums": (drum_res, 900.0), "Cymb": (drum_res, 4500.0),
        "Bass": (S.add_resonance(bass, FS, 220, 9, 8), 220.0),
        "Bus": (S.add_resonance(mix, FS, 2500, 6, 8), 2500.0),
        "Instr": (S.add_resonance(tone, FS, 2800, 9, 10), 2800.0),
    }
    def family(cat):
        if cat.startswith("Vocal") or cat in ("Sidechain", "Restoration Support"):
            return "Vocal"
        if cat in ("Cymbals", "Overheads"):
            return "Cymb"
        if cat in ("Drums", "Percussion", "Drum Bus"):
            return "Drums"
        if cat == "Bass":
            return "Bass"
        if cat in ("Instrument Bus", "Mix Bus", "Mastering", "Reference"):
            return "Bus"
        return "Instr"
    key = {"depth": "depth", "sensitivity": "sensitivity", "detail": "detail", "selectivity": "selectivity", "attack": "attack", "release": "release",
           "maxCut": "maxcut", "lowHz": "low", "highHz": "high", "tilt": "tilt", "deEss": "deess", "midAir": "midair", "highAir": "highair",
           "density": "density", "excitation": "excitation", "ceiling": "ceiling", "dynamicEnhance": "dynamic", "budget": "budget",
           "character": "character", "transientProtection": "transient", "sibilanceProtection": "sibilance", "amount": "amount",
           "link": "link", "scAmount": "scamount", "scHp": "schp", "scLp": "sclp", "mix": "mix", "output": "output", "drive": "drive"}
    modes = {"Spectral Control": "control", "Spectral Enhance": "enhance", "Hybrid Intelligence": "hybrid", "Vocal Integrity": "vocal",
             "Instrument": "instrument", "Mix Bus": "mixbus", "Creative Spectral": "creative"}
    edges = erb_band_edges(150, 16000)
    cen = np.sqrt(edges[:-1] * edges[1:])
    rows, per_preset, flags = {}, [], []
    for f in sorted((ROOT / "Presets" / "Factory").rglob("*.json")):
        doc = json.loads(f.read_text(encoding="utf-8"))
        cat, p = doc["category"], doc["parameters"]
        x, fr = material[family(cat)]
        st = {key[k]: v for k, v in p.items() if k in key}
        st["mode"] = modes[p.get("mode", "Hybrid Intelligence")]
        if p.get("detection") == "Hard":
            st["detection"] = "hard"
        if p.get("stereoMode") == "Mid/Side":
            st["stereo"] = "ms"
        r = render(np.vstack([x, x]), FS, st)
        y = r.aligned()
        finite = bool(np.all(np.isfinite(y)))
        lev = 10 * np.log10(np.mean(y[0] ** 2) / np.mean(x ** 2) + 1e-30)
        d = band_levels_db(y[0][int(FS):], FS, edges) - band_levels_db(x[int(FS):], FS, edges)
        at_res = float(d[int(np.argmin(np.abs(cen - fr)))])
        hf = M.band_energy_db(y[0][int(FS):], FS, 4000, 16000) - M.band_energy_db(x[int(FS):], FS, 4000, 16000)
        lift = float(d.max())
        rows.setdefault(cat, []).append((at_res, lift, hf, lev))
        per_preset.append((cat, doc["name"], p.get("mode", "Hybrid Intelligence"), doc.get("intensity", ""), at_res, lift, hf, lev))
        if not finite or abs(lev) > 3.0:
            flags.append(f"{doc['name']} ({cat}): livello {lev:+.2f} dB, finito {finite}")
    L.append(f"{len(per_preset)} preset resi.\n")
    L.append("| Categoria | Preset | Con taglio ≥ 0,5 dB alla risonanza | Taglio alla risonanza (dB, mediana / massimo) | Con lift ≥ 0,3 dB | Lift massimo (dB) | Livello (dB, min / max) |")
    L.append("|---|---|---|---|---|---|---|")
    for cat in sorted(rows):
        a_ = np.array(rows[cat])
        L.append(f"| {cat} | {len(a_)} | {int(np.sum(a_[:, 0] <= -0.5))} | {np.median(a_[:, 0]):+.2f} / {np.min(a_[:, 0]):+.2f} | "
                 f"{int(np.sum(a_[:, 1] >= 0.3))} | {np.max(a_[:, 1]):+.2f} | {np.min(a_[:, 3]):+.2f} / {np.max(a_[:, 3]):+.2f} |")
    L.append("")
    L.append("**Bandiere:** " + ("nessuna." if not flags else "; ".join(flags)) + "\n")

    def at_res(x, st, fr):
        y = render(np.vstack([x, x]), FS, st).aligned()[0]
        d = band_levels_db(y[int(FS):], FS, edges) - band_levels_db(x[int(FS):], FS, edges)
        return float(d[int(np.argmin(np.abs(cen - fr)))])
    bass_x, _ = material["Bass"]
    mud = {"mode": "instrument", "depth": 0.6, "low": 150, "high": 600, "selectivity": 0.55, "character": 0.45, "transient": 0.55}
    b_bal, b_ultra = at_res(bass_x, dict(mud, quality="balanced"), 220.0), at_res(bass_x, dict(mud, quality="ultra"), 220.0)
    ring = {"mode": "instrument", "depth": 0.5, "detail": 0.45, "attack": 12, "release": 90, "maxcut": 9, "character": 0.4, "transient": 0.85}
    r_hi, r_lo = at_res(drum_res, dict(ring, selectivity=0.8), 900.0), at_res(drum_res, dict(ring, selectivity=0.3), 900.0)
    L.append(f"Lettura. I preset che puntano alla risonanza tipica della loro famiglia la riducono e quelli d'aria alzano; tre famiglie "
             f"fanno poco su questo materiale. (1) Basso: in qualità Balanced la risoluzione di 23 Hz non separa le armoniche di un basso "
             f"a 55 Hz; lo stesso preset *Bass Low-Mid Mud* taglia il rimbombo a 220 Hz di {b_bal:+.2f} dB in Balanced e di {b_ultra:+.2f} dB "
             f"in Ultra (le note dei preset lo indicano). (2) Batteria: uno squillo che segue ogni colpo dà poca evidenza persistente; "
             f"*Drum Ring Control* lo riduce di {r_hi:+.2f} dB con Selectivity 0,8 e di {r_lo:+.2f} dB con 0,3. Limite del motore per gli "
             f"squilli brevi, da rivedere su registrazioni reali. (3) Bus e mastering: preset delicati per scelta su un mix denso.\n")
    L.append("I preset sono stati progettati e verificati oggettivamente; **non sono stati ascoltati** da ascoltatori umani in questa "
             "versione. Elenco completo nell'appendice A.\n")
    return per_preset


def appendix_presets(per_preset):
    L.append("## Appendice A. Misure per preset\n")
    L.append("| Categoria | Preset | Modo | Intensità | Alla risonanza (dB) | Lift massimo (dB) | 4-16 kHz (dB) | Livello (dB) |")
    L.append("|---|---|---|---|---|---|---|---|")
    for cat, name, mode, inten, at_res, lift, hf, lev in per_preset:
        L.append(f"| {cat} | {name} | {mode} | {inten} | {at_res:+.2f} | {lift:+.2f} | {hf:+.2f} | {lev:+.2f} |")
    L.append("")


def main():
    vs = os.environ.get("SPECTRAIR_VOCALSET")
    vocalset = Path(vs) if vs and Path(vs).exists() else None
    start = datetime.datetime.now()
    L.append("# Validazione ZYGOTE SPECTRAIR v0.1\n")
    L.append(f"Generato da `Research/Experiments/v01_validation.py` il {start:%Y-%m-%d %H:%M}. Motore DSP 0.1.0, 48 kHz, qualità Balanced "
             "(N = 2048, latenza 2078 campioni), uscite allineate alla latenza. Materiale sintetico ed etichettato salvo dove indicato: "
             "i numeri valgono per questi segnali e non sostituiscono gli ascolti né le registrazioni reali "
             "(protocollo in `docs/validation/benchmark_strategy.md`).\n")
    section_resonance()
    section_character(vocalset)
    section_enhancement()
    section_coordination()
    per_preset = section_presets()
    L.append("## 6. Latenza e CPU\n")
    L.append("Latenze esatte per modo e frequenza verificate dai test automatici; CPU in `Research/Reports/PERF_v0.1.md`.\n")
    appendix_presets(per_preset)
    REPORT.write_text("\n".join(L) + "\n", encoding="utf-8")
    print(f"report: {REPORT} ({(datetime.datetime.now() - start).total_seconds():.0f} s)")


if __name__ == "__main__":
    main()

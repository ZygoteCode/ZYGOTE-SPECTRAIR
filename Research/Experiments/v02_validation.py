"""ZYGOTE SPECTRAIR v0.2 validation -> Research/Reports/VALIDATION_v0.2.md (Italian), about four minutes.

Every number comes from the production DSP through spectrair_render, outputs aligned by the reported latency.
Optional inputs, all local and never distributed:
  SPECTRAIR_RENDER_V01   the renderer built from the tag v0.1.0: every comparison "v0.1" is measured with it
  SPECTRAIR_VOCALSET     VocalSet (CC BY 4.0), spoken and sung excerpts
  SPECTRAIR_PTDB         PTDB-TUG (ODbL 1.0), folder "SPEECH DATA", read speech
Run: .venv/Scripts/python.exe Research/Experiments/v02_validation.py
"""
from __future__ import annotations

import datetime
import os
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal as sps

ROOT = Path(__file__).resolve().parents[2]
for sub in ("Research/Python", "Research/Experiments", "Presets/Authoring"):
    sys.path.insert(0, str(ROOT / sub))
import v02_presets as PR  # noqa: E402
import v02_regression as REG  # noqa: E402
import v02_voices as VO  # noqa: E402
from zsp import metrics as M  # noqa: E402
from zsp.evaluate import band_levels_db, segment_mask  # noqa: E402
from zsp import musical_noise as MN  # noqa: E402
from zsp import perceptual as P  # noqa: E402
from zsp import signals as S  # noqa: E402
from zsp.render import DEFAULT_EXE, render  # noqa: E402

FS = 48000.0
REPORT = ROOT / "Research" / "Reports" / "VALIDATION_v0.2.md"
V01 = os.environ.get("SPECTRAIR_RENDER_V01")
WORKERS = max(4, (os.cpu_count() or 4) * 3 // 4)
L: list[str] = []


def out(text: str = ""):
    L.append(text)


def fmt(v, d: int = 2) -> str:
    return f"{v:+.{d}f}"


def pmap(f, items):
    with ThreadPoolExecutor(WORKERS) as pool:
        return list(pool.map(f, items))


def with_engine(path, f):
    """Runs f() with another renderer (the tools read SPECTRAIR_RENDER at every call)."""
    before = os.environ.get("SPECTRAIR_RENDER")
    os.environ["SPECTRAIR_RENDER"] = str(path)
    try:
        return f()
    finally:
        if before is None:
            del os.environ["SPECTRAIR_RENDER"]
        else:
            os.environ["SPECTRAIR_RENDER"] = before


def suite(extra: dict | None = None) -> dict:
    cases = REG.build_cases(extra or {})
    return dict(zip((n for n, _ in cases), pmap(lambda c: c[1](), cases)))


# ----------------------------------------------------------------------------------------------
def section_control(v02: dict, v01: dict | None, zero: dict):
    out("## 1. Controllo delle risonanze: v0.1, v0.2 e Zero Latency sullo stesso materiale\n")
    out("Variazione di livello in dB, impostazioni di default (Depth 50 %) salvo indicazione; *forte* = Depth 100 %, Sensitivity 60 %. "
        "*Pulito* = stesso segnale senza risonanza: la peggiore banda (o armonica) toccata. Qualità Balanced; ultima colonna: Zero Latency.\n")
    out("| Segnale | Misura | v0.1 | **v0.2** | v0.2 Zero Latency |")
    out("|---|---|---|---|---|")
    rows = [
        ("tono 200 Hz, +12 dB Q15 a 3 kHz", "tone +12 dB Q15 3k, default", "at", "alla risonanza"),
        ("idem, forte", "tone +12 dB Q15 3k, strong", "at", "alla risonanza"),
        ("tono 200 Hz pulito, forte", "tone clean, strong", "worst", "pulito"),
        ("risonanza **larga** +8 dB Q3 a 5 kHz, Detail 0", "tone +8 dB Q3 5k, Detail 0", "at", "alla risonanza"),
        ("rumore rosa, +12 dB Q15 a 3 kHz", "pink +12 dB Q15 3k, default", "at", "alla risonanza"),
        ("voce sintetica, +10 dB Q12 a 3,5 kHz", "synthetic voice +10 dB Q12 3500, default", "at", "alla risonanza"),
        ("voce sintetica pulita, Vocal Integrity", "synthetic voice clean, vocal", "worst", "pulito"),
        ("**basso** 55 Hz, rimbombo +9 dB Q8 a 220 Hz", "bass +9 dB Q8 220", "at", "alla risonanza"),
        ("idem, armonica vicina a 165 Hz", "bass +9 dB Q8 220", "165 Hz", "vicina"),
        ("basso pulito", "bass clean", "worst", "pulito"),
        ("**batteria**, squillo a 900 Hz", "drum ring 900", "at", "alla risonanza"),
        ("batteria senza squillo, stesse impostazioni", "drums without ring", "worst", "pulito (corpo del rullante)"),
        ("batteria pulita, default", "drum loop clean, default", "worst", "pulito"),
        ("risonanza debole coperta da una banda forte", "weak resonance 2.7k, masked by a loud band", "at", "alla risonanza (non udibile)"),
        ("la stessa, da sola", "weak resonance 2.7k, alone", "at", "alla risonanza"),
        ("flauto 660 Hz con soffio", "flute 660 with loud breath", "worst", "pulito"),
    ]
    for label, case, key, what in rows:
        a = fmt(v01[case][key]) if v01 else "n.d."
        out(f"| {label} | {what} | {a} | **{fmt(v02[case][key])}** | {fmt(zero[case][key])} |")
    out("")
    out("Su questo materiale, a parità di manopole, la v0.2 taglia di più: chi apre una sessione della v0.1 può abbassare Depth. Le parti nuove sono il "
        "basso (analisi da 8192 punti sotto 500-900 Hz), le risonanze larghe (Detail sotto il 50 %), gli squilli che tornano a ogni colpo e il "
        "peso di udibilità. Il corpo di un rullante (190 Hz) è un tono dentro il suo rumore, come uno squillo: al default è lasciato stare; con "
        "Selectivity oltre il 50 %, che cerca gli squilli, va escluso con Low Limit (i preset lo fanno).\n")


def section_voices():
    out("## 2. Voci vere\n")
    mat = VO.material("all")
    if not mat:
        out("Dataset non disponibili in questa esecuzione.\n")
        return
    label = {"spoken": "parlato (VocalSet)", "read": "lettura (PTDB-TUG)", "sung, straight": "canto, note tese (VocalSet)", "sung, vibrato": "canto, vibrato (VocalSet)"}
    with ThreadPoolExecutor(WORKERS) as pool:
        new = VO.measure(mat, {"mode": "vocal"}, pool)
        old = {d: VO.measure(mat, {"mode": "vocal", "depth": d}, pool, V01) for d in (0.35, 0.5, 0.75)} if V01 else None
    people = {k: sum(m[0] == k for m in mat) for k in ("dev", "held")}
    out(f"VocalSet: {sum(len(v) for v in VO.SINGERS.values())} cantanti, ciascuno con un brano parlato, uno cantato a note tese e uno con vibrato; PTDB-TUG: "
        f"{sum(len(v) for v in VO.READERS.values())} lettori. In tutto {len(mat)} registrazioni: metà delle persone è servita a tarare il rilevatore "
        f"({people['dev']} registrazioni), l'altra metà **mai** ({people['held']}). Vocal Integrity, default; a regime (file ripetuti fino a {VO.LENGTH:.0f} s, misura dai "
        f"{VO.START:.0f} s).\n")
    out("*Pulito*: peggiore banda ERB (150 Hz-16 kHz) della registrazione intatta; *zona vocali*: la stessa fra 200 e 3000 Hz. *Presa netta*: variazione a una risonanza "
        "aggiunta (+10 dB, Q12, media di 400, 700, 1500, 3000 e 6000 Hz) meno quella della registrazione intatta nella stessa banda.\n")
    out("| Materiale | File | Pulito: v0.1 → **v0.2** | Zona vocali: v0.1 → **v0.2** | Presa netta: v0.1 → **v0.2** | Presa della v0.1 a parità di danno |")
    out("|---|---|---|---|---|---|")

    def row(name, group, part):
        n = VO.summary(mat, new, group, part)
        if not old:
            out(f"| {name} | {n['n']} | **{fmt(n['harm'])}** | **{fmt(n['low'])}** | **{fmt(np.mean(n['net']))}** | n.d. |")
            return
        o = {d: VO.summary(mat, r, group, part) for d, r in old.items()}
        harm, net = [-o[d]["harm"] for d in sorted(o)], [np.mean(o[d]["net"]) for d in sorted(o)]
        slope = (net[-1] - net[0]) / (harm[-1] - harm[0])
        equal = np.interp(-n["harm"], harm, net) if harm[0] <= -n["harm"] <= harm[-1] else net[0] + slope * (-n["harm"] - harm[0])
        out(f"| {name} | {n['n']} | {fmt(o[0.5]['harm'])} → **{fmt(n['harm'])}** | {fmt(o[0.5]['low'])} → **{fmt(n['low'])}** | {fmt(np.mean(o[0.5]['net']))} → **{fmt(np.mean(n['net']))}** | {fmt(equal)} |")

    for g in VO.GROUPS:
        if any(m[1] == g for m in mat):
            row(label[g], g, None)
    for g in VO.GROUPS:
        if any(m[1] == g for m in mat):
            row(f"solo voci mai usate: {label[g]}", g, "held")
    out("")
    by = {g: VO.summary(mat, new, g)["net"] for g in VO.GROUPS if any(m[1] == g for m in mat)}
    out("Presa netta per frequenza (v0.2): " + "; ".join(f"{label[g].split(' (')[0]} " + ", ".join(f"{fmt(v)} a {f} Hz" for f, v in zip(VO.FREQS, net)) for g, net in by.items()) + ".\n")
    out("Lettura: sul **parlato** la v0.2 prende di più e tocca meno la voce pulita; sul **canto** le due versioni sono alla pari, con meno variazioni nella zona delle vocali "
        "(sulle note tese delle voci mai usate la v0.2 è leggermente peggiore, sul vibrato leggermente migliore). "
        "Le note tenute restano il materiale più difficile: le formanti alte di un cantante (3-8 kHz) stanno ferme come una risonanza e sono strette quanto lei. "
        "Sotto 700 Hz si prende poco: lì stanno le prime formanti, e il motore preferisce proteggerle.\n")
    out("Fino al 21/12/2026 questa suite leggeva di VocalSet solo gli estratti parlati, chiamandoli canto. La misura sul canto vero ha mostrato che il rilevatore di allora era "
        "peggiore della v0.1 sulle note tenute; è stato corretto prima della pubblicazione (DEVELOPMENT_LOG).\n")
    out("Dataset usati da copie locali, solo per misura, non distribuiti: *VocalSet* (Wilkins, Seetharaman, Wahl, Pardo, ISMIR 2018, Zenodo 1442513, "
        "CC BY 4.0); *PTDB-TUG* (Pirker, Wohlmayr, Petrik, Pernkopf, Interspeech 2011, ODbL 1.0).\n")


def section_notes():
    out("## 3. Risonanze del corpo e della stanza su linee melodiche\n")
    lines = {"chitarra pizzicata": PR.melody([110, 123.5, 146.8, 164.8, 174.6, 196, 220, 246.9, 293.7], 10, -7, 0.5),
             "chitarra, registro largo": PR.melody([98, 110, 130.8, 146.8, 164.8, 196, 220, 261.6, 329.6, 392], 10, -9, 0.8, seed=11),
             "archi": PR.melody([196, 220, 246.9, 261.6, 293.7, 329.6, 392, 440], 10, -7, 3.0, seed=2),
             "basso": PR.melody([41.2, 49, 55, 61.7, 73.4, 82.4, 98], 10, -6, 0.8, seed=4)}
    base = {"mode": "instrument", "depth": 0.6, "character": 0.4, "low": 60}
    variants = [("v0.1, Selectivity 75 %", V01, dict(base, selectivity=0.75)), ("v0.2, Selectivity 50 %", DEFAULT_EXE, dict(base, selectivity=0.5)),
                ("**v0.2, Selectivity 75 %**", DEFAULT_EXE, dict(base, selectivity=0.75))]
    freqs = (165, 280, 420, 900)
    out("Note diverse ogni 0,3 s attraverso una risonanza fissa (+10 dB, Q10): la nota che ci cade sopra rimbomba. Dentro un fotogramma una "
        "fondamentale non ha vicini sotto di sé; la v0.2 confronta le note fra loro (profilo delle note, da Selectivity 50 % in su, mai sulle voci).\n")
    out("| Linea | Motore | Pulita, peggiore banda | " + " | ".join(f"{f} Hz" for f in freqs) + " |")
    out("|---|---|---|" + "---|" * len(freqs))
    for name, x in lines.items():
        for label, exe, st in variants:
            if not exe:
                continue

            def run():
                d, _ = PR.change(x, st)
                a = PR.band_levels_db(x, FS, PR.EDGES)
                worst = d[a > a.max() - 55].min()
                at = pmap(lambda hz: PR.change(S.add_resonance(x, FS, hz, 10, 10), st)[0][int(np.argmin(np.abs(PR.CENTRES - hz)))], freqs)
                return worst, at
            worst, at = with_engine(exe, run)
            out(f"| {name} | {label} | {fmt(worst)} | " + " | ".join(fmt(v) for v in at) + " |")

    # What the note profile alone costs on clean lines: on against off.
    ranges = {"guitar": ([110, 123.5, 146.8, 164.8, 174.6, 196, 220, 246.9, 293.7], -7, 0.5), "wide": ([98, 110, 130.8, 146.8, 164.8, 196, 220, 261.6, 329.6, 392], -9, 0.8),
              "strings": ([196, 220, 246.9, 261.6, 293.7, 329.6, 392, 440], -7, 3.0), "bass": ([41.2, 49, 55, 61.7, 73.4, 82.4, 98], -6, 0.8)}
    recurring = [([164.8, 110, 164.8, 146.8, 164.8, 196, 164.8, 220], -7, 0.5), ([98, 146.8, 98, 164.8, 98, 196, 98, 220], -7, 0.5)]
    jobs = [(r, seed) for seed in range(1, 7) for r in ranges.values()] + [(r, seed) for seed in range(1, 4) for r in recurring]

    def cost(job):
        (notes, slope, decay), seed = job
        x = PR.melody(notes, 10, slope, decay, seed)
        a = PR.band_levels_db(x, FS, PR.EDGES)
        use = a > a.max() - 55
        with_profile, without = (PR.change(x, dict(base, selectivity=0.75, notes=v))[0][use] for v in (1, 0))
        return with_profile.min(), (with_profile - without).min()

    total, alone = np.array(pmap(cost, jobs)).T
    out(f"\n**Quanto costa il profilo alle linee pulite** ({len(jobs)} linee senza risonanze, anche melodie che tornano sempre sulla stessa nota; "
        f"Selectivity 75 %, Depth 60 %): da solo sposta la banda più toccata di {fmt(np.median(alone))} dB (mediana), {fmt(alone.min())} dB nel caso peggiore, "
        f"quando una nota ricorrente gli sembra una risonanza. Tutto il motore insieme: {fmt(np.median(total))} dB di mediana, {fmt(total.min())} dB nel caso peggiore.\n")
    return float(alone.min())


def section_musical_noise():
    out("## 4. Rumore musicale\n")
    n = 12.0
    noise = S.white_noise(n, FS, seed=77, rms_db=-20)
    progs = {"rumore rosa": S.pink_noise(n, FS, seed=21), "voce sintetica": S.voice_like(n, FS, seed=11).audio[: len(noise)],
             "batteria con squillo": np.tile(REG.drum_ring()[0], 3)[: len(noise)]}
    progs.update({k: v for k, v in REG.load_voices(n) if k in ("spoken female1", "sung female4", "sung male5")})
    quality = ("eco", "lowlatency", "balanced", "hq", "ultra", "zero")
    jobs = [(q, tag, name, x[: len(noise)]) for q in quality for tag in ("default", "forte") for name, x in progs.items()]

    def one(j):
        q, tag, _, x = j
        st = {"mode": "control", "quality": q, **({"depth": 1, "sensitivity": 0.8} if tag == "forte" else {})}
        r = render(noise[: len(x)], FS, {**st, "sc": "key"}, sidechain=x)
        d = render(x, FS, st, curves=True)
        y = d.aligned()[0]
        shape = MN.delta_kurt_pi(x, y, FS) - MN.delta_kurt_pi(x, MN.static_control(x, d.curves, FS, d.fft_size), FS)
        return MN.log_kurtosis_ratio(noise[: len(x)], r.aligned()[0], FS), shape
    res = pmap(one, jobs)
    test = MN.self_test()
    out("Due indicatori oggettivi. *Kurtosis sul rumore* (Uemura et al. 2008): rumore bianco attraverso i guadagni guidati dal programma via "
        "sidechain, ln(kurt uscita / kurt ingresso); 0 = nessun rumore musicale aggiunto, 0,2 = meno di mezzo punto sulla scala d'ascolto di quel lavoro, "
        "0,45 = un punto su 4. *Forma sul programma* (Torcoli 2019) meno lo stesso valore per un EQ statico con la curva media. Autotest dello "
        f"strumento: rumore bianco {test['white noise (6)']:.2f} (teoria 6), sottrazione spettrale {test['subtraction b = 1 (2.718)']:.3f} (teoria 2,718).\n")
    out("| Qualità | Default: kurtosis media / massima | Default: forma, massima | Forte: kurtosis media / massima | Forte: forma, massima |")
    out("|---|---|---|---|---|")
    names = {"eco": "Eco", "lowlatency": "Low Latency", "balanced": "Balanced", "hq": "High Quality", "ultra": "Ultra", "zero": "Zero Latency"}
    for q in quality:
        cells = []
        for tag in ("default", "forte"):
            sel = [r for j, r in zip(jobs, res) if j[0] == q and j[1] == tag]
            k, s = [r[0] for r in sel], [r[1] for r in sel]
            cells += [f"{np.mean(k):+.3f} / {np.max(k):+.3f}", f"{np.max(s):+.3f}"]
        out(f"| {names[q]} | " + " | ".join(cells) + " |")
    out("")
    out("Ai default il motore resta molto sotto i limiti in ogni qualità: sul rumore non taglia (la tonalità pesa l'evidenza), quindi non insegue picchi "
        "casuali. **Tarature provate e scartate**: un attack più lento dove l'evidenza è debole (30, 60, 90 ms) abbassa la kurtosis del 9 % ma anche "
        "il taglio del 14 %, cioè a parità di taglio non migliora. I massimi vengono dal canto (i tagli seguono le note): sul parlato e sul materiale sintetico le "
        "impostazioni forti restano sotto 0,2 in Balanced. Nessuno di questi indicatori è stato validato con ascolti su soppressori di risonanze.\n")


def section_harmonics():
    out("## 5. Generatore armonico\n")
    fs_test = (3517.0, 5023.0, 7019.0, 9007.0, 11003.0, 13007.0, 15013.0)
    st = {"mode": "enhance", "density": 1.0, "excitation": 1.0}

    def alias(f0):
        y = render(S.sine(f0, 2.0, FS, amp=0.5), FS, st).aligned()[0]
        return M.nonharmonic_ratio_db(y, FS, f0, f_lo=20.0, f_hi=20000.0), M.nonharmonic_ratio_db(y, FS, f0, f_lo=20000.0)
    new = pmap(alias, fs_test)
    old = with_engine(V01, lambda: pmap(alias, fs_test)) if V01 else None
    out("Componenti non armoniche (aliasing) rispetto al segnale, seno di ampiezza 0,5, Harmonic Density e Excitation al 100 %, 48 kHz:\n")
    out("| Frequenza | v0.1, 20 Hz-20 kHz | **v0.2, 20 Hz-20 kHz** | v0.2, 20-24 kHz |")
    out("|---|---|---|---|")
    for i, f in enumerate(fs_test):
        out(f"| {f / 1000:.3f} kHz | {f'{old[i][0]:.0f} dB' if old else 'n.d.'} | **{new[i][0]:.0f} dB** | {new[i][1]:.0f} dB |")
    out("")
    out("**Correzione alla v0.1.** Il report della v0.1 dava componenti non armoniche sotto −104 dB a 1; 3,5; 6 e 12 kHz. A 1, 6 e 12 kHz (sottomultipli di 48) gli "
        "alias cadono esattamente sulle armoniche e non si vedono: accanto, a 12,007 kHz e con le stesse impostazioni, la v0.1 misura −67 dB. Con toni forti e "
        "spinta massima la v0.1 (2×) sta fra −50 e −61 dB da 7 a 15 kHz. La v0.2 lavora a 4×.\n")
    notes = (3520.0, 4186.0, 5587.7, 7040.0, 9397.3, 11175.3, 14080.0)

    def anmr(a):
        f0, exc, fs = a
        y = render(S.sine(f0, 2.2, fs, amp=0.5), fs, dict(st, excitation=exc)).aligned()[0]
        return P.anmr_db(y[: int(2.0 * fs)], fs, f0)
    jobs = [(f, e, fs) for fs in (44100.0, 48000.0) for e in (0.5, 1.0) for f in notes]
    r = dict(zip(jobs, pmap(anmr, jobs)))
    out("Rapporto rumore/maschera pesato A (ANMR, Kahles et al. 2019: sotto −10 dB l'aliasing è considerato inudibile), seno 0,5:\n")
    out("| Impostazione | " + " | ".join(f"{f / 1000:.1f} kHz" for f in notes) + " |")
    out("|---|" + "---|" * len(notes))
    for fs in (44100.0, 48000.0):
        for e in (0.5, 1.0):
            out(f"| {fs / 1000:g} kHz, Excitation {e * 100:.0f} % | " + " | ".join(f"{r[(f, e, fs)]:+.0f}" for f in notes) + " |")
    out("")
    tones = []
    for f1, f2 in ((7000.0, 8000.0), (11000.0, 12000.0)):
        y = render(S.twin_tone(f1, f2, 2.2, 44100.0, 0.2, 0.2), 44100.0, dict(st, excitation=0.7)).aligned()[0]
        d = P.two_tone_imd(y[: 2 * 44100], 44100.0, f1, f2)
        tones.append(f"{f1 / 1000:g} + {f2 / 1000:g} kHz: differenza {d['f2-f1']:.0f} dB, terzo ordine {d['2f1-f2']:.0f} / {d['2f2-f1']:.0f} dB")
    out("Due toni (44,1 kHz, 0,2 ciascuno, Density 100 %, Excitation 70 %): " + "; ".join(tones) + ". I prodotti di terzo ordine fanno parte dell'effetto "
        "(un generatore armonico su due toni li produce per definizione); quelli bassi restano trascurabili.\n")

    def balance(t):
        y = render(S.sine(3500.0, 2.0, FS, amp=0.3), FS, dict(st, excitation=0.7, timbre=t)).aligned()[0]
        seg = y[int(FS):]
        sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg))))
        a = [sp[int(round(k * 3500.0 * len(seg) / FS)) + np.arange(-3, 4)].max() for k in (2, 3, 4, 5)]
        return 20 * np.log10(np.hypot(a[0], a[2]) / np.hypot(a[1], a[3]))
    ts = (0.0, 0.25, 0.5, 0.75, 1.0)
    out("Timbre, armoniche pari rispetto alle dispari (seno 3,5 kHz): " + ", ".join(f"{t * 100:.0f} % → {b:+.0f} dB" for t, b in zip(ts, pmap(balance, ts))) + ".\n")
    v = S.voice_like(4.0, 44100.0, seed=2).audio
    q = pmap(lambda d: P.rnonlin(v, render(v, 44100.0, dict(st, density=d, excitation=0.7)).aligned()[0], 44100.0), (0.0, 0.3, 1.0))
    clip = P.rnonlin(v, np.clip(v, -0.15, 0.15), 44100.0)
    out(f"Rnonlin su voce (1 = nessuna distorsione percepibile): Density 0 % {q[0]:.3f}, 30 % {q[1]:.3f}, 100 % {q[2]:.3f}; per confronto un clip duro della stessa voce {clip:.3f}. "
        "La metrica viene dagli altoparlanti: qui ordina le impostazioni, non le certifica.\n")


def section_restoration():
    out("## 6. Restauro della banda (Restore)\n")
    n = int(8 * FS)
    rng = np.random.default_rng(3)
    env = 0.6 + 0.4 * np.sin(2 * np.pi * 1.7 * np.arange(n) / FS)
    sp = np.fft.rfft(rng.standard_normal(n))
    f = np.fft.rfftfreq(n, 1 / FS)
    full = np.fft.irfft(sp * np.where(f > 50, (np.maximum(f, 50) / 1000) ** (-6.0 / 6.02 / 2 * 1.0), 0), n)  # about -3 dB/octave
    full = 0.12 * full / np.sqrt(np.mean(full ** 2)) * env
    out("Materiale a banda piena (rumore modulato, −3 dB/ottava), tagliato a mattone come fa un codec e poi restaurato in automatico (Restore 100 %):\n")
    out("| Taglio | Banda ricostruita | Prima | Dopo, rispetto all'originale |")
    out("|---|---|---|---|")
    for cut in (9000.0, 12000.0, 15000.0):
        x = np.fft.irfft(np.fft.rfft(full) * (f < cut), n)
        y = render(x, FS, {"mode": "enhance", "restore": 1.0, "midair": 0, "highair": 0}).aligned()[0]
        lo, hi = cut + 700, min(2 * cut, 19000.0)
        i = int(5 * FS)
        ref = M.band_energy_db(full[i:], FS, lo, hi)
        out(f"| {cut / 1000:g} kHz | {lo / 1000:.1f}-{hi / 1000:.1f} kHz | {M.band_energy_db(x[i:], FS, lo, hi) - ref:+.0f} dB | **{M.band_energy_db(y[i:], FS, lo, hi) - ref:+.1f} dB** |")
    dark = sps.sosfilt(sps.butter(2, 3000, btype="low", fs=FS, output="sos"), full)
    y = render(dark, FS, {"mode": "enhance", "restore": 1.0, "midair": 0, "highair": 0}).aligned()[0]
    out("")
    out(f"Registrazione scura per natura (passa-basso a 12 dB/ottava da 3 kHz): variazione massima {np.max(np.abs(y[int(4 * FS):] - dark[int(4 * FS):len(y)])):.1e}, cioè nessun intervento. "
        "Il contenuto è nuovo (seconde armoniche dell'ottava sotto il taglio), non quello perso.\n")


def section_zero():
    out("## 7. Zero Latency: quanto è in ritardo il taglio\n")
    n, t0 = int(6 * FS), int(3 * FS)
    tone = S.harmonic_tone(200, 6.0, FS, slope_db_oct=-6, amp=0.3)
    partial = np.sin(2 * np.pi * 3000 * np.arange(n) / FS + 0.4) * 0.3 * 10 ** (-6 * np.log2(15) / 20) * (10 ** (12 / 20) - 1)
    x = tone[:n].copy()
    x[t0:] += partial[t0:]

    def track(v):
        z = v * np.exp(-2j * np.pi * 3000 * np.arange(len(v)) / FS)
        w = sps.get_window("hann", int(0.012 * FS))
        return 20 * np.log10(np.abs(np.convolve(z, w / w.sum(), "same")) + 1e-9)
    out("Una parziale a 3 kHz sale di 12 dB all'improvviso (Depth 100 %, Sensitivity 60 %); tempi rispetto all'audio allineato in uscita:\n")
    out("| Qualità | Latenza | Metà del taglio finale | 90 % | Taglio finale |")
    out("|---|---|---|---|---|")
    base = track(x)
    for q, name in (("balanced", "Balanced"), ("lowlatency", "Low Latency"), ("zero", "Zero Latency")):
        r = render(x, FS, {"mode": "control", "depth": 1, "sensitivity": 0.6, "selectivity": 0.3, "quality": q})
        d = track(r.aligned()[0][:n]) - base
        final = np.median(d[t0 + int(1.5 * FS): n - 4800])
        after = d[t0 + int(0.006 * FS):]
        half, most = (int(np.argmax(after < k * final)) / FS * 1000 + 6 for k in (0.5, 0.9))
        out(f"| {name} | {r.latency} campioni ({r.latency / FS * 1000:.1f} ms) | {half:.0f} ms | {most:.0f} ms | {fmt(final)} dB |")
    out("")
    out("In Zero Latency nessun campione è trattenuto: il segnale passa per dodici campane a variabili di stato. Il taglio arriva però più tardi del suono, e "
        "sui transienti non c'è lookahead: la modalità è pensata per suonare e per il palco, sulle risonanze che restano.\n")


def section_output():
    out("## 8. Loudness e limitatore\n")
    v = 2.2 * S.voice_like(6.0, FS, seed=8).audio
    v = v + 1.2 * np.pad(S.drum_loop(6.0, FS, seed=8).audio, (0, max(0, len(v) - int(6 * FS))))[: len(v)]
    up = lambda s: 20 * np.log10(np.max(np.abs(sps.resample_poly(s, 8, 1))))  # noqa: E731
    r = render(v, FS, {"mode": "control", "depth": 0, "limiter": 2, "limiterceiling": -1.0})
    y = r.aligned()[0]
    c = render(v, FS, {"mode": "control", "depth": 0, "limiter": 1, "limiterceiling": -1.0}).aligned()[0]
    out(f"Misuratore LUFS: entro 0,03 LU dai segnali EBU Tech 3341 a 44,1, 48 e 96 kHz (test automatici). Limitatore true-peak a −1 dBTP su voce e batteria "
        f"a {up(v):+.1f} dBTP: uscita {up(y):+.2f} dBTP (misura 8×), latenza aggiunta {r.latency - render(v[:4800], FS, {'mode': 'control'}).latency} campioni. "
        f"Soft clip, senza latenza: picco campione {20 * np.log10(np.max(np.abs(c))):+.2f} dBFS, true peak {up(c):+.2f} dBTP (non controlla i picchi fra i campioni).\n")


def section_coordination():
    out("## 9. Coordinamento: A/B/C/D\n")
    c = S.voice_like(12.0, FS, seed=31)
    x = S.add_resonance(c.audio, FS, 6000, 10, 8)
    corpus = S.Corpus(FS, x, c.segments)
    settled = np.arange(len(x)) > 3 * FS
    vowels, fricatives = (segment_mask(corpus, (k,), len(x)) & settled for k in ("vowel", "fricative"))
    common = {"mode": "hybrid", "depth": 0.8, "sensitivity": 0.6, "midair": 0.5, "highair": 0.6, "density": 0.5}
    configs = [("A solo soppressione", dict(common, midair=0, highair=0, density=0)), ("B solo enhancement", dict(common, depth=0)),
               ("C serie non coordinata", dict(common, coordination=0)), ("D Z-SPECTRA", common)]
    out("Voce sintetica con una risonanza nella regione dell'aria (+10 dB Q8 a 6 kHz) e fricative, dopo 3 s. Impostazioni comuni: Hybrid, Depth 80 %, Sensitivity 60 %, "
        "Mid Air 50 %, High Air 60 %, Harmonic Density 50 %. A = senza aria; B = Depth 0; C = entrambi **senza** coordinamento (regole ZSCI e budget ZSB spenti = due "
        "processori in serie); D = Z-SPECTRA completo.\n")
    out("| Configurazione | Vocali, alla risonanza (5,85-6,15 kHz) | Vocali, ai suoi lati (5-5,6 e 6,5-7 kHz) | Vocali, aria 9-14 kHz | Fricative 4-11 kHz |")
    out("|---|---|---|---|---|")
    rows = {}
    for name, st in configs:
        y = render(x, FS, st).aligned()[0]
        # Frame by frame inside the segments: joining them would add clicks louder than the air of a vowel.
        change = lambda mask, *bands: float(np.mean([(band_levels_db(y, FS, np.array(b, float), mask) - band_levels_db(x, FS, np.array(b, float), mask))[0] for b in bands]))  # noqa: E731
        rows[name[0]] = r = [change(vowels, (5850, 6150)), change(vowels, (5000, 5600), (6500, 7000)), change(vowels, (9000, 14000)), change(fricatives, (4000, 11000))]
        out(f"| {name} | {fmt(r[0])} | {fmt(r[1])} | {fmt(r[2])} | {fmt(r[3])} |")
    out("")
    out(f"Lettura: in serie (C) aria e armoniche restituiscono {rows['C'][0] - rows['A'][0]:.1f} dei {-rows['A'][0]:.1f} dB tolti alla risonanza; coordinate (D) ne restituiscono "
        f"{rows['D'][0] - rows['A'][0]:.1f}, e l'aria attorno resta quasi la stessa ({fmt(rows['D'][2], 1)} contro {fmt(rows['C'][2], 1)} dB). Regole: niente lift dove si taglia, né su una "
        "risonanza confermata mentre il suo taglio riposa; niente armoniche sopra regioni soppresse; budget. Materiale sintetico: la verifica percettiva richiede gli ascolti.\n")


def section_performance():
    out("## 10. Latenza e CPU\n")
    exe = ROOT / "build" / "release" / "Tools" / "spectrair_perf.exe"
    text = subprocess.run([str(exe), "--passes", "3"], capture_output=True, text=True).stdout
    (ROOT / "Research" / "Reports" / "PERF_v0.2.md").write_text(text, encoding="utf-8")
    cases = text.split("## ")[1:]
    rows = {}
    for i, c in enumerate(cases):
        for line in c.splitlines():
            f = [v.strip() for v in line.strip("|").split("|")]
            if len(f) == 7 and f[1] == "48000":
                rows.setdefault(f[0], [None, None, None])
                rows[f[0]][i + 1] = float(f[6])
                if i == 0:
                    rows[f[0]][0] = int(f[3])
    old = {"Eco": (5.3, 7.6), "Low Latency": (6.0, 9.1), "Balanced": (7.9, 13.1), "High Quality": (11.1, 20.5), "Ultra": (13.6, 32.7)}
    out("Un core della macchina di sviluppo (AMD Zen 2), stereo, 48 kHz, blocchi da 512; migliore di tre passate. Tabella completa: "
        "[PERF_v0.2.md](PERF_v0.2.md). Fra parentesi la v0.1.\n")
    out("| Qualità | Latenza | Uso tipico | Caso peggiore |")
    out("|---|---|---|---|")
    for q, (lat, a, b) in rows.items():
        o = old.get(q)
        out(f"| {q} | {lat} campioni ({lat / 48:.1f} ms) | {a:.1f} %{f' ({o[0]:.1f})' if o else ''} | {b:.1f} %{f' ({o[1]:.1f})' if o else ''} |")
    out("")
    out("Il caso peggiore della v0.2 comprende più lavoro di quello della v0.1 (restauro, sei bande, limitatore, risonanze larghe). Kernel AVX2 + FMA; senza "
        "AVX2 il motore usa codice portabile, circa 1,5-2,5 volte più lento.\n")


def section_presets():
    out("## 11. Preset di fabbrica\n")
    mat = PR.materials()
    docs = PR.FP.build()
    res = pmap(lambda d: PR.measure(d, mat), docs)
    table = ["# Preset di fabbrica v0.2, misure oggettive\n", "Generato da Research/Experiments/v02_validation.py. Ogni preset sul materiale della sua famiglia, pulito e con una risonanza "
             "di +10 dB nel suo campo di lavoro. Nessun ascolto.\n",
             "| Categoria | Preset | Intensità | Prova (Hz) | Alla risonanza (dB) | Peggiore banda, pulito (dB) | 4-6,3 kHz (dB) | 10-16 kHz (dB) | Loudness (LU) |", "|---|---|---|---|---|---|---|---|---|"]
    by, outside = {}, 0
    for d, m in zip(docs, res):
        table.append(f"| {d['category']} | {d['name']} | {d['intensity']} | {m['hz']:.0f} | {-m['catch']:+.2f} | {-m['clean']:+.2f} | {m['presence']:+.2f} | {m['air']:+.2f} | {m['lu']:+.2f} |")
        if PR.judged(d):
            lo, hi, limit = PR.window(d)
            by.setdefault((PR.is_bus(d), d["intensity"]), []).append(m)
            outside += not (lo <= m["catch"] <= hi and m["clean"] <= limit + 0.05)
    (ROOT / "Research" / "Reports" / "PRESETS_v0.2.md").write_text("\n".join(table) + "\n", encoding="utf-8")
    lu = max(res, key=lambda m: abs(m["lu"]))["lu"]
    out(f"{len(docs)} preset resi sul materiale della loro famiglia ([PRESETS_v0.2.md](PRESETS_v0.2.md)). Taglio della risonanza di prova contro peggiore banda del "
        "materiale pulito, mediane:\n")
    out("| Intensità | Preset | Alla risonanza (dB) | Pulito, peggiore (dB) |")
    out("|---|---|---|---|")
    for (bus, inten), ms in sorted(by.items(), key=lambda kv: (kv[0][0], PR.FP.INTENSITY.index(kv[0][1]))):
        out(f"| {inten}{' (bus e master)' if bus else ''} | {len(ms)} | −{np.median([m['catch'] for m in ms]):.2f} | −{np.median([m['clean'] for m in ms]):.2f} |")
    out("")
    out(f"{outside} preset su {sum(map(len, by.values()))} restano fuori dalla finestra della loro intensità, quasi tutti di pochi decimi; quelli per risonanze sotto 350 Hz "
        f"di una sola linea o di una voce fanno poco su questo materiale. Variazione di loudness massima {fmt(lu, 1)} LU (preset estremi). "
        "I preset sono tarati con le misure, **non con le orecchie**.\n")


def main():
    t0 = time.time()
    out("# ZYGOTE SPECTRAIR v0.2.0 — rapporto di validazione\n")
    out(f"Generato il {datetime.date.today().isoformat()} da `Research/Experiments/v02_validation.py`. 48 kHz, qualità Balanced se non indicato; ogni numero esce dal DSP di produzione "
        "tramite il renderer offline. Le colonne *v0.1* sono misurate oggi con il renderer costruito dal tag v0.1.0, sugli stessi segnali. "
        "Il materiale sintetico ha semi fissi: mostra che cosa fa il motore a segnali noti e non sostituisce gli ascolti, **che non sono ancora stati fatti**.\n")
    v02, zero = suite(), suite({"quality": "zero"})
    v01 = with_engine(V01, suite) if V01 else None
    section_control(v02, v01, zero)
    section_voices()
    recurring_note = section_notes()
    section_musical_noise()
    section_harmonics()
    section_restoration()
    section_zero()
    section_output()
    section_coordination()
    section_performance()
    section_presets()
    out("## 12. Limiti\n")
    out("- Nessun test d'ascolto, nessun confronto con altri prodotti, nessuna prova estesa in DAW diverse.\n"
        "- Risonanze sotto 700 Hz sulle voci: prese solo in parte, per proteggere le prime formanti; sul canto il rilevatore non è migliore della v0.1.\n"
        f"- Il profilo delle note ha bisogno di qualche battuta e può prendere per risonanza una nota ricorrente ({fmt(recurring_note)} dB nel caso peggiore a Depth 60 %, §3).\n"
        "- Picchi stabili e naturali di una voce o di uno strumento (formante del cantante, corpo del rullante) assomigliano a risonanze: Character, Low Limit e le bande servono a escluderli.\n"
        "- Le soglie degli indicatori percettivi vengono da altri ambiti (cancellazione del rumore, altoparlanti, aliasing): qui ordinano le impostazioni.\n")
    out(f"Durata dell'esecuzione: {time.time() - t0:.0f} s.\n")
    REPORT.write_text("\n".join(L), encoding="utf-8")
    print(f"{REPORT.relative_to(ROOT)} written in {time.time() - t0:.0f} s")


if __name__ == "__main__":
    main()

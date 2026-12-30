"""The statistics of LEARN's ear (Source/Engine/ZLS/SoundEvidence.h), in closed form, no network:

  kExpected  least-squares prediction of every point of the envelope from those more than an ERB away. Every recording of the
             "fit" people counts twice, each time through another gentle random chain (three wide bells), so that the
             prediction follows the tilt of a microphone instead of learning one.
  kMean      what is left on average in uncoloured recordings (voiced, noise-like)
  kPerson    how much that differs from person to person, dB^2, sampling error taken off; from the lower half of the
             recordings, which knows nothing of bumps
  kSpread    how much it usually differs from sound to sound of one person, dB^2
  kNatural   share of uncoloured recordings with a steady bump of their own at each place (6 dB give or take 2.5): what the
             spread above does not explain, by expectation and maximisation; voices or instruments, whichever has more. Most
             of all the high formants of singers between 6.5 and 12 kHz, at another frequency for each and in every song

usage: v06_evidence_fit.py fit expected   writes kExpected (the rest stays); then build the renderer
       v06_evidence_fit.py fit doubts     writes the other three from what that renderer hears; build again
       v06_evidence_fit.py exam [--set dev|held] [--old]   added resonances through the built renderer; --old: judged by the
                                      song profile of the same seconds, as LEARN did until v0.5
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
from zsp import signals as S  # noqa: E402
from zsp.render import exe  # noqa: E402
import v06_evidence as E  # noqa: E402
import v06_material as M  # noqa: E402

FS = 48000
P = E.POINTS
PLACES = 2 * P - 1
HZ = (10 ** ((E.ERB0 + 0.25 * np.arange(PLACES)) / 21.4) - 1) * 1000 / 4.37
GROUPS = ("read", "sung", "guitar", "music")
RADIUS, NOISE, MARGIN = 8.0, 0.5, 2
OUT = ROOT / "Source" / "Engine" / "ZLS" / "SoundEvidenceWeights.h"


def ear(x: np.ndarray, frames: bool = False):
    """The renderer's --evidence-dump: (rows per frame, conclusions)."""
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        wavfile.write(d / "in.wav", FS, x.astype(np.float32))
        r = subprocess.run([str(exe()), "--in", str(d / "in.wav"), "--out", "-", "--evidence-dump", str(d / "e.npy")], check=True, capture_output=True, text=True)
        rows = np.load(d / "e.npy") if frames else None
    out = {"findings": [], "curves": []}
    for line in [] if frames else r.stdout.splitlines():
        name, *rest = line.split()
        if name == "curve":
            out["curves"].append(np.array(rest, float))
        elif name == "finding":
            out["findings"].append({k: float(v) for k, v in (p.split("=") for p in rest)})
        elif name == "sounds":
            out.update({k: float(v) for k, v in (p.split("=") for p in rest)})
    return rows, out


def old_ear(x: np.ndarray):
    """What LEARN judged by until v0.5 (SettingsSearch::prepare): bumps of the song profile, for voices the peaks of the average."""
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        wavfile.write(d / "in.wav", FS, x.astype(np.float32))
        subprocess.run([str(exe()), "--in", str(d / "in.wav"), "--out", str(d / "o.wav"), "--song", str(d / "in.wav"), "--song-dump", str(d / "s.npy")],
                       check=True, capture_output=True)
        s = np.load(d / "s.npy")
    voice = float(s[29, 2])
    t = np.clip((s[6] - 3) / 2, 0, 1)
    curve = (1 - voice) * np.maximum(s[0], s[1]) + voice * s[6] * t * t * (3 - 2 * t)
    at = np.interp(E.ERB0 + 0.25 * np.arange(PLACES), 1.0 + 0.25 * np.arange(169), curve)
    top = [i for i in range(1, PLACES - 1) if at[i] >= 3 and at[i] >= at[i - 1] and at[i] > at[i + 1] and 200 < HZ[i] < 10000]
    return None, {"curves": [at, np.ones(PLACES), 1 / (1 + np.exp(-at))], "voiced": 0, "noisy": 0,
                  "findings": [{"hz": HZ[i], "height": at[i], "probability": 0.9} for i in top]}


def bell(hz: float, q: float, gain: float) -> np.ndarray:
    b, a = S.rbj_peak(hz, q, gain, FS)
    z = np.exp(-2j * np.pi * E.HZ / FS)
    return 20 * np.log10(np.abs((b[0] + b[1] * z + b[2] * z * z) / (a[0] + a[1] * z + a[2] * z * z)))


def centred(e):
    return e - e[:, E.USED].mean(axis=1, keepdims=True)


def votes(excess, weight, noisy, which):
    """As SoundEvidence::result(): per kind the mean of the sounds' votes, their spread, their (soft) number."""
    out = []
    for kind in (False, True):
        w, s, q = np.zeros(PLACES), np.zeros(PLACES), np.zeros(PLACES)
        for k in np.unique(which):
            m = (which == k) & (noisy == kind)
            n = weight[m].sum(axis=0)
            v = np.where(n >= 3, excess[m].sum(axis=0) / np.maximum(n, 1e-9), 0)
            a = np.where(n >= 3, n / (n + 6.0), 0)
            w += a
            s += a * v
            q += a * v * v
        mean = np.where(w > 0, s / np.maximum(w, 1e-9), 0)
        out.append((mean, np.where(w > 0, np.maximum(0, q / np.maximum(w, 1e-9) - mean ** 2), 0), w))
    return out


def write(W, mean, person, spread, natural):
    def block(name, a, note):
        text = [f"/** {note} */", f"constexpr float {name}[{len(a)}][{a.shape[1]}] = {{"]
        for row in a:
            cells = [("0" if v == 0 else f"{v:.4g}") for v in row]
            cells = [c + ("f" if any(x in c for x in ".e") else ".0f") for c in cells]
            lines, line = [], "   "
            for c in cells:
                if len(line) + len(c) > 134:
                    lines.append(line)
                    line = "   "
                line += " " + c + ","
            text += ["    {"] + lines + [line, "    },"]
        return text + ["};"]
    text = ["#pragma once", "", "// Written by Research/Experiments/v06_evidence_fit.py: do not edit by hand. Closed-form statistics of recordings of VCTK,",
            "// VocalSet, URSing, GuitarSet and the Free Music Archive (CC BY and CC0 only; see THIRD_PARTY_NOTICES.md).",
            "namespace spectrair::soundevidence", "{"]
    text += block("kExpected", W, "Level of each point (dB, mean of the frame removed) given the others: weights, then a constant.")
    text += block("kMean", mean, "What is left on average where nothing was added: voiced, noise-like sounds (dB).")
    text += block("kPerson", person, "How much that differs between recordings (dB^2).")
    text += block("kSpread", spread, "How much it differs between the sounds of one recording (dB^2).")
    text += block("kNatural", natural[None, :], "Share of recordings with a steady bump of their own at each place.")
    OUT.write_text("\n".join(text + ["} // namespace spectrair::soundevidence", ""]), encoding="utf-8")
    print("written:", OUT)


def fit(stage: str):
    clips = M.load("fit")
    with ThreadPoolExecutor(6) as pool:
        rows = [r[0] for r in pool.map(lambda c: ear(c[2], True), clips)]
    rows = [r[r[:, -1] > np.quantile(r[:, -1], 0.95) - 35] for r in rows]
    env = [r[:, :P].astype(float) for r in rows]
    if stage == "expected":
        rng = np.random.default_rng(4)

        def through(e):
            chain = sum(bell(np.exp(rng.uniform(np.log(150), np.log(12000))), rng.uniform(0.5, 2.0), rng.normal(0, 4)) for _ in range(3))
            return centred(e + chain)

        W = E.fit_expected([through(e[::4]) for e in env for _ in range(2)], MARGIN)
        W[~E.USED] = 0.0
        np.save(M.CACHE / "expected.npy", W)
        write(W, np.zeros((2, PLACES)), np.full((2, PLACES), 4.0), np.full((2, PLACES), 9.0), np.full(PLACES, 0.02))
        return
    hz = (10 ** ((E.ERB0 + 0.25 * np.arange(PLACES)) / 21.4) - 1) * 1000 / 4.37
    used = (hz > 120) & (hz < 14000)

    def one(i):
        r = rows[i]
        return votes(r[:, P: P + PLACES], r[:, P + PLACES: P + 2 * PLACES], r[:, -2] > NOISE, E.sounds(env[i], RADIUS))

    with ThreadPoolExecutor(6) as pool:
        V = list(pool.map(one, range(len(env))))
    group = np.array([c[0] for c in clips])
    share = np.array([1.0 / (group == g).sum() for g in group])
    mean, person, spread = np.zeros((2, PLACES)), np.zeros((2, PLACES)), np.zeros((2, PLACES))
    smooth = lambda v: np.convolve(np.pad(v, 2, "edge"), np.array([1, 2, 3, 2, 1]) / 9, "valid")
    for kind in (0, 1):
        D, B, K = (np.array([v[kind][j] for v in V]) for j in range(3))
        w = (K > 0.8) * share[:, None]
        n = (K > 0.8).sum(axis=0)
        t = np.maximum(w.sum(axis=0), 1e-12)
        m = (w * D).sum(axis=0) / t
        many = (K > 1.5) * share[:, None]
        b = (many * B * K / np.maximum(K - 0.8, 0.5)).sum(axis=0) / np.maximum(many.sum(axis=0), 1e-12)   # variance between sounds
        v = (w * (D - m) ** 2).sum(axis=0) / t - (w * B / np.maximum(K, 1)).sum(axis=0) / t
        # The lower half, with the places half an ERB to both sides: one standard deviation below the middle.
        samp = (w * B / np.maximum(K, 1)).sum(axis=0) / t
        for g in range(PLACES):
            near = slice(max(0, g - 2), g + 3)
            d, q = (D - m)[:, near].ravel(), w[:, near].ravel()
            if q.sum() <= 0:
                continue
            order = np.argsort(d)
            c = np.cumsum(q[order]) / q.sum()
            at = lambda p: d[order][min(np.searchsorted(c, p), len(d) - 1)]
            m[g] += at(0.5)
            v[g] = (at(0.5) - at(0.16)) ** 2 - samp[g]
        enough = (n >= 10) & used
        mean[kind] = np.where(enough, smooth(np.where(enough, m, 0)), 0)
        person[kind] = np.where(enough, np.maximum(smooth(np.where(enough, np.maximum(v, 0.5), 4.0)), 1.0), 1e4)
        spread[kind] = np.where(enough, np.maximum(smooth(np.where(enough, b, 25.0)), 4.0), 25.0)
        print("voiced    " if kind == 0 else "noise-like", "doubt per person / between sounds (dB):",
              " ".join(f"{hz[i]:.0f} Hz {np.sqrt(min(person[kind][i], 9999)):.1f}/{np.sqrt(spread[kind][i]):.1f}" for i in range(12, PLACES - 12, 18)))
    # Bumps of the recordings' own: both witnesses together, as SoundEvidence::result() joins them; then how many of the
    # recordings of a kind need a bump to be explained.
    share_of = {}
    for name, kinds in (("voices", ("read", "sung")), ("instruments and songs", ("guitar", "music"))):
        idx = [i for i, c in enumerate(clips) if c[0] in kinds]
        Y, J = np.zeros((len(idx), PLACES)), np.zeros((len(idx), PLACES))
        for r, i in enumerate(idx):
            h, v = [], []
            for kind in (0, 1):
                D, B, K = V[i][kind]
                between = (K * B + 4 * spread[kind]) / (K + 4)
                h.append(D - mean[kind])
                v.append(person[kind] + between / np.maximum(K, 0.05))
            joint = 1 / (1 / v[0] + 1 / v[1])
            y = joint * (h[0] / v[0] + h[1] / v[1])
            apart = (h[0] - h[1]) ** 2 / (v[0] + v[1]) > 2.7
            Y[r] = np.where(apart, np.minimum(*h), y)
            J[r] = np.where(apart, np.where(h[0] < h[1], v[0], v[1]), joint)
        normal = lambda x, m, v: np.exp(-0.5 * (x - m) ** 2 / v) / np.sqrt(2 * np.pi * v)
        w = share[idx][:, None]
        own = np.full(PLACES, 0.03)
        for _ in range(60):
            a = own * normal(np.minimum(Y, 6.0), 6.0, 2.5 ** 2 + J)
            r = a / (a + (1 - own) * normal(Y, 0.0, J) + 1e-30)
            own = (w * r).sum(axis=0) / w.sum()
        share_of[name] = np.where(used, own, 0)
        print(f"bumps of their own, {name}:", " ".join(f"{hz[i]:.0f} Hz {100 * share_of[name][i]:.1f}%" for i in range(12, PLACES - 12, 7)))
    # Smoothed over three ERBs (a hundred recordings do not say more) and held between 0.5 and 8 %.
    wide = np.hanning(15)[1:-1]
    broad = lambda v: np.convolve(np.pad(v, 6, "edge"), wide / wide.sum(), "valid")
    natural = np.clip(np.maximum(*(broad(v) for v in share_of.values())), 0.005, 0.08)
    print("taken as the source's own:", " ".join(f"{hz[i]:.0f} Hz {100 * natural[i]:.1f}%" for i in range(12, PLACES - 12, 9)))
    write(np.load(M.CACHE / "expected.npy"), mean, person, spread, np.where(used, np.maximum(natural, 0.005), 0.005))


def exam(part: str, ear=ear):
    clips = M.load(part)
    rng = np.random.default_rng(11)
    cases = [(i, None) for i in range(len(clips))]
    cases += [(i, (float(np.exp(rng.uniform(np.log(250), np.log(9000)))), float(rng.uniform(4, 14)), g)) for i in range(len(clips)) for g in (4, 7, 10)]
    with ThreadPoolExecutor(6) as pool:
        out = [r[1] for r in pool.map(lambda c: ear(S.add_resonance(clips[c[0]][2].astype(float), FS, c[1][0], c[1][2], c[1][1]) if c[1] else clips[c[0]][2]), cases)]
    band = (HZ > 200) & (HZ < 10000)
    print(f"{part}: added resonances against the recordings' own peaks (three numbers: +4, +7, +10 dB)")
    print(f"{'':8s}{'area under ROC':>22s}{'found, belief > 0.8':>24s}{'height heard (dB)':>22s}{'off by (oct)':>14s}{'wrong per clean one':>21s}{'sounds':>8s}")
    for g in GROUPS:
        clean = [o for o, c in zip(out, cases) if c[1] is None and clips[c[0]][0] == g]
        if not clean:
            continue
        logit = lambda o: np.log(np.maximum(o["curves"][2], 1e-9) / np.maximum(1 - o["curves"][2], 1e-9))
        bad = np.concatenate([logit(o)[band] for o in clean])
        a, found, height, off = [], [], [], []
        for gain in (4, 7, 10):
            r = [(o, c[1]) for o, c in zip(out, cases) if c[1] and c[1][2] == gain and clips[c[0]][0] == g]
            a.append(E.auc(np.array([logit(o)[int(np.argmin(np.abs(np.log(HZ / q[0]))))] for o, q in r]), bad))
            hits = []
            for o, q in r:
                near = [f for f in o["findings"] if abs(np.log2(f["hz"] / q[0])) < 0.25]
                hits.append(any(f["probability"] > 0.8 for f in near))
                if near and gain == 10:
                    height.append(near[0]["height"])
                    off.append(abs(np.log2(near[0]["hz"] / q[0])))
            found.append(100 * np.mean(hits))
        wrong = np.mean([sum(f["probability"] > 0.8 for f in o["findings"]) for o in clean])
        if "--levels" in sys.argv:
            top = lambda o, hz: max((c for c, h in zip(o["curves"][2], HZ) if abs(np.log2(h / hz)) < 0.12), default=0.0)
            peaks = lambda o: [c for i, c in enumerate(o["curves"][2]) if 2 <= i < PLACES - 2 and c == max(o["curves"][2][i - 2: i + 3]) and band[i] and o["curves"][0][i] > 2.5]
            for level in (0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8):
                hits = [100 * np.mean([top(o, c[1][0]) > level for o, c in zip(out, cases) if c[1] and c[1][2] == gain and clips[c[0]][0] == g]) for gain in (4, 7, 10)]
                print(f"    {g:7s} belief > {level:.1f}: found {hits[0]:3.0f}/{hits[1]:3.0f}/{hits[2]:3.0f} %, wrong {np.mean([sum(p > level for p in peaks(o)) for o in clean]):.2f}")
        print(f"{g:8s}" + ("/".join(f"{v:.2f}" for v in a)).rjust(22) + ("/".join(f"{v:.0f}%" for v in found)).rjust(24)
              + f"{np.mean(height):22.1f}{np.median(off):14.3f}{wrong:21.2f}{np.median([o['voiced'] + o['noisy'] for o in clean]):8.0f}")


if __name__ == "__main__":
    args = sys.argv[1:]
    if args[:1] == ["fit"] and args[1:] in (["expected"], ["doubts"]):
        fit(args[1])
    elif args[:1] == ["exam"]:
        exam(args[args.index("--set") + 1] if "--set" in args else "dev", old_ear if "--old" in args else ear)
    else:
        sys.exit(__doc__)

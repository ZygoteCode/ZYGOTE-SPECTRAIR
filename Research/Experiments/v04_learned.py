"""Training of the learned detector (v0.4, item 15; Source/Engine/ZLD).

Data: VocalSet (CC BY 4.0) and PTDB-TUG (ODbL 1.0), local copies only, never distributed: the eight singers and twelve
readers that v02_voices.py uses neither for tuning ("dev") nor for the check ("held"). Every clip is rendered clean and with
one or two resonances added on purpose (peaking filters, 150 Hz-9 kHz log-uniform, Q 4-16, +3 to +12 dB, at least half an
octave apart), with the engine's defaults; the renderer writes the detector's features per frame (--features). The label of
a band is what the added filter lifts there (mean dB over the band's bins), 0 on clean clips.

Model: 15 features -> 24 -> 12 -> 1, ReLU, shared by all bands; validation on two singers and three readers kept apart.
Shipped (--classify): a classifier, logistic output = probability that the band holds an added resonance; bands with
presence above 0.3, positive where the added filter lifts more than 1 dB, negative below 0.1 dB; binary cross-entropy
with balanced classes, Adam, the weights of the epoch with the best ROC area on the validation people. The engine scales
the cuts of its rules by 0.85 (0.5 + p) on voices. First try (without --classify): the dB an added filter
lifts (softplus out, squared error three times heavier on over-cuts); too timid, dropped. Both write
Source/Engine/ZLD/LearnedWeights.h.

usage: v04_learned.py [--clips N] [--epochs N] [--classify]
"""
from __future__ import annotations

import json
import os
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
import v02_voices as V  # noqa: E402

FS = 48000.0
EXE = Path(os.environ.get("SPECTRAIR_RENDER", ROOT / "build" / "release" / "Tools" / "spectrair_render.exe"))
BANDS, FEATURES = 74, 15
FIRST_ERB, STEP_ERB = 2.79, 0.5
TRAIN_SINGERS = ("female3", "female6", "female9", "male3", "male6", "male7", "male10", "male11")
TRAIN_READERS = ("F02", "F04", "F06", "F07", "F09", "F10", "M02", "M04", "M05", "M07", "M08", "M10")
VALID = {"female9", "male11", "F10", "M10", "M08"}
OUT = ROOT / "Source" / "Engine" / "ZLD" / "LearnedWeights.h"


def erb_to_hz(e):
    return (10 ** (e / 21.4) - 1) * 1000 / 4.37


def band_edges():
    return np.array([erb_to_hz(FIRST_ERB + b * STEP_ERB) for b in range(BANDS + 1)])


def peak_db(f, f0, q, gain_db):
    """Magnitude (dB) of the RBJ peaking filter of zsp.signals.add_resonance at frequencies f."""
    b, a = S.rbj_peak(f0, q, gain_db, FS)
    w = 2 * np.pi * f / FS
    z = np.exp(-1j * w)
    h = (b[0] + b[1] * z + b[2] * z ** 2) / (a[0] + a[1] * z + a[2] * z ** 2)
    return 20 * np.log10(np.abs(h))


def labels(resonances) -> np.ndarray:
    edges = band_edges()
    out = np.zeros(BANDS)
    for b in range(BANDS):
        f = np.linspace(edges[b], edges[b + 1], 16)
        for f0, q, g in resonances:
            out[b] += float(np.mean(peak_db(f, f0, q, g)))
    return np.maximum(out, 0.0)


def clips() -> list[tuple[str, str, np.ndarray]]:
    out = []
    root = V.folder("SPECTRAIR_VOCALSET")
    for s in TRAIN_SINGERS:
        for style in ("spoken", "straight", "vibrato"):
            files = sorted((root / s / "excerpts" / style).glob("*.wav")) if root else []
            for f in files[:3]:
                out.append((s, style, V.tile(V.read(f, 12.0), 12.0)))
    ptdb = V.folder("SPECTRAIR_PTDB")
    for r in TRAIN_READERS if ptdb else ():
        files = sorted((ptdb / ("FEMALE" if r[0] == "F" else "MALE") / "MIC" / r).glob("*.wav"))[5:9]
        out.append((r, "read", V.tile(np.concatenate([V.read(f, 6) for f in files]), 12.0)))
    return out


def random_resonances(rng) -> list[tuple[float, float, float]]:
    res = []
    for _ in range(int(rng.integers(1, 3))):
        for _try in range(20):
            f0 = float(np.exp(rng.uniform(np.log(150), np.log(9000))))
            if all(abs(np.log2(f0 / r[0])) > 0.5 for r in res):
                res.append((f0, float(rng.uniform(4, 16)), float(rng.uniform(3, 12))))
                break
    return res


def render_features(x: np.ndarray) -> np.ndarray:
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        wavfile.write(d / "in.wav", int(FS), x.astype(np.float32))
        subprocess.run([str(EXE), "--in", str(d / "in.wav"), "--out", str(d / "out.wav"), "--features", str(d / "f.npy"),
                        "--block", "256"], check=True, capture_output=True)
        return np.load(d / "f.npy").reshape(-1, BANDS, FEATURES)


def dataset(seed: int = 1):
    rng = np.random.default_rng(seed)
    jobs = []
    for who, style, x in clips():
        jobs.append((who, style, x, []))
        for _ in range(2):
            res = random_resonances(rng)
            y = x
            for f0, q, g in res:
                y = S.add_resonance(y, FS, f0, g, q)
            jobs.append((who, style, y, res))

    def one(job):
        who, style, y, res = job
        f = render_features(y)[int(2.0 * 94):]  # settled part only (2 s at ~94 frames/s)
        return who, f[::2], labels(res)
    with ThreadPoolExecutor(10) as pool:
        out = list(pool.map(one, jobs))
    return out


def stack(rows):
    xs, ys = [], []
    for _who, f, lab in rows:
        n = f.shape[0]
        xs.append(f.reshape(-1, FEATURES))
        ys.append(np.tile(lab, n))
    return np.concatenate(xs).astype(np.float32), np.concatenate(ys).astype(np.float32)


class MLP:
    def __init__(self, rng, sizes=(FEATURES, 24, 12, 1)):
        self.W = [rng.normal(0, np.sqrt(2.0 / a), (b, a)).astype(np.float32) for a, b in zip(sizes[:-1], sizes[1:])]
        self.b = [np.zeros(b, np.float32) for b in sizes[1:]]
        self.b[-1][:] = -3.0  # start near "no excess"

    def forward(self, x):
        acts = [x]
        h = x
        for i, (W, b) in enumerate(zip(self.W, self.b)):
            z = h @ W.T + b
            h = np.maximum(z, 0) if i < len(self.W) - 1 else z
            acts.append(h)
        y = np.where(h > 20, h, np.log1p(np.exp(np.minimum(h, 20))))
        return y[:, 0], acts

    def step(self, x, target, weight, opt, lr):
        y, acts = self.forward(x)
        z = acts[-1][:, 0]
        over = (y > target + 0.25) & (target < 0.5)
        w = weight * np.where(over, 3.0, 1.0)
        dy = 2 * w * (y - target) / max(w.sum(), 1e-9)
        dz = dy * (1 / (1 + np.exp(-np.minimum(z, 20))))  # softplus'
        grads = []
        delta = dz[:, None]
        for i in range(len(self.W) - 1, -1, -1):
            gW = delta.T @ acts[i]
            gb = delta.sum(axis=0)
            grads.append((gW, gb))
            if i > 0:
                delta = (delta @ self.W[i]) * (acts[i] > 0)
        grads.reverse()
        opt["t"] += 1
        for i, (gW, gb) in enumerate(grads):
            for name, g, p in (("W", gW, self.W[i]), ("b", gb, self.b[i])):
                key = f"{name}{i}"
                m, v = opt.setdefault(key + "m", np.zeros_like(p)), opt.setdefault(key + "v", np.zeros_like(p))
                m[:] = 0.9 * m + 0.1 * g
                v[:] = 0.999 * v + 0.001 * g * g
                mh, vh = m / (1 - 0.9 ** opt["t"]), v / (1 - 0.999 ** opt["t"])
                p -= (lr * mh / (np.sqrt(vh) + 1e-8)).astype(np.float32)
        return float((w * (y - target) ** 2).sum() / max(w.sum(), 1e-9))

    def loss(self, x, target, weight):
        y, _ = self.forward(x)
        over = (y > target + 0.25) & (target < 0.5)
        w = weight * np.where(over, 3.0, 1.0)
        return float((w * (y - target) ** 2).sum() / max(w.sum(), 1e-9))


def write_header(model: MLP, mean, std, classifier: bool = False):
    def arr(a):
        return ", ".join(f"{v:.8g}f" for v in np.asarray(a, np.float64).ravel())
    W1, W2, W3 = model.W
    b1, b2, b3 = model.b
    OUT.write_text(f"""#pragma once
// Weights of the learned detector (LearnedDetector.h), written by Research/Experiments/v04_learned.py: 15 -> 24 -> 12 -> 1,
// trained on voices never used for tuning or for the checks, with resonances added on purpose. Do not edit by hand.
namespace spectrair::learned
{{
inline constexpr bool kTrained = true;
inline constexpr bool kClassifier = {"true" if classifier else "false"}; // output: logit of "an added resonance" (else dB)
inline constexpr int kFeatures = {FEATURES}, kHidden1 = {W1.shape[0]}, kHidden2 = {W2.shape[0]};
inline constexpr float kMean[kFeatures] {{ {arr(mean)} }};
inline constexpr float kInvStd[kFeatures] {{ {arr(1.0 / std)} }};
inline constexpr float kW1[kHidden1 * kFeatures] {{ {arr(W1)} }};
inline constexpr float kB1[kHidden1] {{ {arr(b1)} }};
inline constexpr float kW2[kHidden2 * kHidden1] {{ {arr(W2)} }};
inline constexpr float kB2[kHidden2] {{ {arr(b2)} }};
inline constexpr float kW3[kHidden2] {{ {arr(W3)} }};
inline constexpr float kB3 = {float(b3[0]):.8g}f;
}} // namespace spectrair::learned
""", encoding="utf-8")


CACHE = ROOT / "build" / "learned_dataset.npz"


def auc(score, positive) -> float:
    """Area under the ROC curve (Mann-Whitney)."""
    order = np.argsort(score, kind="mergesort")
    ranks = np.empty(len(score))
    ranks[order] = np.arange(1, len(score) + 1)
    n1 = positive.sum()
    n0 = len(score) - n1
    return float((ranks[positive].sum() - n1 * (n1 + 1) / 2) / max(n1 * n0, 1))


def classify(xt, yt, wt, xv, yv, wv, epochs: int) -> None:
    """Can a network tell an added resonance (label > 1 dB) from a clean band better than the rules' cut?"""
    mean, std = xt.mean(axis=0), xt.std(axis=0) + 1e-3
    sel_t = (wt > 0.3) & ((yt > 1.0) | (yt < 0.1))
    sel_v = (wv > 0.3) & ((yv > 1.0) | (yv < 0.1))
    xt, tt = (xt[sel_t] - mean) / std, (yt[sel_t] > 1.0).astype(np.float32)
    xv, tv = (xv[sel_v] - mean) / std, (yv[sel_v] > 1.0)
    rng = np.random.default_rng(3)
    sizes = (FEATURES, 24, 12, 1)
    W = [rng.normal(0, np.sqrt(2.0 / a), (b, a)).astype(np.float32) for a, b in zip(sizes[:-1], sizes[1:])]
    B = [np.zeros(b, np.float32) for b in sizes[1:]]
    pos = tt.mean()
    cw = np.where(tt > 0.5, 0.5 / pos, 0.5 / (1 - pos)).astype(np.float32)   # balanced classes
    m = {k: np.zeros_like(v) for k, v in enumerate(W + B)}
    v2 = {k: np.zeros_like(v) for k, v in enumerate(W + B)}
    t = 0
    best_auc, best_state = [0.0], []
    def forward(x):
        acts = [x]
        h = x
        for i in range(3):
            z = h @ W[i].T + B[i]
            h = np.maximum(z, 0) if i < 2 else z
            acts.append(h)
        return acts
    for epoch in range(epochs):
        order = rng.permutation(len(xt))
        for i in range(0, len(order), 4096):
            idx = order[i:i + 4096]
            acts = forward(xt[idx])
            p = 1 / (1 + np.exp(-np.clip(acts[-1][:, 0], -30, 30)))
            delta = (cw[idx] * (p - tt[idx]) / cw[idx].sum())[:, None]
            grads = {}
            for li in range(2, -1, -1):
                grads[li] = delta.T @ acts[li]
                grads[3 + li] = delta.sum(axis=0)
                if li > 0:
                    delta = (delta @ W[li]) * (acts[li] > 0)
            t += 1
            for k, prm in enumerate(W + B):
                g = grads[k]
                m[k] = 0.9 * m[k] + 0.1 * g
                v2[k] = 0.999 * v2[k] + 0.001 * g * g
                prm -= (1e-3 * (m[k] / (1 - 0.9 ** t)) / (np.sqrt(v2[k] / (1 - 0.999 ** t)) + 1e-8)).astype(np.float32)
        score = forward(xv)[-1][:, 0]
        a = auc(score, tv)
        print(f"epoch {epoch + 1}: AUC network {a:.3f}", flush=True)
        if a > best_auc[0]:
            best_auc[0] = a
            best_state[:] = [w.copy() for w in W + B]
    model = MLP(rng)
    model.W, model.b = best_state[:3], best_state[3:]
    write_header(model, mean, std, classifier=True)
    print(f"weights of the best epoch (AUC {best_auc[0]:.3f}) written to {OUT}")
    raw = xv * std + mean
    print(f"AUC rules' cut {auc(raw[:, 12], tv):.3f}, instantaneous excess {auc(raw[:, 0], tv):.3f}, persistent {auc(raw[:, 1], tv):.3f}, "
          f"max(static, wide) {auc(np.maximum(raw[:, 2], raw[:, 3]), tv):.3f}")


def main() -> None:
    args = sys.argv[1:]
    epochs = int(args[args.index("--epochs") + 1]) if "--epochs" in args else 25
    if CACHE.exists():
        d = np.load(CACHE)
        xt, yt, xv, yv = d["xt"], d["yt"], d["xv"], d["yv"]
    else:
        rows = dataset()
        train = [r for r in rows if r[0] not in VALID]
        valid = [r for r in rows if r[0] in VALID]
        xt, yt = stack(train)
        xv, yv = stack(valid)
        np.savez_compressed(CACHE, xt=xt, yt=yt, xv=xv, yv=yv)
    if "--classify" in args:
        classify(xt, yt, np.clip(xt[:, 5], 0, 1), xv, yv, np.clip(xv[:, 5], 0, 1), epochs)
        return
    wt, wv = np.clip(xt[:, 5], 0.0, 1.0), np.clip(xv[:, 5], 0.0, 1.0)  # presence
    keep = wt > 0.05
    xt, yt, wt = xt[keep], yt[keep], wt[keep]
    mean, std = xt.mean(axis=0), xt.std(axis=0) + 1e-3
    nt, nv = (xt - mean) / std, (xv - mean) / std
    print(f"train {len(xt)} samples ({(yt > 0.5).mean() * 100:.1f} % with an added resonance), valid {len(xv)}")
    rng = np.random.default_rng(7)
    model = MLP(rng)
    opt = {"t": 0}
    best, best_state, patience = np.inf, None, 0
    for epoch in range(epochs):
        order = rng.permutation(len(nt))
        for i in range(0, len(order), 4096):
            idx = order[i:i + 4096]
            model.step(nt[idx], yt[idx], wt[idx], opt, 1e-3)
        lv = model.loss(nv, yv, wv)
        print(f"epoch {epoch + 1}: validation {lv:.4f}", flush=True)
        if lv < best - 1e-4:
            best, best_state, patience = lv, ([w.copy() for w in model.W], [b.copy() for b in model.b]), 0
        else:
            patience += 1
            if patience >= 4:
                break
    model.W, model.b = best_state
    # How the rules compare on the validation people: cut asked for (feature 12) against the label.
    yhat, _ = model.forward(nv)
    pres = wv > 0.05
    for name, pred in (("rules (cut asked for)", xv[:, 12]), ("learned", yhat)):
        with_res = pres & (yv > 2.0)
        clean = pres & (yv < 0.1)
        print(f"{name:22s}: mean on added resonances {pred[with_res].mean():.2f} dB (label {yv[with_res].mean():.2f}), "
              f"mean on clean bands {pred[clean].mean():.3f} dB, 99th percentile {np.percentile(pred[clean], 99):.2f} dB")
    write_header(model, mean, std)
    print(f"weights written to {OUT}")


if __name__ == "__main__":
    main()

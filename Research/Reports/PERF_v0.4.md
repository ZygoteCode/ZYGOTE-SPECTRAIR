# spectrair_perf (DSP 0.4.0, AVX2 + FMA kernels)

AMD Ryzen 5 3600, Windows 11. **Measured while other heavy programs were running** (several research jobs of other projects
used most cores for the whole session and could not be stopped): absolute figures are higher than on a quiet machine
(Balanced, typical: about 6 % here against 3.9 % for v0.3.0 in [PERF_v0.3.md](PERF_v0.3.md)) and move by about ±5 % from run
to run. So v0.4 was measured **side by side with v0.3.0**: the two builds alternate, mode by mode, and each keeps its best
(lowest) load over 3 rounds of 7 passes of 1 s; the ratio is what this report states. Quiet-machine figures of v0.3.0 are in
[PERF_v0.3.md](PERF_v0.3.md).

## v0.4 against v0.3.0, stereo, 48 kHz, block 512

Typical: linked analysis, control + air + harmonics, no sidechain (v0.4: Learned voice on, its default).

| Quality | v0.3.0 (%) | v0.4 (%) | v0.4 / v0.3.0 |
|---|---|---|---|
| Eco | 3.40 | 3.63 | 1.07 |
| Low Latency | 7.42 | 7.32 | 0.99 |
| Balanced | 5.88 | 6.18 | 1.05 |
| High Quality | 8.76 | 9.36 | 1.07 |
| Ultra | 9.41 | 9.65 | 1.03 |
| Zero Latency | 7.85 | 7.59 | 0.97 |

Worst case: 50 % link (three analyses), unmasking sidechain, every module, all bands, reference match, limiter, gain match.

| Quality | v0.3.0 (%) | v0.4 (%) | v0.4 / v0.3.0 |
|---|---|---|---|
| Eco | 8.76 | 9.50 | 1.08 |
| Low Latency | 17.10 | 23.68 | 1.38 |
| Balanced | 15.27 | 15.34 | 1.00 |
| High Quality | 22.12 | 22.56 | 1.02 |
| Ultra | 25.33 | 26.37 | 1.04 |
| Zero Latency | 22.90 | 22.35 | 0.98 |

- **Low Latency** now runs the filter path of Zero Latency (2048-point analysis, state-variable bells, known cuts waiting
  between notes) with its old latency as lookahead: same load in the typical case, **+38 %** in the worst case, where it now
  costs as much as Zero Latency (the price of cuts 23.4 Hz apart instead of 187.5).
- **Zero Latency** is 2–3 % lighter (the short analysis runs only after a new sound).
- Every other difference is within the ±5–8 % that this machine showed between runs of identical code.

## The learned voice detector

v0.4 with and without it (`--no-learned`), alternated, typical case; worst case for Eco and Balanced below the table.
The network is evaluated for all 74 bands at once (vectorised across bands, output identical bit for bit to a band-by-band
evaluation); its cost is below what this machine can resolve.

| Quality | without (%) | with (%) | ratio |
|---|---|---|---|
| Eco | 3.53 | 3.69 | 1.045 |
| Low Latency | 7.57 | 7.35 | 0.971 |
| Balanced | 5.99 | 6.42 | 1.072 |
| High Quality | 9.02 | 9.08 | 1.007 |
| Ultra | 9.23 | 9.76 | 1.057 |
| Zero Latency | 6.90 | 7.16 | 1.038 |

Worst case, the same way: Eco 9.08 % without, 8.75 % with (0.96); Balanced 15.44 % without, 15.77 % with (1.02).

## Surround (typical settings, mirrored pairs, LFE dry)

Absolute load on the busy machine (best of 10 passes); in the same session stereo Balanced took about 6.2 %. 5.1 has three
analysis groups (L/R, C, Ls/Rs), 7.1.4 six, 9.1.6 eight: the load grows with the groups (Balanced: 2.7×, 5.2× and 7.4× the
stereo load). With Surround Link **All** every channel belongs to one group (one analysis); not measured here.

| Quality | layout (48 kHz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%) |
|---|---|---|---|---|---|---|
| Eco | 5.1 | 512 | 1060 | 1339.6 | 1842.7 | 9.69 |
| Eco | 7.1.4 | 512 | 1060 | 2469.7 | 2783.6 | 17.81 |
| Eco | 9.1.6 | 512 | 1060 | 1962.7 | 3642.2 | 23.55 |
| Low Latency | 5.1 | 512 | 292 | 2203.1 | 3638.2 | 20.97 |
| Low Latency | 7.1.4 | 512 | 292 | 4022.2 | 8841.7 | 38.98 |
| Low Latency | 9.1.6 | 512 | 292 | 5236.8 | 6113.8 | 49.56 |
| Balanced | 5.1 | 512 | 2116 | 1830.3 | 1984.4 | 17.03 |
| Balanced | 7.1.4 | 512 | 2116 | 3483.8 | 3782.6 | 31.96 |
| Balanced | 9.1.6 | 512 | 2116 | 4543.1 | 8528.8 | 45.71 |
| High Quality | 5.1 | 512 | 2116 | 2821.1 | 3271.8 | 26.57 |
| High Quality | 7.1.4 | 512 | 2116 | 5231.0 | 9892.7 | 50.13 |
| High Quality | 9.1.6 | 512 | 2116 | 6741.7 | 8709.9 | 63.34 |
| Ultra | 5.1 | 512 | 4164 | 3353.3 | 4267.1 | 31.44 |
| Ultra | 7.1.4 | 512 | 4164 | 5783.9 | 7667.1 | 54.43 |
| Ultra | 9.1.6 | 512 | 4164 | 7644.3 | 9694.3 | 72.29 |
| Zero Latency | 5.1 | 512 | 0 | 1969.2 | 2299.2 | 18.37 |
| Zero Latency | 7.1.4 | 512 | 0 | 3684.2 | 4088.0 | 34.70 |
| Zero Latency | 9.1.6 | 512 | 0 | 5088.7 | 6517.0 | 47.93 |

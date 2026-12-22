# spectrair_perf (DSP 0.5.0, AVX2 + FMA kernels)

AMD Ryzen 5 3600, Windows 11, 48 kHz, stereo, block 512. **Measured while other heavy programs were running** (builds of other
projects): the absolute figures are higher than on a quiet machine (quiet-machine figures of v0.3.0 are in
[PERF_v0.3.md](PERF_v0.3.md)) and move by several percent from run to run. So three engines were measured **side by side**:
v0.4.0 built from its tag, the v0.5.0 build with Algorithm v0.4, and the same build with Algorithm v0.5. They alternate, mode
by mode, and each keeps its best (lowest) load over 5 rounds of 5 passes of 1 s. The ratios are what this report states.

## Typical

Linked analysis, control + air + harmonics, no sidechain, Learned voice on.

| Quality | v0.4.0 (%) | v0.5 alg 4 (%) | v0.5 alg 5 (%) | v0.5 alg 5 / v0.4.0 | alg 5 / alg 4 |
|---|---|---|---|---|---|
| Eco | 3.43 | 3.53 | 3.67 | 1.07 | 1.04 |
| Low Latency | 7.84 | 7.87 | 8.18 | 1.04 | 1.04 |
| Balanced | 7.09 | 7.18 | 7.12 | 1.00 | 0.99 |
| High Quality | 10.56 | 11.12 | 11.10 | 1.05 | 1.00 |
| Ultra | 10.70 | 11.23 | 11.33 | 1.06 | 1.01 |
| Zero Latency | 7.52 | 8.07 | 7.95 | 1.06 | 0.99 |

Against v0.4.0 the new engine costs 0 to 7 % more, close to what this machine shows between runs of identical code; inside one
binary, Algorithm v0.5 costs −1 to +4 % against v0.4.

## Worst case

**Not measured on the final build** in every mode. An earlier build of the same day, with the same analysis (before Mid Air
Focus), gave for Balanced 15.29 % with Algorithm v0.4 and 15.84 % with v0.5 (1.04), same binary, 50 % link, unmasking
sidechain, every module on.

## What the noise evidence costs, and what was done about it

The average shape of the noise-like frames ([dsp_formulation.md](../../docs/mathematics/dsp_formulation.md), § 14) is the one
thing Algorithm v0.5 adds to every frame. As first written it made Balanced and High Quality 4 to 7 % heavier. Now the map
from bins to cells is computed once, the average is updated every other frame (overlapping frames say nearly the same) and the
levels use the fast logarithm: same results on the voices and in the regression suite.

Latency is the same as in v0.4 in every mode.

Reproduce: `spectrair_perf --case typical --quality 0..5 --rate 48000 --passes 5 [--algorithm 4|5]`, alternating with the
binary of v0.4.0.

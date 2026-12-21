# spectrair_perf (DSP 0.2.0, AVX2 + FMA kernels, best of 3 passes of 1.0 s)

## Typical: stereo, linked analysis, control + air + harmonics, no sidechain

| Quality | fs (Hz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%) |
|---|---|---|---|---|---|---|
| Eco | 44100 | 512 | 1060 | 332.3 | 345.1 | 1.96 |
| Eco | 48000 | 512 | 1060 | 121.0 | 342.1 | 2.11 |
| Eco | 96000 | 512 | 2084 | 109.8 | 436.7 | 3.57 |
| Low Latency | 44100 | 512 | 292 | 514.7 | 529.3 | 4.44 |
| Low Latency | 48000 | 512 | 292 | 488.1 | 505.5 | 4.51 |
| Low Latency | 96000 | 512 | 548 | 285.9 | 547.7 | 7.09 |
| Balanced | 44100 | 512 | 2116 | 437.7 | 497.3 | 3.82 |
| Balanced | 48000 | 512 | 2116 | 413.0 | 451.9 | 3.86 |
| Balanced | 96000 | 512 | 4164 | 163.4 | 619.6 | 6.46 |
| High Quality | 44100 | 512 | 2116 | 631.8 | 673.0 | 5.44 |
| High Quality | 48000 | 512 | 2116 | 590.3 | 610.3 | 5.43 |
| High Quality | 96000 | 512 | 4164 | 460.2 | 581.4 | 9.00 |
| Ultra | 44100 | 512 | 4164 | 662.9 | 674.1 | 5.71 |
| Ultra | 48000 | 512 | 4164 | 592.9 | 653.6 | 5.76 |
| Ultra | 96000 | 512 | 8260 | 128.8 | 957.8 | 9.55 |
| Zero Latency | 44100 | 512 | 0 | 415.6 | 426.4 | 3.58 |
| Zero Latency | 48000 | 512 | 0 | 375.1 | 411.8 | 3.61 |
| Zero Latency | 96000 | 512 | 0 | 116.8 | 569.6 | 6.02 |

## Worst case: stereo, 50 % link (three analyses), unmasking sidechain, every module, all bands, limiter, gain match

| Quality | fs (Hz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%) |
|---|---|---|---|---|---|---|
| Eco | 44100 | 512 | 1142 | 710.9 | 729.2 | 4.31 |
| Eco | 48000 | 512 | 1148 | 294.9 | 719.4 | 4.61 |
| Eco | 96000 | 512 | 2244 | 268.3 | 906.1 | 8.02 |
| Low Latency | 44100 | 512 | 374 | 947.7 | 966.2 | 8.17 |
| Low Latency | 48000 | 512 | 380 | 908.5 | 946.8 | 8.50 |
| Low Latency | 96000 | 512 | 708 | 613.5 | 878.0 | 13.50 |
| Balanced | 44100 | 512 | 2198 | 1021.0 | 1041.0 | 8.80 |
| Balanced | 48000 | 512 | 2204 | 879.7 | 1008.8 | 8.67 |
| Balanced | 96000 | 512 | 4324 | 300.2 | 1361.4 | 14.38 |
| High Quality | 44100 | 512 | 2198 | 1534.7 | 1560.9 | 12.89 |
| High Quality | 48000 | 512 | 2204 | 1498.2 | 1538.7 | 13.62 |
| High Quality | 96000 | 512 | 4324 | 1166.9 | 1383.8 | 21.86 |
| Ultra | 44100 | 512 | 4246 | 1814.5 | 1869.0 | 15.66 |
| Ultra | 48000 | 512 | 4252 | 1515.4 | 1734.8 | 14.93 |
| Ultra | 96000 | 512 | 8420 | 2131.2 | 2619.5 | 24.98 |
| Zero Latency | 44100 | 512 | 82 | 1177.0 | 1244.2 | 10.19 |
| Zero Latency | 48000 | 512 | 88 | 1116.1 | 1237.7 | 10.41 |
| Zero Latency | 96000 | 512 | 160 | 362.3 | 1625.7 | 16.56 |

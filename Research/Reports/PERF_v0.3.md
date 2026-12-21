# spectrair_perf (DSP 0.3.0, AVX2 + FMA kernels; typical: best of 15 passes of 1.0 s, worst case: best of 45 in three runs)

AMD Ryzen 5 3600, Windows 11, with other programs running: they can only add time, so the best pass is kept.
Worst case since v0.3: also the reference match with all of its 29 bells at work.

## Typical: stereo, linked analysis, control + air + harmonics, no sidechain

| Quality | fs (Hz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%) |
|---|---|---|---|---|---|---|
| Eco | 44100 | 512 | 1060 | 333.0 | 359.9 | 1.97 |
| Eco | 48000 | 512 | 1060 | 136.0 | 386.4 | 2.16 |
| Eco | 96000 | 512 | 2084 | 129.1 | 462.4 | 3.61 |
| Low Latency | 44100 | 512 | 292 | 522.6 | 570.1 | 4.53 |
| Low Latency | 48000 | 512 | 292 | 500.2 | 564.3 | 4.68 |
| Low Latency | 96000 | 512 | 548 | 297.2 | 560.0 | 7.15 |
| Balanced | 44100 | 512 | 2116 | 442.6 | 475.5 | 3.84 |
| Balanced | 48000 | 512 | 2116 | 424.0 | 462.5 | 3.89 |
| Balanced | 96000 | 512 | 4164 | 188.0 | 632.7 | 6.51 |
| High Quality | 44100 | 512 | 2116 | 639.0 | 682.0 | 5.48 |
| High Quality | 48000 | 512 | 2116 | 618.1 | 653.2 | 5.72 |
| High Quality | 96000 | 512 | 4164 | 468.9 | 631.5 | 9.44 |
| Ultra | 44100 | 512 | 4164 | 698.7 | 749.8 | 6.06 |
| Ultra | 48000 | 512 | 4164 | 665.6 | 722.8 | 6.09 |
| Ultra | 96000 | 512 | 8260 | 913.7 | 1352.3 | 10.92 |
| Zero Latency | 44100 | 512 | 0 | 571.4 | 616.0 | 4.95 |
| Zero Latency | 48000 | 512 | 0 | 546.7 | 598.2 | 5.08 |
| Zero Latency | 96000 | 512 | 0 | 613.2 | 743.4 | 8.58 |

## Worst case: stereo, 50 % link (three analyses), unmasking sidechain, every module, all bands, limiter, gain match

| Quality | fs (Hz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%) |
|---|---|---|---|---|---|---|
| Eco | 44100 | 512 | 1142 | 827.7 | 871.8 | 5.32 |
| Eco | 48000 | 512 | 1148 | 524.0 | 877.3 | 5.75 |
| Eco | 96000 | 512 | 2244 | 413.8 | 1119.0 | 10.44 |
| Low Latency | 44100 | 512 | 374 | 1100.6 | 1296.7 | 9.62 |
| Low Latency | 48000 | 512 | 380 | 1059.2 | 1208.6 | 9.94 |
| Low Latency | 96000 | 512 | 708 | 937.8 | 1040.3 | 16.01 |
| Balanced | 44100 | 512 | 2198 | 1185.4 | 1225.4 | 10.23 |
| Balanced | 48000 | 512 | 2204 | 1104.7 | 1200.0 | 9.96 |
| Balanced | 96000 | 512 | 4324 | 429.0 | 1661.5 | 17.37 |
| High Quality | 44100 | 512 | 2198 | 1727.8 | 1815.1 | 14.61 |
| High Quality | 48000 | 512 | 2204 | 1683.1 | 1891.4 | 15.44 |
| High Quality | 96000 | 512 | 4324 | 1313.2 | 1610.8 | 24.85 |
| Ultra | 44100 | 512 | 4246 | 1938.7 | 2179.4 | 16.88 |
| Ultra | 48000 | 512 | 4252 | 1825.5 | 2087.1 | 16.55 |
| Ultra | 96000 | 512 | 8420 | 484.0 | 2967.6 | 28.28 |
| Zero Latency | 44100 | 512 | 82 | 1504.9 | 1889.9 | 13.15 |
| Zero Latency | 48000 | 512 | 88 | 1460.1 | 1679.4 | 13.58 |
| Zero Latency | 96000 | 512 | 160 | 1573.9 | 2176.6 | 24.48 |

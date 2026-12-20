# spectrair_perf (DSP 0.1.0)

## Typical: stereo, linked analysis, control + air + harmonics, no sidechain

| Quality | fs (Hz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%) |
|---|---|---|---|---|---|---|
| Eco | 44100 | 512 | 1054 | 645.0 | 976.5 | 5.39 |
| Eco | 48000 | 512 | 1054 | 616.1 | 854.0 | 5.56 |
| Eco | 96000 | 512 | 2078 | 599.4 | 1169.8 | 12.08 |
| Low Latency | 44100 | 512 | 286 | 747.3 | 1015.1 | 6.17 |
| Low Latency | 48000 | 512 | 286 | 766.4 | 1074.8 | 6.90 |
| Low Latency | 96000 | 512 | 542 | 740.5 | 1042.6 | 13.18 |
| Balanced | 44100 | 512 | 2078 | 951.2 | 1214.0 | 7.83 |
| Balanced | 48000 | 512 | 2078 | 949.7 | 1281.9 | 8.62 |
| Balanced | 96000 | 512 | 4126 | 1058.9 | 1787.8 | 17.30 |
| High Quality | 44100 | 512 | 2078 | 1451.1 | 1828.0 | 12.08 |
| High Quality | 48000 | 512 | 2078 | 1421.2 | 1754.8 | 12.95 |
| High Quality | 96000 | 512 | 4126 | 1497.6 | 2371.3 | 27.84 |
| Ultra | 44100 | 512 | 4126 | 1961.4 | 2426.5 | 16.56 |
| Ultra | 48000 | 512 | 4126 | 1875.1 | 2381.0 | 17.19 |
| Ultra | 96000 | 512 | 8222 | 2901.8 | 5093.4 | 39.07 |

## Worst case: stereo, 50 %% link (three analyses), unmasking sidechain, every module, gain match

| Quality | fs (Hz) | block | latency (samples) | median per block (us) | p99 per block (us) | real-time load (%) |
|---|---|---|---|---|---|---|
| Eco | 44100 | 512 | 1054 | 927.5 | 1129.1 | 7.68 |
| Eco | 48000 | 512 | 1054 | 916.5 | 1236.0 | 8.44 |
| Eco | 96000 | 512 | 2078 | 861.8 | 1576.8 | 16.09 |
| Low Latency | 44100 | 512 | 286 | 1168.2 | 1512.2 | 9.84 |
| Low Latency | 48000 | 512 | 286 | 1155.4 | 1531.8 | 10.43 |
| Low Latency | 96000 | 512 | 542 | 1052.5 | 1362.6 | 18.97 |
| Balanced | 44100 | 512 | 2078 | 1751.1 | 2124.3 | 14.78 |
| Balanced | 48000 | 512 | 2078 | 1620.5 | 2065.2 | 14.71 |
| Balanced | 96000 | 512 | 4126 | 1661.9 | 2877.7 | 25.64 |
| High Quality | 44100 | 512 | 2078 | 2848.4 | 3444.8 | 23.96 |
| High Quality | 48000 | 512 | 2078 | 2638.5 | 3238.8 | 24.25 |
| High Quality | 96000 | 512 | 4126 | 2288.6 | 2829.9 | 41.87 |
| Ultra | 44100 | 512 | 4126 | 4229.4 | 5068.9 | 36.07 |
| Ultra | 48000 | 512 | 4126 | 3774.8 | 4549.8 | 35.06 |
| Ultra | 96000 | 512 | 8222 | 4724.8 | 6991.4 | 60.37 |

Measured on the development machine (one core, Release build), while other builds were running: treat the numbers as indicative. The typical case is the default way of working; the worst case adds per-channel analyses (link below 100 %), the sidechain analysis and gain match.

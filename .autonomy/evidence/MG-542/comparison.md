# MG-542 baseline: run 1 vs run 2 (same build, same host, back to back)

Host: Intel(R) Core(TM) i9-14900K, 32 logical processors, 63.7 GiB, Windows 11 Version 26H2 kernel 10.0.26300; MSVC 195136260, Qt 6.11.1, Release, platform windows, revision 70cd6429+mg542-wip.

- run 1: 2026-12-01T08:08:56Z, CPU load before 0.96, after 1.00, loaded_host True
- run 2: 2026-12-01T08:09:17Z, CPU load before 0.58, after 0.43, loaded_host True

Both runs were taken while other agents' builds were using this machine (load column); they are labelled loaded host where the threshold was exceeded and are not idle-host numbers.

| Journey | reps | run 1 p50 / p95 / max (ms) | run 2 p50 / p95 / max (ms) | p50 difference | peak working set run 1 / run 2 (MiB) | peak private run 1 / run 2 (MiB) | same output hash |
|---|---:|---|---|---:|---|---|---|
| paint | 30 | 8.070 / 11.097 / 13.118 | 14.032 / 19.369 / 27.669 | +73.9% | 43.0 / 43.0 | 13.8 / 13.9 | yes |
| edit | 30 | 88.886 / 190.739 / 199.835 | 82.134 / 229.411 / 410.786 | -7.6% | 55.0 / 55.1 | 23.7 / 23.7 | yes |
| save | 30 | 6.138 / 15.713 / 21.191 | 4.530 / 5.502 / 5.787 | -26.2% | 38.7 / 38.6 | 21.4 / 21.2 | yes |
| open | 30 | 107.084 / 642.401 / 899.127 | 64.081 / 72.438 / 82.929 | -40.2% | 36.8 / 37.0 | 19.5 / 19.6 | yes |
| generate | 30 | 12.321 / 18.172 / 24.563 | 11.909 / 13.161 / 13.297 | -3.3% | 29.2 / 29.3 | 12.8 / 13.0 | yes |
| playback | 30 | 20.536 / 37.216 / 55.790 | 9.152 / 10.260 / 11.508 | -55.4% | 23.4 / 23.4 | 8.1 / 8.1 | yes |

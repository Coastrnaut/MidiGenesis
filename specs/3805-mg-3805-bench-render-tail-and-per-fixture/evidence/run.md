# Run of 2026-12-21 13:10 EST

`ctest --preset agent-ninja-release -V -R "backlog.cap_0315.ac0[67]_"`: both passed (2.0 s and 0.6 s). Release, Windows x64,
builds of other agents running (100% CPU load read shortly after). All runs count; no time is judged.

| number | run 1 | run 2 |
|---|---|---|
| tail heard above -60 dBFS (1000 ms rendered) | 792.29 ms | 792.29 ms |
| old song silent, p95 of 10 claims | 48.30 ms | 32.87 ms |
| new song audible, p95 of 10 claims | 50.84 ms | 43.44 ms |

No claim came after the render's end, and the old song gave 0 frames after a claim.

| fixture | notes | edit median, ms | export median, ms |
|---|---|---|---|
| 8x1 | 64 | 0.019 | 0.274 |
| 8x2 | 112 | 0.032 | 0.345 |
| 16x1 | 128 | 0.033 | 0.417 |
| 16x2 | 224 | 0.059 | 0.649 |
| 128x8 | 8998 | 2.905 | 37.384 |

The new parts take about 8 s of a default `bench run`, which took 102 s on the loaded machine.

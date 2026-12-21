# Run of 2026-12-21 13:11 EST

`ctest --preset agent-ninja-release -V -R backlog.cap_0315.ac02_input_to_frame_latency`: passed, 12.5 s. Release, offscreen
platform, Windows x64, builds of other agents running (100% CPU load read shortly after). All samples count; none was dropped.

Without a known wait, ms:

| condition | input | input to frame p50 | p95 | max | paint p95 | samples |
|---|---|---|---|---|---|---|
| idle | press | 1.01 | 1.35 | 1.35 | 1.11 | 4 |
| idle | drag | 1.00 | 2.98 | 8.74 | 2.75 | 20 |
| during render | press | 1.01 | 1.71 | 1.71 | 1.59 | 4 |
| during render | drag | 1.17 | 1.65 | 2.41 | 1.49 | 20 |
| after zoom | press | 0.85 | 0.98 | 0.98 | 0.85 | 4 |
| after zoom | drag | 0.92 | 1.20 | 1.43 | 1.04 | 20 |

With a known wait of 40 ms before the roll handles each input, p50 rose to 46.60..57.39 ms while paint p95 stayed at
1.42..6.18 ms: the time outside painting is counted, and paint is not the latency.

Limits: the offscreen platform has no compositor and no display, so the time until light leaves the screen comes on top.
Press rows hold 4 samples, so their p95 equals their max.

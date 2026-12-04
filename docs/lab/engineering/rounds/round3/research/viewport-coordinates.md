# Research notes: MG-408 Viewport coordinates

Sources: S420, S424, S425, S428 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S425 Goldberg 1991 | Floating point rounds most results; simple decimals are inexact; absolute spacing grows with magnitude; computed equality is unreliable | Integer ticks and pixels with a rational zoom make the mapping and its inverse exact at any song length | Double pixels-per-tick (the legacy editor uses 0.1) | Round trips against an independent quotient/remainder oracle near 0 and near 2^40 |
| S420 Qt QPainter | Raster coordinates beyond about ±2^15 are not guaranteed | Absolute pixels stay int64 internally; only small viewport-relative values reach Qt | World transforms with tick coordinates | Guard-band assertions on every draw-list coordinate |
| S424 Qt coordinate system | Logical coordinates go through window/viewport/world transforms; QRect edge conventions | No world transform; half-open integer rects | QTransform scaling | Draw list and hit tests share one rect function |
| S428 Qt High DPI | Device-independent pixels; fractional device pixel ratios on Windows | Musical mapping in device-independent pixels; ratio applied only by QPainter | Mapping in physical pixels | Mapping API has no DPI input |

## Limits

- No display or DPI hardware was tested; DPI independence follows from the API having no DPI input.
- The TimeMap bar index is a 32-bit int; grids are skipped and flagged where a bar index could overflow (judged by the song's shortest bar; a 4/4 song keeps its grid up to 2^40).

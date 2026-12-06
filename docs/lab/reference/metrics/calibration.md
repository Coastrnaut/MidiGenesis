# Metric calibration (MG-273, `mg.calibration.v1`)

API: `include/midigenesis/analysis/calibration.h` (Qt-free). Report: `metric_tool calibrate` (JSON).
Independent oracle: `mg_oracle_stats check calibration` (`tests/oracles/stats/`, C++ since MG-863; CTest `oracle.metric_calibration`).

## What the reference material is (and is not)

The built-in reference set (`syntheticCalibrationSet()`) is **original synthetic material** written for this
project by fixed rules in `src/analysis/calibration.cpp`: three styles (`common_practice`, `pop_rock`,
`electronic`), twelve 8-bar pieces each (variants 0..11 vary tonic, progression, melody/rhythm pattern, tempo and
arrangement entry). Every piece carries the provenance label "synthetic original fixture (MG-273); ... not a
corpus; no copied music; no human ratings".

Consequences, stated plainly:

- Bands describe these synthetic pieces, i.e. the project's own explicit stylistic assumptions made measurable.
  They are **not** statistics of real-world genres and say nothing about quality or listener preference.
- No human ratings or listening data are used. Human evidence for the evaluation protocol
  (`docs/lab/engineering/protocol/human-evidence.json`) is pending and remains pending.
- The protocol's sealed held-out prompt set (`docs/lab/engineering/protocol/prompts/holdout.json`) is never read.
- Callers can calibrate on any other labelled admissible set (`calibrateMetrics(refs)`).

## Method

- **Split before fitting**: variant % 4 == 3 is held-out (3 pieces per style), the rest calibration (9 per style).
  Bands are fitted on calibration values only; changing a held-out piece cannot move a band (test
  `heldOutDoesNotMoveBands`).
- **Metrics**: all symbolic registered metrics (the registry minus the 7 audio preview descriptors: 103 of 110 when
  the summary below was measured, 111 of 118 now). Audio descriptors are render-level and listed as `not_calibrated`.
- **Distribution** per (style, metric) over known calibration values: counts, min, max, mean, q10, q25, q50, q75,
  q90 (Hyndman and Fan 1996 definition 7, register S110). Unknown values are excluded and counted, never zero.
- **Band** = [q10 - 0.02, q90 + 0.02] clamped to 0..1; fewer than 5 known values -> `insufficient` (no band;
  interpretation falls back to the MG-261 advisory range, which is unchanged).
- **Confidence** = (known / total) x min(1, known / 30) x mean metric confidence. With 9 calibration pieces it
  is at most 0.3: small synthetic samples cannot support confident targets.
- **Held-out coverage** = held-out known values inside the band / held-out known values, per target and pooled.
- **Calibrated fit** (`calibratedFit`) = 1 inside the band, else max(0, 1 - d / max(0.1, band width)): a two-sided
  distance to the band. There is no maximize-everything objective: the all-maximum vector fits worse than the
  median vector for every style (test `maximumVectorFitsWorse`).
- **Sensitivity sweeps** (`sensitivitySweep`): transpose +k semitones, tempo x (1 + 0.1k), velocity x (1 - 0.06k),
  thinning (drop notes with per-track index i % 8 < k; for k >= 8 every note is dropped and values become unknown).
  Each metric is classified invariant (< 1e-9 change), sensitive, or unknown.

## Measured summary (built-in set, `metric_tool calibrate`, Debug build, 2026-11-30)

| style | targets | sufficient | band ends below 1.0 | held-out inside / known |
|---|---|---|---|---|
| common_practice | 103 | 95 | 81 | 269 / 285 |
| electronic | 103 | 95 | 78 | 271 / 283 |
| pop_rock | 103 | 94 | 82 | 267 / 280 |

Pooled held-out coverage: 0.952 (stated expectation in the test: >= 0.5). Maximum target confidence: 0.3.
Insufficient targets (25) are mostly section/arc metrics that need three or more sections or phrase rests the
8-bar references do not have (for example `longform.energy_arc_fit`, `tension.curve_correlation`,
`form.phrase_length_entropy`). Built-in calibration plus all tests run in about 2 s in Debug.

Limitation: the held-out pieces are produced by the same rules as the calibration pieces, so high coverage shows
that bands generalise across variants of the same construction, not to other music. External validity requires an
admissible external reference set and, for preference claims, real human evidence; neither exists yet.

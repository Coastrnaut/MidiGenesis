# Data model: the `chart_v2` block

Present only when the `original` input is given. Values are numbers or the string `"unknown"`.

- `version`: `"mg.chart.v2/1"`; `definition_sha256`: hex of the frozen definition; `status`: `"candidate"` (v1 official).
- `role`: `value`, `pairs` (rows: `a`, `b` lane codes, `o_distance`, `c_distance` or `"missing"`, `credit`),
  `missing_lanes`, `extra_lanes`.
- `velocity`: `value`, `eligible` (count), `lanes` (rows: `lane`, `o_p5`, `o_p95`, `c_p5`, `c_p95` or `"unknown"`,
  `c_notes`, `credit`, `pinned_127`, `below_band`, `above_band`), `separate` (rows: `lane`, `side` `"original"` or
  `"candidate"`, `reason` `"sparse"` or `"zero_span"` or `"missing"`, `notes`).
- `harmonic_overlap`: `diagnostic: true`, `scored: false`, `pairs` (rows: `a`, `b`, `original`, `candidate`, each a
  clash-free share or `"unknown"`), `original`, `candidate` (means over known pairs or `"unknown"`).
- `composite`: `name` `"C_W v2"`, `weights`, `coverage`, `excluded`, `value`.
- `versus_v1`: rows for `arrangement.role_separation`, `expression.velocity_range`, `composite`: `v1`, `v2`, `delta`
  (`"unknown"` when either side is unknown).

Validation: O must be a readable chart of the call's dialect within the candidate's caps; otherwise the call fails with
`chart.analysis.original` (or the reader's error), and no report is returned.

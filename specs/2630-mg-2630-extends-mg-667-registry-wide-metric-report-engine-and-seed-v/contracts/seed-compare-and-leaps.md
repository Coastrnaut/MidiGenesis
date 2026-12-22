# Contract: seed-aware comparison, sample statement, per-leap report (MG-2630)

Command family `mg.studio.cli/1` (R6-061, docs/cli/studio-cli.md). Offline, writes nothing, 0 USD. Exit codes are the
existing studio codes only (usage 2, I/O 3, parse 4, validation 5).

## `studio analyze seeds-compare --spec A --against B --n N [--json]`
- Its own command row (the MG-667 row `analyze seeds` and its schemas are not touched). Params schema (closed):
  `branch`, `n` and `spec` exactly as `analyze seeds`, plus `"against": {"type": "string", "minLength": 1,
  "maxLength": 4096, "description": "second MGL plan to compare with --spec over the same seeds"}`; `required`
  `["against", "n", "spec"]`; a missing `against` is `studio.usage.params` (2).
- `against` that is not MGL: `studio.usage.spec_format` (2); unreadable: 3; does not compile: 5. Nothing partial.
- Result:
  `{schema: "mg.analyze_seeds.compare.v1", interpretation: "diagnostic, not quality", spec: {file, sha256},
  against: {file, sha256}, seeds: [1..N], realisations: {spec: [{seed, score_hash}], against: [{seed, score_hash}]},
  bootstrap: {seed, resamples, level, quantile, statistic: "mean; difference of means (against - spec), independent
  resampling"}, registry_size, metric_count, sample: {per_side: [N, N], seed_spread: true, interval: true, note},
  metrics: [{id, family, kind, evidence_status, spec: {known, unknown, mean, sd, ci_low, ci_high}, against: {...},
  difference, difference_low, difference_high, unknown_any}]}`. Absent numbers are `null`, never 0. `unknown_any` is true
  when either side is unknown for every seed.

## Sample statement (all listed comparison reports)
`sample: {per_side: [int...], seed_spread: bool, interval: bool, note: string}`.
- `evaluate.compare` (MCP): `per_side: [1, 1]`, `seed_spread: false`, `interval: false`, note "one sample per side: no
  seed spread or interval; use studio analyze seeds-compare for seed-aware comparison". Output schema gains `sample`
  (object, required keys per_side, seed_spread, interval, note) but `required` of the result stays as it was.
- durable-critique role tool `evaluate_compare`: the same object in its tool result.
- MG-502: `orch::comparisonSample(const MetricComparison&)` returns `per_side` = 1 per column; not in `toJson()`, not in
  the fingerprint.

## `studio analyze leaps [--input FILE | --project DIR [--branch B]] [--json]`
- Reads the song envelope like other `studio analyze` rows; side effect `read`.
- Result: `{schema: "mg.leap_report.v1", interpretation: "diagnostic, not quality", reason?, leaps_total,
  leaps_listed, leaps: [{index, position, interval, direction, recovery: {qualified, answered, step}, gap_fill:
  {qualified, answered, step}}], rules: [{metric: "melody.leap_recovery" | "interval.gap_fill", leaps, qualified,
  coverage, answered, answered_at_once, answered_late, share, unknown, reason?}]}`. `step` is an integer or `null`; `coverage` and
  `share` are `null` with `reason` "no leaps" when there are none; a rule with `unknown: true` carries its registered
  metric's reason; with no melody line the top-level `reason` is set and `leaps` is empty.
- Examples (catalog): `studio analyze leaps --input {song} --json` exit 0.

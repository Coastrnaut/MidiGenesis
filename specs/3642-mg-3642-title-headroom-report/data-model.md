# Data model: MG-3642

- **Inputs**: `original` (MG Chart text), `current` (MG Chart text), `dialect` (industrial|funk), `weights` (profile name),
  `lead_lane` (optional lane code; reported as the code or `auto`), `witnesses` (0..32 of {`id` 1-80 chars unique, `source` MG Chart text, `verdict`
  optional object `mg.accept.verdict/1`}).
- **Guard result**: `guard` (RG7|HD1|pcset30|bass_line|legato|held_ratio|E1), `status` (pass|fail|unknown), `lanes`
  (array, fail only), `reason` (unknown only: no_verdict | verdict_error | verdict_unbound | verdict_mismatch |
  section_missing | entropy_unknown).
- **Witness row**: `id`, `sha256`, `chart` (number|unknown), `chart_v2` (number|unknown), `verdict` (string|none),
  `rules_stamp` (string|none), `guards` (7 guard results, fixed order), `guard_passing` (bool).
- **Term row**: `term`, `weight_share`, `current` {`value`, `score`} or unknown, `current_points`, `missing_points`,
  `best` {`score`, `witness`} or none, `gain_to_best_points` (number|none), `alone_needed_score` (number|unknown),
  `reachable_alone` (bool|unknown), `where` {`lanes`, `pairs`, `bars`}.
- **Slice list**: `not_applicable`, or {`below_full` count, `rows` up to 5 of {`lane`|`pair` [a, b]|`bar`, `score`,
  `notes`}}.
- **Report** `mg.chart.headroom/1`: `schema`, `dialect`, `weights`, `lead_lane`, `interpretation`, `guard_rules`,
  `original` {sha256, chart}, `current` {sha256, chart, chart_v2, coverage, excluded}, `goal` {threshold 0.9,
  needed_points}, `status` (feasible|infeasible|no_witness), `blocking_guard` (string|none), `blocked_by` {guard: count},
  `best_witness` {id, chart, chart_v2, above_goal} or none, `mixed_bound` {value, note} or none, `terms`, `witnesses`.

State: none (each call is independent; nothing is stored).

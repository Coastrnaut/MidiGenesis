# Data model: MG-3642 (revision 2)

- **Inputs**: `original` (MG Chart text), `current` (MG Chart text), `parent` (optional MG Chart text), `dialect`
  (industrial|funk), `weights` (profile name), `lead_lane` (optional lane code; reported as the code or `auto`),
  `witnesses` (0..32 of {`id` 1-80 chars unique, `source` MG Chart text, `verdict` optional object
  `mg.accept.verdict/1`, or its JSON text: the MCP tool takes the text because MCP inputs are closed objects}).
- **Guard result**: `guard` (RG7|HD1|pcset30|bass_line|legato|held_ratio|E1|silent_140|length_141|terms_equal_O|stamp|
  acceptance), `status` (pass|fail|unknown), `lanes` (fail, or unknown with lanes), `reason` (unknown only:
  no_verdict | verdict_error | verdict_unbound | verdict_mismatch | section_missing | lanes_missing | entropy_unknown |
  receipt_missing | stamp_mismatch | rule_hashes_missing | verdict_pending | verdict_inconclusive), and the guard's
  numbers: RG7 `numbers` {lane: {o_min, o_max, envelope [lo, hi], o_median, cand_median, shift, median_slack, out,
  total}}; HD1 {lane: {same_interval, same_interval_share, slack}}; pcset30 {lane: {new_pc, new_pc_share, slack}};
  bass_line {lane: {lowest, changed}}; legato {lane: {longer_than_o, largest_stretch}}; held_ratio {lane: {ratio,
  slack}}; E1 {o, value, slack, verdict_e1 (carried block or none), flags}; silent_140 {silent_new, unknown_new,
  unresolved_new} or "not measured"; length_141 {below}; terms_equal_O {missing_terms, extra_terms, lead, o_lead};
  stamp {stamp, expected}; acceptance {verdict, other_causes}.
- **E1 row** (current, parent, witness): `o`, `value`, `slack` = 0.2 - (o - value) (number|unknown).
- **Population**: {`label` fixed|in_place|changed, `era`, `lanes` {lane: {notes, ref_notes, onsets, ref_onsets, added,
  removed}}, `lead_moving_intervals`, `ref_lead_moving_intervals`}; witnesses have `vs_O` and `vs_current`, the current
  chart has `vs_O`; `lane_counts` (verdict, carried) or none.
- **Witness row**: `id`, `sha256`, `chart`, `chart_v2`, `verdict` (string|none), `rules_stamp` (string|none), `guards`
  (12, fixed order), `passing` (bool), `first_unresolved_guard` (string|none), `e1`, `population`.
- **Term row**: `term`, `weight_share`, `current` {`value`, `score`} or unknown, `current_points`, `missing_points`,
  `best` {`score`, `witness`} or none, `gain_to_best_points`, `alone` {`bound_class` conditional, `assumptions`,
  `needed_score`, `reachable`}, `where` {`lanes`, `pairs`, `bars`} or none.
- **Ceiling**: {`id`, `bound_class` conditional, `assumptions` {frozen_terms, fixed_population, fixed_timing, guards},
  `value`}.
- **Report** `mg.chart.headroom/1`: `schema`, `use`, `dialect`, `weights`, `lead_lane`, `interpretation`,
  `chart_v2_assumptions`, `guard_rules` {order, e1_limit, goal, stamp}, `original` {sha256, chart}, `parent` {given, sha256,
  chart, e1} ({given: false} when none), `current` {sha256, chart, chart_v2, coverage, excluded, e1, population}, `goal` {threshold 0.9,
  needed_points}, `status`, `status_basis` heuristic, `proven_bound` {value none, reason}, `top_unresolved_guard`,
  `blocked_by` {guard: count}, `best_witness` {found, id, chart, chart_v2, raw_v1_above_0_90, gap_from_best_points, gain_vs_O,
  gain_vs_O_above_1e-9, gain_vs_parent, gain_vs_parent_above_1e-9} ({found: false} when none: MCP output types are fixed), `ceilings`, `terms`, `witnesses`.

State: none (each call is independent; nothing is stored).

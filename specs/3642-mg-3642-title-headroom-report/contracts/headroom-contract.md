# Contract: chart headroom (MG-3642)

## Surfaces
- CLI: `midigenesis_ws studio chart headroom <current.mgchart> --original O.mgchart --dialect industrial|funk
  --weights PROFILE [--lead-lane CODE] [--parent FILE] [--witness FILE]... [--verdict FILE]... --json`. Exit 0 with the report; 2 usage
  (`studio.usage.chart`), 3 unreadable file (`studio.io.chart`), 7 holdout path (`studio.refused.chart.holdout_path`).
  Witness id = file name without folder. Each verdict file is attached to the witness whose text SHA-256 equals its
  `hashes.final.source`; a verdict matching no witness, an unreadable or non-object verdict, or two witnesses with the
  same file name is `studio.usage.chart`.
- MCP: tool `chart.headroom`, read-only (`mgl.read`), inputs `original`, `current`, `parent`, `dialect`, `weights`, `lead_lane`,
  `witnesses` [{`id`, `source`, `verdict` (the verdict's JSON text, at most 1 MiB)}], all inline. Errors are `chart.headroom.*` or `chart.analysis.*` codes.
- Parity: the same inputs give the same `result` byte for byte.

## Core refusals
`chart.headroom.weights` (no profile), `chart.headroom.witnesses` (not an array, more than 32, an id empty, over 80
characters or repeated, a source missing, a verdict not an object), plus every `chart.analysis.*` refusal of reading O,
the current chart or a witness, and `score.unknown_profile`.

## Guards (fixed order)
| guard | read from | pass / fail / unknown |
|---|---|---|
| RG7 | `register.flagged`, `register.lanes`, `register.missing_lanes` | fail when flagged non-empty; unknown `lanes_missing` |
| HD1, pcset30, bass_line | `harmony_drift.rules.<name>.lanes`, `harmony_drift.lanes`, `.bass_line`, `.missing_lanes` | fail when lanes non-empty |
| legato, held_ratio | `legato.rules.<name>.lanes`, `legato.lanes`, `.missing_lanes` | fail when lanes non-empty |
| E1 | computed: O and chart `melody.interval_entropy`; verdict `e1` carried | fail when slack 0.2 - (O - x) < 0 |
| silent_140 | `silent` | pass when measured with 0 new silent/unknown/unresolved; fail on new silent; else unknown `receipt_missing` |
| length_141 | `lengths.below` | pass when 0; else unknown `receipt_missing` |
| terms_equal_O | computed: known metric terms and lead lane vs O | fail with the differing terms |
| stamp | `rules_stamp`, `rule_hashes` | pass only for `128-142+RG7+HD1+E1` with rule_hashes; else unknown |
| acceptance | `verdict`, `causes` | pass for `strict pass` or `retained reference` with only CHART/gain causes; `pending`/`inconclusive` unknown; other causes fail |

Verdict-read guards are `unknown` with `no_verdict`, `verdict_error`, `verdict_unbound` or `verdict_mismatch` when the
verdict is absent or not bound to the witness; a missing section is `section_missing`.

## Output
`mg.chart.headroom/1` as in data-model.md. Points are CHART x 100. `goal.threshold` is 0.9; `raw_v1_above_0_90` only
when the CHART is strictly above 0.9 (accept.py rule). `needed_points` = max(0, 90 - 100 x current). Per term:
`current_points` = 100 w s / W_known, `missing_points` = 100 w (1 - s) / W_known, `gain_to_best_points` =
100 w (best - s) / W_known, `alone.needed_score` = s + needed_points x W_known / (100 w), `alone.reachable` = needed <= 1.
`best_witness` is the passing witness with the highest v1 CHART (first in input order on ties); `gap_from_best_points` =
max(0, 90 - 100 x its CHART); gains are CHART differences against O and the parent, tested > 1e-9.
`ceil_frozen5` = (sum over known weighted terms of w x (s if frozen else 1)) / W_known. No value combines different
witnesses. `status_basis` is `heuristic`; `proven_bound.value` is `none`. `use` is "triage only; F19 decides credit".
The report never writes, never changes a score, and its `interpretation` says so.

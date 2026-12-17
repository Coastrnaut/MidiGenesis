# Contract: chart headroom (MG-3642)

## Surfaces
- CLI: `midigenesis_ws studio chart headroom <current.mgchart> --original O.mgchart --dialect industrial|funk
  --weights PROFILE [--lead-lane CODE] [--witness FILE]... [--verdict FILE]... --json`. Exit 0 with the report; 2 usage
  (`studio.usage.chart`), 3 unreadable file (`studio.io.chart`), 7 holdout path (`studio.refused.chart.holdout_path`).
  Witness id = file name without folder. Each verdict file is attached to the witness whose text SHA-256 equals its
  `hashes.final.source`; a verdict matching no witness, an unreadable or non-object verdict, or two witnesses with the
  same file name is `studio.usage.chart`.
- MCP: tool `chart.headroom`, read-only (`mgl.read`), inputs `original`, `current`, `dialect`, `weights`, `lead_lane`,
  `witnesses` [{`id`, `source`, `verdict`}], all inline. Errors are `chart.headroom.*` or `chart.analysis.*` codes.
- Parity: the same inputs give the same `result` byte for byte.

## Core refusals
`chart.headroom.weights` (no profile), `chart.headroom.witnesses` (not an array, more than 32, an id empty, over 80
characters or repeated, a source missing, a verdict not an object), plus every `chart.analysis.*` refusal of reading O,
the current chart or a witness, and `score.unknown_profile`.

## Guards (fixed order)
| guard | read from | fail when |
|---|---|---|
| RG7 | `register.flagged` | non-empty |
| HD1, pcset30, bass_line | `harmony_drift.rules.<name>.lanes` | non-empty |
| legato, held_ratio | `legato.rules.<name>.lanes` | non-empty |
| E1 | computed: O and witness `melody.interval_entropy` | O - witness > 0.2 |

Verdict-guard `unknown` reasons: `no_verdict`, `verdict_error` (verdict "error"), `verdict_unbound` (no
`hashes.final.source`), `verdict_mismatch` (hash differs), `section_missing`. E1 `unknown` reason: `entropy_unknown`.

## Output
`mg.chart.headroom/1` as in data-model.md. Points are CHART x 100. `goal.threshold` is 0.9 and a witness is
`above_goal` only when its CHART is strictly above 0.9 (accept.py rule). `needed_points` = max(0, 90 - 100 x current).
Per term: `current_points` = 100 w s / W_known, `missing_points` = 100 w (1 - s) / W_known, `gain_to_best_points` =
100 w (best - s) / W_known, `alone_needed_score` = s + needed_points x W_known / (100 w), `reachable_alone` =
`alone_needed_score` <= 1. The mixed bound is the v1 composite with each term at its best guard-passing score where one
exists (current score otherwise), over the same known set.
The report never writes, never changes a score, and its `interpretation` says so.

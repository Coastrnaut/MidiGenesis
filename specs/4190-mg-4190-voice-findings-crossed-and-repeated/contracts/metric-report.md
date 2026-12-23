# Contract: metric reading output (studio theory check)

`midigenesis_ws studio theory check --input SONG --rules <metric.voice.*> --json`: `families.metric` is the
`mg.theory.metric_report/1` object:

- `findings`: as today, only real findings.
- `counted` (only when non-empty, after `findings`): objects with `schema` `mg.theory.metric_counted/1`, `rule_id`,
  `metric`, `tracks`, `voices`, `bar`, `beat`, `tick`, `mark` (`crossed_parts` | `repeated_then_resolved` | `repeated`),
  `evidence` (as a finding's).
- `observations`: unchanged.

Rule outcome: `findings` when the rule has at least one finding, else `clean` (counted places do not count).

Text output: unchanged form (the `ok` line, then the result document), so the counted places appear in it.

Exit codes unchanged.

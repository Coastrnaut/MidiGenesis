# Data model: MG-1376

## CostSum (JSON: usd_eq, attempts, at_most, attempts_at_worst, at_least, attempts_unknown)
- The sum of the known costs, the number of attempts, of those at the worst case and of those with no figure at all.
  at_most is true with an attempt at the worst case, at_least with an unknown one. A run has one worst case or none, so they
  never stand together.

## AcceptedSong
- cell, title, retries (attempts - 1), song (CostSum of all its attempts), accepted_attempt (CostSum of the last one),
  joined_not_accepted

## AcceptedCostReport (`mg.factory.accepted_cost/1`)
- run (folder name), unit, mock, accepted_by (`delivered` | `picks`), still_going, cells, accepted, total, discards (with cells),
  fallbacks, per_accepted_song (null when none is accepted), joined_not_accepted [cell], songs, errors [{cell, code, message}]
- Rules: sums without rounding, printed with 6 decimals; a mock run has every cost 0 and no fallbacks; mock and real attempts in
  one folder are refused (`factory.accepted_cost_mixed`).

## Error codes
- `factory.run` (no run.json or unreadable), `factory.accepted_cost_mixed`, `factory.picks_missing` /
  `factory.picks_schema` (from readPicks, with `--picks`), `factory.accepted_cost_pick_undelivered` (error line, not fatal).

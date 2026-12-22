# Data model: MG-1376

## AttemptCost
- cell (int), attempt (int), state (string from the record; "unreadable" when the record cannot be read; "sending" when
  no end), route_match (bool, default true when the field is absent), mock (bool)
- cost (optional double USD-eq), basis: `reported` | `worst_case` | `unknown`

## AcceptedSongRow
- cell, title, attempts (count), retries (attempts - 1), song_cost (sum of all its attempts' known costs),
  accepted_attempt (the latest, replied), accepted_attempt_cost, basis (`reported` when every attempt is reported,
  `worst_case` when any is at the worst case), at_least (true when any attempt is unknown)

## AcceptedCostReport (`mg.factory.accepted_cost/1`)
- run (folder name), mock (bool), accepted_by (`delivered` | `picks`), accepted (count), attempts (count),
  total (USD-eq), discards {cells, attempts, cost}, fallbacks {attempts, cost}, per_accepted_song (total / accepted, or
  null with `"none"` printed), at_least (bool), songs [AcceptedSongRow], errors [{cell, code, message}]
- Rules: sums in double without rounding, printed with 6 decimals; unknown never adds 0 silently, it sets at_least;
  mock true → every cost 0 (mock records carry no cost); mixed mock and real → `factory.accepted_cost_mixed`.

## Error codes
- `factory.run` (no run.json or unreadable), `factory.accepted_cost_mixed`, `factory.picks_missing` /
  `factory.picks_schema` (from readPicks, with `--picks`), `factory.accepted_cost_pick_undelivered` (error line, not fatal).

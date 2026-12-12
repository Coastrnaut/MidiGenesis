# Data Model: MG-1137

- `auto log` parameters: `run` (integer >= 1, song run) XOR `album_run` (integer >= 1, album run); `trace`,
  `trace_budget`, `census_runs` only with `run`.
- `auto log` result: unchanged members (`run`, `records`, `chain`, optional `trace`, `census`) plus `album_run: true`
  for album runs only (`run` then holds the album run number).
- mg.auto.album_run/1: new `run` (integer >= 1). `log_run`: decision-log index inside the album session.

# Contract: `mg_evidence kit check` scope fields (MG-1130, amends MG-1045 contracts/cli.md)

Usage unchanged: `kit check --base FILE [--output FILE] --locks FILE --out FILE [--case ID] [--tuples]`.

## Computed values

- N_base = base note tuples, all tracks.
- N_scope = base tuples with track = `scope.track` and `scope.start <= onset < scope.end` (0 without scope).
- E_max = N_base + N_scope. R_scope = 0 when the output is valid and every check passes, else N_scope.
- Bars B = (end - start) / bar length, bar length = numerator x 1920 / denominator of the base's first time
  signature (1920 when none).
- Checks read the output tuples of `scope.track` with onset in the scope range; a missing track or invalid output:
  fail.
  - `program`: the output track's first program equals `value` (no program change: fail).
  - `pitch_range`: every such pitch in [min, max].
  - `notes_per_bar`: count x md >= mn x B and count x xd <= xn x B, decimals mn/md, xn/xd.
  - `bar_count`: B equals `value`.
  - `key`: KK key of the notes' pitch-class counts is defined, untied and equals (tonic, mode).

## Reported

`N_base`, `N_scope`, `E_max`, `scope_bars`, `scope_track_present`, `scope_checks_failed`, `scope_checks[{id, kind,
pass}]` (key: `pc_counts`, `key {tonic_pc, mode}` or null, `tied`) and `checks {id: pass|fail}`.

## Refusals (exit 5, `evidence.kit.locks_invalid`)

`N_base` or `N_scope` given; a check with `pass`; unknown kind (chord-at-bar included); missing or wrong-typed target;
`scope` without `track`; a scope range not a whole number of bars; start >= end.

# Data model: MG-1102

## expected.json (`mg.oracle.lock.cases/1`)
- `s6_source`: `{ "path": "docs/lab/research-review-audit/s6-golden-cases.md", "commit": "41942816c", "sha256":
  "9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c" }` (the test refuses another digest).
- `g17_digests`: file name → sha256 for the nine corrupt files (S-6 G17).
- `cases`: list of Case.

## Case
- `id` (G01, G10b, G17_bad_magic, ...), `group` (G01..G22), `base`, `output` (path relative to `tests/oracles`, or
  null for no output), `lock` (list of LockEntry), `scope` (Scope or null), `expect` (map field → value),
  `planted` (`{ "field", "value", "models" }`), `derivation` (S-6 section reference).
- Validation: unknown keys, negative ticks, start ≥ end, an empty track name → exit 5.

## LockEntry
- `track` (string, optional), `start`, `end` (integers, optional, both or neither); at least one of track or range.

## Scope
- `track`, `start`, `end`, `checks`: list of `{ "id", "kind": program|pitch_range|notes_per_bar|bar_count|key, ... }`
  with `value` (program, bar_count), `min`/`max` (pitch_range integers; notes_per_bar decimal strings), or `expect`
  (key label, compared by the test against the theory oracle).

## Result (`mg.oracle.lock.result/1`)
- `flags` (output flags: name, track, tick, division or reason), `output_valid`, `round_trip_ok`, `invalid_reason`.
- `flag_count` (number of invalidating flags: `ppq_not_integral`, `track_id_ambiguous`), `O_list` (sorted output
  tuples in the lock set, as [track, program, pitch, onset, duration, velocity]).
- `L`, `O`, `both`, `lost`, `added`, `P_num`, `P_den`, `P_defined`, `D_lock`.
- `N_base`, `N_scope`, `E_max`, `checks` (id → pass|fail), `R_scope`, `E`, `acceptable` (null when no scope).
- `tempo`: `{ "base": n, "output": m, "changed": bool }`; `pc_counts` (12 integers, key checks only).

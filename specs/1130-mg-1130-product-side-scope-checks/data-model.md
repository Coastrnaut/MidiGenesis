# Data model: MG-1130

## mg.kit.locks/1 (input; changed)

| Field | Rule |
|---|---|
| `locks[]` | unchanged: `{track, ranges?}` |
| `scope` | optional `{track, start, end}`; `track` required when `scope` is present; `end - start` a whole number of bars |
| `scope_checks[]` | `{id, kind, ...targets}`; kinds: `program {value}`, `pitch_range {min, max}`, `notes_per_bar {min, max}` (decimal text), `bar_count {value}`, `key {tonic 0-11, mode major|minor}` |
| `N_base`, `N_scope`, `pass` | refused (`locks_invalid`): computed by kit check |

## mg.kit.check/1 (output; additions)

- `N_base`, `N_scope`, `E_max`: computed.
- `scope_checks[]`: `{id, kind, pass}`; a key check adds `pc_counts[12]` and `key {tonic_pc, mode}` (null when
  undefined or tied) and `tied`.
- `checks`: `{id: "pass"|"fail"}`.
- `scope_track_present`: whether the output holds the scope track.

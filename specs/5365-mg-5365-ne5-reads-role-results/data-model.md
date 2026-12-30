# Data model: MG-5365

| Name | Fields | Rule |
|---|---|---|
| Window | + `role` | from `key`; empty = every track |
| Answer | + `from_check` (0 when absent) | used only with source `check` |
| Receipt | + `window` (0 when absent) | used only for role-result answers |
| Rebuilt note | origin, cause, chain, window, role, start, end, pitch, velocity | the overlap step changes start, end and chain only |

## What NE5' reads of a role result

| Part | Rule |
|---|---|
| `schema` | absent, `mg.role.result/1` or `mg.role.result/2` |
| `patch.add[]` | `track` (optional), `pitch` 0-127, `start` >= 0, `duration` >= 1, `velocity` 1-127, all whole numbers |
| `patch.remove[]`, `patch.modify[]` | each entry is an undeclared construct: no note |
| `summary`, `findings`, `claims` | not read |

## Overlap step

State per track and pitch: the last note in order. `smf_overlap_trim` is added when a note is shortened before the next one, `smf_overlap_shift` when its start moved (a moved note may
get a new end too; that adds no trim).

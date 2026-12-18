# Data Model: A merge brings the other version's song-wide parts

## Part left out (new, in the staged merge)

| Field | Values |
|---|---|
| part | `tempo`, `metre`, `key`, `motif:<name>`, `region_lock:<id>`, `engine_record:<track number in the merged song>` |
| reason | `both_changed`, `outside_scope`, `locked`, `metre_not_merged`, `lock_not_merged`, `engine_record_lost` |

The list is sorted by part. Not stored with the song; it is part of the staged merge and its report.

## Compared parts

| Part | Equal when | Taken when |
|---|---|---|
| tempo | the tempo changes (tick, microseconds per quarter) and the "tempo declared" flag are equal | only the other side changed, whole-song scope, lock rules pass |
| metre | the metre changes (bar, numerator, denominator) are equal | never |
| key | key, "key declared" and key changes are equal | as tempo |
| motif `<name>` | the definitions are equal (or absent on both) | only the other side changed (added, changed, removed) |
| region lock `<id>` | the stored locks with that id are equal | never |

Reasons, in order of test: the other side did not change → nothing; both changed to the same → nothing; both changed differently → `both_changed`; metre → `metre_not_merged`; region lock → `lock_not_merged`; not a whole-song scope (tempo, key) → `outside_scope`; lock rules fail → `locked`.

## Taken items

`applied` gains `tempo`, `key` and `motif:<name>`.

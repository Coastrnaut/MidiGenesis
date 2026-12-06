# Data model: Edit-op and lock commands (MG-689)

## Op file
JSON array, 1..512 items, at most 1 MiB. Schema: docs/cli/schema/edit-ops.schema.json.

| field | type | used by | bounds |
|---|---|---|---|
| op | string | all | add, remove, modify, move, quantize, transpose |
| note | integer | modify | >= 1, an existing note id |
| notes | array of integer | remove, move, quantize, transpose | 1..4096 ids, existing, no duplicates |
| track | integer | add | existing track id |
| start | integer | add, modify | 0..2^40 |
| duration | integer | add, modify | 1..2^40 |
| pitch | integer | add, modify | 0..127 |
| velocity | integer | add, modify | 1..127 (add default 100) |
| delta_ticks, delta_pitch | integer | move | -2^40..2^40, -127..127 |
| semitones | integer | transpose | -127..127, not 0 |
| division | integer | quantize | 1, 2, 4, 8, 16, 32, 64 (default 16) |
| strength | integer | quantize | 1..100 (default 100) |
| ends | boolean | quantize | default false |

Rules: fields not used by the op are refused (`studio.validation.ops`, op index and field named); ops apply in file
order to one working copy; the file is one commit.

## Changed ids
`{added: [id], removed: [id], modified: [id]}`, ascending; computed from head and result by note id.

## Lock
- track: `Track.locked` (id, name); section: `Section.locked` (label, start bar, bars); note: `Note.locked` (ids);
  chord: `ChordEvent.locked` (index, symbol); region: MG-443 `RegionLock` (id rlN, start/end ticks, tracks, kinds,
  reason, scope range).

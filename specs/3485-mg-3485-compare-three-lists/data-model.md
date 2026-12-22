# Data Model: MG-3485

## ListEntry
- `field` (string): notes list: added, removed, pitch, track, start, duration; notation list: key, key_changes, meters,
  ties; expression list: velocity, release_velocity, articulation, timing_start, timing_duration, controllers, tempos.
- `note` (stable id, 0 when none), `track` (stable id, 0 when none), `text` (plain description, before and after).

## ThreeListDiff
- `notes`, `notation`, `expression` (lists of ListEntry, sorted by note, track, field).
- `empty()`; `summary()`: "notes N, notation N, expression N".

Rules: a note in only one side gives added/removed in notes and nothing else. A note moved beyond the tolerance gives
start or duration in notes and no ties entry. Within the tolerance it gives timing_start or timing_duration in expression.

# Data Model: MG-3748

- **Sidecar row view** (read-only): `lane` (track name), `logical_id` (string or null), `midi_id`, `occurrence` key (string or null).
  Derived: `pattern` (key prefix before `#`), `pass` = (section, statement, position, repeat) integers.
- **Pass index**: for one pattern in the lead lane, the distinct passes sorted by (section, statement, position, repeat); `NAME[K]` is the K-th (1-based), `NAME[last]` the final one.
- **Hook item**: one of logical id | `NAME` | `NAME[K]` | `NAME[last]` | `A..B`. Validation: K >= 1 and <= pass count; 1 <= A <= B; ranges need a matching MIDI.
- **Bar map**: midi_id -> 1-based bar of onset, built from the MIDI file only when a range or `occurrences list --midi` needs it.

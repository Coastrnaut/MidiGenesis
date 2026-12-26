# Data model: MG-4577

**Finding place** (extra fields of a guard, a read-back line and a stored reason):

| Field | Rule |
|---|---|
| kind | `bars`, `chart_lines`, `whole_song`; no field for a pass |
| at | at most 6 places, in song order; each with `song_bar`, `last_song_bar` (1 or more, last not below first), `section`, `section_bar` (1 or more; missing in a song without sections), `lane` and, for several, `lanes` (missing when no lane is meant), `equals_song_bar` (first bar of the model, only for copied bars). For `chart_lines` each entry has only `line` (1 or more) |
| places | number of all places found, not below the number listed; for copied bars the number of copied bars |
| where | the text that a person reads |

The judge's part of a new record has `places_rules`: `mg.factory.places/1`. A record without it is complete, and has none of these fields. A stored record is never rewritten.

# Data model: MG-4577

**Finding place** (extra fields of a guard, a read-back line and a stored reason):

| Field | Rule |
|---|---|
| kind | `bars`, `chart_lines`, `whole_song`; no field for a pass |
| places | at most 6, in song order; each with first, last (1 or more, last not below first), lanes (may be empty), equals (first bar of the model, only for copied bars) |
| places_total | all places found, not below the number listed |
| where | the text that a person reads |

The judge's part of a new record has `places_rules`: `mg.factory.places/1`. A record without it is complete, and has none of these fields. A stored record is never rewritten.

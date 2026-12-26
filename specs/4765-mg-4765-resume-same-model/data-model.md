# Data model: MG-4765

## The resume record (`mg.composer.resume/1`), draft `composer.resume` in the song folder

| Field | Type | Meaning |
|---|---|---|
| `model` | text | the model that works on the run; absent: an older record, or a run without AI |
| `provider` | text | the kind of provider: `claude`, `local-compatible`, `mock`; absent as above |
| `earlier_models` | list of `{model, provider}` | the models that worked on this run before, oldest first; an entry with empty names stands for a model that an older record did not name; absent when there is none |

- Written with the record at the start of a run part, before the first request (FR-001), and carried through every later save.
- `model` is `unreported` when the caller of the run named none. It never counts as the same model; the question calls it
  "a model without a name". In the studio every caller names one.
- The schema name stays: older programs ignore the fields, and this program reads records without them (FR-008).
- No address, key, account or text (FR-011).

## Comparison at Resume

| The run used AI | Record | Now | Result |
|---|---|---|---|
| yes | any | no AI | not resumed (FR-007) |
| yes | same name and kind | | goes on, no question |
| yes | other name or kind, or `unreported` | | the question |
| yes | no model | any | the question, which says that the record names none |

Names are compared without the spaces around them, otherwise byte for byte.

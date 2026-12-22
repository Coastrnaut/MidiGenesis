# Data model: MG-4131

## NoteRange (in memory)

| Field | Meaning |
|---|---|
| `name` | instrument in this song, for example `drop_c_guitar` |
| `low`, `high` | the wider end of the usual range and the song's range |
| `known` | false for drums and percussion and for a program without an entry: such notes are never refused for their range |

## Event `answer.refused`, schema `mg.answer.refused/1`

Subject: the task. Written once per refused answer, never changed.

| Field | Meaning |
|---|---|
| `schema` | `mg.answer.refused/1` |
| `of` | id of the contextual action or of the revision request |
| `title` | "Vary selection: Guitar, bars 5-6" or "Revision: Guitar, bars 5-6" |
| `code` | the first `ingest.*` code |
| `reasons` | 1 to 20 sentences of the program |
| `more` | number of further reasons (0 when none) |
| `notes` | the note patch (`add`, `remove`, `modify`) in the form that answers have, or null when none could be read |
| `lines` | the notes in words, at most 64 |
| `model` | the model that served the answer, "" when unknown |
| `mock` | true for a MOCK |

## Changed records (new fields only, absent when empty)

- `context.result`: `reason` (words of the first refusal), `refused` (number of answers kept as refused).
- `revision.result`: `reason`, `kept` (true when the answer is kept).
- variant result: `message` is now also set for a refused variant.

A record without these fields reads as before.

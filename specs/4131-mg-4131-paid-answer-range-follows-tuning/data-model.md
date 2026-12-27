# Data model: MG-4131

## NoteRange (in memory)

| Field | Meaning |
|---|---|
| `name` | instrument in this song, for example `drop_c_guitar` |
| `low`, `high` | the wider end of the usual range and the song's range |

No range (nothing is judged) for drums and for a program without an entry of its own.

## Event `answer.refused`, schema `mg.answer.refused/1`

Subject: the task. Written once per refused answer, never changed.

| Field | Meaning |
|---|---|
| `schema` | `mg.answer.refused/1` |
| `of` | id of the contextual action or of the revision request |
| `title` | "Vary selection: Guitar, bars 5-6" or "Revision: Guitar, bars 5-6" |
| `code` | the first `ingest.*` code |
| `reasons` | 1 to 20 sentences of the program |
| `more` | number of reasons that were not kept, repeated ones included (0 when none) |
| `notes` | the hash of the stored note patch (`add`, `remove`, `modify`, in the form that answers have), or null when none could be read; stored with the event in one transaction, because an event holds at most 16,384 bytes and an answer up to 512 changes |
| `lines` | the notes in words, at most 64, fewer when the event would be too large |
| `model` | the model that served the answer, "" when unknown |
| `mock` | true for a MOCK |

## Changed records (new fields only, absent when empty)

- `context.result`: `reason` (words of the first refusal), `refused` (number of answers kept as refused), `refusedWithNotes` (how many
  of them have readable notes).
- `revision.result`: `reason`, `kept` (true when the answer is kept), `keptNotes` (true when its notes could be read).
- variant result: `message` is now also set for a refused variant.

A record without these fields reads as before.

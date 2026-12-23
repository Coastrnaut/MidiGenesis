# Data Model: MG-4173

## Studio transcript file (unchanged format, MG-179)
`<folder>/<id>.json`, id `[A-Za-z0-9_-]{1,64}`:
`{"version": 1, "session": "<id>", "entries": [{"at": ISO-8601 UTC, "provider", "model", "request", "response"}]}`

Classification of each `*.json` regular file directly in the folder (links and sub-folders are never listed):
- **studio transcript**: the shape above, session equal to the file stem.
- **not a studio transcript**: an unsafe stem, JSON that does not parse, or any other shape. Left in place, named.
- **unreadable**: cannot be opened for reading. Left in place, named as a failure.

## Entry end date
`at + retention days`. An entry expires when `at < now - retention days` (an entry exactly at the cut-off stays).
`at` invalid or missing means no readable end date: kept while retention > 0. Retention 0: every entry of every
studio transcript expires.

## TranscriptExpiry (result and preview)
| Field | Meaning |
|---|---|
| entriesRemoved | entries really removed (preview: that would be removed) |
| filesDeleted | studio transcript files deleted because no entry is left |
| filesShortened | studio transcript files rewritten with fewer entries |
| failed | file names that could not be read, deleted or rewritten (their entries stay) |
| undated | file names kept (whole or partly) because an entry date cannot be read |
| foreign | `.json` file names that are not studio transcripts, left in place |

`changedNothing()` is true when all counts are 0 and the three lists are empty. `text()` is the person-facing summary;
empty when there is nothing to say.

## State: retention change in the studio
`old` → `new`:
- `new >= old`: applied at once, no question.
- `new < old` and the preview is empty: applied, no question.
- `new < old` and the preview is not empty: question with the preview's file and entry counts; Yes → applied and
  expired, note shows the result; No → `old` kept, box shows `old`, nothing deleted.

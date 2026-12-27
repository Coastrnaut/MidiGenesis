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
| entriesHeld, held | expired entries kept because they are dated before `keepUpTo` (retention 0: every entry), and their files |
| oldestRemoved, newestRemoved | the earliest and latest date among the removed entries that have one (invalid when none) |

`changedNothing()` is true when all counts are 0 and the three lists are empty. `text()` is the person-facing summary;
empty when there is nothing to say.

## Stored retention (MG-4173, reader a44)
State `Stored` (with `days`) or one of `NotStored`, `UnknownVersion`, `Damaged`, `OutOfRange`, `Unreadable` (each
with a person-facing reason). Answers per setting: `confirmedDays`, `declinedDays` (a damaged answer is no answer).

## State: retention change in the studio
`old` → `new`:
- the preview for `new` is empty: applied, no question; `new` becomes confirmed.
- the preview for `new` is not empty (a shorter time, 0, or older files kept under an unconfirmed setting): question with
  the preview's file and entry counts and the oldest and newest date; Yes → applied, confirmed and expired, note shows
  the result; No → `old` kept, box shows `old`, nothing deleted.

## State: each expiry run
- stored retention not `Stored`: nothing deleted, no question; note names the reason while transcript files exist.
- `Stored`, confirmed (`confirmedDays == days`): expire, no question.
- `Stored`, not confirmed, preview empty: nothing to ask; nothing deleted.
- `Stored`, not confirmed, `declinedDays == days`: no question. `declinedAt` unreadable: nothing deleted, note says
  so. Otherwise expire with `keepUpTo = declinedAt - days`: entries dated before it (0 days: every entry) stay
  and are counted (`entriesHeld`), newer expired ones go; the note counts the held entries and "Delete the kept
  transcripts" (shown only then) deletes them and confirms the setting.
- `Stored`, not confirmed, otherwise: question (at creation: once the event loop runs); answer saved; yes → expire with
  the same `now`, no → nothing deleted, the answer stored with its time. While any deletion question (this one or a
  retention change) is open, no run deletes or asks.

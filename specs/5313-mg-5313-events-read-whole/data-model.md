# Data model: MG-5313

No table, no file and no setting changes. One word is new in an existing entry: a change that is held because its permission can't be read gets the cause `records_unread`.

| Thing | Where | Values | Life |
|---|---|---|---|
| Broken-off note | in the memory of one open read or write of the song file | none, or the first failed step's error | begins empty with each `read()` and `write()`; ends with it |
| Answer "read whole" | asked from the reader | yes, or the error `ws.store.part_read` with the first reason | computed when asked |
| Note handed on | a field of the answer of a reader that views or stops use too (pause, limits used, rules of a run, variant job, campaign, open requests of a song from one sentence) | none, or that error | as long as the answer |

Rules:

- The note is set by the lists that a deciding place can read: branches, sessions, tasks, task order, requests, requests of a session, all events, events of one subject.
- The lists of budgets and booked requests are errors themselves since MG-5309 and need no note.
- The first reason stays; a later list that is read to its end doesn't remove it.

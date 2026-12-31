# Research: MG-2462

## R1 to R3 (candidate list, key, folding)
- Dropped 2026-12-30: AC-1 is withdrawn (spec, Clarifications).

## R4 Closed and killed
- Decision: the child takes `close` or `kill`. Both runs write a checkpoint at the start: without one the normal close can't be recorded, and
  a killed song would look like one that was never opened by the studio.
- Decision: both files are opened the same way, so Recover also runs on the closed file when a request is still marked dispatched. The
  child's session is a plain request session, which the normal close leaves alone (MG-560).
- Ids and times differ between two runs, so queues are compared by role, scope and status.

## R5 Independent note reader
- Decision: tests/support/independent_notes.h joins branches, revisions and blobs in SQL and reads the song with Qt's JSON reader. It uses
  neither WorkspaceService nor decodeEnvelope nor mg::Json.
- The expected notes of each stage are also written down in the test, so a fault in the child's own list is seen.

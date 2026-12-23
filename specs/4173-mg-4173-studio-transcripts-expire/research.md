# Research: MG-4173

## R1 Which caller runs the expiry
- Decision: the provider studio (src/gui/provider_studio.cpp), at creation, on `setTranscriptDirectory`, after every
  `recordTranscript`, and on a 60-minute QTimer.
- Rationale: it is the only writer of these files (provider_studio.cpp:1081-1095) and the only place that states the
  retention (:762-764). MainWindow creates it once at start (mainwindow.cpp:569), which is "the studio starts".
- Alternatives: a purge inside `append` only (misses start-up and quiet periods); a purge in MainWindow (splits the
  owner of the folder from the owner of the promise).

## R2 Which files are studio transcripts
- Decision: a regular file (not a link) directly in the folder, named `<id>.json` with a safe id, whose JSON is an
  object with `"version": 1`, `"session"` equal to the id and an `"entries"` array. Anything else is "not a studio
  transcript" and is left byte-identical and named.
- Rationale: the format `writeFile` produces (transcripts.cpp:37-44). Today a damaged or foreign `<id>.json` reads as
  zero entries and is deleted as "empty" (transcripts.cpp:72-83), which breaks AC-4.
- Alternatives: a side index file (a second source of truth that can go stale); file-name prefix only (a foreign
  `studio_x.json` would still be deleted).

## R3 Entries without a readable date
- Decision: kept while retention is above 0, and their file is named "kept: date not readable". With retention 0
  every studio transcript goes.
- Rationale: lead instruction ("a transcript without a readable end date stays and is named"); 0 means the person
  turned transcripts off (spec Assumptions).

## R4 Failures
- Decision: a failed delete or rewrite is named in `failed`; the rewrite uses QSaveFile, so a failed rewrite leaves
  the old file whole, and its entries are not counted as removed.
- Rationale: AC-3; counts must match what really happened.

## R5 Asking before a lower retention deletes
- Decision: `planExpiry` on a store built with the new retention gives the counts; the studio asks through a
  replaceable confirmation (default QMessageBox, Yes/No, No as default); the spin box sets keyboard tracking off.
- Rationale: FR-004 and the clarification; the seam keeps tests free of modal dialogs (as in
  preference_feedback_panel.cpp:28-29, 116).

## R6 Clock
- Decision: the studio takes an optional clock function (default `QDateTime::currentDateTimeUtc`) so tests can plant
  dates without waiting.

# Data model: MG-498 Before/after note diff

Read-only projections; nothing is stored.

- **NoteField**: `track | start | pitch | duration | velocity` (fixed order).
- **LabelledNoteChange**: `kind` (added | removed | changed), `note` (stable ID), `before`/`after` (optional note items),
  `fields` (changed only), `track` (shown track name), `bar`, `beat` (1-based, shown side), `locked`, `cue` ("+", "x",
  "~", "L" prefix when locked), `label` ("Added" | "Removed" | "Changed: f1, f2"), `text`.
- **NoteDiff**: `beforeLabel`, `afterLabel`, `diff` (MG-427 entries), `changes` (same order), `added`, `removed`,
  `changed`, `unchanged` (= notes before - removed - changed), `locked`; `summary()`, `text()`.
- **CandidateNoteDiff**: `candidate`, `baseCandidate` ("" = base version), `baseRevision`, `before`, `after`, `diff`.

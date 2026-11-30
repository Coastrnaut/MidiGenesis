# Data model: MG-159 MGL patches

- **Project**: `plan` (MGL Document), `score` (mg::Composition).
- **TxOp**: `kind` (ReplaceMotif | ReviseChord | RegeneratePhrase | AdjustTrack) and fields: `theme`, `motif[]`, `rhythm[]`,
  `intervals?`; `harmony`, `bar`, `chords[]`; `track`, `section?`, `from?`, `to?`, `seed?`; `program?` (0..127),
  `channel?` (1..16), `engine?`, `mute?`, `transpose?` (-127..127), `velocityOffset?` (-126..126).
- **Transaction**: `baseRevision`, `ops` (1..256).
- **ScoreDiff**: `notesAdded`, `notesRemoved`, `notesModified` (ids), `chordsBefore`, `chordsAfter`, `chordsChanged` (indices),
  `tracksChanged` (names), `sectionsChanged` (labels), `planPaths` (JSON pointers, ≤ 1000), `empty()`.
- **TxReceipt**: `ok`, `diagnostics`, `beforeRevision`, `afterRevision`, `diff`, `undo` (Project snapshot).

State: project at revision R → apply(tx with base R) → R' (receipt R→R') → undo(receipt) at R' → R.

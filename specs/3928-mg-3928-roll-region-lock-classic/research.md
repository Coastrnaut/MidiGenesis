# Research: MG-3928

## R1 Where the classic path was open
- Decision: the check goes into `roll::applyEdit`.
- Rationale: the probe (tests/gui/test_roll_region_lock.cpp, before the fix) showed 24 of 24 classic cases changed and saved,
  while 24 of 24 song-folder cases were right. LayeredRollEditor::submit calls `roll::validateEdit` and then
  `StudioDocument::apply` with `roll::applyEdit`; in a classic song neither checks region locks, and the workspace service
  is what refused them in song folders. `applyEdit` is shared by every roll edit (keyboard, mouse, draw, paste) and by the
  command line's studio edit.
- Alternatives: a check in LayeredRollEditor (GUI copy of the rule, rejected by the lead); a check in StudioDocument::apply
  (covers every classic edit, needs the lock-change handling of the workspace; probed separately and kept for its own id).

## R2 Which rule
- Decision: MG-443's `regionLockViolations(before, after)`, which already applies MG-1559's aspects (all, time, edit) and the
  sounding-interval and fail-closed rules; message from `describeLockViolations`.
- Alternatives: `orch::lockViolations` (adds track/note/chord/section locks; the roll's own checks already refuse track and
  note locks, and chords and sections are not roll edits).

## R3 Song folders and the command line
- Decision: song folders keep their outcome (refused earlier, by the core, with the same lock named); the command line maps
  `pianoroll.region_locked` to `ws.service.locked` like the other roll lock codes.

## R4 Planted variant
- Decision: on the core function itself, so a later document-level check (MG-3931) cannot hide it: a test-only recording
  `roll::EditSink` passes each edit the roll submits on to the studio's editor and keeps it; each protected edit is replayed
  on `roll::applyEdit`, which must answer `pianoroll.region_locked` naming the lock with the song unchanged; planted, the
  same edit applied with the region-lock value taken out of the song (the check removed) must break the lock. No product
  switch.

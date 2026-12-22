# Tasks: MG-3061 Undo after a track switch keeps the active track

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/undo-track.md](contracts/undo-track.md)

## Phase 1: Setup

None (existing test program `test_layered_roll_focus`).

## Phase 2: Foundational

- [X] T001 Add the `UndoTrackObservation` struct and the oracle `undoKeptTrack(obs)` with the data-model rule ("pass ⇔ songAfterUndo == songBeforeEdit ∧ songAfterEdit ≠ songBeforeEdit ∧ activeAfterUndo == switchedTo ∧ drawTrackAfterUndo == switchedTo ∧ scopeHoldsSwitchedTo ∧ activeSignalsDuringUndo == 0 ∧ songAfterRedo == songAfterEdit ∧ activeAfterRedo == switchedTo") in tests/gui/test_layered_roll_focus.cpp

## Phase 3: User Story 1 - Undo reverses the edit, not the track switch (P1)

**Independent test**: `ctest -R "^test_layered_roll_focus$"`.

- [X] T002 [US1] Add slot `undoAfterTrackSwitchKeepsTrack`: drag one B note, Alt+Down (lands on C; D hidden), `doc.undo()` with a spy on `activeTrackShown`, `doc.redo()`; fill the observation and require `undoKeptTrack` in tests/gui/test_layered_roll_focus.cpp (FR-001..003, SC-001, SC-003)
- [X] T003 [US1] In the same slot build the two planted observations from the real one (active back to B; song left at the edit) and require `undoKeptTrack` to refuse both, in tests/gui/test_layered_roll_focus.cpp (FR-004, SC-002)
- [X] T004 [US1] Only if T002 fails: fix the active-track loss on Undo in src/gui/pianoroll_edit.cpp and say so in the report (not needed: the test passed with no product change)

## Phase 4: Polish

- [X] T005 Update the file's header comment to name MG-3061; build `test_layered_roll_focus` and run it offscreen through the tokens (quickstart.md)

## Dependencies

T001 → T002 → T003 → (T004 if needed) → T005. MVP = US1.

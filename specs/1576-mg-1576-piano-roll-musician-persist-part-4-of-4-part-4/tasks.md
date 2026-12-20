# Tasks: Passage and track undo that keeps later independent changes (MG-1576)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/scoped-undo.md](contracts/scoped-undo.md)

**Tests**: requested by the ledger acceptance (`backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes`).

## Phase 1: Setup

- [X] T001 Confirm the reuse points (read only): UndoHistory in include/midigenesis/core/project.h, StudioDocument::apply/undo in src/gui/document.h, active track and selection in src/gui/pianoroll_raster.h

## Phase 2: Foundational (Qt-free)

- [X] T002 Add read-only UndoHistory accessors cursor(), stateAt(i), labelAt(i) in include/midigenesis/core/project.h (inline or src/core/project.cpp)
- [X] T003 Add include/midigenesis/pianoroll/scoped_undo.h and src/pianoroll/scoped_undo.cpp: UndoScope ("tracks (stable ids, at least one), bars (optional pair first,last; 1-based inclusive, first<=last)"), ScopedUndoResult, touchesScope, scopedUndo (created/deleted/edited notes by id; note in range when its start before or after is in it; conflict when current != after for a changed note or a restored note overlaps a later note of the same pitch on the same track; whole-track scope restores changed settings; locks refuse; label "Undo <stepLabel> in <tracks>[, bars a-b]")

## Phase 3: User Story 1 - undo one track or passage without losing later work (P1)

- [X] T004 [US1] Write tests/core_standalone/pianoroll_scoped_undo_check.cpp (three steps on two tracks: track scope keeps the later track B and later track A bar edits outside the range; bar scope; edited and deleted conflicts; overlap conflict; settings restore on a whole-track scope only; other tracks byte-identical; one UndoHistory undo restores) and register `backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes` in tests/pianoroll.cmake
- [X] T005 [US1] StudioDocument::undoScoped(scope, message) in src/gui/document.h/.cpp: legacy history only (attached: doc.ws.scoped_undo_unsupported), latest step k<=cursor with touchesScope, result through apply() as one step
- [X] T006 [US1] LayeredRollWidget Ctrl+Alt+Z in src/gui/pianoroll_raster.cpp: scope = active track, bars = span of its selected notes; status text = label or refusal
- [X] T007 [US1] Slot scopedUndo in tests/gui/test_layered_roll_interact.cpp: edit Soprano, then Bass; Ctrl+Alt+Z on Soprano restores Soprano only, Bass edit kept, one document step

## Phase 4: Polish

- [X] T008 Dropped-list row for the new core-built backlog test (tests/governance/gate_core_step/core-step-dropped-tests.tsv); build and run the targeted tests through the tokens
- [X] T009 Re-run the targeted tests after the final `git merge main`

## Dependencies

T002, T003 → T004, T005 → T006 → T007; T008-T009 last.

## Parallel example

T004 while T005 is written.

## Implementation strategy

MVP = the Qt-free merge and its acceptance check; then the document and the roll key.

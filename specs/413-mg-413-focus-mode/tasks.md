# Tasks: MG-413 Focus mode

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/focus-edit-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S502 (Qt QUndoCommand) and S504 (NN/g modes) with MG-413 (and S426, S500 informs) in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/focus-mode.md; run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTest `core.pianoroll_focus` (PASS `pianoroll_focus_check: OK`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare the edit API (include/midigenesis/pianoroll/edit.h) and gesture API (include/midigenesis/pianoroll/gesture.h) per contracts/focus-edit-contract.md; stub src/pianoroll/edit.cpp and src/pianoroll/gesture.cpp (validate returns ok, gestures return None)
- [X] T004 Write tests/core_standalone/pianoroll_focus_check.cpp (see US1-US3 tasks) and record the failing run in .autonomy/evidence/MG-413/red-phase.log

## Phase 3: User Story 1 - edit only the active track (P1)

- [X] T005 [US1] Tests: focusScope for none/hidden/not editable/locked/unknown active ("focus:<id>" token); press on active note selects it; on context note refused `pianoroll.ghost_not_editable` naming the track, selection unchanged; drag body -> Move edit of the selection; drag end -> Resize; additive click toggles; empty click clears; Delete -> one Delete edit; randomized driver >= 2,000 gestures over random songs/layers applying each edit with `applyEdit` and asserting inactive tracks byte-identical and context notes never selected
- [X] T006 [US1] Implement EditScope/focusScope/NoteEdit/validateEdit/applyEdit in src/pianoroll/edit.cpp (only target notes change; note order within a track re-sorted by (start, pitch, id); controls untouched)
- [X] T007 [US1] Implement RollGesture press/move/release/deleteSelection/syncSelection/setScope and previewRects in src/pianoroll/gesture.cpp

## Phase 4: User Story 2 - one gesture, one edit (P1)

- [X] T008 [US2] Tests: 50 moves then release -> exactly one Edit result; moves produce no result; cancel -> None and preview cleared; click without movement -> no Edit; clamping (start >= 0, pitch 0..127, duration >= 1)
- [X] T009 [US2] Add input forwarding, selection/preview drawing, `setEditSink`, `editRefused` signal, status text and StrongFocus to src/gui/pianoroll_raster.h/.cpp
- [X] T010 [US2] Add src/gui/pianoroll_edit.h/.cpp: `LayeredRollEditor` (document <-> scene/layers, `setActiveTrack`, `currentScope`, `EditSink::submit` via `StudioDocument::apply`)
- [X] T011 [US2] Add tests/gui/test_layered_roll_focus.cpp: QTest drag with 50 moves -> 1 `changed` signal, undo restores exact song JSON, Escape -> 0 changes, context click refused with message and no change, Delete one step, inactive tracks unchanged

## Phase 5: User Story 3 - locks and stale state (P2)

- [X] T012 [US3] Tests: validateEdit codes (edit_empty, edit_duplicate_target, edit_noop, scope_changed, out_of_scope, note_missing, note_track_mismatch, track_locked, note_locked, edit_out_of_range) each leave the song unchanged; locked note press refused `pianoroll.note_locked`; scope changed between press and submit refused by the editor sink

## Phase 6: Polish

- [X] T013 Release build -j 16; ctest -R "core\.pianoroll_|test_layered_roll"; core-only build and ctest; save .autonomy/evidence/MG-413/verification.log

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish.

## Implementation Strategy

MVP = US1 (core guarantee); US2 wires the widget and document; US3 hardens refusals.

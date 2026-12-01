# Tasks: MG-420 Note creation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/create-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S568 (Ableton 10.4.1 Draw Mode) and S569 (Logic Pro X "Add notes in the Piano Roll Editor") for MG-420 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/note-creation.md; run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTest `core.pianoroll_create` in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare EditKind::Create, NewNote ("start >= 0, duration >= 1, start + duration <= kMaxTick, pitch 0..127, velocity 1..127") and NoteEdit::creations in include/midigenesis/pianoroll/edit.h; RollTool, DrawPreview, setTool/tool/setActiveTrack/activeTrack/defaultVelocity/setDefaultVelocity/drawPreview/createAtCursor in include/midigenesis/pianoroll/gesture.h (stubs)
- [X] T004 Write tests/core_standalone/pianoroll_create_check.cpp and record the failing run in .autonomy/evidence/MG-420/red-phase.log

## Phase 3: User Story 1 - draw a note (P1)

- [X] T005 [US1] Tests: Create validation (scope token, track missing/out of scope/locked, ranges) and apply (new IDs, canonical order, label, undo byte-identical); click in draw mode -> one Create (snapped start 530 -> 480, length 120 at 1/16; snap off -> 530 and one beat)
- [X] T006 [US1] Implement Create in src/pianoroll/edit.cpp and the Draw tool press/release in src/pianoroll/gesture.cpp

## Phase 4: User Story 2 - drag length and cancel (P1)

- [X] T007 [US2] Tests and implementation: drag lengthens (snapped end, never below default), cancel/leaving the pitch range -> no edit; randomized >= 2,000 draw gestures with many moves: completed -> exactly one Create of one note, cancelled -> none

## Phase 5: User Story 3 - locked tracks (P1)

- [X] T008 [US3] Tests and implementation: refusals with codes when the active track is locked/hidden/not editable/out of scope; randomized lock/visibility states and lock applied between press and apply: no note ever created in a locked/hidden/context track

## Phase 6: User Story 4 - defaults and keyboard (P2)

- [X] T009 [US4] Tests and implementation: default velocity 100, then the last selected/drawn note's velocity; createAtCursor (Ctrl+Enter) one Create at the next grid position after the cursor
- [X] T010 [US4] Widget: B toggles the draw tool (mode text, accessible description), Ctrl+Enter, preview overlay, Escape/focus loss cancel, active track from the editor, in src/gui/pianoroll_raster.h/.cpp and src/gui/pianoroll_edit.cpp
- [X] T011 [US4] Add tests/gui/test_layered_roll_create.cpp (offscreen with StudioDocument: B, click -> one change, drag length, Escape cancel, locked track refused with message, Ctrl+Enter, undo exact)

## Phase 7: Polish

- [X] T012 Release build -j 16; ctest -R "core\.pianoroll_|test_layered_roll|timeline" -j 16; core-only build and ctest; save .autonomy/evidence/MG-420/verification.log

Optional real validation (not part of this feature's evidence): owner walkthrough drawing a melody with the mouse.

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 -> Polish. T001/T002 parallel.

## Phase 8: Convergence

- [X] T013 Test in tests/core_standalone/pianoroll_create_check.cpp that Ctrl+Enter without a note cursor adds at the first grid position at or after the view's left edge on middle C, and that it is refused (no edit) for a locked active track, per FR-008 / FR-006 (partial)
- [X] T014 Test in tests/core_standalone/pianoroll_create_check.cpp that a hidden or non-editable active track refuses drawing with pianoroll.no_edit_scope and a message naming the reason, per FR-006 (partial)

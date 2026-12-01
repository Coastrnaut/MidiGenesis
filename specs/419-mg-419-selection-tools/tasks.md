# Tasks: MG-419 Selection tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/selection-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S566 (Ableton 10.5.2) and S567 (Microsoft Win32 List Views guideline) for MG-419 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/selection-tools.md; run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTest `core.pianoroll_selection` in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare the selection contract in include/midigenesis/pianoroll/select.h (stubs in src/pianoroll/select.cpp), the RollGesture additions in include/midigenesis/pianoroll/gesture.h and SharedSelection notes()/setNotes()/clearNotes() in include/midigenesis/timeline/selection.h ("sorted unique note IDs")
- [X] T004 Write tests/core_standalone/pianoroll_selection_check.cpp and record the failing run in .autonomy/evidence/MG-419/red-phase.log

## Phase 3: User Story 1 - lasso and range (P1)

- [X] T005 [US1] Tests: >= 3,000 random lasso/range gestures on random multi-track songs with locked notes vs an independent oracle (rect intersection / start-in-span over editable in-scope notes) and combineSelection modes; Shift-click adds; Ctrl-click toggles; plain empty click clears
- [X] T006 [US1] Implement notesInRect (Scene::query + noteRect), notesStartingIn, combineSelection in src/pianoroll/select.cpp and the Marquee/Range gesture states and setSelectModifiers in src/pianoroll/gesture.cpp

## Phase 4: User Story 2 - keyboard equivalence (P1)

- [X] T007 [US2] Tests: cursor stepping order ((start, pitch, ID); Up/Down rules), toggle, extend to first/last, clear; >= 1,000 random targets: mouse result reproduced by keyboard-only commands and keyboard result reproduced by mouse clicks (equal ID sets)
- [X] T008 [US2] Implement scopeOrder, stepCursor and the gesture keyboard API (stepCursor, toggleCursor, extendCursorTo, clearSelection) in src/pianoroll/select.cpp and src/pianoroll/gesture.cpp

## Phase 5: User Story 3 - visible count (P1)

- [X] T009 [US3] Tests and implementation: selectionSummary texts (0, 1, many, IDs <= 8); widget draws the count (Label layer, bottom-left) and lasso rectangle (Overlay, dashed), accessible description and status contain the summary, keys Ctrl+arrows/Ctrl+Shift+arrows/Ctrl+Space/Ctrl+Shift+Home/End/Escape, Shift/Alt forwarded, in src/gui/pianoroll_raster.h/.cpp

## Phase 6: User Story 4 - IDs and shared selection (P2)

- [X] T010 [US4] Tests and implementation: resolveIds/selectIds with missing, out_of_scope and locked rejections; SharedSelection notes (notification, no-op silence); LayeredRollEditor::setSharedSelection publish/adopt (incl. timeline range notes) without feedback loops, in src/pianoroll/select.cpp, src/timeline/selection.cpp, src/gui/pianoroll_edit.h/.cpp
- [X] T011 [US4] Add tests/gui/test_layered_roll_selection.cpp (real mouse lasso/Shift/Ctrl/Alt range, keys, count text drawn and described after each step, shared selection round trip with a range, song unchanged)

## Phase 7: Polish

- [X] T012 Release build -j 16; ctest -R "core\.pianoroll_|test_layered_roll|timeline" -j 16; core-only build and ctest; save .autonomy/evidence/MG-419/verification.log

Optional real validation (not part of this feature's evidence): Narrator reading the selection count.

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 -> Polish. T001/T002 parallel.

## Phase 8: Convergence

- [X] T013 Assert in tests/gui/test_layered_roll_selection.cpp that the lasso rectangle is drawn (dashed Overlay) while dragging and gone after release, and a range spans the full height, per plan: lasso overlay / FR-001 (partial)
- [X] T014 Assert in tests/core_standalone/pianoroll_selection_check.cpp that the note cursor is dropped when its note disappears (scene rebuilt after deletion) and the next Ctrl+Right starts from the first note, per spec Edge Cases "note cursor on a note that disappears" (partial)

# Tasks: MG-421 Move and resize

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/move-resize-contract.md](contracts/move-resize-contract.md), [research.md](research.md)
**Tests**: Required (test-first, Round 3 rules).

## Phase 1: Setup

- [X] T001 Merge main until MG-416..MG-420 and MG-517..MG-520 are present; confirm `core.pianoroll_*` and `test_layered_roll*` build in Release (worktree root)
- [X] T002 Register `core.pianoroll_move` (Qt-free, mg_core only) in tests/pianoroll.cmake and `test_layered_roll_move` in tests/gui/CMakeLists.txt

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/pianoroll_move_check.cpp with the ResizeStart validate/apply/undo cases, `pianoroll.edit_nonpositive_length` for Resize and ResizeStart (song unchanged), and hit-part cases (start/end handles at >= 8 px "4 px each", narrow-note fallback, brute-force oracle) and `static_assert(kStartHandleMinWidthPx == 2 * kResizeHandlePx)`
- [X] T004 Record the red-phase build/test log in .autonomy/evidence/MG-421/red-phase.log
- [X] T005 Append `EditKind::ResizeStart` ("start += d, duration -= d") and the non-positive length check to include/midigenesis/pianoroll/edit.h and src/pianoroll/edit.cpp (label "Resize start of N notes")
- [X] T006 Append `HitPart::ResizeStart`, `kStartHandleMinWidthPx = 8` to include/midigenesis/pianoroll/hittest.h and implement the handle rule in src/pianoroll/hittest.cpp

## Phase 3: User Story 1 - Constrained move (P1)

**Independent test**: random Shift-constrained drags change only the dominant axis and equal the free move on that axis.

- [X] T007 [US1] Add constraint property (>= 2,000 random drags, ties -> time, toggling restores free move) to tests/core_standalone/pianoroll_move_check.cpp
- [X] T008 [US1] Implement `Axis`, `DragPreview::axis`, `setConstrain`, `constrained()` in include/midigenesis/pianoroll/gesture.h and src/pianoroll/gesture.cpp
- [X] T009 [US1] Implement `describePreview` in src/pianoroll/gesture.cpp

## Phase 4: User Story 2 - Edge handles (P1)

**Independent test**: random start-handle drags keep every end fixed; lengths >= 1 tick (grid step for the pressed note with snapping).

- [X] T010 [US2] Add start/end handle drag properties (snap on/off) to tests/core_standalone/pianoroll_move_check.cpp
- [X] T011 [US2] Implement ResizeStart press/move/release with snapping and clamping in src/pianoroll/gesture.cpp

## Phase 5: User Story 3 - Cancellation restores original (P1)

**Independent test**: >= 2,000 random drags cancelled at random points leave song bytes and selection identical, 0 edits.

- [X] T012 [US3] Add the randomized cancel driver (Escape/cancel, setScope, setTool, syncSelection) to tests/core_standalone/pianoroll_move_check.cpp
- [X] T013 [US3] Implement `preSelection_`, restoring `cancel()` (returns bool), private `reset()` for completed releases, and cancel-on-sync in src/pianoroll/gesture.cpp

## Phase 6: User Story 4 - Locks and non-positive length (P1)

**Independent test**: >= 2,000 random drags with random locks and lock races: 0 applied edits on locked notes/tracks, 0 lengths < 1.

- [X] T014 [US4] Add the randomized lock/length driver (lock applied between press and apply refused) to tests/core_standalone/pianoroll_move_check.cpp

## Phase 7: User Story 5 - Keyboard equivalents (P2)

- [X] T015 [US5] Add keyboard edge-resize cases (equal to one-grid-step drag; one beat without snap; refusals) to tests/core_standalone/pianoroll_move_check.cpp
- [X] T016 [US5] Implement `RollGesture::resizeEdge(scene, Edge, steps)` in src/pianoroll/gesture.cpp

## Phase 8: Widget integration

- [X] T017 Write tests/gui/test_layered_roll_move.cpp: Shift-constrained drag through StudioDocument (one undo step), start-handle drag, Escape and focus loss leave revision/undo count unchanged and restore selection, hover cursor over handles, Alt+Shift/Alt+Ctrl arrows, locked note refused
- [X] T018 Update src/gui/pianoroll_raster.h/.cpp: mouse tracking + hover cursor/hint, Shift constraint in mouseMoveEvent, drag status/accessible text, restoring cancel with selectionChanged, edge-resize keys before the Ctrl selection keys

## Phase 9: Polish

- [X] T019 [P] Add sources S610, S611 to docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; write docs/round3/research/move-and-resize.md; run `python -I scripts/research_check.py`
- [X] T020 Release build + `ctest -R "core\.pianoroll_|test_layered_roll"`, core-only build + core ctest, -j 16; save .autonomy/evidence/MG-421/verification.log
- [X] T021 Commit MG-421 (scoped; no attribution)
- [X] T022 Separate commit: `TransportAuditionOutput` in src/gui/roll_audition_bridge.{h,cpp} forwarding the layered-roll keyboard AuditionOutput to the MG-520 KeyAuditioner; tests/gui/test_layered_roll_audition_bridge.cpp with the logical transport (press -> transport owner "key audition", release/focus loss/hide/another owner -> stopped; no device claims)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005/T006 -> US1..US5 (US2 depends on T006; US3/US4 depend on US1/US2 gesture paths) -> T017/T018 -> T019..T021 -> T022.

## Parallel opportunities

T019 (docs) runs in parallel with any code task. Within the check file tasks are sequential (one file).

## Optional real validation (not claimed)

- Listening to the audition bridge on a real device and human usability of the handles are not performed; automation only.

## Strategy

MVP = US1..US4 (acceptance criteria); US5 and the widget follow in the same commit.

## Phase 10: Convergence

- [X] T023 Emit selectionChanged when a scope change, tool change or song change cancels a drag and restores the pre-press selection in src/gui/pianoroll_raster.cpp (setEditScope, setTool, setScene call cancelGesture first) per FR-006 (partial)

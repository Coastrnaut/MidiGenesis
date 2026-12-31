# Tasks: A contextual action works on the bars that the window shows as selected

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/selection-and-words.md](contracts/selection-and-words.md)

**Rule**: a box is ticked only when a build log exists. All tests run offline with a stand-in model.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg4079.ac01_newest_part` (new file tests/core_standalone/mg4079_newest_part_check.cpp) in tests/core/CMakeLists.txt and the window tests of tests/gui/test_mg4079_action_range.cpp in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Core cases for the newest part in tests/core_standalone/mg4079_newest_part_check.cpp: the table "Transitions" of data-model.md, row by row
- [ ] T003 Add `SelectionPart`, `SelectionCause`, `newest()`, `gesture()` to include/midigenesis/timeline/selection.h and src/timeline/selection.cpp
- [ ] T004 Use `Derived` in src/gui/timeline_view.cpp (rebuild) and src/timeline/selection_carry.cpp

## Phase 3: User Story 1 - The action works on what I selected last (P1)

**Goal**: preview, request, inspector and timeline name the bars selected last. **Independent test**: note in bar 20, bars 4-6, Ctrl+Alt+G.

- [ ] T005 [US1] Window cases in tests/gui/test_mg4079_action_range.cpp: note then bars, with a stand-in model: 1 request, naming bars 4-6, also after another selection while the window is open; bars then note; the same bars again; a louder note stays the target and the roll's selection stays
- [ ] T006 [US1] Report `chose` in include/midigenesis/pianoroll/gesture.h and src/pianoroll/gesture.cpp
- [ ] T007 [US1] Signal `selectionChosen` in src/gui/pianoroll_raster.h and .cpp; publish and adopt by cause in src/gui/pianoroll_edit.h and .cpp
- [ ] T008 [US1] Carry `newest` in `EditorContext`; order and `chosen` in `contextTargets`; stop at a refused choice in `toolbarTarget` (include/midigenesis/orchestration/contextual_actions.h, src/orchestration/contextual_actions.cpp)
- [ ] T009 [US1] Menu order and names of the bars in src/gui/context_ai_actions.cpp
- [ ] T010 [US1] Describe the newest part in include/midigenesis/shell/inspector.h, src/shell/inspector.cpp and src/gui/context_inspector.cpp; say in src/gui/timeline_view.cpp that bars aren't in use

## Phase 4: User Story 2 - A range brings its own tracks (P1)

**Goal**: tracks of the range that play. **Independent test**: Bass lane, then a section with Bass, Keys and an empty Lead.

- [ ] T011 [US2] Core cases in tests/core_standalone/mg4079_newest_part_check.cpp: playing tracks only; no track plays: all; locked: refused and no other target; the request's record has the same tracks and no new key
- [ ] T012 [US2] `tracksStartingIn` in include/midigenesis/timeline/range.h and src/timeline/range.cpp; use it for the target in src/orchestration/contextual_actions.cpp and for the row Tracks in src/shell/inspector.cpp
- [ ] T013 [US2] Window case in tests/gui/test_mg4079_action_range.cpp: every chosen track locked: no window, 0 requests, the message names the lock

## Phase 5: User Story 3 - "Widened" only when it is true (P2)

**Goal**: the notice is true. **Independent test**: a range that starts inside a bar, read for section and track.

- [ ] T014 [US3] Read the preview from the product service in tests/core_standalone/context_range_check.cpp; cases for section, track and notes
- [ ] T015 [US3] Pass "widened" only for the section target in src/orchestration/contextual_actions.cpp

## Phase 6: Polish

- [ ] T016 [P] One sentence in docs/guides/quickstart.md: the newest choice decides
- [ ] T017 Planted faults, each red alone and green after: old order in `toolbarTarget`; the same bars dragged again don't count; a derived range counts as a choice; the range's tracks with the empty Lead; the lock isn't a stop; "widened" for the track; the range line missing in the preview; the inspector shows the old note; a click on a selected note doesn't count; Create reads the selection again
- [ ] T018 Run the tests of quickstart.md and `ctest --preset agent-ninja-product`

## Dependencies

T001 -> T002 -> T003 -> T004 -> story 1 -> story 2 -> story 3 -> T017 -> T018. T016 any time.

## Parallel work

T016 beside everything. Within story 1, T010 beside T009 after T008.

## Strategy

First story 1: it stops the paid request for the wrong bars. Stories 1 and 2 join together, because a right range with wrong tracks costs the same.

# Tasks: Edit apply names a note that a move takes out of the key (MG-4152)

**Tests**: required. **CTest regex**: `^mg4152\.moved_note$` (touched area: `^backlog\.r8_006\.ac01$`, `^cli\.studio`).

## Phase 1: User Story 1 (P1)

Planted fault: the pitch-only condition (`was->second.second != place.second`) -> the move gives no warning and the
test fails.

- [X] T001 [US1] In applyOpWithReport (src/cli/studio/studio_edit.cpp) count a note as moved when `was->second != place` (tick or pitch); for a `move` op replace the leading "transposing moves" with "moving puts"
- [X] T002 [US1] Qt test tests/cli/studio/edit/test_mg4152_moved_note.cpp through the in-process studio command line: song in C major with a key change to G major at bar 2, F4 in bar 1, `{"op":"move","notes":[F],"delta_ticks":1920}` -> exit 0, exactly one warning starting `op 1: moving puts 1 note out of the key: F4, first at bar 2, outside G major`, the note now at bar 2; an E moved one bar in a C-major-only song -> no warning; a move with delta_ticks and delta_pitch together counted once
- [X] T003 Register `mg4152.moved_note` in tests/cli/CMakeLists.txt beside MG-2279 (Qt offscreen environment)

## Phase 2: Polish

- [X] T004 (built, g7-build7.log; mg4152.moved_note and backlog.r8_006.ac01 passed, g7-final-1.log; the pitch-only plant turned mg4152.moved_note red, g7-plants.tsv) Build after the gate; run the regexes; plant the fault once and record it caught

## Dependencies

T001 -> T002 -> T003 -> T004.

## Phase 3: Convergence

- [X] T005 Run `^mg4152\.moved_note$|^backlog\.r8_006\.ac01$|^cli\.studio` and the MG-2279 test from a77's q-try drop, then plant the pitch-only condition once and record it caught, per SC-001 and SC-002 (partial: written, not yet built or run) (gate 4c review 2026-12-25: the gate 4c build ran in place of the q-try drop: mg4152.moved_note, backlog.r8_006.ac01 (the MG-2279 test) and all 48 cli.studio* tests passed in test-product.log; the pitch-only plant was recorded caught under T004 (g7-plants.tsv))

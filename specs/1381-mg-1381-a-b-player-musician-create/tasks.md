# Tasks: Choose what a switch between A and B keeps: the bar or the time

**Input**: design documents in `specs/1381-mg-1381-a-b-player-musician-create/`
**Tests**: requested (constitution V), written with the code; their run is deferred to the final test run.

## Phase 1: Setup

- [x] T001 Read `include/midigenesis/export/ab_audition.h` and `src/gui/ab_audition_controller.cpp` for today's switching rule, start bar and loop handling

## Phase 2: Foundational

- [x] T002 Add `AbAlignment`, `abAlignmentName` and `planElapsedSwitch` to `include/midigenesis/export/ab_audition.h` and `src/export/ab_audition.cpp` as in `contracts/alignment.md` (FR-002, FR-005)

## Phase 3: User Story 1 - Same moment in time (P1)

**Goal**: a switch at 10.0 s lands at 10.0 s. **Independent test**: `gui.ab_audition.alignment_mode_kept_on_return`.

- [x] T003 [US1] Write the tests in `tests/gui/test_ab_audition.cpp`: landing at the same second (within 0.01 s), the end of the song, the start bar and the loop limits, today's rule unchanged
- [x] T004 [US1] Use the chosen rule in `AbAuditionController::switchTo` in `src/gui/ab_audition_controller.cpp`, with the loop kept on its bars (FR-002, FR-003)

## Phase 4: User Story 2 - The choice stays (P1)

**Goal**: nothing but the musician changes the choice. **Independent test**: four switches, a second load, stop and cancel.

- [x] T005 [US2] Keep the choice across load, stop, cancel and start bar in `src/gui/ab_audition_controller.h` (FR-004, FR-007)
- [x] T006 [US2] Add the list "Keep when switching" with its access key, spoken name and description to `src/gui/ab_audition_panel.cpp` (FR-001, FR-006)
- [x] T007 [P] [US2] Add the access key to the Compare dock table of `docs/lab/engineering/rounds/round3/ux/keyboard.md`

## Phase 5: Checks

- [x] T008 Register `gui.ab_audition.alignment_mode_kept_on_return` in `tests/qt/CMakeLists.txt` and add its row to `tests/test-audit.tsv`
- [x] T009 Compile the touched targets in Release without a warning
- [x] T010 Run the new tests and the existing A/B tests (SC-001..SC-003); run deferred to the final test run (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001, T002, then T003 and T004, then T005 and T006; T007 at any time; T008..T010 last.

## Implementation strategy

T001..T004 already give the second rule (first usable result); T005..T007 make it a lasting, reachable choice.

## Phase 6: Review corrections

- [x] T011 Change the access key of "Keep when switching" from Alt+K, which other panels of the window use, to Alt+Z, which none uses (FR-006)
- [x] T012 Compile the touched targets in Release without a warning

## Phase 7: Convergence

- [x] T013 Play from the second that the switch named when the sides were switched while stopped, not from the start bar of the new side, in `src/gui/ab_audition_controller.cpp`, with a check in `tests/gui/test_ab_audition.cpp` per FR-002 (contradicts)

## Phase 8: Convergence (a test for each half)

- [x] T014 Test slot elapsedTimeInThePlayer: the choice before anything is loaded, a paused pair that stays paused, the end of the song, the start bar and the loop as the player applies them, and one landing for both choices at one tempo, per FR-002, FR-004, FR-005, FR-007 and Edge Cases (partial) (written, not run)

Review of T014 (2026-12-13): the one-tempo part now also checks that the switch lands at 10 s, not only that both choices agree.

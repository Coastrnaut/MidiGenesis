# Tasks: A fair pair of candidates from one seed

**Input**: design documents in `specs/1384-mg-1384-a-b-player-musician-interact-part-3/`
**Tests**: requested (constitution V), written with the code; their run is deferred to the final test run.

## Phase 1: Setup

- [x] T001 Add `include/midigenesis/orchestration/fair_ab.h` with the request, pair, origin and verdict of `data-model.md`

## Phase 2: Foundational

- [x] T002 Read the recorded origin of a candidate from the job records in `src/orchestration/fair_ab.cpp` (FR-003, FR-005)

## Phase 3: User Story 1 - Ask for a fair pair (P1)

**Goal**: two stored candidates from one seed. **Independent test**: `cli.candidate.fair_ab_seed_lock`.

- [x] T003 [US1] Write `tests/core_standalone/fair_ab_check.cpp`: equal recorded seeds and tracks, same notes when repeated, refusals, unchanged song
- [x] T004 [US1] Make the pair in `src/orchestration/fair_ab.cpp`: plain generation, then the second job with the setting, both from the same starting version (FR-002, FR-004, FR-007, FR-008)
- [x] T005 [US1] Add the request controls to the A/B page in `src/gui/compare_dock.cpp` and open the pair afterwards (FR-001, FR-007, FR-008)

## Phase 4: User Story 2 - See how each side was made (P1)

**Goal**: seed and track of both sides. **Independent test**: `gui.ab_audition.fair_pair`.

- [x] T006 [US2] Judge two origins in `src/orchestration/fair_ab.cpp` (FR-006)
- [x] T007 [US2] Show both origins and the verdict in `src/gui/ab_audition_panel.cpp`, filled by `src/gui/compare_dock.cpp` (FR-005, FR-006)
- [x] T008 [US2] Write `fairPairInPanel` in `tests/gui/test_ab_audition.cpp`

## Phase 5: Checks

- [x] T009 Register both tests (`tests/ab_player.cmake`, `tests/qt/CMakeLists.txt`) and add their rows to `tests/test-audit.tsv`
- [x] T010 Add the new controls to `docs/lab/engineering/rounds/round3/ux/keyboard.md` and `capability-map.md`
- [x] T011 Compile the touched targets in Release without a warning
- [x] T012 Run both tests and the A/B tests (SC-001..SC-004); run deferred to the final test run (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001, T002, then T003..T005, then T006..T008; T009..T012 last.

## Implementation strategy

T001..T005 give the fair pair; T006..T008 make it visible for every pair.

## Phase 6: Review corrections

- [x] T013 Read the method of each side as plain, a known setting or another way, and call a pair fair only when exactly one setting differs (`src/orchestration/fair_ab.cpp`, FR-006)
- [x] T014 Make side A of the motif setting with "fits the other tracks" and report the extra plain candidate (FR-004)
- [x] T015 Refuse a track whose name isn't unique before anything is stored (Edge Cases)
- [x] T016 One self-test case for each wrong combination in `tests/core_standalone/fair_ab_check.cpp`, and the refusal after a failed save in `fairPairInPanel`
- [x] T017 Compile the touched targets in Release without a warning

## Phase 7: Convergence

- [x] T018 Say that both sides have the same notes when the setting changed nothing, instead of refusing side B as "made the same way" (the store keeps equal notes once), in `src/orchestration/fair_ab.cpp` and `src/gui/compare_dock.cpp`, with the case `equal notes` in `tests/core_standalone/fair_ab_check.cpp` per Edge Cases (contradicts)

## Phase 8: Amendment 001

The tasks and what is still open are in `amendments/001.md`.

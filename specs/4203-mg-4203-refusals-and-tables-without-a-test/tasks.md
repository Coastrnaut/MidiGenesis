# Tasks: Two stated refusals of the change walk get a test, and a table no longer names a retired check

**Input**: Design documents from `specs/4203-mg-4203-refusals-and-tables-without-a-test/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/refusals.md

**Tests**: required (ledger criteria with a planted failure).

## Phase 1: Setup

None: existing test program and files.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - A locked part and a song open for reading only stay as they are (Priority: P1)

**Goal**: each refusal of contracts/refusals.md is reached. **Independent test**: `backlog.r8_225.ac01`.

- [x] T001 [US1] Case in `tests/core_standalone/change_walk_check.cpp`: the walk was started before the lock; stale with all and with some changes
  accepted; nothing written (scenario 3)
- [x] T002 [US1] Case in `tests/core_standalone/change_walk_check.cpp`: up to date, the stored version has the lock and changed notes in the locked
  track; `ws.service.locked` with "alters locked material"; nothing written (scenario 1, first way)
- [x] T003 [US1] Case in `tests/core_standalone/change_walk_check.cpp`: up to date, the stored version is without the lock; `ws.service.locked` with
  "lock_change"; nothing written (scenario 1, second way)
- [x] T004 [US1] Case in `tests/core_standalone/change_walk_check.cpp`: up to date, some changes accepted; `review.walk.revalidate` with `ingest.lock`;
  nothing written (scenario 2)
- [x] T005 [US1] Case in `tests/core_standalone/change_walk_check.cpp`: a lock on another track; the walk is applied (edge case)
- [x] T006 [US1] Case in `tests/core_standalone/change_walk_check.cpp`: read-only, all and some accepted, `ws.service.read_only`, nothing written; then
  writable again, applied (scenarios 4 and 5)

## Phase 4: User Story 2 - The table says truthfully whether something checks it (Priority: P2)

**Goal**: no claim of a check that is not run. **Independent test**: reading.

- [x] T007 [P] [US2] Note and the rows `governance.r8_dispositions` and `governance.r8_dispositions_selftest` in `tests/governance/dispositions.json` by
  data-model.md; first comment of `tools/repo_check/checks/dispositions.cpp`
- [x] T008 [P] [US2] Comparison of the table with the registered governance tests, by name, with the counts, in
  `C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/dispositions-comparison.md` (compared once, on 2026-12-22, at commit 9ad061f557: rows of the table 452, registered governance tests 283, in both 270, rows without a registered test 182, registered tests without a row 13)

## Phase 5: Polish

- [x] T009 Run the test of quickstart.md; it passes (22 December 2026, Windows, Release: `ctest --preset agent-ninja-release -R "^backlog\.r8_225\.ac01$"`: 1 of 1 passed; C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md)
- [x] T010 Plant the faults 4203a to 4203c of quickstart.md, note what fails, take each back; write
  `C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md` (22 December 2026, the test failed at: 4203a line 145, scenario 1; 4203b line 141, scenario 2, expected `review.walk.revalidate` (`ingest.lock`), got `ws.service.locked`; 4203c line 177, scenario 4, expected `ws.service.read_only`, got `ws.store.read_only`)

## Dependencies

T001 to T006 are in one file, one after the other. T007 and T008 need nothing. T009 and T010 come last.

## Strategy

Story 1 alone closes the gap in MG-2498. Story 2 can follow on its own.

## Phase 6: Convergence

- [X] T011 Put the comparison of the table with the registered governance tests (names and counts: 452 rows, 283 tests, 270 in both, 182 rows without a test, 13 tests without a row) where the table's note says it is, specs/4203-mg-4203-refusals-and-tables-without-a-test/evidence/dispositions-comparison.md, or change the note in tests/governance/dispositions.json:3 to name where it is kept; today the note names a file that does not exist, per FR-006 and SC-004 (missing) (2026-12-24: kept in converge.md; the note at tests/governance/dispositions.json:3 names it, 14f0ad55fb; governance.dispositions_note passed, test-2.log)
- [X] T012 Name the log of the planted runs 4203a to 4203c (which line of change_walk_check fails for each) in converge.md, read from C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md, per SC-002 (partial: the plants are not in the gate and no log is named in the repository) (2026-12-24: converge.md section "Planted faults 4203a to 4203c", 14f0ad55fb)
- [ ] T013 Once MG-4231 gives the change walk a window or a command, add a test that applies a walk from there on a locked and on a read-only song (codes `ws.service.locked`, `review.walk.revalidate`, `ws.service.read_only`, `ws.service.stale`), per FR-001..FR-004 and SC-001 (missing: applyChangeWalk has no caller outside tests)

## Gate 4c review (2026-12-25)

- T013 open: applyChangeWalk still has no caller outside tests (waits for MG-4231).

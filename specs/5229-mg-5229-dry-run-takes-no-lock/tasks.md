# Tasks: A dry run takes no run lock and reads no key ring

**Input**: Design documents from `/specs/5229-mg-5229-dry-run-takes-no-lock/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/dry-run-plan.md

**Tests**: asked for (test first). A box is ticked only from a reviewer's report or a test log.

**Format**: `[ID] [P?] [Story?] Description with file path`

## Phase 1: Setup

- [ ] T001 The count of the locks asked for, `testing::locksAskedFor()`, in tests/tools/real_validation.h and tests/tools/real_validation.cpp
- [ ] T002 Register `backlog.mg_5229.<name>` in tests/qt/CMakeLists.txt

## Phase 2: User Story 1 - Plan the next run while a lane is running (P1)

**Goal**: no lock, no live record. **Independent test**: `dryRunTakesNoLock`.

- [ ] T003 [US1] Tests `dryRunTakesNoLock` (four commands with a lock that can't be had; a real run is still refused) and `dryRunOpensNoLiveRecord` in tests/qt/test_real_validation_authz.cpp
- [ ] T004 [US1] The share of a real dry run without paths, and the run lock only for a run that needs it, in tests/tools/real_validation.cpp
- [ ] T005 [US1] `--spend-records` on a real dry run: the path checks and no file, in tests/tools/real_validation.cpp

## Phase 3: User Story 2 - The plan says what it doesn't know (P1)

**Goal**: "accepted" promises nothing about the money left. **Independent test**: `dryRunSaysWhatItDidNotRead`.

- [ ] T006 [US2] Test `dryRunSaysWhatItDidNotRead` in tests/qt/test_real_validation_authz.cpp: the sentence, `recorded_amounts` = `not_read`, no amount as spent or left, the refusal of a run that alone is above a cap
- [ ] T007 [US2] The caps, the credit gate, the song cap, the limits and the preflight of `production` in tests/tools/real_validation.cpp

## Phase 4: After the outside reading

- [ ] T010 [US2] `dryRunSaysWhatItDidNotRead` for the end date and `--allowance-usd` of all four commands and the upper limits of `production`; `dryRunLeavesTheRecordOfARunAlone` and `practiceDryRunAddsNothingToAResult`; in tests/qt/test_real_validation_authz.cpp
- [ ] T011 [US2] `production` uses the fixed limits of the other commands and says "at most"; the last line of an accepted plan; in tests/tools/real_validation.cpp
- [ ] T012 [US1] A folder that holds a run is refused, and a dry run never adds to a result, in tests/tools/real_validation.cpp

## Phase 5: Polish

- [ ] T008 Build, then `ctest -R "mg_5229|real_validation|real_song|fsc|fsa"` on the merged tree; the log is named here
- [ ] T009 The planted fault of AC-3 (a real dry run asks for the lock), after the owner's own yes; the log is named here

## Dependencies

- T001 and T002 first; T003 before T004 and T005; T006 before T007; T010 before T011 and T012; T008 last. T009 waits for the owner.

## Implementation strategy

Both stories join together: without the second the first would mislead.

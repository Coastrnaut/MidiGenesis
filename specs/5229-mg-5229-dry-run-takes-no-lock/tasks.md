# Tasks: A dry run takes no run lock and reads no key ring

**Input**: Design documents from `/specs/5229-mg-5229-dry-run-takes-no-lock/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/dry-run-plan.md

**Tests**: asked for (test first). A box is ticked only from a reviewer's report or a test log.

**Format**: `[ID] [P?] [Story?] Description with file path`

## Phase 1: Setup

- [x] T001 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.mg_5229.dryRunTakesNoLock no. 1674 Passed) The count of the locks asked for, `testing::locksAskedFor()`, in tests/tools/real_validation.h and tests/tools/real_validation.cpp
- [x] T002 (the log of gate 30: backlog.mg_5229.* no. 1674 to 1678 Passed) Register `backlog.mg_5229.<name>` in tests/qt/CMakeLists.txt

## Phase 2: User Story 1 - Plan the next run while a lane is running (P1)

**Goal**: no lock, no live record. **Independent test**: `dryRunTakesNoLock`.

- [x] T003 [US1] (the log of gate 30: no. 1674 and 1675 Passed) Tests `dryRunTakesNoLock` (four commands with a lock that can't be had; a real run is still refused) and `dryRunOpensNoLiveRecord` in tests/qt/test_real_validation_authz.cpp
- [x] T004 [US1] (the log of gate 30: dryRunTakesNoLock no. 1674, dryRunOpensNoLiveRecord no. 1675 Passed) The share of a real dry run without paths, and the run lock only for a run that needs it, in tests/tools/real_validation.cpp
- [x] T005 [US1] (the log of gate 30: dryRunOpensNoLiveRecord no. 1675 Passed) `--spend-records` on a real dry run: the path checks and no file, in tests/tools/real_validation.cpp

## Phase 3: User Story 2 - The plan says what it doesn't know (P1)

**Goal**: "accepted" promises nothing about the money left. **Independent test**: `dryRunSaysWhatItDidNotRead`.

- [x] T006 [US2] (the log of gate 30: dryRunSaysWhatItDidNotRead no. 1676 Passed) Test `dryRunSaysWhatItDidNotRead` in tests/qt/test_real_validation_authz.cpp: the sentence, `recorded_amounts` = `not_read`, no amount as spent or left, the refusal of a run that alone is above a cap
- [x] T007 [US2] (gate 31, run 20261230T222057Z at 7a6ffd4fdd, C:/GIT/MidiGenesis-tmp/evidence-backup-g31/test-product.log, sha256 690cf4d1ce: backlog.mg_5229.dryRunSaysWhatItDidNotRead no. 1676, dryRunRefusesASongCapAboveTheShare no. 1677 Passed) The caps, the credit gate, the song cap, the limits and the preflight of `production` in tests/tools/real_validation.cpp

## Phase 4: After the outside reading

- [x] T010 [US2] (the log of gate 30: no. 1676, 1677 and 1678 Passed) `dryRunSaysWhatItDidNotRead` for the end date and `--allowance-usd` of all four commands and the upper limits of `production`; `dryRunLeavesTheRecordOfARunAlone` and `practiceDryRunAddsNothingToAResult`; in tests/qt/test_real_validation_authz.cpp
- [x] T011 [US2] (the log of gate 30: dryRunSaysWhatItDidNotRead no. 1676, dryRunTakesNoLock no. 1674 Passed) `production` uses the fixed limits of the other commands and says "at most"; the last line of an accepted plan; in tests/tools/real_validation.cpp
- [x] T012 [US1] (the log of gate 30: no. 1677 and 1678 Passed) A folder that holds a run is refused, and a dry run never adds to a result, in tests/tools/real_validation.cpp

## Phase 5: Polish

- [x] T008 Build, then `ctest -R "mg_5229|real_validation|real_song|fsc|fsa"` on the merged tree; the log is named here: the log of T001 (the whole product suite), 46 of these 47 names Passed, fullsong.fsc_qualify_local skipped, because it needs a local model
- [x] T009 (C:/GIT/MidiGenesis-tmp/closeout/plant-MG-5229-T009-P1.log at 4815c366b6: backlog.mg_5229.dryRunTakesNoLock red for the planted lock, green after the revert; tested files unchanged to 61ca852466; C:/GIT/MidiGenesis-tmp/closeout/reads-low-9-fixed.md, sha256 4f17cb94c5, independent reader, read at 71f2c8ef5f, section 1) The planted fault of AC-3 (a real dry run asks for the lock), after the owner's own yes; the log is named here

## Dependencies

- T001 and T002 first; T003 before T004 and T005; T006 before T007; T010 before T011 and T012; T008 last. T009 waits for the owner.

## Implementation strategy

Both stories join together: without the second the first would mislead.

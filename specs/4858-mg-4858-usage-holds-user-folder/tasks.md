# Tasks: Usage holds survive a cleaned temporary folder (MG-4858)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/usage-record.md, quickstart.md
**Tests**: required. Plants are patch files outside the repository, named in brackets; each puts one old fault back and must turn its test red.
A box is ticked from a build or test log only.

## Phase 1: Setup

- [ ] T001 Test seams for the old place: `setOldUsageFolder` in include/midigenesis/qt/cli_studio_route.h and `MG_TEST_USAGE_OLD_DIR` (stand-in only) in src/qt/cli_studio_route.cpp

## Phase 2: Foundational

- [ ] T002 `SharedUsage::readAnew` (`read_anew`), `kUsageStateMissingCode` and `stricterUsage` in include/midigenesis/ai/cli_usage_reader.h and src/ai/cli_usage_reader.cpp, by the table in data-model.md
- [ ] T003 Rule test for each row of that table, both orders, in tests/ai/cli_usage_reader_check.cpp [looser-merge]

## Phase 3: User Story 1 - A hold outlives the temporary folder (P1)

**Goal**: the record lies in the user's own data. **Independent test**: hold, empty the temporary folder, second route with another one: held.

- [ ] T004 [US1] `holdsLiveInTheUsersOwnFolder` in tests/qt/test_claude_cli_usage_reader.cpp: a route of the real program with a login of its own, two temporary folders, each kind of hold [temp-folder]
- [ ] T005 [US1] `userClaudeFolder` and `usageShareFolder()` in src/qt/cli_studio_route.cpp; the folder is made where a record is prepared
- [ ] T006 [US1] Help texts in the same way: `storedHelpPath` in src/qt/cli_studio_route.cpp; a planted text in the temporary folder is not used, tested in tests/qt/test_claude_cli_usage_reader.cpp [temp-help]

## Phase 4: User Story 2 - Holds of an earlier version are taken over (P1)

**Goal**: no hold is lost by the update. **Independent test**: old hold, one look, old place emptied: held.

- [ ] T007 [US2] `oldHoldsAreTakenOver`, `theStricterHoldCounts`, `aClearedStopStaysCleared`, `anUnreadableOldRecordHolds` in tests/qt/test_claude_cli_usage_reader.cpp [no-takeover, stop-revived]
- [ ] T008 [US2] `takeOverOldUsage()` in src/qt/cli_studio_route.cpp, called by `storedUsageHold()` and `prepareUsageState()`
- [ ] T009 [US2] Batch path with typed figures: old hold, refused; old place emptied, refused again, in tests/cli/factory/test_factory_hold_before_start.cpp [no-takeover]
- [ ] T010 [US2] The stand-in is set when the reader is made in src/cli_ws/factory_host.cpp

## Phase 5: User Story 3 - A lost record is not "no hold" (P1)

**Goal**: ruling 294. **Independent test**: send, remove the record, typed figures: refused until a reading succeeded.

- [ ] T011 [US3] `aLostRecordNeedsAReading` (missing, then a failed reading, then a new start, then a good one) `aFirstStartWorks` and `aFirstRecordThatCannotBeMadeStartsNothing` in tests/qt/test_claude_cli_usage_reader.cpp [missing-is-no-hold, failure-ends-it, no-record-at-first-send]
- [ ] T012 [US3] `usedBefore()`, the used mark, `read_anew` and `keepUsageRecord()` in src/qt/cli_studio_route.cpp
- [ ] T013 [US3] `usageHoldCode` in src/ai/factory/factory_run.cpp knows the new code; batch path in tests/cli/factory/test_factory_hold_before_start.cpp: song 1, record removed, typed figures: exit 4 and no start [factory-code]
- [ ] T014 [US3] The refused press reads the usage: src/gui/cli_send_preview.cpp and tests/gui/test_cli_send_preview.cpp [press-refused-again]

## Phase 6: Polish

- [ ] T015 docs/cli/README.md: folder, takeover, `cli.usage.state_missing`
- [ ] T016 Run quickstart.md and every plant; keep the logs outside the repository

## Dependencies

T001, T002 before the rest. US1 before US2 (folder). US3 needs T005. Tests of one story can be written side by side with its code; T003, T009, T014 are in files of their own.

## Implementation strategy

US1 with US2 is the smallest safe step: US1 alone would lose the holds of the earlier version.

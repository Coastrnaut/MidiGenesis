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

- [ ] T011 [US3] `aLostRecordNeedsAReading` (missing, then a failed reading, then a new start, then a good one) `aFirstStartWorks` and `aFirstRecordThatCannotBeMadeStartsNothing` in tests/qt/test_claude_cli_usage_reader.cpp [missing-is-no-hold, failure-ends-it, no-record-at-start, record-failure-ignored]
- [ ] T012 [US3] `usedBefore()`, the used mark, `read_anew` and `recordStart()` in src/qt/cli_studio_route.cpp
- [ ] T013 [US3] `usageHoldCode` in src/ai/factory/factory_run.cpp knows the new code; batch path in tests/cli/factory/test_factory_hold_before_start.cpp: song 1, record removed, typed figures: exit 4 and no start [factory-code]
- [ ] T014 [US3] The refused press reads the usage: src/gui/cli_send_preview.cpp and tests/gui/test_cli_send_preview.cpp [press-refused-again]

- [ ] T017 [US3] `recordStart()` in the factory's `beforeStart` (src/qt/factory_cli_route.cpp), set in src/cli_ws/factory_host.cpp, src/gui/factory_ask_view.cpp and src/gui/studio_shell.cpp
- [ ] T018 [US3] Batch with typed figures: its own start leaves the record; removed: exit 4; the lock held: exit 4, in tests/cli/factory/test_factory_hold_before_start.cpp [only-the-window-records]; Ask view and Run page: `songStartLeavesTheUsageRecord` in tests/gui/test_local_only_stops_claude_code.cpp [ask-does-not-record, run-page-does-not-record]
- [ ] T019 [US3] `aHoldAtTheLastMomentCounts` and `withoutTheLockNothingStarts` in tests/qt/test_claude_cli_usage_reader.cpp [no-second-look, lock-ignored]
- [ ] T020 [US2] `holdsOnlyInTheOldestRecordCount`, and the emptied place in `anUnreadableOldRecordHolds`, in tests/qt/test_claude_cli_usage_reader.cpp [v3-ignored, unreadable-not-noted]
- [ ] T021 [US1] `usageHoldsFolder()` with a planted data root: `theHoldsFolderIsTheUsersData` in tests/qt/test_claude_cli_usage_reader.cpp [temp-folder]
- [ ] T022 [US3] Texts of an unreadable and of a lost record in src/qt/cli_studio_route.cpp, their words checked in tests/qt/test_claude_cli_usage_reader.cpp [old-words]

- [ ] T023 [US2] Ruling 332, the rule: `SharedUsage::refused`, `noteRefusedLimit()`, `refusedLimit()`, `mergeSharedReading()` and `stricterUsage()` in src/ai/cli_usage_reader.cpp; tested in tests/ai/cli_usage_reader_check.cpp [one-reset-time, unknown-time-ignored, old-reading-ends-it, merge-drops-refused, one-window-length, stored-end-moves]
- [ ] T025 [US2] Ruling 332, the studio: src/qt/cli_studio_route.cpp; `aRefusedLimitHoldsUntilItsReset` [newer-figures-win, takeover-time-not-kept], `bothLimitsKeepTheirOwnReset` [five-hour-time-for-both] and `aRefusedLimitWithoutAResetNeedsAReading` in tests/qt/test_claude_cli_usage_reader.cpp
- [ ] T026 [US2] Ruling 332, the batch: src/ai/factory/factory_run.cpp; tests/cli/factory/test_factory_reset_wait.cpp and tests/cli/factory/test_factory_hold_before_start.cpp [limit-marks-a-song]
- [ ] T027 [US2] Ruling 332, the send window: src/gui/cli_send_preview.cpp; `aRefusedLimitIsReadAtThePress` in tests/gui/test_cli_send_preview.cpp [limit-press-refused]
- [ ] T028 [US3] The record comes after every other last look: `aSendStoppedByTheLastLookLeavesNoTrace` in tests/qt/test_claude_cli_usage_reader.cpp, with MG-4805's look once both are merged [recorded-too-early]
- [ ] T029 [US2] A refusal without a figure, a time or a known status: `StreamUsage::weeklyRejected`, `refusedInReply()`, `addRefusedLimits()` in src/ai/cli_usage_reader.cpp, `cliLimitOfReply()` in src/ai/provider/claude_cli_stream.cpp, `shareReplyReading()` in src/qt/cli_studio_route.cpp; tests/ai/cli_usage_reader_check.cpp, `aRefusalWithoutAFigureHolds` and `aRefusalInWordsHolds` in tests/qt/test_claude_cli_usage_reader.cpp [weekly-needs-a-figure, words-not-stored]
- [ ] T030 [US2] A refusal that cannot be written: `rememberRefusedLimits()` in src/qt/cli_studio_route.cpp; `anUnstoredRefusalHoldsInThisProgram` in tests/qt/test_claude_cli_usage_reader.cpp [unwritten-is-forgotten]
- [ ] T031 [US2] A late refusal holds nothing: src/qt/cli_studio_route.cpp; `aLateRefusalHoldsNothing` in tests/qt/test_claude_cli_usage_reader.cpp [late-refusal-holds]
- [ ] T032 [US2] The last look, for the last song and an interleave: src/ai/factory/factory_run.cpp; tests/cli/factory/test_factory_hold_before_start.cpp [last-look-marks]
- [ ] T033 [US2] A batch with typed figures stores a refusal: `FactoryCliRouteFacts::usageLimits` in src/qt/factory_cli_route.cpp, set in src/cli_ws/factory_host.cpp; tests/cli/factory/test_factory_hold_before_start.cpp [typed-batch-stores-nothing]
- [ ] T034 [US2] Each press after a refusal reads: src/gui/cli_send_preview.cpp and `pastLimit` in src/qt/cli_studio_route.cpp; `afterARefusedLimitEachPressReads` in tests/gui/test_cli_send_preview.cpp [press-shows-refusal-again, old-figures-answer-the-press]
- [ ] T035 [US2] A later reply ends only its own window: `aLaterReplyEndsOnlyItsOwnWindow` in tests/qt/test_claude_cli_usage_reader.cpp [unknown-figure-ends-it, old-reading-ends-it]
- [ ] T036 [US2] An unnamed refusal without figures waits for the figures with `--wait-for-reset`, as MG-3910 says; both codes and two jobs are tested; the text of the stop without a wait: src/ai/factory/factory_run.cpp; tests/core_standalone/factory_reset_wait_check.cpp [unnamed-refusal-stops, unnamed-stop-says-nothing]
- [ ] T037 [US2] After the whole window only a reading that worked ends a limit: `afterTheWindowOnlyAReadingThatWorkedEndsTheLimit` in tests/qt/test_claude_cli_usage_reader.cpp [time-alone-ends-it]
- [ ] T024 [US3] `withoutTheUsedMarkNothingStarts` in tests/qt/test_claude_cli_usage_reader.cpp [mark-failure-ignored]; an old hold during the check of the program in tests/cli/factory/test_factory_hold_before_start.cpp

## Phase 6: Polish

- [ ] T015 docs/cli/README.md: folder, takeover, `cli.usage.state_missing`
- [ ] T016 Run quickstart.md and every plant; keep the logs outside the repository

## Dependencies

T001, T002 before the rest. US1 before US2 (folder). US3 needs T005. Tests of one story can be written side by side with its code; T003, T009, T014 are in files of their own.

## Implementation strategy

US1 with US2 is the smallest safe step: US1 alone would lose the holds of the earlier version.

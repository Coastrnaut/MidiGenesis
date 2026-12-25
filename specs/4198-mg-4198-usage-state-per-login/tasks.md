# Tasks: Usage state per login

**Input**: Design documents from `specs/4198-mg-4198-usage-state-per-login/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/usage-state-files.md

**Tests**: requested (spec Independent Tests, SC-001..SC-005); planted stand-in only.

## Phase 1: Foundational

- [X] T001 Replace `kUsageSharedFileName` with `kUsageSharedFileNameV3` ("midigenesis-claude-usage-shared-v3.json", read only), add `kUsageStateUnreadableCode` ("cli.usage.state_unreadable") and declare `usageStateFileName(loginKey)` in include/midigenesis/ai/cli_usage_reader.h
- [X] T002 Implement `usageStateFileName` ("midigenesis-claude-usage-state-v4-" + first 16 hex digits of the login key + ".json") in src/ai/cli_usage_reader.cpp

## Phase 2: User Story 1 - A stop of one login survives another login's reads (P1)

**Independent test**: two settings folders, one share folder: A model-reply (1 read, paused), B good (1 read), A again refused, 0 reads.

- [X] T003 [US1] Route every read and write of the state to the login's own file (`usageStateFileName(usageLoginKeyNow())`) in readUsage, beginUsageRun, clearSuspectedStop, shareReplyReading and logShareWriteFailure in src/qt/cli_studio_route.cpp
- [X] T004 [US1] Add `"login"` (16 hex digits) to every start-log line in logReadStart in src/qt/cli_studio_route.cpp
- [X] T005 [US1] Add slot `twoLoginsKeepTheirOwnState` (cases 5a-5c, failure count of A unchanged by B, two files, no path in the names) to tests/qt/test_claude_cli_usage_reader.cpp

## Phase 3: User Story 2 - The state of today's file is never lost (P1)

**Independent test**: planted v3 file with a stop for this login, another login, damaged, no login; own file damaged.

- [X] T006 [US2] Add a loader with a 2 s retry that tells missing from unreadable ("cannot be opened, damaged, another schema, or another or no login named") for the own file in src/qt/cli_studio_route.cpp
- [X] T007 [US2] Add the takeover: with no own file, classify the v3 file (this login: copy its bytes into the own file under the write lock after re-checking, log "state taken over from midigenesis-claude-usage-shared-v3.json"; another login: ignore; unreadable or no login: refusal); never write the v3 file, in src/qt/cli_studio_route.cpp
- [X] T008 [US2] Refuse with `cli.usage.state_unreadable` (message names the file and "check the file and then repair or remove it; the program never changes it") in the look of readUsage and in clearSuspectedStop; skip the reply write in shareReplyReading; make writeShared leave an unreadable own file as it is, in src/qt/cli_studio_route.cpp
- [X] T009 [US2] Update existing slots to the own file name (planting, reading back; `rejectedSharedFilesForceARead` damaged and other-login cases now expect the refusal; `olderProgramFileIsNeverTouched` checks the v3 and /2 files byte-identical) in tests/qt/test_claude_cli_usage_reader.cpp, tests/cli/factory/test_factory_auto_usage.cpp and tests/cli/factory/test_factory_reset_wait.cpp
- [X] T010 [US2] Add slots `previousFileTakenOver` and `unreadableStateStopsReads` to tests/qt/test_claude_cli_usage_reader.cpp

## Phase 4: User Story 3 - One reading per login with two logins (P2)

- [X] T011 [US3] Add slot `sixtyLanesWhileAnotherLoginReads` (60 lanes of the default login and one slow lane of a second login: 1 read each) to tests/qt/test_claude_cli_usage_reader.cpp

## Phase 5: Polish

- [X] T012 Update the comments that name the shared file in include/midigenesis/qt/cli_studio_route.h and include/midigenesis/ai/cli_usage_reader.h
- [X] T013 Build the needed targets through the build token and run the targeted tests (the 66 set of the c1605ffea8 drop plus test_claude_cli_usage_reader, core.cli_usage_reader, cli.factory_auto_usage, cli.factory_reset_wait, governance.interface_index) through the test token

## Dependencies

T001-T002 first; T003-T004 before T005; T006-T008 before T009-T011; T013 last. US1 and US2 share src/qt/cli_studio_route.cpp, so they are done in order; test slots T005, T010 and T011 are in one file.

## Implementation Strategy

US1 (the fault) and US2 (no stop lost) together are the minimum that can be handed to research; US3 proves no new reads.

## Phase 6: Convergence

The code and the tests are written (reader's check of round 2); no build or run of them has a log yet.

- [X] T014 Run test_claude_cli_usage_reader, core.cli_send_guard and core.factory_reset_wait with a saved log: extraUsageWhileTheStateIsLockedHoldsEveryLane, extraUsageBesideTheStateBindsALaneThatIsReading, extraUsageBesideTheStateBindsALanesOwnReply, expiredExtraUsageMarkIsRenewed, extraUsageNoteThatCannotBeReadIsNamed, clearingWhenTheStateTurnsUnreadableClearsNothing per FR-010, SC-006, FR-007 (partial)
- [ ] T015 Show that planted-usage-guard-note-not-seen-at-read-end, -note-not-seen-by-own-reply, -unreadable-note-not-named, -unreadable-note-goes-into-the-state and -clear-says-cleared turn those tests red, with a saved log per FR-010, FR-007 (partial)

## Phase 7: Convergence

The code and the tests are written (reader's check of the joint branch); no build or run of them has a log yet.

- [X] T016 Run test_claude_cli_usage_reader with a saved log: typedFiguresMeetThePreviousProgramsExtraUsage, typedFiguresMeetALockedStateFile per FR-011, SC-007 (partial)
- [X] T017 Show that planted-usage-guard-previous-file-not-seen turns typedFiguresMeetThePreviousProgramsExtraUsage red, with a saved log per FR-011 (partial)

## Phase 8: Convergence

- [ ] T018 Run the five planted reverts named in T015 against test_claude_cli_usage_reader and keep one red log per plant, per FR-010/FR-007 (partial)

## Gate 4c review (2026-12-25)

- T015 and T018 open: the planted-usage-guard-*.patch files exist in spec-handover/, but no red log of any of the five plants is saved.

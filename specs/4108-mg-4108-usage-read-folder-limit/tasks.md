# Tasks: Usage-read limit for the whole share folder (MG-4108)

**Input**: Design documents from `specs/4108-mg-4108-usage-read-folder-limit/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/folder-limit.md, quickstart.md

**Tests**: requested by the spec (FR-010, SC-001..SC-006); every test uses the planted stand-in and a made-up clock.

## Phase 1: Setup

- [X] T001 Restate the constants in include/midigenesis/ai/cli_usage_reader.h: `kUsageFolderLimitFailures = 8`, `kUsageFolderLimitWaitSeconds = 1800`, `kUsageStartGraceSeconds = 30`, and the codes `cli.usage.folder_limit` and `cli.usage.start_record_unwritable`; schema `kUsageSharedSchema` becomes `mg.cli_usage_shared/3` with `/2` accepted on read

## Phase 2: Foundational (shared file /3 and the decision)

- [X] T002 Add to `SharedUsage` in include/midigenesis/ai/cli_usage_reader.h: `nextReadDue` (integer s, "0: none"), `startSeq` (integer), `openStart` (optional `{n, at, lane, pid}`), `modelReplyStop` (optional `{at, lane}`, "no expiry"); parse and write them in src/ai/cli_usage_reader.cpp (a /2 file parses "with `start_seq` 0, no `open_start`, no `next_read_due`, no stop")
- [X] T003 Add `enum class UsageStepKind { Use, Stopped, Charge, Wait, CountDead, FolderLimit, Read }`, `struct UsageStep` and `UsageStep decideUsageStep(const SharedUsage*, std::int64_t charged, std::int64_t now, std::int64_t holdSeconds, std::int64_t readLimitSeconds)` in include/midigenesis/ai/cli_usage_reader.h and src/ai/cli_usage_reader.cpp, in the order of data-model.md (Use, Stopped, Charge, Wait for an open record, CountDead, FolderLimit, Wait for the hold, Read), with `failuresInRow = max(0, failed_reads - failed_reads_at_success)`
- [X] T004 Add `std::string usagePauseText(...)` helpers in src/ai/cli_usage_reader.cpp giving the message of each code in contracts/folder-limit.md (reason, failures in a row, due time in UTC and EST or the clearing step, an action)
- [X] T005 [P] Decision table and /3 round trip in tests/ai/cli_usage_reader_check.cpp (every row of data-model.md; a /2 file; a stop never expiring at +24 h; a reply reading leaving the count unchanged)

## Phase 3: User Story 1 - Failing reads stop after eight (P1)

**Goal**: 8 starts, none for 30 minutes, then 1; a failure gives 30 more; a success gives 0.

**Independent test**: `folderLimitEightThenThirtyMinutes` in tests/qt/test_claude_cli_usage_reader.cpp.

- [X] T006 [US1] In src/qt/cli_studio_route.cpp replace the look's own rules by `decideUsageStep`; on a failed read, under the write lock, set `next_read_due = failure time + 1800` when the failures in a row reach 8 or more, and clear it on a good read; a reply reading never touches the counters (FR-002)
- [X] T007 [US1] FolderLimit gives `cli.usage.folder_limit` with the pause text, not retried by the run's retry loop, in src/qt/cli_studio_route.cpp (src/cli_ws/factory_host.cpp retries only `cli.usage.reader_failed`)
- [X] T008 [US1] Test `folderLimitEightThenThirtyMinutes` in tests/qt/test_claude_cli_usage_reader.cpp: made-up clock, failing stand-in, lanes arriving every step; 8 starts, none until +1800 s, 1 start, it fails, none for another 1800 s, then a good read gives count 0

## Phase 4: User Story 2 - A suspected model reply stops the whole folder (P1)

**Goal**: the first suspected reply stops every read until a person clears it.

**Independent test**: `suspectedReplyStopsTheFolder`.

- [X] T009 [US2] In src/qt/cli_studio_route.cpp, a read ending in `cli.usage.reader_model_reply_suspected` writes `model_reply_stop {at, lane}` with its failure; Stopped gives that code with the stop text
- [X] T010 [US2] Add `CliStudioRoute::clearSuspectedStop()` (include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp): under the write lock remove only the stop, keep the counters, log "folder stop cleared by a person" to the start log; start and send nothing
- [X] T011 [US2] Handle `factory usage --clear-suspected` in the host (src/cli_ws/factory_host.cpp, dispatched from src/cli_ws/ws_cli.cpp before `runFactoryCommand`), name it in the help text of src/cli/factory_batch_cli.cpp, and test it in tests/cli/factory/test_factory_auto_usage.cpp
- [X] T012 [US2] Test `suspectedReplyStopsTheFolder` in tests/qt/test_claude_cli_usage_reader.cpp: 60 lanes, a model-like reply, exactly 1 start; +24 h, still 1; after `clearSuspectedStop`, one read may start

## Phase 5: User Story 3 - Every read is announced before it starts (P2)

**Goal**: no read without a start record; a dead lane's record counts once.

**Independent test**: `readOnlySharedFileStartsNothing`, `deadLaneCountsAsAFailure`.

- [X] T013 [US3] In src/qt/cli_studio_route.cpp, before a read write `open_start {n = start_seq + 1, at, lane, pid}` and `start_seq` under the write lock (re-reading first); on a write error start nothing and fail with `cli.usage.start_record_unwritable`; the read's result clears `open_start`
- [X] T014 [US3] CountDead: the looking lane, under the write lock, adds one failure for an `open_start` older than the read limit + 30 s (`failed_at` = its time + read limit), clears it and logs it; remove the `.invalid` marker rule of MG-3929 (a reading older than `open_start.at` is never used)
- [X] T015 [US3] Tests `readOnlySharedFileStartsNothing` and `deadLaneCountsAsAFailure` in tests/qt/test_claude_cli_usage_reader.cpp; adjust `heldSharedFileNeverLeavesTheOlderReading` to the start record

## Phase 6: Polish

- [X] T019 [US3] FR-016: the /3 file gets its own name (`kUsageSharedFileName` "midigenesis-claude-usage-shared-v3.json", `kUsageSharedFileNameV2` the old one, never touched) in include/midigenesis/ai/cli_usage_reader.h; test `olderProgramFileIsNeverTouched` in tests/qt/test_claude_cli_usage_reader.cpp (the old file byte-identical, its 10% never used, the stop kept)
- [X] T016 [P] docs/cli/README.md: the four rules, the codes and the clearing command; drop the "do not use --auto-usage before MG-4108" note only as "the folder limit is in place; research decides on turning --auto-usage on"
- [X] T017 Regenerate the interface index (new schema /3, codes) with tests/governance/interface_index/interface_index.cmake
- [X] T018 Build the needed targets through the build token (not before 17:30 EST) and run the quickstart's targeted tests through the test token; planted faults of quickstart.md step 4, reverted

## Dependencies

- T001 → T002 → T003 → T004; T005 after T004.
- US1 (T006-T008), US2 (T009-T012) and US3 (T013-T015) all edit src/qt/cli_studio_route.cpp and the same test file, so they run in order US1 → US2 → US3.
- T016-T018 last.

## Parallel examples

- T005 (core check) beside T006 (route); T016 (README) beside any story.

## Phase 7: Research check of 9cf024f13f (lead, 2026-12-22)

- [X] T020 Read the shared file at now() at a read's end and go by a newer or rejecting reading and extra usage written meanwhile (FR-017) in src/qt/cli_studio_route.cpp
- [X] T021 Keep stop notes dated more than 60 s ahead from the reader's clock, drop only an allowed reading there, and write such a file back once (FR-018) in src/ai/cli_usage_reader.cpp, include/midigenesis/ai/cli_usage_reader.h and src/qt/cli_studio_route.cpp
- [X] T022 Tests extraUsageDuringALongReadStopsEveryLane, fiveHourRejectionDuringALongReadStopsEveryLane, futureStopNotesAreKept, farDueTimeRunsOut in tests/qt/test_claude_cli_usage_reader.cpp and the parse cases in tests/ai/cli_usage_reader_check.cpp; plants caught (SC-007)

## Implementation strategy

MVP is US1 (the 30-minute limit, the reason `--auto-usage` stays off); US2 and US3 follow in the same branch and one build.

## Phase 8: Convergence

The code and the tests are written (reader's check of round 2); no build or run of them has a log yet.

- [ ] T023 Run test_claude_cli_usage_reader with a saved log: unwritableFolderStopStillStopsEveryLane, lockedStateFileDuringReadIsNeverReplaced, clearingWhenTheStateTurnsUnreadableClearsNothing per FR-019, SC-008 (partial)
- [ ] T024 Show that planted-usage-guard-stop-without-number and planted-usage-guard-clear-says-cleared turn those tests red, with a saved log per FR-019 (partial)

## Phase 9: Convergence

- [ ] T025 Add a test to tests/qt/test_claude_cli_usage_reader.cpp that searches the start record and the start log for the report's text, a planted key and the account name after a successful, a failed and a suspected read per FR-014, SC-009 (missing)
- [ ] T026 Run olderProgramFileIsNeverTouched with a saved log per FR-016, SC-010 (partial)

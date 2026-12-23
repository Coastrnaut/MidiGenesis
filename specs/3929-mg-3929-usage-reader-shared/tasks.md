# Tasks: MG-3929 usage reader shared reading

**Input**: spec.md, plan.md, data-model.md, contracts/usage-reader.md. Tests are requested (planted stand-in only).

## Phase 1: Foundational (Qt-free rules)

- [X] T001 Constants kUsageReadTimeoutSeconds = 300, kUsageLockWaitSeconds = 330, kUsageShareMaxAgeSeconds = 300, kUsageFailureHoldSeconds = 60 in include/midigenesis/ai/cli_usage_reader.h
- [X] T002 SharedUsage, usageLoginKey, parseSharedUsage ("0 <= now - read_at <= 300", read_at at most 60 s ahead, weekly 0..100), sharedUsageText (no key, path or account name), mergeSharedReading (newest by source time, same time the higher) in src/ai/cli_usage_reader.cpp
- [X] T003 UsageReading.shared and UsageReading.limitReached in include/midigenesis/ai/cli_send_guard.h

## Phase 2: US1 slow report (P1)

- [X] T004 [US1] Read limit from kUsageReadTimeoutSeconds and lock wait kUsageLockWaitSeconds in src/qt/cli_studio_route.cpp and include/midigenesis/qt/cli_studio_route.h
- [X] T005 [P] [US1] FAKE_CLAUDE_USAGE_DELAY_MS in tests/tools/fake_claude_cli.cpp; slot slowAnswerBelowAndAboveTheLimit in tests/qt/test_claude_cli_usage_reader.cpp

## Phase 3: US2 runs read once (P1)

- [X] T006 [US2] readUsage uses a valid shared reading after the turn (logged shared with source_read_at) and writes it after a real read with QSaveFile; share folder seam and stand-in rule in src/qt/cli_studio_route.cpp
- [X] T007 [P] [US2] Slots fourRunsReadOnce and rejectedSharedFilesForceARead in tests/qt/test_claude_cli_usage_reader.cpp; sharedCases and mergeCases in tests/ai/cli_usage_reader_check.cpp

## Phase 4: US3 figures missing (P1)

- [X] T008 [US3] Heading lines count as usage labels and the reason starts "figures missing" in src/ai/cli_usage_reader.cpp; the 60 s hold recorded in the shared file in src/qt/cli_studio_route.cpp
- [X] T009 [P] [US3] Fixture tests/fixtures/claude_cli/usage_headings_no_figures.txt; headingCases in tests/ai/cli_usage_reader_check.cpp; slot headingsWithoutFiguresAreRetriedAndHeld in tests/qt/test_claude_cli_usage_reader.cpp

## Phase 5: US4 unknown never sends (P1)

- [X] T010 [US4] Slot unknownIsNeverZero in tests/qt/test_claude_cli_usage_reader.cpp (the factory pause on an unknown reading is covered by tests/cli/factory/test_factory_auto_usage.cpp AC-3)

## Phase 6: US5 reply event (P1)

- [X] T011 [US5] readingFromStream in src/ai/cli_usage_reader.cpp; CliStudioRoute::shareReplyReading in src/qt/cli_studio_route.cpp
- [X] T012 [US5] FactoryOptions::usageFromReply in include/midigenesis/ai/factory.h; settle first from the reply, checkUsage shared 300 s rule and limitReached stop, record usage_shared and usage_after_source in src/ai/factory/factory_run.cpp
- [X] T013 [US5] ReplyUsageSource in src/cli/factory_batch_cli.h and src/cli/factory_batch_cli.cpp; reader wiring and "shared-" source names in src/cli_ws/factory_host.cpp
- [X] T014 [P] [US5] streamCases in tests/ai/cli_usage_reader_check.cpp; slot replyEventIsTheSharedReading in tests/qt/test_claude_cli_usage_reader.cpp; the MG-3929 AC-6/AC-7 block in tests/cli/factory/test_factory_auto_usage.cpp

## Phase 7: Polish

- [X] T015 Build mg_core_tests, mg_qt_tests, midigenesis_ws, midigenesis; run the quickstart tests and the claude_cli/factory area tests

## Phase 8: Lead review, many lanes (FR-001, FR-010..FR-013, SC-005, SC-006)

- [X] T016 Waiting runs poll the shared file every 250 ms, read only with the turn, never after the wait ran out;
  every started failed read recorded; one charge per recorded failure (chargedFailureAt_); short write lock for the
  shared file; parseSharedUsage hold parameter (src/qt/cli_studio_route.cpp, include/midigenesis/qt/cli_studio_route.h,
  src/ai/cli_usage_reader.cpp, include/midigenesis/ai/cli_usage_reader.h)
- [X] T017 testFolderRefusal: the real program refuses while MG_TEST_USAGE_LOCK_DIR or MG_TEST_USAGE_SHARE_DIR is set;
  the folders apply to the planted stand-in only (src/qt/cli_studio_route.cpp)
- [X] T018 FAKE_CLAUDE_USAGE_HANG_FIRST in tests/tools/fake_claude_cli.cpp; slots manyLanesOneHangThenAnswer,
  manyLanesFourFailuresAllPause and realRouteRefusesTestFolders in tests/qt/test_claude_cli_usage_reader.cpp
- [X] T019 The factory tests take their own lock folder (MG_TEST_USAGE_LOCK_DIR) in
  tests/cli/factory/test_factory_auto_usage.cpp and tests/cli/factory/test_factory_parallel_processes.cpp
- [X] T020 Build and run the targeted tests (usage, claude_cli, factory, send_guard)

## Dependencies

T001-T003 first; US1..US5 then in any order (US5 needs T002); T015 last.

## Phase 9: Convergence

- [X] T021 Align the wording of FR-003 in spec.md (the shared file holds the last failed read that started, time and reason only) with FR-010 per FR-003 (partial)

## Phase 10: Rate-limit statuses (lead, research finding)

- [X] T022 readingFromStream: allowed and allowed_warning by the percentage; rejected weekly / five-hour / no type; unknown status gives no reading; isUsingOverage in any event; utilization above 1 is 100% (src/ai/cli_usage_reader.cpp, include/midigenesis/ai/cli_usage_reader.h)
- [X] T023 UsageReading: weeklyRejected, fiveHourRejected, resetsAt, usingOverage replace limitReached (include/midigenesis/ai/cli_send_guard.h); factory checkUsage and the studio guard use them (src/ai/factory/factory_run.cpp, src/ai/cli_send_guard.cpp)
- [X] T024 Shared file schema /2 with the new fields and extra_usage_at; /1 ignored; an unknown status drops the shared reading (src/ai/cli_usage_reader.cpp, src/qt/cli_studio_route.cpp)
- [X] T025 Tests: tests/ai/cli_usage_reader_check.cpp (statuses, overage, 1.02, schema /1) and tests/qt/test_claude_cli_usage_reader.cpp (second lane stops through the shared file; unknown status drops the shared reading); planted fault: status != "allowed" as the stop
- [X] T026 Build the needed targets and run the reader, guard, factory and governance.interface_index tests
- [X] T027 Running failed-read number in the shared file (failed_reads, failed_reads_at_success); readUsage charges one try per failure since the run's start (src/ai/cli_usage_reader.cpp, src/qt/cli_studio_route.cpp); planted test unseenFailuresStillCostTries
- [X] T028 Shared writes: 2 s bounded retry under the lock, delete-sharing readers, logged failure, removed or marked untrusted (300 s marker); test heldSharedFileNeverLeavesTheOlderReading with the fake's --hold-file (src/qt/cli_studio_route.cpp, tests/tools/fake_claude_cli.cpp)
- [X] T029 20 runs of two copies of test_claude_cli_usage_reader at once, all clean

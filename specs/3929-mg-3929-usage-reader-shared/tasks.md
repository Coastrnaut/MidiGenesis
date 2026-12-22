# Tasks: MG-3929 usage reader shared reading

**Input**: spec.md, plan.md, data-model.md, contracts/usage-reader.md. Tests are requested (planted stand-in only).

## Phase 1: Foundational (Qt-free rules)

- [ ] T001 Constants kUsageReadTimeoutSeconds = 300, kUsageLockWaitSeconds = 330, kUsageShareMaxAgeSeconds = 300, kUsageFailureHoldSeconds = 60 in include/midigenesis/ai/cli_usage_reader.h
- [ ] T002 SharedUsage, usageLoginKey, parseSharedUsage ("0 <= now - read_at <= 300", read_at at most 60 s ahead, weekly 0..100), sharedUsageText (no key, path or account name), mergeSharedReading (newest by source time, same time the higher) in src/ai/cli_usage_reader.cpp
- [ ] T003 UsageReading.shared and UsageReading.limitReached in include/midigenesis/ai/cli_send_guard.h

## Phase 2: US1 slow report (P1)

- [ ] T004 [US1] Read limit from kUsageReadTimeoutSeconds and lock wait kUsageLockWaitSeconds in src/qt/cli_studio_route.cpp and include/midigenesis/qt/cli_studio_route.h
- [ ] T005 [P] [US1] FAKE_CLAUDE_USAGE_DELAY_MS in tests/tools/fake_claude_cli.cpp; slot slowAnswerBelowAndAboveTheLimit in tests/qt/test_claude_cli_usage_reader.cpp

## Phase 3: US2 runs read once (P1)

- [ ] T006 [US2] readUsage uses a valid shared reading after the turn (logged shared with source_read_at) and writes it after a real read with QSaveFile; share folder seam and stand-in rule in src/qt/cli_studio_route.cpp
- [ ] T007 [P] [US2] Slots fourRunsReadOnce and rejectedSharedFilesForceARead in tests/qt/test_claude_cli_usage_reader.cpp; sharedCases and mergeCases in tests/ai/cli_usage_reader_check.cpp

## Phase 4: US3 figures missing (P1)

- [ ] T008 [US3] Heading lines count as usage labels and the reason starts "figures missing" in src/ai/cli_usage_reader.cpp; the 60 s hold recorded in the shared file in src/qt/cli_studio_route.cpp
- [ ] T009 [P] [US3] Fixture tests/fixtures/claude_cli/usage_headings_no_figures.txt; headingCases in tests/ai/cli_usage_reader_check.cpp; slot headingsWithoutFiguresAreRetriedAndHeld in tests/qt/test_claude_cli_usage_reader.cpp

## Phase 5: US4 unknown never sends (P1)

- [ ] T010 [US4] Slot unknownIsNeverZero in tests/qt/test_claude_cli_usage_reader.cpp (the factory pause on an unknown reading is covered by tests/cli/factory/test_factory_auto_usage.cpp AC-3)

## Phase 6: US5 reply event (P1)

- [ ] T011 [US5] readingFromStream in src/ai/cli_usage_reader.cpp; CliStudioRoute::shareReplyReading in src/qt/cli_studio_route.cpp
- [ ] T012 [US5] FactoryOptions::usageFromReply in include/midigenesis/ai/factory.h; settle first from the reply, checkUsage shared 300 s rule and limitReached stop, record usage_shared and usage_after_source in src/ai/factory/factory_run.cpp
- [ ] T013 [US5] ReplyUsageSource in src/cli/factory_batch_cli.h and src/cli/factory_batch_cli.cpp; reader wiring and "shared-" source names in src/cli_ws/factory_host.cpp
- [ ] T014 [P] [US5] streamCases in tests/ai/cli_usage_reader_check.cpp; slot replyEventIsTheSharedReading in tests/qt/test_claude_cli_usage_reader.cpp; the MG-3929 AC-6/AC-7 block in tests/cli/factory/test_factory_auto_usage.cpp

## Phase 7: Polish

- [ ] T015 Build mg_core_tests, mg_qt_tests, midigenesis_ws, midigenesis; run the quickstart tests and the claude_cli/factory area tests

## Dependencies

T001-T003 first; US1..US5 then in any order (US5 needs T002); T015 last.

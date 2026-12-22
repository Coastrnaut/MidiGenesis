# Tasks: Usage reader never sends a prompt (MG-3908)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/usage-reader.md](contracts/usage-reader.md)

## Phase 1: Setup

- [x] T001 Add planted fixtures `usage_model_reply.txt` (prose, no label) and `usage_week_only.txt` in tests/fixtures/claude_cli/, and give tests/fixtures/claude_cli/usage_malformed.txt a "Usage" heading so it stays a broken report
- [x] T002 [P] Add `FAKE_CLAUDE_COUNT` (one appended line per start, the arguments joined by spaces) to tests/tools/fake_claude_cli.cpp

## Phase 2: Foundational

- [x] T003 `usageReportArgs()` returns exactly `{"-p", "/usage"}` in src/ai/cli_usage_reader.cpp; update its comment in include/midigenesis/ai/cli_usage_reader.h

## Phase 3: User Story 1 - no prompt send (P1)

- [x] T004 [US1] Update tests/ai/cli_usage_reader_check.cpp argsCase: the arguments are exactly `-p /usage`, no `--bare`
- [x] T005 [US1] Update tests/qt/test_claude_cli_usage_reader.cpp: recorded argv after the fake's name is exactly `-p /usage`; week-only and session-and-week reports read ok; MG_NO_LIVE_CALLS=1 set

## Phase 4: User Story 2 - model reply caught, not retried (P1)

- [x] T006 [US2] Classify in `parseUsageReport` (src/ai/cli_usage_reader.cpp): no "Current week (all models):" line, a non-space character and no label line (research R1) -> `cli.usage.reader_model_reply_suspected`; add `possible_send: true` for that code in `usageLogEntry`
- [x] T007 [US2] Factory pause note for the new code in src/cli_ws/factory_host.cpp (no retry: the loop retries only `cli.usage.reader_failed`); pass `FAKE_CLAUDE_COUNT` to the planted fake
- [x] T008 [US2] Tests: parser cases in tests/ai/cli_usage_reader_check.cpp; route case (one start, code, possible_send) in tests/qt/test_claude_cli_usage_reader.cpp; factory case (one start, pause note, nothing sent) plus empty output and exit 1 retried (four starts) in tests/cli/factory/test_factory_auto_usage.cpp

## Phase 5: User Story 3 - protections hold (P2)

- [x] T009 [US3] `auth_mode` on every usage-log line in `usageLogEntry` (src/ai/cli_usage_reader.cpp); API-key case asserts zero starts via FAKE_CLAUDE_COUNT in tests/qt/test_claude_cli_usage_reader.cpp

## Phase 6: Polish

- [x] T010 [P] Docs: docs/cli/README.md reader paragraph (plain `claude -p /usage`, the new code, no retry on it); header comments in include/midigenesis/qt/cli_studio_route.h and src/cli_ws/factory_host.cpp
- [x] T011 Regenerate generated files with cmake/regen_generated.cmake (BUILD=OFF) and keep only real changes
- [x] T012 Build the needed targets and run the quickstart.md test regex

## Dependencies

T001-T003 first; US1 and US2 then US3; T010 parallel; T011-T012 last. MVP: US1 + US2.

## Phase 7: Convergence

T013 was added by hand for research's FR-009 (relayed by the lead), not by a converge run.

- [x] T013 Log `at_utc` and `exit_code` on every usage-log line (src/ai/cli_usage_reader.cpp, src/qt/cli_studio_route.cpp) and assert in tests/cli/factory/test_factory_auto_usage.cpp that a one-cell run has one cell, one attempt and two usage lines (reads are never cells, attempts or sends) per FR-009 (missing)

## Phase 8: Lead recheck (batch O report)

- [X] T014 [US3] Log `api_key_set` when a key is set and the program is not found (src/qt/cli_studio_route.cpp `readUsage`); assert it in tests/qt/test_claude_cli_usage_reader.cpp
- [X] T015 `checkUsageReportArgs` refuses any argument after `/usage` (src/ai/live_call_guard.cpp); tests/ai/live_call_guard_check.cpp refuses the old `--setting-sources` form
- [X] T016 [P] `--auto-usage` help names `claude -p /usage` and `cli.usage.reader_model_reply_suspected` (src/cli/factory_batch_cli.cpp); regenerate any help golden
- [X] T017 [US4] Assert `exit_code` null after a time-out (tests/qt/test_claude_cli_usage_reader.cpp) and, in the interleave block of tests/cli/factory/test_factory_auto_usage.cpp, 2 positions in order.json and 2 distinct `order` stamps
- [X] T018 Build and run the targeted tests (core.cli_usage_reader, core.live_call_guard, test_claude_cli_usage_reader, cli.factory_auto_usage, the CLI help tests)

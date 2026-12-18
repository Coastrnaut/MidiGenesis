# Tasks: Automatic usage reader for the Claude Code route (MG-3662)

**Input**: specs/3662-mg-3662-usage-reader/ (spec, plan, research, data-model, contracts)
**Tests**: required (AC-3, FR-008); the fake claude only.

## Phase 1: Foundational (Qt-free core)

- [x] T001 Reader core: `kUsageReaderSource` "claude /usage", 90 s limit, 300 s interval, `usageReportArgs()` (no `--bare`), `parseUsageReport(text, now)` (both lines, 0..100, `cli.usage.reader_failed`), `readingDue(last, now)` (missing or older than 600 s), `usageLogEntry(...)` (`mg.cli_usage_reading/1`, no report text) in include/midigenesis/ai/cli_usage_reader.h and src/ai/cli_usage_reader.cpp
- [x] T002 [P] Core check `cli_usage_reader_check` (valid, decimal, CRLF, missing line, 141%, -3%, args without --bare, log entry fields, due rule) in tests/ai/cli_usage_reader_check.cpp, registered as `core.cli_usage_reader` in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - Readings taken automatically (P1)

- [x] T003 [US1] Fake claude `FAKE_CLAUDE_MODE=usage`: prints the file named by FAKE_CLAUDE_FIXTURE, exits with FAKE_CLAUDE_USAGE_EXIT (default 0) in tests/tools/fake_claude_cli.cpp; planted reports tests/fixtures/claude_cli/usage_ok.txt, usage_week79.txt, usage_session96.txt, usage_malformed.txt
- [x] T004 [US1] `CliStudioRoute::readUsage(std::optional<std::int64_t> delivered)` and `usageLogFile()`: API-key preflight, program check, child environment, closed input, 90 s limit (killed at the limit), parse, one log line per attempt; a log line that cannot be written returns `cli.usage.log_unwritable` (the send is refused, the run pauses) in include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp
- [x] T005 [US1] Send preview: at Send, when the newest reading is due, take one automatic reading; a valid one is used, shown with its source in src/gui/cli_send_preview.cpp

## Phase 3: User Story 2 - Failures pause with a named reason (P1)

- [x] T006 [US2] Send preview: a reader failure refuses the send with its code and reason (nothing started); hand readings still count in src/gui/cli_send_preview.cpp
- [x] T007 [US2] Qt test rows: ok reading allows; week 79% stops; session 96% pauses; malformed, exit 3 and missing program give `cli.usage.reader_failed`; an API-key variable gives `cli.usage.api_key_set` with no start in tests/qt/test_claude_cli_usage_reader.cpp

## Phase 4: User Story 3 - Every reading recorded (P2)

- [x] T008 [US3] Test row: three attempts give three log lines in order with time and source and no report text in tests/qt/test_claude_cli_usage_reader.cpp

## Phase 5: Polish

- [x] T009 Build and run `core.cli_usage_reader`, `test_claude_cli_usage_reader`, `test_claude_cli_studio_route`, `test_cli_send_preview` (targeted, test token)

## Dependencies

T001 -> T002, T004; T003 -> T007; T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Phase 6: Convergence

- [x] T010 Add the run-time rule `runReadingDue(last, now)` (no reading, or the newest one at least `kUsageReadIntervalSeconds` old) beside `readingDue` in include/midigenesis/ai/cli_usage_reader.h and src/ai/cli_usage_reader.cpp, with core check cases in tests/ai/cli_usage_reader_check.cpp; the batch runner view (MG-3665 T007) calls it before each run step per FR-007 (partial)

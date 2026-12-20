# Tasks: Factory auto-usage reader diagnostics (MG-3773)

**Input**: Design documents from `specs/3773-mg-3773-factory-usage-reader-diagnostics/`
**Tests**: requested by AC-1..AC-5.

## Phase 1: Foundational (Qt-free)

- [X] T001 maskUsageReport (64 KiB cap with the note "[cut at 64 KiB]", `[email]`, `[token]`) and usageLogEntry's optional raw_file in include/midigenesis/ai/cli_usage_reader.h and src/ai/cli_usage_reader.cpp
- [X] T002 UsageReading::failureNote in include/midigenesis/ai/cli_send_guard.h; checkUsage in src/ai/factory/factory_run.cpp appends it to the factory.usage_unknown message

## Phase 2: User Story 1 - the text is kept (P1)

- [X] T003 [US1] src/qt/cli_studio_route.cpp and include/midigenesis/qt/cli_studio_route.h: setKeepRawUsageReport, lastUsageRawFile; an exit-0 unreadable report is saved as usage-raw-<at>.txt (numbered if taken) and named in the log line

## Phase 3: User Story 2 - retries on a schedule (P1)

- [X] T004 [US2] src/cli_ws/factory_host.cpp: keep raw reports; on cli.usage.reader_failed retry after 3, 30 and 60 s (kUsageRetryWaitsMs in include/midigenesis/ai/cli_usage_reader.h; MG_FACTORY_USAGE_RETRY_MS replaces every wait in tests), each try a usage-log line; on a final failure return a reading with failureNote naming the saved file
- [X] T005 [US2] tests/tools/fake_claude_cli.cpp: FAKE_CLAUDE_USAGE_ONCE (a report printed on the first call only, marked by a `.used` file); pass it through factory_host's fake environment list

## Phase 4: User Story 3 - turns across processes (P1)

- [X] T006 [US3] src/qt/cli_studio_route.cpp: QLockFile `midigenesis-claude-usage.lock` in the temporary folder around the report run (wait up to 120 s, stale time 0)

## Phase 5: Tests

- [X] T007 [P] tests/ai/cli_usage_reader_check.cpp: masking of a planted e-mail and token, report lines kept, the 64 KiB cut, raw_file in the log entry (AC-3)
- [X] T008 tests/cli/factory/test_factory_auto_usage.cpp: garbled on all four tries → pause naming usage-raw-*.txt, the file masked, four log lines each with its reason and file (AC-1, AC-3); garbled once then good → no pause (AC-2); two runs at once both read (AC-4); exit1 now gives four lines; apikey still one; nothing sent to a model (AC-5)
- [X] T009 tests/core_standalone/factory_run_check.cpp: a usage source returning a failure note pauses with factory.usage_unknown and the note in the message

## Phase 6: Polish

- [X] T010 docs/cli README auto-usage section: raw file, retry, turn-taking
- [X] T011 Build and run `^ai\.cli_usage_reader$|^cli\.factory_auto_usage$|^core\.factory_run$`

## Dependencies

T001-T002 first; T003/T006 same file in order; T004 after T003; tests after code.

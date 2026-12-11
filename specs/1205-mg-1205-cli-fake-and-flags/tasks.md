# Tasks: MG-1205 CLI fake executable and flag check

**Input**: Design documents from `specs/1205-mg-1205-cli-fake-and-flags/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

Tests are part of the acceptance (ledger) and are written first.

## Phase 1: Setup

- [X] T001 Create the fixture folder tests/fixtures/claude_cli/ with a README line stating that every file is hand-written (no real prompt, reply, account or credential data; FR-012)
- [X] T002 Register the Qt-free test program `fake_claude_cli` in tests/qt/CMakeLists.txt with `mg_test_program(mg_core_tests fake_claude_cli tools/fake_claude_cli.cpp)` and add, for every test named `test_claude_cli*`, the defines MG_FAKE_CLAUDE (the mg_core_tests path), MG_FAKE_CLAUDE_PROGRAM ("fake_claude_cli") and MG_CLAUDE_CLI_FIXTURES (the fixture folder)

## Phase 2: Foundational

- [X] T003 Declare the flag table and flag report in include/midigenesis/ai/claude_cli.h: enum CliFlagClass {Required, Optional, Forbidden}; struct CliFlag {name, cls, purpose}; struct CliFlagRow; struct CliFlagReport {rows, missingRequired, ok, mock, versionText, mayPass(flag)}; cliBackendFlags(); checkCliHelp(helpText, mock, versionText); flagReportJson(report) (schema `mg.claude_cli.flag_report/1`)

## Phase 3: User Story 1 - fake claude (P1)

**Goal**: offline stand-in for `claude -p`. **Independent test**: start the fake, compare output with the fixture, read the record.

- [X] T004 [P] [US1] Write fixtures tests/fixtures/claude_cli/success.jsonl (init, assistant text, result success) and tests/fixtures/claude_cli/two_lines.jsonl in the stream-json shapes of research.md R4
- [X] T005 [US1] Write the US1 cases in tests/qt/test_claude_cli_flags.cpp: replay byte equality, record (args in order, cwd, env with a credential-named variable shown as `[redacted]`, stdin_bytes), `exit:7`, `slow:50` (elapsed >= 2*50 ms for 2 lines), `hang` killed by the test after the lines arrive, `silent_hang` with no output, missing fixture gives exit 3, `--help`/`--version` without a record
- [X] T006 [US1] Implement tests/tools/fake_claude_cli.cpp (MG_TEST_MAIN_ARGS entry): read stdin fully, write the record (schema `mg.fake_claude.record/1`) before output, modes `replay`, `hang`, `silent_hang`, `exit:N` (0..255), `slow:D` (0..60000 ms), fixed `--help` listing every flag of cliBackendFlags() plus `--bare`, `--version` = `0.0.0-fake (Claude Code fake)`; no network, no child processes, no file read except the fixture

## Phase 4: User Story 2 - flag check (P1)

**Goal**: pass/fail with named missing flags. **Independent test**: the fake's help, help minus one flag, help without `--max-turns`.

- [X] T007 [US2] Write the US2 cases in tests/qt/test_claude_cli_flags.cpp: fake help passes 16/16 with mock true; each of the 16 required flags removed fails naming it; a 2.1.332-like help without `--max-turns` passes with `--max-turns` absent; `--bare` present is reported forbidden and does not change ok; empty text fails with 16 missing; CRLF text equals LF text; `--max-turns-foo` and "max turns" do not count
- [X] T008 [US2] Implement src/ai/provider/claude_cli_flags.cpp: the flag table (16 required, `--max-turns` and `--effort` optional, `--bare` forbidden; `-p` checked as `--print` or `-p,`), whole-token matching per the Clarifications rule, report JSON per contracts/flag-report.md

## Phase 5: User Story 3 - optional flags (P2)

- [X] T009 [US3] Add the case "help with `--effort` and without `--max-turns`: mayPass gives `--effort` only; mayPass(`--bare`) is false even when present" to tests/qt/test_claude_cli_flags.cpp

## Phase 6: Polish

- [X] T010 Build Release through the build token and run `ctest -R "^test_claude_cli_flags$"` and `^(governance|docs)\.` through the test token; fix findings
- [X] T011 Confirm no 64-hex literal and no credential path string in the new files; confirm mg_core still links no Qt (governance.qt_free_core)

## Dependencies

T001-T003 before US phases; US1 (T004-T006) and US2 (T007-T008) are independent except that the fake's help text uses cliBackendFlags() (T008 table first, or T006 lists the same names); US3 after US2.

## Parallel examples

T004 with T003; T007 with T005 (same file, write sequentially in practice).

## Implementation strategy

MVP = US1 + US2 (both P1, the ledger acceptance); US3 is a small query on the same report.

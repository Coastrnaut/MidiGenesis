# Implementation Plan: The tool loop's turn limit holds in every order of arrival (MG-4433)

**Branch**: `feat/mg-4369-no-silent-repeat` (on top of MG-4369) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4433-mg-4433-turn-limit-order/spec.md`

## Summary

When the runner keeps the turn limit itself, a tool call on the bridge is served only after the stream has shown its tool
use within the budget. The bridge host server gets a hold question that it asks before it answers a call; the tool loop
answers it from the turn limit's count of tool uses shown. A held call stays unanswered in the server's buffer while the
runner reads the stream; once the stream ends the budget, the program is ended and the held call is never run. The loop
record counts the held calls (`calls_held`). The stand-in for Claude Code gets a setting that sends each tool call before it
writes the stream lines before it, so the test sees the bad order every time.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and Apple Clang on the development platforms)

**Primary Dependencies**: Qt 6 Core and Network (QLocalServer/QLocalSocket of the bridge host, QProcess of the invoker) in the
test tooling only; mg_core is not touched

**Storage**: N/A (the loop record is JSON in memory, written by mg_real_run's lanes as before)

**Testing**: QtTest `test_cli_tool_loop` in mg_qt_tests (tests/qt/test_cli_tool_loop.cpp), with the stand-in
`cli_bridge_fake_claude` and the real bridge `cli_bridge_server` from mg_qt_tests; the API loop over a scripted provider is
the reference

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (CI)

**Project Type**: test tooling of the experiment lanes (tests/tools/cli_bridge, linked into mg_real_run and mg_qt_tests)

**Performance Goals**: no measurable change in the usual order; in the forced order each call waits for its line (the
stand-in's 3 seconds per call in the test, about 30 seconds for the new row)

**Constraints**: no new limit and no new failure code; a held call is never answered after the program ends; with
`--max-turns` confirmed nothing changes; no build in this step (lead, 2026-12-23)

**Scale/Scope**: 4 files of code (bridge_host.h/.cpp, cli_tool_loop.cpp, bridge_fake_cli.cpp), 1 test file, the mg1212 README

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: C++ and CMake only, no new target, no platform code. Pass.
- II. Offline, deterministic core: mg_core is not touched; the tooling makes no network connection (a local socket only,
  as before). Pass.
- III. Safe optional integrations: no provider is contacted; the test uses the stand-in only (never `claude`). Nothing is
  resent: a held call is answered once or never. Pass.
- IV. MIDI correctness: not touched. Pass.
- V. Proportionate verification: one focused test that forces the bad order, one planted fault, the existing loop tests
  unchanged; the test is not made to run alone as a cure. Pass.
- VI. No unsupported claims: the assumption about Claude Code's order (tool use in the stream before the tool runs) is named
  as an assumption, with its safe failure. Pass.
- VII. Provenance and privacy: no data leaves the process; the record gains one count. Pass.

Re-check after Phase 1: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4433-mg-4433-turn-limit-order/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── order-rule.md
├── checklists/
│   └── requirements.md
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
tests/tools/cli_bridge/
├── bridge_host.h        # BridgeHostServer::setHold (the question asked before a line is answered)
├── bridge_host.cpp      # poll(): a held line stays in the buffer, unanswered
├── cli_tool_loop.cpp    # TurnLimit counts the tool uses shown; the hold; calls_held in the loop record
└── bridge_fake_cli.cpp  # MG_FAKE_CLAUDE_CALL_FIRST=<ms>: the call before its lines
tests/qt/test_cli_tool_loop.cpp   # turnLimitHoldsWhenTheCallComesFirst
tests/fixtures/mg1212/README.md    # the new setting
```

**Structure Decision**: The order rule lives in the tool loop (it owns the turn limit) and asks the host server through one
hook, so the server stays free of turn knowledge and the bridge program is unchanged.

## Complexity Tracking

No violations.

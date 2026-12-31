# Implementation Plan: Attempted, accepted or never attempted, per window, with its response (MG-3020)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`orch::windowAttemptState(const WindowReport&, const std::vector<RequestRecord>&, const TimeStop*)` decides accepted | attempted | never_attempted and the
not-sent reason from the window's request records and its own record (`windowAccepted`, `WindowAttempt::beforeSending`, `JobOutcome`,
`errorCode`, time-stop membership). `windowOutcomesJson` gains two optional inputs (the run's `RequestRecord`s and the
time stop) with defaults, so every existing caller and output field stays as is; with them it adds `attempt_state`,
`not_sent_reason` (never attempted only) and `source_response` per window. real_validation passes its request records and
the report's time stop. The batch summary (`mg.fullsong_summary/1`, fullsong_records.cpp ~line 700) adds an
`attempt_states` object per row from the outcomes, or `"not_recorded"` when the rows carry no `attempt_state`.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `WindowReport`, `WindowAttempt`, `TimeStop`, `JobOutcome` (full_song_workflow.h, parallel_roles.h); `RequestRecord`, `windowAccepted`, `windowClass`, `windowOutcomesJson` (fullsong_records.h, MG-1134)

**Storage**: the run's records files (written as before, with added fields)

**Testing**: CTest; new Qt-free program `window_state_check` (tests/core_standalone/window_state_check.cpp, registered in tests/workspace/CMakeLists.txt next to `core.fullsong_records`)

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core orchestration library plus the real_validation test tool

**Performance Goals**: one pass over windows and requests (requests grouped by window key)

**Constraints**: Qt-free, network-free; no provider contacted; existing fields byte-identical; default arguments keep old call sites compiling with the old output

**Scale/Scope**: one header and one source edit, one tool call-site edit, one test program with three tests

## Constitution Check

- I: plain C++20. PASS.
- II: mg_core, deterministic (plan order of windows, send order of requests). PASS.
- III: no provider is contacted; records only. PASS.
- V/VI Honest: "never attempted" only from recorded facts; a missing request record is "not recorded", never invented; planted wrong states are rejected. PASS.
- VII Privacy: only the request id, a SHA-256 of the answer, stop reason and failure code; no answer text. PASS.
- Workspace rules: no workspace write; old records keep reading (missing field: not recorded, old counts kept). PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/fullsong_records.h   # WindowAttemptState, windowAttemptState(), windowOutcomesJson(windows, requests = {}, timeStop = nullptr)
src/orchestration/fullsong_records.cpp                 # state rule, source response, summary attempt_states
tests/tools/real_validation.cpp                        # ~line 5418: pass the run's request records and time stop
tests/core_standalone/window_state_check.cpp           # planted run, oracle, summary
tests/workspace/CMakeLists.txt                         # backlog.mg_3020.* registration
src/orchestration/song_outcome.cpp                     # windowStateLines, composeDetailLines
src/cli_ws/ws_cli.cpp, src/mcp/tools/song_workspace_tools.cpp   # the two answers (after group 3 and feat/chart4)
```

**Structure Decision**: extend the one writer of window outcomes instead of adding a second record.

## Complexity Tracking

None.

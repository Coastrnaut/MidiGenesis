# Implementation Plan: A stopped campaign keeps its work, and plans are read by one rule

**Branch**: `feat/mg-4674-4511-4691-lost-work` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

A small platform part turns Ctrl+C into a flag, which the campaign already knows how to obey. `evolve` obeys it after each song. One function reads the JSON text of a plan with the plan limits; every reader of plans uses it.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: none new

**Testing**: CTest: two Qt-free checks and one program test with a real signal

**Target Platform**: Windows; Linux and macOS in CI

**Constraints**: mg_core stays Qt-free; a campaign without a stop gives the same bytes

## Constitution Check

No Qt in mg_core, no network, no provider, no new stored format. Platform code stays in src/platform. Passed before and after design.

## Design

| Requirement | Place |
|---|---|
| FR-001 | include/midigenesis/core/stop_request.h with src/platform/stop_request_windows.cpp and src/platform/stop_request_posix.cpp: `stopOnCtrlC()` sets the handler and gives the flag. The first signal sets the flag, the second gets the system's own answer |
| FR-001, FR-004 | `cmdCampaign` in src/cli/main.cpp passes the flag, prints the sentence and returns 130 |
| FR-001, FR-002, FR-003 | `evolve` in src/evolution/evolution.cpp: a first set that `generateBatch` reports as cancelled, and a flag before each new song, give the stop reason "cancelled"; src/evolution/campaign.cpp then discards the job, as today |
| FR-005 | the flag changes no random number; nothing else in the path changes |
| FR-006 | `readPlanJson` in src/mgl/ast_json.cpp, declared in include/midigenesis/mgl/ast.h; used by `loadJson`, `loadPlanSource` (src/mgl/editor.cpp), `formatSource` (src/mgl/format.cpp), `classifyInput` (src/mgl/input_kind.cpp) and the `mgl` commands (src/cli/mgl_cli.cpp, through `loadPlanSource`) |
| FR-007 | `Json::Limits` in include/midigenesis/core/json.h isn't touched |
| FR-008 | `runLint` in src/mcp/tools/mgl_tools.cpp uses `loadPlanSource` and adds its notes and warnings to the findings |
| FR-009 | no writer is involved |

## Project Structure

```text
include/midigenesis/core/stop_request.h        src/platform/stop_request_windows.cpp   src/platform/stop_request_posix.cpp
tests/core_standalone/campaign_stop_check.cpp  tests/core_standalone/plan_limits_check.cpp
tests/cli/campaign/test_campaign_stop.cpp
```

## Risks

- The message of a JSON plan that can't be parsed gets the parser's code and a hint in `mgl validate`, as `format` and `mgl.lint` have today.
- A program without a console (started by another program with none) gets no Ctrl+C; it is ended as today.

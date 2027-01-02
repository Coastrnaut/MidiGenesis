# Implementation Plan: Cancel keeps the last playable section and the missing coverage (MG-3028)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Mirror the MG-1631 time stop for a person's cancel in the full song workflow
(include/midigenesis/orchestration/full_song_workflow.h, src/orchestration/full_song_workflow.cpp). A new option
`FullSongOptions::cancelRequested` (`std::function<bool()>`, empty = never) is asked in the existing per-job start wrapper
(~line 707) before the time check; when it answers true the wrapper returns
`orch.parallel.cancelled`, which the batch already maps to `JobOutcome::Cancelled`, so the part writes nothing and every later
part is refused the same way (`CancelCheck` asks one thread at a time and keeps the yes). The shared budget is not cancelled, so
that a part already sent can finish with its repairs. After the stages, beside the time-stop block
(~line 738), a `CancelStop` (same shape as `TimeStop`) is built when any window is Cancelled: complete sections, last playable
section, and the cancelled windows as `RemainingWindow`s in plan order. The review stage is skipped with
`critiqueStop = "skipped_cancel"` unless a time stop already set `skipped_time_stop`. `cancelRequested` is also asked once before the review stage (DurableCritiqueLoop, local and offline) and, through `CritiqueLoopConfig::cancelRequested`, before each of its rounds. A yes before the review skips it with `skipped_cancel`; a yes during or after a round ends it with `cancelled`, and the rounds that ran are named. When every part was written, no cancel stop record is made. `toJson` writes `cancel_stop` only when
set, so other reports keep their bytes.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `runFullSongWorkflow`, `FullSongOptions`, `FullSongReport`, `TimeStop`, `RemainingWindow` (full_song_workflow.h); `SharedBudget::cancel`, `JobOutcome::Cancelled`, `jobOutcomeFor` (parallel_roles.h)

**Storage**: drafts as now (merged windows stay on draft branches); main untouched

**Testing**: CTest; new Qt-free program `cancel_stop_check` (tests/core_standalone/cancel_stop_check.cpp, modelled on time_stop_check.cpp) registered in tests/workspace/CMakeLists.txt beside `backlog.cap_0228.ac02_time_stop_keeps_last_section`

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library

**Performance Goals**: one callback call per part

**Constraints**: Qt-free, offline; no resend (a cancelled part makes no request); reports without a cancel byte-identical; the time-stop test unchanged

**Scale/Scope**: the workflow (one header, one source) and the way in (command, tool, host); four test programs

## Constitution Check

- I/II: mg_core only; no Qt, no network. PASS.
- III: a cancelled part makes no provider call; nothing is resent; no silent switch. PASS.
- Way in: the command and the tool call the same workflow and the same words; no provider is called, nothing is written beside the drafts. PASS.
- V/VI: planted false records rejected by an oracle that recomputes from window outcomes and the draft. PASS.
- Studio 2.0: durable drafts kept; main changes only by the person's approval; no stored field added to projects. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/full_song_workflow.h   # cancelRequested option, CancelStop alias, report member, kCancelStopCritique
src/orchestration/full_song_workflow.cpp                 # start check, record, review skip, toJson
tests/core_standalone/cancel_stop_check.cpp
tests/workspace/CMakeLists.txt                           # backlog.mg_3028.* registration
src/cli_ws/ws_cli.cpp, src/cli_ws/mcp_main.cpp           # Ctrl+C; the host's reading ahead
include/midigenesis/mcp/line_input.h, src/mcp/protocol/line_input.cpp, src/mcp/protocol/server.cpp, src/mcp/tools/song_workspace_tools.cpp
src/orchestration/song_outcome.cpp                       # composeCancelled, addComposeStop
tests/core_standalone/compose_stop_tool_check.cpp, tests/workspace_qt/test_ws_cli_compose_stops.cpp, tests/cli/compose/test_compose_stop_path.cpp
```

## Splits

None (ruling 580): the way in through the command and the tool is phase 7 of tasks.md, on this branch, with the existing words
where they fit. It touches src/cli_ws/ws_cli.cpp (after group 3) and src/mcp/tools/song_workspace_tools.cpp (after feat/chart4).

## Complexity Tracking

None.

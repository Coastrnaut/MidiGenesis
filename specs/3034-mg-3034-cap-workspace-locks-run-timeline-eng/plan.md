# Implementation Plan: Run timeline with the earliest cascading failure (MG-3034)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free builder `orch::runTimeline(const std::vector<WindowReport>& windows)` in a new
include/midigenesis/orchestration/run_timeline.h and src/orchestration/run_timeline.cpp. It orders the windows in run order
(stage from `TaskKind` as the MG-1631 time-stop code names it: Harmony/Motif foundation, Bass/Rhythm rhythm, else
orchestration; then `index % 2` even before odd; then plan order), keeps every window with `!windowAccepted(w)` and marks it by
`windowClass(w)` (fullsong_records.h), then finds the earliest cascading failure as the first position p such that every
window from p to the end is not accepted and the chain length is at least 2. `runTimelineJson` and `runTimelineLine` render
it. `midigenesis_ws compose` (src/cli_ws/ws_cli.cpp, after `runFullSongWorkflow`) adds `run_timeline` to its JSON and the line
to its text output only when the timeline has entries. A new file keeps this feature disjoint from fullsong_records.cpp.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `WindowReport`, `StudyWindow`, `TaskKind` (full_song_workflow.h); `windowClass`, `windowAccepted` (fullsong_records.h); `Json`

**Storage**: none

**Testing**: CTest; new Qt-free program `run_timeline_check` (tests/core_standalone/run_timeline_check.cpp) registered in tests/workspace/CMakeLists.txt beside the full-song tests; plus one CLI test in tests/cli (an offline compose output byte-identical to its committed expectation, all windows accepted)

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library plus the midigenesis_ws CLI

**Performance Goals**: one sort of at most a few hundred windows

**Constraints**: Qt-free core; reads only; all-accepted compose output byte-identical; no provider call

**Scale/Scope**: new header and source, one CLI edit, two test registrations

## Constitution Check

- I/II: mg_core, no Qt, no network; deterministic order. PASS.
- III: sends nothing. PASS.
- V/VI: planted false timelines rejected by an oracle recomputing from the windows. PASS.
- Studio 2.0: no stored field, no score change. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/run_timeline.h
src/orchestration/run_timeline.cpp                 # mg_core glob (re-configure)
src/cli_ws/ws_cli.cpp                              # compose: run_timeline when not all accepted
tests/core_standalone/run_timeline_check.cpp
tests/workspace/CMakeLists.txt                     # backlog.mg_3034.* registration
```

## Splits

None.

## Complexity Tracking

None.

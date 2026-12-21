# Implementation Plan: Completeness check of a song against its plan (MG-3039)

**Branch**: `feat/g-reports` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`analysis::checkCompleteness(plan, song)` lists one place for every part and section of the stored MGL plan and says what the
song has there: sounding notes, a gap with one reason, or a planned rest. `analysis::verifyCompleteness(report, plan, song)`
looks at every place again, one by one, and rejects a report that is wrong. `studio song completeness` reads the song and its
plan from the workspace, makes the report, verifies it and prints it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mgl::compileArrangement (which part plays in which section, mutes
included), mgl::buildTimeline, workspace snapshot (score, plan, plan state) | **Storage**: none | **Testing**: CTest,
Qt-free check program with planted songs | **Target Platform**: Windows x64 first, Linux and macOS build | **Project Type**:
library and CLI | **Performance Goals**: at most one pass over the notes per place, under 1 s for a normal song |
**Constraints**: read-only, offline | **Scale/Scope**: one core file, one command

## Constitution Check

- I Platforms: plain C++20 with no platform code. PASS.
- II Qt-free core: the rules live in mg_core; no Qt, no network. PASS.
- III/IV Honest evidence: the report says what it measured and what it cannot tell; every criterion has a planted case that must be rejected. PASS.
- Workspace: read-only; one durable song, no schema change, locks and the stale-revision refusal untouched. PASS.
- Offline default: no provider, nothing is sent. PASS.
- Re-check after design: no violation; Complexity Tracking is not needed.

## Project Structure

```text
include/midigenesis/analysis/plan_completeness.h, src/analysis/plan_completeness.cpp   # report, verification, JSON
src/cli/studio/studio_song_reports.cpp                                                 # studio song completeness
tests/cli/studio/reports/song_plan_reports_check.cpp, tests/cli/studio/reports/reports.cmake  # backlog.mg_3039.*
```

**Structure Decision**: a new file beside the other analysis measures; the command goes into one new file for the three song reports
of this group (MG-3039, MG-2992, MG-3048), which leaves studio_song_measure.cpp as it is.

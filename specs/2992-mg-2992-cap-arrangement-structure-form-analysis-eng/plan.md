# Implementation Plan: Section labels and the boundaries the notes show (MG-2992)

**Branch**: `feat/g-reports` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`analysis::noteChanges(song)` finds the bars where the music changes, from the notes of the sounding parts only: one row per bar
with the notes each part begins there, cut by the existing `formSegment`, and a cut kept only when the bars before and after it
really differ. `analysis::sectionBoundaries(song)` gives every section its label, its planned start and the nearest change within one bar,
or "unknown" with a reason. `verifySectionBoundaries` rejects a report that does not fit the song. `studio song sections` prints it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `analysis::formSegment` (MG-920) with its fixed parameters | **Storage**: none |
**Testing**: CTest, Qt-free check program with planted songs | **Target Platform**: Windows x64 first, Linux and macOS build |
**Project Type**: library and CLI | **Performance Goals**: under 1 s for 500 bars | **Constraints**: labels, markers and metadata are never read by
the change finder | **Scale/Scope**: one core file, one command

## Constitution Check

- I Platforms: plain C++20 with no platform code. PASS.
- II Qt-free core: the rules live in mg_core; no Qt, no network. PASS.
- III/IV Honest evidence: the report says what it measured and what it cannot tell; every criterion has a planted case that must be rejected. PASS.
- Workspace: read-only; one durable song, no schema change, locks and the stale-revision refusal untouched. PASS.
- Offline default: no provider, nothing is sent. PASS.
- Re-check after design: no violation; Complexity Tracking is not needed.

## Project Structure

```text
include/midigenesis/analysis/section_boundaries.h, src/analysis/section_boundaries.cpp   # changes, sections, verification, JSON
src/cli/studio/studio_song_reports.cpp                                                   # studio song sections
tests/cli/studio/reports/song_plan_reports_check.cpp, tests/cli/studio/reports/reports.cmake    # backlog.mg_2992.*
```

**Structure Decision**: a new analysis file; `formSegment`, the form score and the import estimate are used, not changed.

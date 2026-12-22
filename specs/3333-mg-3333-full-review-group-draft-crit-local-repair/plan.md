# Implementation Plan: Resolved only when the bars changed as requested (MG-3333)

**Branch**: `feat/g-critique-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`buildReviewerDashboard` (MG-480) decides each no-longer-measured citation of a kept critique round through a new core
function `roundResolution(before, after, citation, deviationBefore, deviationAfter)` that diffs the notes of the two
stored versions by stable id, keeps the notes whose onset bar (before or after) lies in the cited bars and, for a track
slice, on the cited track, and checks that the size of the deviation fell. Resolved citations stay in `resolved`;
the others go to a new `notResolved` list with one reason. The panel shows them with the state "not counted as
resolved". Versions are read with `WorkspaceService::snapshotAt`: the round's candidate revision, and the previous kept
round's candidate of the same loop and task or else the candidate's first parent.

## Technical Context

**Language/Version**: C++20, CMake 3.25

**Primary Dependencies**: mg_core (orchestration, workspace); Qt Widgets for the panel only

**Storage**: none new; reads stored revisions and critique round events

**Testing**: core.reviewer_dashboard (extended), gui reviewer dashboard panel test

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: two snapshot reads per kept no-longer-measured round; at most 64 rounds in tests

**Constraints**: read-only, offline, deterministic; existing outputs change only in the resolved list and the counts text

**Scale/Scope**: one function, one list, one panel row kind

## Constitution Check

- II Local-first, offline, deterministic core: no provider; reads only. PASS
- V Proportionate verification: planted rounds for each of the four reasons. PASS
- VI Honest quality: a repair is credited only when the cited bars changed and the deviation fell. PASS
- VII Provenance: nothing written. PASS

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/reviewer_dashboard.h   # RoundResolution, roundResolution(), notResolved
src/orchestration/reviewer_dashboard.cpp
src/gui/reviewer_dashboard_panel.cpp                      # not-resolved rows
tests/core_standalone/reviewer_dashboard_check.cpp        # planted rounds
tests/gui/test_reviewer_dashboard_panel.cpp               # row state text
```

**Structure Decision**: extend MG-480 in place.

## Complexity Tracking

None.

# Implementation Plan: MG-469 Progress map

**Branch**: `worktree-agent-a0a1c2bec0e2554d8` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A track x section matrix whose cell statuses are derived only from the stored tasks of one durable session and their
recorded moves. Pure builder over the song (main head) and a `SessionView`; loader reads the head snapshot and the
session (one reader, released). Qt panel: QTableWidget grid (arrow-key navigation built in), detail list, session combo.

Core (Qt-free, module `orchestration`):
- `include/midigenesis/orchestration/progress_map.h`, `src/orchestration/progress_map.cpp`: `ProgressStatus`
  (not started, queued, running, draft, approved, blocked), `taskProgress(task, session)` (approved only with a
  WaitingApproval -> Succeeded move by actor "user"; blocked when the task failed/interrupted/uncertain or any direct or
  indirect prerequisite failed/cancelled/interrupted/uncertain; cancelled tasks do not count), `ProgressCell`,
  `ProgressRow` (missing-track rows), `ProgressColumn` (section bars 1-based inclusive; "outside sections" when needed),
  `ProgressMap{cell, cellsWithStatus, cellLabel, text}`, `buildProgressMap(song, session*)`, `progressMapFor(service, session)`.
- `agent_viz.cpp`: cues for "not started", "draft", "approved", "blocked" (queued and running reuse the task-state cues).

Qt (mg_gui): `src/gui/progress_map_panel.{h,cpp}`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets in the GUI only.
**Primary Dependencies**: MG-357 (states, moves, actors), MG-358 (prerequisites), MG-359/360 (sessions, assignment scope), MG-467/468 (cues, sources).
**Storage**: none new; read-only.
**Testing**: `core.agentviz_progress_map` (two sections x two tracks + a missing-track row; every status; independent
oracle using the stored graph's `dependsOn`); `test_progress_map_panel` (SQLite workspace; grid size, cell texts,
arrow keys, detail ids, naming, no writes).
**Constraints**: no percent/estimate; zero writes; zero network.
**Scale/Scope**: up to 512 tasks x (tracks x sections) cells; O(tasks x cells).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| VI Honest claims (no fake progress) | Pass (stored states and approval moves only; exact counts) |
| VII Privacy | Pass (ids, keys, roles only) |
| Studio 2.0 durable workspace | Pass (read-only) |

## Project Structure

```text
include/midigenesis/orchestration/progress_map.h, src/orchestration/progress_map.cpp, src/orchestration/agent_viz.cpp
src/gui/progress_map_panel.{h,cpp}
tests/core_standalone/agentviz_progress_map_check.cpp, tests/gui/test_progress_map_panel.cpp, tests/agentviz.cmake
docs/round3/research/mg-469-progress-map.md; source S843 (reused S622, S691)
```

## Complexity Tracking

None. Post-design re-check: all gates pass.

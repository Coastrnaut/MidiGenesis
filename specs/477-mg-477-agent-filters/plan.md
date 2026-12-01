# Implementation Plan: MG-477 Agent filters

**Branch**: `477-mg-477-agent-filters` (worktree branch `worktree-agent-aa2062de963221829`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free read model in `mg_core` (`include/midigenesis/orchestration/agent_filters.h`,
`src/orchestration/agent_filters.cpp`). `loadAgentRecords(sessions)` lists every MG-359 session
(`SessionService::list`, creation order) and loads each (`SessionService::load`): one `AgentRecord` per task with the
plan key, role id and title (MG-218 `findRoleProfile`), region (MG-358), tracks of the current MG-360 assignment scope
(empty = all tracks), MG-357 state and provider profile id. Damaged sessions become notes. `applyAgentFilter(records,
filter, registry)` evaluates OR within a facet and AND across facets and returns the visible records (stable order),
the total, and for each of the five facets every value with its label and its count (records visible with that facet's
selection replaced by exactly that value). The undocked Qt `AgentFiltersPanel` shows five checkable facet lists
("Bass specialist (5)"), a result tree with text rows, a summary label "Showing V of M tasks", Clear (Alt+L) and
Refresh (Alt+U). Nothing is written.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-359 `SessionService` (`list`, `load`), MG-358 `TaskRegion`, MG-357 `TaskState`, MG-360
`TaskAssignment::scope.tracks` and `providerProfile`, MG-218 role profiles, MG-483 `ProviderProfileRegistry` (labels).

**Storage**: none (read only; no migration).

**Testing**: `core.agent_filters` (Qt-free, `tests/core_standalone/agent_filters_check.cpp`): two sessions on the
shared mode fixture plus reassigned tasks (tracks, provider ids incl. an unconfigured one) and moved states; brute-force
oracle over a filter matrix for visible records and every facet count; summary text; unknown profile label; no events
written; damaged session note; 512-record timing (reported). `test_agent_filters_panel` (offscreen): accessible names,
Space toggles in facet lists, summary equals row count, Alt+L clears, no colour-only state.

**Performance Goals**: NFR-001: < 50 ms for 512 records with five facets (measured and printed by the check).

**Constraints**: Qt-free core, no network, no writes.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: model in mg_core, panel in mg_gui. |
| V Test-first | Pass: red phase recorded before implementation. |
| VI Honest claims | Pass: counts from records only; unknown profiles named, never substituted. |
| VII Provenance | Pass: S860, S861 registered. |
| Studio 2.0 (single durable service, no invented progress) | Pass: read-only projection of durable tasks. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/agent_filters.h, src/orchestration/agent_filters.cpp
src/gui/agent_filters_panel.{h,cpp}
tests/core_standalone/agent_filters_check.cpp, tests/agent_controls.cmake (new, included from tests/CMakeLists.txt)
tests/gui/test_agent_filters_panel.cpp
docs/round3/research/mg-477-agent-filters.md, docs/research/*, docs/round3/ux/capability-map.md
```

`tests/agent_controls.cmake` is a new file for MG-477..481 so the parallel MG-467..476 agents' CMake files stay disjoint.

## Thread and transaction boundaries

One read snapshot per session load (SessionService opens and releases it). Filtering is pure in-memory work on the UI
thread (bounded by 512 tasks per session). No transactions.

## Complexity Tracking

None.

# Implementation Plan: MG-481 Visualization integration

**Branch**: `481-mg-481-visualization-integration` (worktree branch `worktree-agent-aa2062de963221829`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

An integration gate, no new product code. A shared Qt-free fixture header
(`tests/core_standalone/visualization_fixture.h`) seeds one guided session over the 20-bar mode fixture with
scripted candidates from four roles (form, bass x2, rhythm), a failed harmony task retried by the person (MG-478), a
conflict recorded by the MG-365 rebase check after the person writes into the bar a bass candidate writes, a queue move
and a skipped review (MG-478), a rhythm role configuration saved and applied through the MG-461 handoff (MG-479), and
two running tasks at close (one with a dispatch intent). It provides a history fingerprint (every event of the
session, its tasks and the song-level role configuration records) and the durable (task -> state, provider) map.

`core.visualization_integration` (Qt-free, memory store) maps every merged view against durable records before and
after a "restart" (all services dropped, new services, MG-359 restart rule): MG-477 filters, MG-478 queue, MG-479
apply plan, MG-480 dashboard (coverage tasks, re-verified findings), MG-454 inbox (candidates, mock labels), MG-472
findings (only recorded findings), MG-473 handoffs (tasks, states, providers, candidates), MG-474 conflicts (exactly the
recorded conflict), MG-475 result summaries (every line an artifact; verifyArtifacts), MG-476 stage history (entries
kept). History after = before + the two restart transitions (+ the session status record). A read-only reopen maps the
same and writes nothing. `test_visualization_integration` (Qt, tests/gui, real SQLite file): seeds on disk, closes and
reopens the file in a new store, applies the restart rule, and builds the merged panels (filters, queue, role settings,
reviewer dashboard, findings, handoffs, conflicts, results, stage history), checking each task's single row and state
text, no rows for tasks without results, and that nothing was written by opening the views.

MG-467..471 (role catalog, task cards, progress map, timeline task events, provenance badges) are not merged on main at
integration time: recorded as a divergence note in the evidence, not simulated.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets and Qt Sql (SQLite store) for the GUI check.

**Primary Dependencies**: the MG-454, MG-472..480 read models and panels; MG-357..365 orchestration services; MG-461
handoff; `SqliteWorkspaceStore` (mg_workspace_qt) for the on-disk check.

**Storage**: none new.

**Testing**: the two tests above; no provider (attempt tables empty); scripted candidates labelled mock.

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first | Pass: the checks are written before the fixture is complete; red phase recorded. |
| VI Honest claims | Pass: mocks labelled; unmerged views listed as divergence, never simulated; no human or provider evidence. |
| II Qt-free core | Pass: the core check links mg_core only. |
| Studio 2.0 (durable history, no auto resend, no fabricated progress) | Pass: restart rule only; nothing sent. |

Post-design re-check: pass.

## Project Structure

```text
tests/core_standalone/visualization_fixture.h, tests/core_standalone/visualization_integration_check.cpp
tests/gui/test_visualization_integration.cpp (links mg_workspace_qt and Qt6::Sql via tests/agent_controls.cmake)
docs/round3/research/mg-481-visualization-integration.md, docs/research/*
```

## Complexity Tracking

None.

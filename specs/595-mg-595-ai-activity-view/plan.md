# Implementation Plan: MG-595 AI activity view

**Branch**: `595-mg-595-ai-activity-view` (worktree branch `worktree-agent-a04dd2e31acd58331`) | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free read model in `mg_core` (`include/midigenesis/orchestration/ai_activity.h`, `src/orchestration/ai_activity.cpp`)
builds one `AiActivity` from durable records only:

- open sessions (`SessionService::list` + `load`, active / paused / interrupted) with counted progress by task state
  ("N of M tasks finished" plus running, waiting approval, uncertain, interrupted, failed, queued counts) and MG-475
  `buildResultSummary` counts; sessions whose every task is finished are counted in one line (`settledSessions`);
- tasks working now from MG-468 `roleTaskCardsFor` (running, uncertain, interrupted) with provider and model texts, and
  the MG-469 `taskProgress` reason;
- the MG-454 `buildApprovalInbox` items (title, text, link to candidate / task / session);
- the MG-463 `costTokenView` of the newest budget period with a stored budget or attempts (`budgetPeriods`), using
  `totalsText` (lower bound with unknown costs) and always labelled as an estimate;
- MG-594 actions without a final outcome (`ContextActionService::list`: interrupted, uncertain).

Each row carries an `ActivityLink {kind, id, session}`; summary and text helpers never print a percentage or an estimate
of time. Nothing is written.

Qt (`src/gui/ai_activity_view.{h,cpp}`): `AiActivityView` (tree with five sections, Refresh, summary label; Enter /
double-click emits `detailsRequested(link)`), `AiActivityButton` (status-bar tool button with the summary), and
`installAiActivity(MainWindow*)`: dock `dockAiActivity` (hidden until opened), permanent status-bar button, 5-second
read-only refresh while visible, detail routing (Roles views for task/session, AI composer Approvals for approval/action,
Cost and tokens for cost). One call from `MainWindow` so MG-584 can move it.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.
**Primary Dependencies**: MG-359, MG-454, MG-463 (+ MG-485 ledger), MG-468, MG-469, MG-475, MG-594.
**Storage**: none (reads only).
**Testing**: `core.ai_activity` (Qt-free): empty song (idle), guided session with a finished, a running and a held task
(counts equal the records; no percent / estimate words), inbox equality, ledger with a known, an unknown and an
uncertain attempt (lower bound, estimate label, uncertain count), cancelled session not "now", MG-594 uncertain action
listed, every link kind present, building writes nothing. `test_ai_activity_view` (offscreen): button summary, one-step
open from the status bar, rows as text, Enter emits the link, no workspace message, accessible names.
**Constraints**: core Qt/network-free; no timing benchmarks.

## Constitution Check

| Principle | Status |
|---|---|
| II Core offline, deterministic | Pass (read-only, no network). |
| V Test-first | Pass (red-phase log). |
| VI Honest, measurable | Pass: counts only; unknown named; estimates labelled. |
| Studio 2.0 (real provenance, no invented progress) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/ai_activity.h   (new)
src/orchestration/ai_activity.cpp                 (new)
src/gui/ai_activity_view.{h,cpp}                  (new)
src/gui/mainwindow.cpp                            (one install call)
tests/core_standalone/ai_activity_check.cpp       (new)
tests/gui/test_ai_activity_view.cpp               (new, globbed)
tests/round4_ai_flow.cmake                        (register core.ai_activity)
docs/round4/research/ai-activity-view.md          (new)
docs/round3/ux/capability-map.md, inventory.*     (new controls)
```

## Divergence note

MG-584 (information architecture) is designed in parallel and decides the final home (Studio tab); until then the
status-bar button is the menu-free path and the dock can be placed anywhere by one installer call.

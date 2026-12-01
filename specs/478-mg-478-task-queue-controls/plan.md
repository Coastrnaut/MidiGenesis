# Implementation Plan: MG-478 Task queue controls

**Branch**: `478-mg-478-task-queue-controls` (worktree branch `worktree-agent-aa2062de963221829`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free service in `mg_core` (`include/midigenesis/orchestration/queue_controls.h`,
`src/orchestration/queue_controls.cpp`). `readQueue(sessions, session)` loads the MG-359 session view and builds one
`QueueEntry` per task in queue order with its prerequisites, its unfinished dependents (transitive, from the MG-358
graph), and the availability of move earlier / move later / retry / skip with a reason in words, plus a queue version
(SHA-256 over id, queue, state and transition count). `QueueControls` (store, sessions, ids, clock) performs the person's
changes after checking the actor, the session status, read-only and the expected version: `move` rewrites the queue
field of the two swapped tasks' plan records (`updateTask`) and appends one `task.queue_move` event in a single store
transaction; `retry` and `skip` use `SessionService::transition` (retry, resume, retry_uncertain with acknowledgement;
skip = person cancel with reason "skipped by the person[: text]"). Readiness (`readyTasks`, MG-358) already follows
queue order because the session graph is built in queue order. The undocked Qt `QueueControlsPanel` lists the
session's queue as text rows and offers Move earlier (Alt+E), Move later (Alt+L), Retry (Alt+R), Skip (Alt+K), an
acknowledgement check box for uncertain retries, a reason field and a preview naming the dependents that block a skip.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-359 SessionService (`load`, `transition`, `loadSessionFrom`), MG-358 TaskGraph
(`dependsOn`, `readyTasks`), MG-357 lifecycle, workspace store (`write`, `updateTask`, `appendEvent`), `sha256Hex`.

**Storage**: existing tables only: tasks.scope (task plan record `queue` field) and events; no migration.

**Testing**: `core.queue_controls` (Qt-free) on the shared mode fixture: skip-preview oracle for every task of the
default plan; skip refused/allowed; moves (independent swap, dependency refusals, edges, non-pending), durability
(reload, readiness order, event payload), retry matrix incl. uncertain acknowledgement, person-only, stale, closed
session, read-only store (refused, nothing written), no attempts or revisions, 512-task view timing.
`test_queue_controls_panel` (offscreen): names, keyboard shortcuts, reasons, acknowledgement, durability through a new
panel.

**Performance Goals**: NFR-002 < 200 ms for a 512-task queue view (measured, printed).

**Constraints**: Qt-free core, no network, person-only, no new task states.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| V Test-first | Pass: red phase before implementation. |
| VI Honest claims | Pass: availability from durable state; no invented progress. |
| VII Provenance | Pass: S862, S863 registered; S791 reused (retry of uncertain requests). |
| Studio 2.0 (single durable service, stale refusal, no auto resend) | Pass: one transaction per change, version check, uncertain retry needs acknowledgement. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/queue_controls.h, src/orchestration/queue_controls.cpp
src/gui/queue_controls_panel.{h,cpp}
tests/core_standalone/queue_controls_check.cpp, tests/agent_controls.cmake, tests/gui/test_queue_controls_panel.cpp
docs/round3/research/mg-478-task-queue-controls.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Reading opens one snapshot. A move is one write transaction that re-reads the session (`loadSessionFrom`) inside the
transaction, rechecks version and rules, then writes; retry/skip are one `SessionService::transition` each (its own
transaction with its own expected-state check) after the version check. UI thread only.

## Complexity Tracking

None.

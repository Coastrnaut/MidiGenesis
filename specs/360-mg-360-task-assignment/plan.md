# Implementation Plan: MG-360 Task assignment

**Branch**: worktree branch (spec dir `360-mg-360-task-assignment`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free assignment layer in `include/midigenesis/orchestration/task_assignment.h` and `src/orchestration/task_assignment.cpp`:

- `TaskScope` (region + tracks), `TaskAssignment`, `AssignmentRecord`.
- `validateAssignment`, `isValidProviderProfileId`, and JSON in both directions.
- `AssignmentService` with `current`, `history` and `reassign`. `reassign` takes the expected version, the actor and the reason.

Persistence uses the MG-359 records. Each version is an append-only `task.assignment` event (subject = task id). The current values are mirrored into the task row in the same transaction:

| Assignment field | Task row field |
|---|---|
| role | `role` |
| provider profile | `provider_profile` |
| base revision | `base_revision` |
| seed | `seed` |
| scope and constraint ids | `read_set` JSON (footprint, plus constraint ids) |
| scope footprint | `write_set` JSON |

The full assignment is kept in the event payload, at most 12 KiB. See the [data model](data-model.md).

`SessionService::create` records version 1 for every task: the default role, `offline`, the region scope, the branch head, no constraints and the derived seed. `loadSessionFrom` exposes the current assignment and its version on `SessionTaskView`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX.
**Dependencies**: MG-357 (states), MG-358 (regions), MG-359 (store records and session load), MG-202 (`IntentConstraint`, `validateConstraints`, `constraintToJson`/`constraintFromJson`), MG-203 role profiles (`mayUseProvider`).
**Storage**: existing tables; no migration.
**Testing**: `tests/unit/test_task_assignment.cpp` (memory store) and an extension of `tests/workspace_qt/test_session_sqlite.cpp` (history across reopen). The core check gains an assignment smoke test.

## Constitution Check

| Principle | How the plan meets it | Result |
|---|---|---|
| II | Offline, no provider construction, no network | Pass |
| VII | Only opaque profile ids are stored. Key-shaped strings are refused by format | Pass |
| Studio 2.0 | Reassignment never writes a revision or moves a head; it is tested against branch heads and revision count | Pass |
| V | Red phase first | Planned |

## Design

See [contracts/task-assignment.md](contracts/task-assignment.md) for the interface.

How `reassign` works:

1. Open a write transaction and load the session (MG-359). The session must not be closed.
2. Check the actor: only the user or the system may reassign.
3. Check the task state: it must be queued, ready, failed, interrupted or cancelled.
4. Check the expected version.
5. Validate the assignment, including that the base revision lies on the target branch's first-parent history (at most 1000 steps back).
6. If nothing changed, stop without storing anything.
7. Otherwise write the task row and the event, then commit.

## Project Structure

```text
include/midigenesis/orchestration/task_assignment.h
src/orchestration/task_assignment.cpp
src/orchestration/session_service.cpp      (version 1 at create; view exposes assignment)
include/midigenesis/orchestration/session_service.h
tests/unit/test_task_assignment.cpp
tests/workspace_qt/test_session_sqlite.cpp  (extended)
tests/core_standalone/orchestration_tasks_check.cpp (extended)
```

## Complexity Tracking

None.

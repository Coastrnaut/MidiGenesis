# Implementation Plan: MG-370 Pause and resume

**Branch**: worktree branch (spec dir `370-mg-370-pause-and-resume`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`orch::PauseControl` (`include/midigenesis/orchestration/pause_resume.h`, `src/orchestration/pause_resume.cpp`),
Qt-free, over `SessionService` (status, transitions), `ws::RequestJournal` (MG-341 `resolve(Abandon)` for never-sent
intents, `pendingDecisions`), and `ws::WorkspaceService::checkpoint`.

1. `requestPause(session, actor, reason)`: person only; session active; no pending request. Steps: for every ready
   task, MG-357 `requeue` (user); for every journal attempt of the session in state intent, `resolve(Abandon, user)`;
   then a `session.pause_requested` event (requeued, abandoned). Then `settle`.
2. `settle(session)`: if a pause is pending and no task is running: MG-326 checkpoint of the target branch (reason
   stage, as the person), `SessionService::pause(user)`, `session.pause_settled` event (checkpoint id). Idempotent;
   returns `PauseState` (running | pausing(n) | paused). The dispatcher calls it after each task move.
3. Gate `checkTransition(task, to)` and `admit(session)`: refuse starts and request admission while a pause is pending
   or the session is paused/interrupted (`orch.pause.pending`, `orch.pause.paused`); `admitTask(task)` additionally
   refuses a task with an unresolved unknown or incomplete journal attempt (`orch.pause.unknown_request`).
4. `resumePlan(session)`: read-only lists (checkpoint, completed, to run, waiting approval, interrupted, uncertain,
   pending decisions).
5. `resume(session, actor)`: person only; `SessionService::resume` (paused or interrupted -> active) when needed; each
   interrupted task -> queued (MG-357 `resume`, user); a `session.resumed` event (requeued); clears a pending pause.
   Never touches succeeded, uncertain or waiting tasks or any journal attempt.

Integration fix found while implementing: the MG-341 `RequestJournal::resolve` wrote `tasks.status` directly (cancelled
on abandon, queued on retry), which bypasses the MG-357 history and makes an MG-359 session load as `orch.session.corrupt`.
`ws::ResolveOptions` gains `keepTaskStatus` (default false, previous behaviour unchanged); session-aware callers (MG-370
pause, MG-371 cancel) pass true and leave the task state to the session lifecycle.

Pending state = newest of (`session.pause_requested`, `session.resumed`) is a request and the session is not paused.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX. **Dependencies**: mg_core only. **Storage**: events + checkpoints; no
migration. **Testing**: `tests/unit/test_pause_resume.cpp`, `tests/workspace_qt/test_pause_resume_sqlite.cpp`
(crash while pausing, reopen, recover, resume), `tests/core_standalone/pause_resume_check.cpp`.

## Constitution Check

| Principle | How | Result |
|---|---|---|
| Durability, no automatic network on reopen | resume never sends; unknown requests wait for the person | Pass |
| Human control | pause/resume person only | Pass |
| Offline core | no provider/network | Pass |

## Project Structure

```text
include/midigenesis/orchestration/pause_resume.h
src/orchestration/pause_resume.cpp
tests/unit/test_pause_resume.cpp
tests/workspace_qt/test_pause_resume_sqlite.cpp
tests/core_standalone/pause_resume_check.cpp
docs/round3/research/mg-370-pause-and-resume.md     (S684; S680 also informs)
```

# Implementation Plan: MG-459 Session controls

**Branch**: `worktree-agent-a7f7444ad5f4fe8bf` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/orchestration/session_controls.h`, `src/orchestration/session_controls.cpp`, mg_core):
`SessionControls` over the MG-359 session service, the MG-340 request journal and the workspace service.
`state(session)` returns the truthful state: mode, status, pause phase (MG-370), whether the run is started, actual
counts per MG-357 state, the session's pending MG-341 decisions, and an availability with a reason for each of Start,
Pause, Resume, Cancel and Save & close. The controls are person-only, and each refuses with
`orch.controls.unavailable` and the reason when the control is not available:
- `start` checks plan approval (MG-367 `planChoiceFor` on the session's decisions) and, for collaborative sessions,
  milestones (MG-368). For autonomous sessions it calls MG-369 `AutonomousMode::start` with the current MG-458 policy's
  limits. It records a `session.run_started` event (reason start).
- `pause` runs MG-370 `requestPause` and then `settle`.
- `resume` runs MG-370 `resume` when the session is paused, interrupted or pausing, then records `session.run_started`
  (reason resume).
- `cancel` runs MG-371 `SessionCanceller::cancel`, using the controls' own cancellation signal.
- `saveAndClose` pauses an active run, saves a close checkpoint (`WorkspaceService::checkpoint`, reason close) and
  records `session.closed_by_person` (checkpoint, running tasks, pending decisions, counts).
- `reopen` runs the MG-359 `recoverAfterRestart` only. On a writable project it then records `session.reopened`. It
  never dispatches.
- `admitTask` is the dispatcher gate. It refuses `orch.cancel.cancelled`, `orch.session.closed`,
  `orch.session.interrupted`, `orch.pause.pending`, `orch.pause.paused` and `orch.controls.not_started`.

The run counts as started while the newest `session.run_started` is newer than the newest `session.reopened`.
`taskCountsText` and `sessionStatusText` give plain text with counts only.

GUI (`src/gui/session_controls_bar.{h,cpp}`): `SessionControlsBar` with five buttons. The tooltip and the
`unavailableReason` property carry the reason when a button is disabled. It has a counts label and a status label.
Cancel goes through a replaceable confirmer (default question with "No" as the default). Save & close emits
`closeRequested`. `reopen()` is called by the host after opening a project.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the bar
**Primary Dependencies**: MG-359, MG-367, MG-368, MG-369, MG-370, MG-371, MG-340/341, MG-458 RunPolicyService
**Storage**: three new event kinds on the session subject; checkpoint record; no schema change
**Testing**: `core.session_controls` (Qt-free, memory store, includes the crash matrix of reopen with and without
running tasks and with a dispatch intent) and `test_session_controls_bar` (offscreen, SQLite file, close and reopen in a
new store instance, `requestCensus` before and after equal)
**Constraints**: no provider object exists in any test; reopening and every control must leave the request journal and
ledger census unchanged except where an existing authority itself records (cancel abandons never-sent requests only)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| III No hidden network | Pass: no provider handle anywhere in this code; reopen sends nothing |
| V Test-first | Pass: red build recorded |
| VI Honest | Pass: counts only; no progress estimate |
| Studio 2.0 | Pass: explicit resume after reopen; pause on save failure is unchanged (MG-350) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/session_controls.h, src/orchestration/session_controls.cpp
src/gui/session_controls_bar.h, src/gui/session_controls_bar.cpp
tests/core_standalone/session_controls_check.cpp (tests/composer_controls.cmake), tests/gui/test_session_controls_bar.cpp
docs/round3/research/mg-459-session-controls.md
```

## Complexity Tracking

None.

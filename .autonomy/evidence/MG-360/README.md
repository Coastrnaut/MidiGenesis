# MG-360 Task assignment: evidence

Worktree agent run on 2026-11-30, built on top of MG-359.

## Logs

| File | What it shows |
|---|---|
| `red-phase-build.log` | `test_task_assignment` did not compile (C2039: `assignment` and `assignmentVersion` are not members of `SessionTaskView`). The tests and header existed, but the integration and the `task_assignment.cpp` implementation did not. The same log also shows a test bug (C2280, copying a `unique_ptr` out of a `Result`), which was fixed before the green build. |
| `configure.log`, `build-release.log` | Full Release build (/W4 /WX) with 0 compiler warnings. Debug was not built in the worktree, per the lead rule. |
| `ctest-release-targeted.log` | 158/158 passed. This covers `test_task_assignment`, `test_session_service`, `test_session_sqlite` (now including the assignment history across reopen), every `*workspace*`, `*session*`, `*provider*` and `*mcp*` suite, `core.*`, `test_orch*`, `test_task*` and `test_role_routing`. |
| `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log` | Qt-free core preset: 66/66 `core.*` tests passed, including `core.orchestration_tasks` with a reassignment smoke test (version 2, no revision written, stale version refused). |

## What is tested

- **Version 1 for every task**: each of the 16 tasks gets version 1 with the default role, `offline`, the planned region, the branch head, no constraints, a seed equal to the session seed plus the queue position, actor `user` and reason "initial plan". The same values are exposed on the session view.
- **Reassignment does not change the song**: five reassignments (provider, narrowed scope with tracks, a task constraint, seeds) leave every branch head, every branch token and the workspace revision sequence identical. Reassigning a ready task keeps it ready. History is attributed with actor, reason and version. A no-op reassignment stores nothing.
- **State rules**: running, waiting-approval, succeeded and uncertain tasks are refused with `orch.assign.state`. Failed and interrupted tasks can be reassigned. A cancelled session is refused with `orch.session.closed`.
- **Validation**: each case is refused and nothing is stored.
  - unknown role
  - key-shaped or malformed profile ids
  - offline-only role given a profile
  - scope bars out of range, too many tracks, an empty, duplicate or control-character track
  - duplicate constraints, or more than 32
  - unknown base revision, or a base revision on another branch's history
  - an agent actor
  - a stale version
  - the system widening the scope beyond the planned region (the user may widen it)
- **JSON**: the assignment round-trips through JSON.
- **SQLite**: the assignment history and the row mirror are identical after the workspace file is closed and reopened.

## Limits

- Choosing a provider through the routing table (MG-484) is left to the caller. This feature stores the resolved id, and consent and availability are checked at dispatch.
- There is no GUI for reassignment yet.

# MG-359 Session lifecycle - evidence

Worktree agent run on 2026-11-30, on top of MG-357/358 and main as of merge 702ed7d (workspace bridges MG-327..331, provider persistence 0002..0004).

## Logs

- `red-phase-build.log`: `test_session_service` did not compile (C2039: `SessionMode`, `SessionRow`, `TaskRow`, `eventsFor` and `insertSession` are not members of `mg::ws` / `StoreReader`). The service and tests existed before the store port was extended.
- `configure.log`, `build-release.log`: full Release build (/W4 /WX), 0 compiler warnings. Debug was not built in the worktree, per the lead's rule.
- `ctest-release-targeted.log`: 157/157 passed. The run covers:
  - `test_session_service` (memory store) and `test_session_sqlite` (a real SQLite file across close/reopen)
  - every `*workspace*`, `*session*`, `*provider*`, `*mcp*`, `core.*`, `test_orch*` and `test_task*` suite, plus `test_role_routing`

  This includes the existing SQLite adapter, writer-queue, provider budget/audit and workspace bridge suites, which now run against the extended store port.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, including `core.orchestration_tasks` with a memory-store create, run, dispatch intent, recover and reload round trip.
- `workspace-access-check.log`: `workspace_access_check: OK`. Only the adapter touches the database, and every new SQL statement uses constant text with bound values.

## After converge

Converge appended T017 and T018, and both are implemented:

- **T017**: on a read-only workspace, recovery reports what it would change (`stored=false`) and writes nothing.
- **T018**: while a session is paused or interrupted, the system may still cancel a single task.

The logs from the rebuild after these fixes are:

- `build-release-convergence.log`: incremental Release build, no warnings.
- `ctest-release-targeted.log`: rerun after the fixes, 157/157 passed.
- `core-build-debug-convergence.log` and `ctest-core-debug-convergence.log`: all 66 `core.*` tests passed.

The full core run (`ctest-core-debug.log`, 257/257) was taken before these two small changes.

## What is tested

- **Create and load**: a session created from a 16-task plan reloads equal on every field. That covers mode, branch, stage, policy values, brief, queue order, keys, kinds, regions, roles, prerequisite sets, exact states (ready kept distinct from queued), coarse status projection and history.
- **Create refusals**:
  - unknown branch
  - a main-branch target outside guided mode
  - an oversized brief
  - checkpoint or revision bounds out of range
  - an agent as creator

  Zero-task sessions and sessions without a brief are allowed.
- **Stale and failed writes**: stale state or count is refused (`orch.session.stale`), illegal moves and actors are refused (MG-357), and an injected commit failure leaves the stored session unchanged. A read-only store refuses writes.
- **Stage, mode and status rules**:
  - The system advances the stage one step at a time; the user may set any stage.
  - Only the user changes the mode, and main requires guided mode.
  - Pause and resume are user-only. While a session is paused, system moves are refused.
  - Complete requires every task to be final.
  - Cancel cancels every non-final task in the same write.
  - A closed session refuses changes.
- **Crash recovery**:
  - A running task with a recorded dispatch intent becomes uncertain; one without becomes interrupted. Both moves are recorded as system transitions with a restart reason.
  - The session becomes interrupted.
  - A second recovery changes nothing.
  - Only the user resumes, and only the user retries the uncertain task.
- **SQLite across reopen**: the same create, move and close sequence reconstructs an identical session after reopen. Recovery then works, and is idempotent across another reopen. `integrityProblems()` is empty.
- **Store constraints**: the SQLite store refuses a task whose session does not exist, and a reason longer than 2000 bytes.
- **Read-only recovery and paused cancel**: on a read-only store, recovery reports the move and stores nothing. In an interrupted session, a system cancel of a single task is allowed, while other system moves and agent moves are refused.
- **Corrupt history**: a tampered coarse status is detected on load (`orch.session.corrupt`).

## Provider calls

The service has no provider or network parameter. The SQLite test keeps a scripted mock provider in scope and asserts it recorded 0 calls. This is a structural check, not a claim about any real model.

## Limits

- No GUI: Resume, the progress map and the pending-task dialog come later.
- The MG-330 composer-session checkpoint record is unchanged and still used by the legacy studio panel. Integration comes later (see research.md).
- Power-cut durability is not claimed. SQLite durability is the MG-323/324 adapter's, with WAL and synchronous FULL.

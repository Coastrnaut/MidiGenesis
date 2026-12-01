# Implementation Plan: MG-376 Session integration gate

**Branch**: worktree branch (spec dir `376-mg-376-session-integration-gate`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A gate feature: one shared scenario run for each of the three modes on two stores, plus two small Qt-free helpers.

- `include/midigenesis/orchestration/session_gate.h` + `src/orchestration/session_gate.cpp` (mg_core):
  - `sessionFingerprint(reader, session)` -> canonical JSON: session id, mode, status, stage; per task (plan key
    order): id, key, state, transition count, assignment version and provider profile; decision count (mode.decision
    events); content hashes of main and of the session's target branch head.
  - `requestCensus(reader)` -> journal attempts by dispatch state, dispatched count, total; provider-ledger attempt
    count. Read-only.
- Scenario `tests/core_standalone/session_gate_scenario.h` (shared; `open()` / `restart()` callbacks like MG-340):
  per mode (guided on main; collaborative and autonomous on a draft): plan approval / milestone / autonomous start;
  foundation tasks succeeded; bass@s01 result stored (guided: waiting approval; others: running); bass@s02 running
  with an MG-340 intent + dispatch (no-op sender) + MG-359 dispatch intent (autonomous: MG-369 admit first); bass@s03
  running; fingerprint + census; CRASH (restart). Reopen: `recoverAfterRestart()`, journal `recover()`, expected states,
  identical ids and branch hashes, census unchanged except dispatched -> uncertain, idempotent second recovery; person
  resumes the session; provider switch of bass@s03 (refusals: agent, bad profile), resume move; MG-341 abandon of the
  unknown request with `keepTaskStatus`, uncertain -> queued; manual edit of the target; stale result: guided approval
  refused / collaborative and autonomous staging held; committed target == the edit; main unchanged (collab/auto);
  census: no new attempts; RESTART again: fingerprint identical.
- Runs: `core.session_gate_standalone` (memory store, restart = new services on the same store) and
  `test_session_gate_sqlite` (real file, close and reopen).

## Technical Context

C++20; dependencies MG-339..341, MG-357..371; no new storage; no provider objects. Single writer per call.

## Constitution Check

II Qt-free helpers; III no network (census proves no new request); V test-first; Studio 2.0 resume from committed
boundary, no automatic network on reopen, no stale overwrite. Pass.

## Project Structure

```text
include/midigenesis/orchestration/session_gate.h, src/orchestration/session_gate.cpp
tests/core_standalone/session_gate_scenario.h, tests/core_standalone/session_gate_check.cpp
tests/workspace_qt/test_session_gate_sqlite.cpp
docs/round3/research/mg-376-session-integration-gate.md (no new source: reuses S743/S744, S556, S520)
.autonomy/evidence/MG-376/
```

# Implementation Plan: MG-369 Autonomous mode

**Branch**: worktree branch (spec dir `369-mg-369-autonomous-mode`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`orch::AutonomousMode` (`include/midigenesis/orchestration/autonomous_mode.h`, `src/orchestration/autonomous_mode.cpp`),
Qt-free, over the session service, the MG-340/341 request journal (read-only use of `attemptsForSession` and
`RequestJournal::budgetUsage`), the MG-368 staging/promotion helpers and the MG-367 decision records.

1. `start(session, limits, policy, actor, rationale, restartClock=false)`: the person only; autonomous sessions only;
   limits validated (requests 0..10,000; seconds 1..604,800; cost 0..1,000,000,000 micro-units); two ordered writes:
   the MG-367 plan approval decision, then an `auto.start` event (`mg.auto.start/1`: version, limits, policy, plan
   digest, `startedAt` = first start unless `restartClock`). A stop between them leaves an approved plan without a
   start, which the gate still refuses (no start record), so the order is safe.
2. `usage(session)`: requests = number of the session's journal attempts; counted cost = journal
   `budgetUsage(session).countedMicros`; elapsed = now - startedAt; stop = newest `auto.stopped` for the current start
   version.
3. `admit(session, reserveMicros)`: refuses (`orch.auto.not_started`, `orch.session.paused|closed`, `orch.auto.limit`)
   and on a limit records `auto.stopped` (reason calls | time | cost) once per start version. Returns the usage the
   caller may proceed with. The dispatcher calls it immediately before `RequestJournal::recordIntent`.
4. Gate `checkTransition(task, to)`: starts need a start record and no stop on the current version.
5. `stage(session, hash)`: policy stage_valid -> MG-368 shared `stageOnDraft` (safe -> agent version + task complete;
   unsafe -> held); afterwards `WorkspaceService::checkpoint(draft, Stage, nullopt, system)`. Policy hold_all -> held.
6. `decidePatch` and `promote`: the MG-368 shared person paths (promotion needs no milestones here).
7. `status(session)`: start, usage, staged records, held tasks, decisions.

MG-368 exposes the shared helpers `stageOnDraft(...)`, `decideOnDraft(...)` and `promoteDraft(...)` (free functions in
`collaborative_mode.h`) so both modes run the same staging and promotion code.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX.
**Primary Dependencies**: mg_core only (session service, request journal, candidate store, workspace service).
**Storage**: events `auto.start`, `auto.stopped`, `collab.staged`, `mode.decision`; checkpoints; no migration.
**Testing**: `tests/unit/test_autonomous_mode.cpp` (limits for calls, time, cost; policies; locks; promotion; restart
persistence on the memory store via a reopened service), `tests/workspace_qt/test_autonomous_sqlite.cpp`,
`tests/core_standalone/autonomous_mode_check.cpp`.
**Constraints**: the controller never sends; it reads the journal only.

## Constitution Check

| Principle | How | Result |
|---|---|---|
| II offline core; no unauthorized spending | limits checked before every request intent; unknown cost counted conservatively | Pass |
| Studio 2.0 human control | explicit start and promotion by the person; main protected | Pass |
| Durability | persisted start time and counters derived from durable journal rows | Pass |

## Project Structure

```text
include/midigenesis/orchestration/autonomous_mode.h
src/orchestration/autonomous_mode.cpp
include/midigenesis/orchestration/collaborative_mode.h  (shared helpers)
tests/unit/test_autonomous_mode.cpp
tests/workspace_qt/test_autonomous_sqlite.cpp
tests/core_standalone/autonomous_mode_check.cpp
docs/round3/research/mg-369-autonomous-mode.md         (S683)
```

# Implementation Plan: MG-368 Collaborative mode

**Branch**: worktree branch (spec dir `368-mg-368-collaborative-mode`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free controller `orch::CollaborativeMode` (`include/midigenesis/orchestration/collaborative_mode.h`,
`src/orchestration/collaborative_mode.cpp`) over the MG-359 session service, the MG-363 candidate store, the workspace
service and the MG-367 decision records (`mode.decision`, extended with subjects `milestone` and `promotion`).

1. **Plan approval**: same rule and record as MG-367 (`decidePlan`, digest-bound), shared through a small common layer
   `orch::modeDecisions` in `guided_mode.h` (record writer, reader, person check).
2. **Milestones**: `defineMilestones(session, milestones, actor)` - the person only; plan approved; every planned task
   key in exactly one milestone; 1..32 milestones; names 1..64 bytes, unique, no control characters; allowed only while
   every task is queued. Stored as an append-only `collab.milestones` event (payload `mg.collab.milestones/1`, version
   n+1, plan digest). The newest definition counts.
3. **Gate** `checkTransition(task, to)`: in collaborative sessions queued -> ready and ready -> running need the plan
   approved, milestones defined, and every earlier milestone approved (newest milestone decision is approve).
4. **Auto-staging** `stage(session, candidateRecordHash, actor=system)`: loads and verifies the candidate (MG-363), its
   task running in this session's open milestone, then:
   - safe (candidate base == draft head): `WorkspaceService::commit` on the draft with kind agent_patch as
     `agent:<role>` against the candidate's base token (the service re-checks locks and refuses main), then the MG-357
     `complete` move (system), then a `collab.staged` event (task, candidate, revision);
   - unsafe: MG-357 `submit_for_review` move with reason `held for review: <cause>`; nothing written to the draft.
   A repeat after a stop between the commit and the move finds the draft head content equal to the candidate and only
   records the move and event.
5. **Held candidates** `decidePatch(session, person, hash, choice, actor, rationale)`: same as MG-367 on the draft (the
   person's compare-and-commit against the candidate's base).
6. **Milestone decisions** `decideMilestone(session, name, choice, actor, rationale)`: the person; all milestone tasks
   final; a `mode.decision` (subject milestone, field `milestone`) plus MG-338 decision record.
7. **Promotion** `promote(session, mainPerson, actor, rationale)`: the person; all milestones approved; one merge version
   on main through `WorkspaceService::commit` (kind merge, base token = the main token the bridge holds, second parent =
   draft head, content = draft head envelope, MG-338 promote decision in the same transaction), then a
   `mode.decision` event of subject `promotion`.
8. **Status**: milestones with their states, decisions, staged list, held tasks, main token.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX.
**Primary Dependencies**: mg_core only (session service, candidate store, workspace service, document bridge, store port).
**Storage**: events (`collab.milestones`, `collab.staged`, `mode.decision`), decisions, revisions; no migration.
**Testing**: `tests/unit/test_collaborative_mode.cpp` (memory store), `tests/workspace_qt/test_collaborative_sqlite.cpp`
(reopen), `tests/core_standalone/collaborative_mode_check.cpp` (core-only: main token invariant through a full session).
**Constraints**: offline; no provider; never writes main except `promote` by the person.

## Constitution Check

| Principle | How | Result |
|---|---|---|
| II offline core | no network/provider | Pass |
| Studio 2.0 human control | milestones, held candidates and merge are the person's; main protected | Pass |
| Studio 2.0 durability | atomic records; compare-and-commit; idempotent repeat | Pass |
| V test first | red-phase log | Planned |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/collaborative_mode.h
src/orchestration/collaborative_mode.cpp
include/midigenesis/orchestration/guided_mode.h        (subjects milestone/promotion, `milestone` field, shared writer)
src/orchestration/guided_mode.cpp
tests/unit/test_collaborative_mode.cpp
tests/workspace_qt/test_collaborative_sqlite.cpp
tests/core_standalone/collaborative_mode_check.cpp
docs/round3/research/mg-368-collaborative-mode.md      (S682; S681 also informs)
```

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Milestones as events, not a table | durable, append-only, versioned, no migration | a milestones table (migration for small, rarely written data) |

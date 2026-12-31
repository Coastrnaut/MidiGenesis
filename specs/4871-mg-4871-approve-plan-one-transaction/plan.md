# Implementation Plan: Approving a paid AI plan is one step

**Branch**: `feat/mg-4670-4708-lostwork` (MG-4871) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`SongSessionPlanner::adoptAndStart` today commits five or more times: it saves the plan (PlanEditor::save), creates the
session (SessionService::create), records the plan's start (PlanEditor::start), appends the llm_plan.adopted link,
approves the plan (GuidedMode::decidePlan) and moves each first task to ready (transition). This feature writes all of
that in one store transaction that the planner owns and commits once. It adds the in-transaction forms these steps need
(`...In(StoreTransaction&, ...)`, as `transitionIn` and `writeModeDecisionIn` already are) and keeps the old functions as
thin wrappers. A second entry, `resumeApproved(attempt)`, returns the stored adoption of an approved plan whose session
has no run. The studio offers it as "Start generation", and the command line calls it when approval is repeated.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets
**Primary Dependencies**: mg_core orchestration and workspace store (Qt-free); Qt Widgets only in src/gui
**Storage**: workspace store (SQLite in the product, MemoryWorkspaceStore in tests), one write transaction at a time
**Testing**: core.* standalone checks (mg_core_tests), QtTest window tests (mg_studio_tests, offscreen), CLI test
**Target Platform**: Windows x64 (record), Linux/macOS dev
**Project Type**: desktop application plus core library
**Performance Goals**: no change: the approval is local and small
**Constraints**: no provider request in the approval (FR-004); mg_core never links Qt; no automatic resend
**Scale/Scope**: about 4 core files, 2 callers, 3 tests

## Constitution Check

- Qt-free core: all transaction work is in src/orchestration (mg_core). Pass.
- Offline default / no silent send / no automatic resend: the approval sends nothing. "Start generation" starts the
  existing run path with its existing consent and budget checks. Pass.
- Transactional changes (Round 3 rules: atomic validated commits): this feature applies that rule to the approval. Pass.
- Preserve historical records: the event and decision formats are unchanged; only their grouping into one commit changes.
  Pass.

## Design

1. `PlanEditor::saveIn(tx, draft, actor)` and `PlanEditor::recordStartIn(tx, plan, head, session)`. These are the
   bodies of save and start without their own write and commit. save and start keep their behaviour through them.
2. `SessionService::createIn(tx, config, graph, actor)` returns the new session's id and its queued tasks without
   committing. `create` = write + createIn + commit + load.
3. `decidePlanIn(tx, ...)`: the plan approval decision (the body of decidePlanFor, writing through writeModeDecisionIn).
4. In adoptAndStart: read checks first (attempt, status, read-only). Then one `store().write()`: saveIn, planGraphFor,
   createIn, recordStartIn, the adopted event, decidePlanIn (guided) and transitionIn(Queued→Ready) for every task with
   no prerequisites. Then one commit. After the commit, read the plan record and session back for the PlanAdoption.
5. `resumeApproved(attempt, sessions)`: for an attempt with an adopted link whose session exists, is active and has no
   started task and no stored attempt, it returns the PlanAdoption rebuilt from the records. Otherwise it fails with
   `orch.llmplan.has_run` or `orch.llmplan.not_adopted`. It writes nothing.
6. Studio (ai_song_flow.cpp): after a reopen, if the latest proposal is adopted with no run, the plan card shows
   "Start generation" (owner wording) instead of Approve. Pressing it calls resumeApproved and then the same composer
   start as after an approval. The adoption-to-run code is moved into one function used by both.
7. CLI (studio_song.cpp ~941): when `orch.llmplan.adopted` would be returned, the CLI calls resumeApproved and goes on
   with that adoption (FR-007).
8. Failure text when the one commit fails: "Not approved: %1. Nothing was stored or sent; the plan is kept, approve it
   again." (owner wording, draft).

## Project Structure

### Documentation (this feature)

```text
specs/4871-mg-4871-approve-plan-one-transaction/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/approve-plan.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/{llm_song_plan.h, plan_editing.h, session_service.h, guided_mode.h}
src/orchestration/{llm_song_plan.cpp, plan_editing.cpp, session_service.cpp, guided_mode.cpp}
src/gui/ai_song_flow.cpp, src/cli/studio/studio_song.cpp
tests/core_standalone/llm_song_plan_check.cpp (or the adoption check that exists), tests/gui/test_ai_song_flow.cpp
```

## Complexity Tracking

None. The in-transaction forms follow the existing `transitionIn` / `alsoInTransaction` pattern.

## Coordination

MG-4802 (Compose plan stored, w-4802) changes the same planner. This feature touches only adoptAndStart, the new
resumeApproved, the `...In` helpers and the two callers. Conflicts, if any, are resolved at the joiner's merge.

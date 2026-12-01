# Tasks: MG-367 Guided mode

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/guided-mode.md](contracts/guided-mode.md)
**Tests**: required (constitution V, test first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Merge main so MG-362..MG-366 (result ingestion, candidate store, `footprint.h`) are present; confirm `include/midigenesis/orchestration/candidate_store.h` exists
- [X] T002 Register `src/orchestration/guided_mode.cpp` in the mg_core source list (src/CMakeLists.txt) and the tests `unit.guided_mode`, `workspace_qt.guided_sqlite`, `core.guided_mode` in tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/guided_mode.h: `kModeDecisionSchema = "mg.mode.decision/1"`, `kModeDecisionEvent = "mode.decision"`, `DecisionSubject` (plan | patch), `DecisionChoice` (approve | reject | revise), name/fromName functions, `planDigest`, `ModeDecision`, `modeDecisionToJson/FromJson`, `sessionDecisions`, `PendingPatch`, `GuidedStatus`, class `GuidedMode`
- [X] T004 Implement names, `planDigest` (SHA-256 hex of `graph.toJson().dump()`), decision JSON round trip (rationale "<= 2000 bytes, no control characters other than tab"; error `orch.mode.record`) and `sessionDecisions` (events of the session subject with kind `mode.decision`, oldest first) in src/orchestration/guided_mode.cpp

## Phase 3: User Story 1 - plan approval gate (P1)

**Goal**: no task becomes ready or running before the person approves the current plan.
**Independent test**: start refused with `orch.guided.plan_pending`; agent/system plan approval refused; after the person's approval the start is accepted; approval survives reload.

- [X] T005 [US1] Write failing tests for the plan gate and plan decisions in tests/unit/test_guided_mode.cpp (record the red phase in .autonomy/evidence/MG-367/red-phase.log)
- [X] T006 [US1] Implement `GuidedMode::decidePlan` (person only `orch.guided.not_permitted`; guided only `orch.guided.mode`; closed sessions `orch.session.closed`; decision record + event in ONE store write; base revision = target branch head) in src/orchestration/guided_mode.cpp
- [X] T007 [US1] Implement `GuidedMode::checkTransition` and `GuidedMode::transition` (queued -> ready and ready -> running need the newest plan decision for the current digest to be approve) in src/orchestration/guided_mode.cpp

## Phase 4: User Story 2 - patch approval (P1)

**Goal**: the target branch changes only through the person's approval of a stored candidate.
**Independent test**: three candidates; approve / reject / revise; exactly one new target version.

- [X] T008 [US2] Write failing tests: completing a task with a stored candidate refused (`orch.guided.approval_required`); agent/system patch decisions refused; three-candidate scenario with head checks; stale approval refused with no decision stored; candidate of another session or task not waiting approval refused (`orch.guided.candidate`) in tests/unit/test_guided_mode.cpp
- [X] T009 [US2] Implement the approval gate on `running -> succeeded` (MG-363 `listCandidates` non-empty) in src/orchestration/guided_mode.cpp
- [X] T010 [US2] Implement `GuidedMode::decidePatch` (loadCandidate verify; task in session and waiting approval; bridge on target branch; approve = `approveCandidate` then MG-357 approve then decision with result revision; reject = MG-357 reject; revise = MG-357 revise; repeat after crash with head already holding the candidate content records the decision without a second version) in src/orchestration/guided_mode.cpp
- [X] T011 [US2] Implement `GuidedMode::status` (plan digest, approved flag, decisions, pending patches) in src/orchestration/guided_mode.cpp

## Phase 5: User Story 3 - decision log (P2)

**Goal**: decisions are durable, atomic and listable after reopen.
**Independent test**: five decisions identical after a SQLite close and reopen; failed commit leaves nothing.

- [X] T012 [P] [US3] Failed-commit test (a store whose next commit fails) and order test in tests/unit/test_guided_mode.cpp
- [X] T013 [P] [US3] SQLite reopen test in tests/workspace_qt/test_guided_sqlite.cpp
- [X] T014 [P] [US3] Qt-free end-to-end check printing `guided_mode_check: OK` in tests/core_standalone/guided_mode_check.cpp; it also asserts FR-009/SC-004 (the controller takes no provider and no task gains a dispatch intent or a request-journal attempt during any guided call)

## Phase 6: Polish

- [X] T015 [P] Research note docs/round3/research/mg-367-guided-mode.md with sources S680 and S681 added to docs/research/sources.json and docs/research/source-register.md; run `python -I scripts/research_check.py`
- [X] T016 Release build, targeted ctest (`-R "guided"`), core-only build and core ctest with logs in .autonomy/evidence/MG-367/
- [X] T017 Scoped commit for MG-367

## Dependencies

T001 -> T002 -> T003 -> T004 -> US1 (T005-T007) -> US2 (T008-T011) -> US3 (T012-T014) -> T015-T017. US3 tests can be written in parallel ([P]) once US2 is done.

## Implementation strategy

MVP = US1 + US2 (the acceptance criterion). US3 proves durability across reopen.

## Phase 7: Convergence

- [X] T018 Add a read-only workspace refusal test for plan and patch decisions in tests/unit/test_guided_mode.cpp per Spec Edge Cases (partial)

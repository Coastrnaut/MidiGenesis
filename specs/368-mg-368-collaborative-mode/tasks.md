# Tasks: MG-368 Collaborative mode

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/collaborative-mode.md](contracts/collaborative-mode.md)
**Tests**: required (test first; red-phase log in .autonomy/evidence/MG-368/).

## Phase 1: Setup

- [X] T001 Confirm MG-367 (`include/midigenesis/orchestration/guided_mode.h`) is committed on this branch; register `core.collaborative_mode` and `test_collaborative_sqlite` in tests/CMakeLists.txt (unit test is globbed)

## Phase 2: Foundational

- [X] T002 Extend `DecisionSubject` with `Milestone` (milestone) and `Promotion` (promotion), add the optional `milestone` field to `ModeDecision` and its JSON, and expose a shared writer `recordModeDecision(store, ids, session, decision, at, decisionKind)` in include/midigenesis/orchestration/guided_mode.h and src/orchestration/guided_mode.cpp (MG-367 behaviour unchanged)
- [X] T003 Declare the contract in include/midigenesis/orchestration/collaborative_mode.h (constants `mg.collab.milestones/1`, `collab.milestones`, `mg.collab.staged/1`, `collab.staged`, `kMaxMilestones = 32`, `kMaxMilestoneNameBytes = 64`; types `Milestone`, `MilestoneState` locked | open | review | approved, `MilestoneView`, `StagingRecord`, `StageOutcome`, `StageResult`, `CollaborativeStatus`; class `CollaborativeMode`)

## Phase 3: User Story 1 - milestones (P1)

- [X] T004 [US1] Failing tests: milestone definition validation ("every plan key in exactly one milestone", names "1..64 bytes, unique, no control characters", "1..32 milestones"), person-only, plan-pending, redefinition locked after work started, start refused before earlier milestones are approved, milestone decision refused with unfinished tasks, in tests/unit/test_collaborative_mode.cpp
- [X] T005 [US1] Implement `decidePlan`, `defineMilestones`, milestone state derivation, `checkTransition`/`transition`, `decideMilestone` in src/orchestration/collaborative_mode.cpp

## Phase 4: User Story 2 - safe auto-staging (P1)

- [X] T006 [US2] Failing tests: safe candidate staged as `agent:<role>` (one draft version, task succeeded, `collab.staged` event); base moved -> held (task waiting_approval, nothing written); held candidate approved by the person on the draft; repeat after a stop between commit and move; paused session refuses staging; main token unchanged throughout, in tests/unit/test_collaborative_mode.cpp
- [X] T007 [US2] Implement `stage` and `decidePatch` in src/orchestration/collaborative_mode.cpp

## Phase 5: User Story 3 - explicit merge (P1)

- [X] T008 [US3] Failing tests: merge refused with an unapproved milestone and for agent/system; merge by the person against current main creates exactly one merge version (second parent = draft head, content = draft head, MG-338 promote decision); merge against an outdated main refused, in tests/unit/test_collaborative_mode.cpp
- [X] T009 [US3] Implement `promote` and `status` in src/orchestration/collaborative_mode.cpp

## Phase 6: Polish

- [X] T010 [P] SQLite reopen test (milestones, decisions, staged records identical) in tests/workspace_qt/test_collaborative_sqlite.cpp
- [X] T011 [P] Qt-free full-session check printing `collaborative_mode_check: OK` (main token invariant until promote) in tests/core_standalone/collaborative_mode_check.cpp
- [X] T012 [P] Research note docs/round3/research/mg-368-collaborative-mode.md; source S682 in docs/research/sources.json, docs/research/source-register.md and the research review inventory; `python -I scripts/research_check.py` and `python -I scripts/research_review_check.py`
- [X] T013 Release build, targeted ctest, core-only build and core ctest; logs in .autonomy/evidence/MG-368/
- [X] T014 Scoped commit for MG-368

## Dependencies

T001 -> T002 -> T003 -> US1 -> US2 -> US3 -> T010..T014. US2 and US3 depend on US1's gate and milestone states.

## Implementation strategy

MVP: US1 + US2 (milestones and protected-draft staging); US3 completes the acceptance criterion (approved merge).

## Phase 7: Convergence

- [X] T015 Add tests: a cancelled session refuses milestone definitions, milestone decisions and the merge; a failed store write while defining milestones leaves no definition, in tests/unit/test_collaborative_mode.cpp per Spec Edge Cases (partial)

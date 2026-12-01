# Tasks: MG-369 Autonomous mode

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/autonomous-mode.md](contracts/autonomous-mode.md)
**Tests**: required (red-phase log in .autonomy/evidence/MG-369/).

## Phase 1: Setup

- [X] T001 Confirm MG-368 shared helpers (`stageOnDraft`, `decideOnDraft`, `promoteDraft`) exist in include/midigenesis/orchestration/collaborative_mode.h (add them there if MG-368 kept them private); register `core.autonomous_mode` and `test_autonomous_sqlite` in tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare the contract in include/midigenesis/orchestration/autonomous_mode.h: limits "requests 0..10,000; seconds 1..604,800; cost 0..1,000,000,000 micro-units", `AcceptancePolicy` stage_valid | hold_all, `AutonomyStop` none | calls | time | cost, events `auto.start` (`mg.auto.start/1`) and `auto.stopped` (`mg.auto.stopped/1`)
- [X] T003 Implement names, `validateLimits` and start/stop JSON round trips in src/orchestration/autonomous_mode.cpp

## Phase 3: User Story 1 - explicit start (P1)

- [X] T004 [US1] Failing tests: starts refused before the start (`orch.auto.not_started`); agent/system start refused; invalid limits refused; start recorded with plan approval decision, in tests/unit/test_autonomous_mode.cpp
- [X] T005 [US1] Implement `start` (two ordered writes: MG-367 plan approval, then `auto.start`) and `checkTransition`/`transition` in src/orchestration/autonomous_mode.cpp

## Phase 4: User Story 2 - limits (P1)

- [X] T006 [US2] Failing tests: calls limit 3 (three journal intents admitted, fourth refused `calls`, one stop record, starts refused); time limit with the injected clock; cost limit with reservations; restart keeps counters and stop; new start with higher limits resumes, in tests/unit/test_autonomous_mode.cpp
- [X] T007 [US2] Implement `usage` and `admit` (journal attempts and `budgetUsage`, stop recorded once per (version, reason)) in src/orchestration/autonomous_mode.cpp

## Phase 5: User Story 3 - draft, locks, promotion (P1)

- [X] T008 [US3] Failing tests: stage_valid stages every safe result with a checkpoint each; main token unchanged; a lock added by the person on the draft after the candidate was made holds the result; hold_all holds everything; promotion by agent refused, by the person one merge version, in tests/unit/test_autonomous_mode.cpp
- [X] T009 [US3] Implement `stage` (policy, MG-368 helper, draft checkpoint), `decidePatch`, `promote`, `status` in src/orchestration/autonomous_mode.cpp

## Phase 6: Polish

- [X] T010 [P] SQLite reopen test in tests/workspace_qt/test_autonomous_sqlite.cpp
- [X] T011 [P] Qt-free check printing `autonomous_mode_check: OK` in tests/core_standalone/autonomous_mode_check.cpp
- [X] T012 [P] Research note docs/round3/research/mg-369-autonomous-mode.md; source S683 registered (sources.json, register, review inventory); research checks
- [X] T013 Release + core builds and targeted tests; logs in .autonomy/evidence/MG-369/
- [X] T014 Scoped commit for MG-369

## Dependencies

T001 -> T002 -> T003 -> US1 -> US2 -> US3 -> polish.

## Phase 7: Convergence

- [X] T015 Add a test that admission is refused while the autonomous session is paused, in tests/unit/test_autonomous_mode.cpp per Spec Edge Cases (partial)
- [X] T016 Assert that after a restart with new limits a later limit stop is recorded for the new start version, in tests/unit/test_autonomous_mode.cpp per Spec Edge Cases (partial)

# Tasks: MG-370 Pause and resume

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/pause-resume.md](contracts/pause-resume.md)
**Tests**: required (red-phase log in .autonomy/evidence/MG-370/).

## Phase 1: Setup

- [X] T001 Register `core.pause_resume` and `test_pause_resume_sqlite` in tests/CMakeLists.txt (unit test globbed)

## Phase 2: Foundational

- [X] T002 Declare the contract in include/midigenesis/orchestration/pause_resume.h (events `session.pause_requested` `mg.pause.request/1`, `session.pause_settled` `mg.pause.settled/1`, `session.resumed` `mg.pause.resumed/1`; reason "<= 2000 bytes"; `PausePhase` running | pausing | paused)

## Phase 3: User Story 1 - pause after the atomic task (P1)

- [X] T003 [US1] Failing tests: person-only pause; ready tasks requeued; never-sent journal intents abandoned (MG-341 cancelled, no charge); starts and admission refused while pausing; running tasks finish (agent/system moves allowed); settle pauses with a checkpoint only after the last running task moves; immediate pause with nothing running; second request refused, in tests/unit/test_pause_resume.cpp
- [X] T004 [US1] Implement `requestPause`, `settle`, `state`, `checkTransition`, `admit` in src/orchestration/pause_resume.cpp

## Phase 4: User Story 2 - resume without regenerating or resending (P1)

- [X] T005 [US2] Failing tests: resume plan lists; resume keeps succeeded task histories identical and journal attempt count unchanged; interrupted -> queued by the person; uncertain task and unknown request untouched and still pending; `admitTask` refuses the uncertain task; resume from interrupted after a simulated crash, in tests/unit/test_pause_resume.cpp
- [X] T006 [US2] Implement `resumePlan`, `resume`, `admitTask` in src/orchestration/pause_resume.cpp

## Phase 5: Polish

- [X] T007 [P] SQLite crash-while-pausing, reopen, recover and resume test in tests/workspace_qt/test_pause_resume_sqlite.cpp
- [X] T008 [P] Qt-free check printing `pause_resume_check: OK` in tests/core_standalone/pause_resume_check.cpp
- [X] T009 [P] Research note docs/round3/research/mg-370-pause-and-resume.md; source S684 registered; research checks
- [X] T010 Release + core builds and targeted tests; logs in .autonomy/evidence/MG-370/
- [X] T011 Scoped commit for MG-370

## Dependencies

T001 -> T002 -> US1 -> US2 -> polish.

## Phase 6: Convergence

- [X] T012 Test that resolving with keepTaskStatus leaves an MG-359 session loadable while the default resolution still writes the task status, in tests/unit/test_pause_resume.cpp per plan: journal integration fix (partial)
- [X] T013 Test that a read-only workspace refuses pause and resume, in tests/unit/test_pause_resume.cpp per Spec Edge Cases (partial)

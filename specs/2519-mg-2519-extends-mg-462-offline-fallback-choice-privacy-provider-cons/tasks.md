# Tasks: MG-2519 Offline finish after a budget stop or a stopped run

**Input**: spec.md, plan.md, data-model.md, contracts/stop-finish.md

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/2519-mg-2519-extends-mg-462-offline-fallback-choice-privacy-provider-cons/RESUME.md (done, next step, commands)

## Phase 2: Foundational

- [x] T002 Declare StopFinishInput, StopFinish, decideStopFinish, stopFinishToJson and compareFinishVariants in include/midigenesis/orchestration/stop_finish.h (source "campaign" | "offline_finish" | "none"; reasons budget, run_stopped, brief_<state>, interrupted, persistence, "")

## Phase 3: User Story 1 - budget stop finishes offline (P1)

- [x] T003 [US1] Implement decideStopFinish's exported, budget and brief branches in src/orchestration/stop_finish.cpp with the existing announcement wording byte for byte (from tests/tools/real_validation.cpp)
- [x] T004 [US1] Test mode `budget` in tests/core_standalone/mg2519_stop_finish_check.cpp: oracle over budget/brief/completed/persistence with and without an accepted plan; planted decision reverted to MG-462 (budget stop gives no offline finish) must differ

## Phase 4: User Story 2 - stopped run, explicit choice (P1)

- [x] T005 [US2] Implement the interrupted branch (offer without the choice; `run_stopped` offline finish with the choice) in src/orchestration/stop_finish.cpp
- [x] T006 [US2] Test mode `stopped` in tests/core_standalone/mg2519_stop_finish_check.cpp; planted decision reverted to MG-462 (no offer, choice ignored) must differ
- [x] T007 [US2] Wire tests/tools/real_validation.cpp production: option `--finish-offline` (only `yes`; else usage error exit 2), stop hook stops at the first before-send point when chosen, song block uses decideStopFinish, `song.offer` written only when it applies
- [x] T008 [US2] Mock run test tests/qt/test_mg2519_finish_offline.cpp (program name follows the tests/qt glob): run stopped after the plan, then the same command with `--finish-offline yes`; song source `offline_finish`, song file present, zero mock calls in the choice run; register `backlog.r8_246.ac02_run` in tests/qt/CMakeLists.txt

## Phase 5: User Story 3 - variation comparison (P2)

- [x] T009 [US3] Implement compareFinishVariants in src/orchestration/stop_finish.cpp (per track name: remote_notes, offline_notes, shared, only_remote, only_offline; totals; fixed wording, never an equivalence claim)
- [x] T010 [US3] Test mode `compare` in tests/core_standalone/mg2519_stop_finish_check.cpp: differing and identical songs; planted wording "equivalent" must be rejected

## Phase 6: Polish

- [x] T011 Register backlog.r8_246.ac01/ac02/ac03 in tests/privacy_provider_r7.cmake and add their rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [x] T012 Reconfigure, build mg_core_tests and the Qt test target, run the quickstart regex and test_real_song_production; delete RESUME.md

## Dependencies

T002 before T003-T010; T007 before T008; T011 before T012. US1, US2 and US3 are otherwise independent. MVP: US1.

# Tasks: role run summary, requested and optional work, paired output limits (MG-2826)

**Input**: spec.md, plan.md, contracts/role-run-report.md

## Phase 1: Setup

- [ ] T001 Declare the role run report functions in include/midigenesis/orchestration/role_run_report.h

## Phase 2: User Story 1 - summary names the fallback (P1)

- [ ] T002 [US1] `shortRoleName`, `roleOutcomeLine`, `roleRunSummary` in src/orchestration/role_run_report.cpp
- [ ] T003 [US1] Core check tests/core_standalone/role_run_report_check.cpp: a Coordinator session with the AI song roles and a scripted mock that cuts `bass_specialist`; exactly one line `bass: truncated, fallback used`, text ends `all_roles_model_written=false`; line kinds for model, mock and offline outcomes; register `core.role_run_report` in tests/ai_song_flow.cmake
- [ ] T004 [US1] Add `generation.role_summary` and `generation.work` to the aisong result in tests/tools/real_validation.cpp; add both keys to the new-key list of tests/qt/test_real_validation_role_outcomes.cpp and check the cut role's line in partialCutIsAnnouncedTruncation

## Phase 3: User Story 2 - requested and optional work (P2)

- [ ] T005 [US2] `roleWorkRecord` in src/orchestration/role_run_report.cpp; check cases in role_run_report_check.cpp: every coordinator role classed, an unlisted specialist in optional_skipped, the review step requested, a requested role not run when the step limit is 1

## Phase 4: User Story 3 - paired output limits (P2)

- [ ] T006 [US3] `pairedLimitComparison` in src/orchestration/role_run_report.cpp (refusals `orch.compare.request_differs`, `orch.compare.same_limit`, `orch.compare.bad_limit`)
- [ ] T007 [US3] Check cases: two sessions (same song, seed, roles) at a large and a small output limit with a mock whose answers use 100 output tokens; the small arm lists the cut roles; note counts equal an independent count; planted pairs refused; identical songs give zero changes

## Phase 5: Polish

- [ ] T008 Run the targeted tests (core.role_run_report, core.role_fallback_outcomes, test_real_validation_role_outcomes) and record the results

## Dependencies

T001 -> T002 -> T003 -> T004; T005, T006 after T001; T007 after T006.

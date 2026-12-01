# Tasks: MG-458 Milestone settings

**Input**: specs/458-mg-458-milestone-settings/ (plan, spec, research, data-model, contracts/run-policy.md, quickstart).
Tests are required (constitution V).

## Phase 1: Setup

- [X] T001 Register `core.run_policy` (executable `run_policy_check`, mg_core only, "run_policy_check: OK") in tests/composer_controls.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write `include/midigenesis/orchestration/run_policy.h` per contracts/run-policy.md (declarations only)
- [X] T003 [P] Write `tests/core_standalone/run_policy_check.cpp` over the MG-367 session fixture (guided on main; guided/collaborative on a draft)
- [X] T004 [P] Write `tests/gui/test_run_policy_panel.cpp` (offscreen, SQLite project, reopen)
- [X] T005 Build Release and record the red phase in .autonomy/evidence/MG-458/red-phase.log

## Phase 3: User Story 1 - Choose the policy with explicit boundaries (P1)

- [X] T006 [US1] Implement `permissionStatements` (guided/collaborative/autonomous; draft name; limits; locks; main; consent; no silent fallback) in src/orchestration/run_policy.cpp
- [X] T007 [US1] Implement `current`, `history`, `preview` (refuses collaborative/autonomous on main with orch.policy.branch) and `apply` (person only; "maxRequests 0..10000, maxSeconds 1..604800, maxCostMicros 0..10^9" via validateLimits; identical policy stores nothing; one `run.policy` event)
- [X] T008 [US1] Checks: at least four statements per mode including main protection and locks; stored statements equal previewed; main refusal stores nothing; agent refused; read-only and closed refused; reload equal

## Phase 4: User Story 2 - Milestones before the run (P1)

- [X] T009 [US2] Implement `stageMilestones` (Foundation/Parts/Arrangement/Review, empty groups dropped) and milestone handling in `apply` (only collaborative; MG-368 defineMilestones when changed; mode rollback on refusal)
- [X] T010 [US2] Checks: partition of the plan; unapproved plan refused with the mode unchanged; after a task moved, different milestones refused and stored milestones unchanged

## Phase 5: User Story 3 - Future tasks only (P1)

- [X] T011 [US3] Implement kept tasks (running, waiting_approval, uncertain), `effectiveFor` (restart after a move to ready uses current) and policy-aware `stage`
- [X] T012 [US3] Checks: guided -> collaborative with one running task: its candidate is held, a task started later is staged on the draft; kept task re-queued and started again uses the new version; no provider request, no task move, no song version from apply
- [X] T013 [US3] Implement src/gui/run_policy_panel.{h,cpp}: mode radios with descriptions, milestone table and suggestion button, limits and acceptance, live statement list, apply, current version line, status with kept tasks

## Phase 6: User Story 4 - Accessibility (P2)

- [X] T014 [US4] Accessible names/descriptions, buddies and tab order; GUI test reads them

## Phase 7: Polish

- [X] T015 [P] Research note docs/round3/research/mg-458-milestone-settings.md (reused S310, S311, S680); feature-map row in docs/research/source-register.md and sources.json; research_check
- [X] T016 Release build, targeted ctest plus governance/docs, core-only build and test; logs in .autonomy/evidence/MG-458/
- [X] T017 Scoped commit `feat(mg-458): ...`

Optional real validation: none (no provider involvement).

## Dependencies

Phase 1-2 first; US1 -> US2 -> US3 (same file); US4 after T013.

## Phase 8: Convergence

- [X] T018 Add a core.run_policy scenario with milestones that do not partition the plan: mode restored to guided, no policy version stored, both mode changes in the session history per Spec Edge Cases / plan Complexity Tracking (partial)
- [X] T019 Add a test_run_policy_panel check that re-applying the same policy reports "Nothing changed" per Spec Edge Cases (partial)

# Tasks: Requested-form completion check, cap-hit counters and retry alignment (MG-678, R6-045)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/budget-form.md](contracts/budget-form.md)
**Tests**: required (test-first): `core.r6_cap_hits`, `core.r6_plan_budget_precheck`, `core.r6_requested_form`.

## Phase 1: Setup

- [X] T001 Register the three tests in tests/core/CMakeLists.txt (mg_core_tests programs from tests/r6/budget/, PASS_REGULAR_EXPRESSION `<program>: OK`, every preset)

## Phase 2: Foundational

- [X] T002 Declare the public API (red-phase stubs): `CapHitCount`, `kUnlabelledCallClass`, `BudgetLedger::recordCapHit/capHits/capHitsJson`, `PlanShareLine`, `PlanPrecheck`, `precheckPlanBudget`, `planPrecheckGate`, `BudgetedProvider::precheckPlan` in include/midigenesis/ai/budget.h; `scoreVsTargets`, `FormField`, `RequestedForm`, `checkRequestedForm` in include/midigenesis/analysis/brief_adherence.h

## Phase 3: User Story 1 - cap hits per call class (P1)

**Independent test**: `core.r6_cap_hits`.

- [X] T003 [P] [US1] Write tests/r6/budget/cap_hits_check.cpp: request limit 2 with three `lead_composer` requests (requests: 1 hit, 1 refused); output limit crossed by `critic` with an allowing approver (1 hit, 1 approved); unlabelled class; no-cap attempts leave counters empty; an attempt crossing two caps counts in both; JSON sorted keys with hits = refused + approved; retry regression: 500, 502, 503, 529, 408, 504 and a client timeout sent once and returned, 429 resent; `ws::classifyFailure`/`decideRetryAction` unchanged; red against the stubs
- [X] T004 [US1] Implement the counters in src/ai/budget.cpp and record one hit per crossed dimension in `BudgetedProvider::preflight` (pace waits are not cap hits)

## Phase 4: User Story 2 - plan precheck against the role's share (P1)

**Independent test**: `core.r6_plan_budget_precheck`.

- [X] T005 [P] [US2] Write tests/r6/budget/plan_budget_precheck_check.cpp: 10 requests left / 2 roles, plan 6 refused `budget.plan_over_share` naming requests (share 5, plan 6), mock call count 0; plan 5 admitted with lines; output-token share refusal; unlimited dimensions never refuse; prior usage shrinks the share; zero-call plan admitted; roles 0 -> `budget.plan_invalid`; red against the stubs
- [X] T006 [US2] Implement `precheckPlanBudget` (share ceil(remaining / roles) for counts, remaining / roles for cost; unknown cost under a cost limit is over), `planPrecheckGate` and `BudgetedProvider::precheckPlan` in src/ai/budget.cpp

## Phase 5: User Story 3 - requested form after a normal end (P1)

**Independent test**: `core.r6_requested_form`.

- [X] T007 [P] [US3] Write tests/r6/budget/requested_form_check.cpp: compiled 4-section song (32 bars, 100 BPM): complete; first two sections -> incomplete on sections and length; tempo 120 -> tempo flagged; not ended normally -> not_checked with the stop reason; tempo not stated -> not_stated, form complete; red against the stubs
- [X] T008 [US3] Implement `scoreVsTargets` and `checkRequestedForm` in src/analysis/brief_adherence.cpp (field order sections, length, tempo; statuses "delivered | missing | not_stated"; results "complete | incomplete | not_checked") and switch src/orchestration/critique_iteration.cpp to `scoreVsTargets`

## Phase 6: Polish & cross-cutting

- [X] T009 Build agent-ninja-release (build token), run the named tests plus `core.r6_recheck_gate` (shared helper), confirm 3 tests for the acceptance regex
- [x] T010 Write evidence under .autonomy/evidence/MG-678/ (command, exit code, log sha256, revision)
- [x] T011 Checklist count 0, full Release ctest after the final main merge (group run), final report (P9)

## Dependencies

T001, T002 -> T003, T005, T007 (tests, red) -> T004, T006, T008; all -> T009 -> T010 -> T011.

## Parallel example

T003, T005, T007 (different files).

## Implementation strategy

MVP is US1 (counters); US2 and US3 are independent of each other and add to the same headers.

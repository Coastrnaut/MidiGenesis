# Tasks: Step allowance and wait bound in the plan precheck, section order, scope statement and truncation counts (MG-2648)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/budget-form-ext.md

**Test regex (targeted run)**: `^(backlog\.r8_375\.ac0[1-4]|core\.r6_(cap_hits|plan_budget_precheck|requested_form)|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2648-mg-2648-extends-mg-678-requested-form-completion-check-cap-hit-count/RESUME.md (moved out of the repository to C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-2648/RESUME.md)

## Phase 2: Foundational

- [X] T002 Declare in include/midigenesis/ai/budget.h: `kPlanOverStepsCode` ("budget.plan_over_steps"), `kPlanWaitOverBoundCode` ("budget.plan_wait_over_bound"), `PlanBounds` (stepAllowance "absent or 0 = no step check; < 0 -> budget.plan_invalid"; maxWaitMs "absent or 0 = no wait check; outside 1..86,400,000 -> budget.plan_invalid"), `PlanStepLine`, `PlanWaitLine`, `PlanPrecheck::steps/wait/lateCancelled/failedChecks()`, `AttemptRecord::lateCancel`, `BudgetTotals::lateCancelledAttempts`, `StopCount`, `BudgetLedger::recordStop/stopCounts/countersJson`, the overloads of `precheckPlanBudget` and `BudgetedProvider::precheckPlan`, with contract comments per contracts/budget-form-ext.md
- [X] T003 Declare `RequestedForm::sectionOrder` (FormField `section_order`) and `firstDifference` in include/midigenesis/analysis/brief_adherence.h; update the MG-678 block comment (fields stay sections, length, tempo)

## Phase 3: User Story 1 - step allowance and wait bound, independently (P1)

**Independent test**: `backlog.r8_375.ac01`

- [X] T004 [US1] In src/ai/keys/budget.cpp: the bounds overload of `precheckPlanBudget` (MG-678 six-argument version forwards empty bounds, result and `toJson()` unchanged); step line `withRetries` = calls x (1 + maxRateLimitRetries), `over` = calls > allowance; wait line `paceWaitMs` = (calls - 1) x ceil(60000 / requestsPerMinute) (0 when pace off or calls <= 1), `retryWaitWorstMs` = calls x maxRateLimitRetries x maxRetryWaitMs, `over` = paceWaitMs > boundMs, `mayExceed` = paceWaitMs + retryWaitWorstMs > boundMs; `admitted()`, `message()`, `failedChecks()` and `planPrecheckGate` (code = first failing in order share, steps, wait; message names all); `toJson()` writes `steps`, `wait`, `late_cancelled` only when bounds are given
- [X] T005 [US1] In src/ai/keys/budget.cpp `recordResult` (:476): `a.lateCancel = a.sent && !r.ok && r.failure.kind == FailureKind::Cancelled`; `BudgetLedger::record` (:180) counts `lateCancelledAttempts`; charges unchanged; `BudgetedProvider::precheckPlan(plan, roles, bounds)` passes its limits, totals, prices and model
- [X] T006 [US1] Cases `ac01` in tests/ai/budget/budget_form_ext_check.cpp (scripted mock provider and fake clock from tests/ai/budget/budget_mock.h): steps alone over, wait alone over (rpm 6, bound 30000, 5 calls -> 40000), all three over, all within, invalid bounds, `may_exceed` without refusal, a late cancel counted and charged, a pre-send cancel not counted, empty bounds equal to MG-678 `toJson()`; mock call count 0

## Phase 4: User Story 2 - section order (P1)

**Independent test**: `backlog.r8_375.ac02`

- [X] T007 [US2] In src/analysis/adherence/adherence_instrument.cpp `checkRequestedForm` (:596): build `sectionOrder` from `scoreVsTargets` `sections.detail[i].label_match` for positions present on both sides (shorter list); `not_stated` when every brief label is empty or the brief has no sections; `missing` with comma-joined requested and delivered labels and the 1-based first difference; `missing` makes status `incomplete`; `not_checked` leaves it `not_stated`; `fields` keeps three entries
- [X] T008 [US2] Cases `ac02` in tests/ai/budget/budget_form_ext_check.cpp: verse-chorus-verse-chorus brief against the swapped song (incomplete, only order flagged, first difference 1), case and space variants (delivered), unlabelled brief (not_stated), shorter delivered song with matching prefix (order delivered, sections missing)

## Phase 5: User Story 3 - scope statement (P2)

**Independent test**: `backlog.r8_375.ac03`

- [X] T009 [US3] `RequestedForm::toJson()` in src/analysis/adherence/adherence_instrument.cpp adds `section_order` and `scope` {"checks": ["sections", "section_order", "length", "tempo"], "not_established": ["human_referenced_soft_bands", "genre_soft_ranges", "musical_quality"]}; `BudgetLedger::countersJson()` in src/ai/keys/budget.cpp carries `scope` {"counts": "events", "not_established": ["musical_quality"]}; `capHitsJson()` unchanged
- [X] T010 [US3] Cases `ac03` in tests/ai/budget/budget_form_ext_check.cpp: complete, incomplete and not_checked results and the counters JSON each carry the exact scope arrays; `capHitsJson()` of an empty ledger is still `{}`

## Phase 6: User Story 4 - truncation counts per call class (P2)

**Independent test**: `backlog.r8_375.ac04`

- [X] T011 [US4] In src/ai/keys/budget.cpp: `recordStop(callClass, stopReason)` from `recordResult` for sent attempts only (call class = `req.role` or `unlabelled`): `sent`++, `MaxTokens` -> `maxTokens`++, `None` -> `stopUnknown`++; `countersJson()` `stops` with sorted keys
- [X] T012 [US4] Cases `ac04` in tests/ai/budget/budget_form_ext_check.cpp: 10 `critic` replies with 3 max-token stops (3 of 10), a refused-before-send attempt (counted nowhere), no stop reason (stop_unknown), a cap hit that is also truncated (both counters), unlabelled class

## Phase 7: Polish

- [X] T013 Register `budget_form_ext_check` in tests/privacy_provider.cmake (`mg_test_program(mg_core_tests budget_form_ext_check ai/budget/budget_form_ext_check.cpp)`, link mg_core, `mg_apply_flags`) and `backlog.r8_375.ac01..ac04` (`mg_core_tests budget_form_ext_check acNN`, PASS_REGULAR_EXPRESSION "budget_form_ext_check: OK", TIMEOUT 300); a reviewed honesty entry (id, programs `budget_form_ext_check`, reason) in tests/r6/end_user_paths/honesty-reasons.json, checked with `mg_repo_check test-honesty`; rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops them
- [ ] T014 Build `mg_core_tests`, run the test regex above, fill plan Results in specs/2648-mg-2648-extends-mg-678-requested-form-completion-check-cap-hit-count/plan.md

## Dependencies

T002, T003 -> stories. US1 (T004, T005) and US4 (T011) touch budget.cpp: sequential. US2/US3 form parts (T007, T009
first half) touch adherence_instrument.cpp [can overlap budget.cpp work]. Test cases in one file are sequential.
T013, T014 last.

## Strategy

MVP is US1 + US2 (AC-1, AC-2). US3 adds AC-3, US4 adds AC-4. No GUI, CLI or split.

## Phase 8: Convergence

- [ ] T015 Call the bounded plan precheck from the product before a planned batch is sent (factory/fullsong plan path) so `budget.plan_over_steps` and `budget.plan_wait_over_bound` refuse before any send, per FR-001/FR-002/FR-003/SC-001 (missing)
- [ ] T016 Report the late-cancel count and used totals from the product ledger to the person (or a product report), per FR-004/SC-002 (partial)
- [ ] T017 Call checkRequestedForm with the section-order finding and scope statement from a product report path (CLI, MCP or studio), per FR-005/FR-007/SC-003/SC-004 (missing)
- [ ] T018 Expose BudgetLedger::countersJson (truncation and stop-unknown counts with scope) from a product report, per FR-008/SC-005 (missing)
- [ ] T019 Fill the plan Results from a build and the test regex, per T014 (partial)

## Gate 4c review (2026-12-25)

- T014-T019 stay open: converge.md lists 13 gaps (plan precheck, ledger counters, requested-form check not reached from the product) and plan Results were never filled.

# Outside converge: MG-2648

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps**

Product entry points searched: src/cli*, src/mcp, src/studio, src/gui, src/qt. No product code calls
`precheckPlanBudget` / `BudgetedProvider::precheckPlan` (src/ai/keys/budget.cpp), `checkRequestedForm`
(src/analysis/adherence/adherence_instrument.cpp:643), `BudgetLedger::countersJson` (budget.cpp:274) or `capHitsJson`;
the only callers are tests/ai/budget/budget_form_ext_check.cpp and the MG-678 checks. The spec (FR-010) and plan
(:40, :76) add no CLI, exit code or GUI part by design, but no product path calls the MG-678 functions either, so the
step/wait refusal, the late-cancel count, the section-order finding, the scope statement and the truncation counters
never reach a person. The one product-reached piece is the ledger write: `BudgetedProvider` is built by
src/qt/provider_factory.cpp:437, so `recordResult` sets `lateCancel` and `BudgetLedger::record` counts it
(budget.cpp:203) on real sends; nothing reads the count outside tests.

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 step allowance, `budget.plan_over_steps` | not reached (test-only) | backlog.r8_375.ac01 (tier_gate, Passed) | refusal code checked in test | gap: not reached (money) |
| FR-002 wait bound, `budget.plan_wait_over_bound` | not reached | backlog.r8_375.ac01 (Passed) | code checked in test | gap: not reached |
| FR-003 independent verdicts, sends nothing | not reached | backlog.r8_375.ac01 (Passed) | n/a | gap: not reached (money) |
| FR-004 late cancel counted at charge | partial: counted on real sends (provider_factory.cpp:437 -> budget.cpp:203), read only by the unreached precheck (budget.cpp:410) | backlog.r8_375.ac01 (Passed) | n/a | gap: partial (money: used totals under-reported to no one) |
| FR-005 section-order finding | not reached (checkRequestedForm has no product caller) | backlog.r8_375.ac02 (Passed) | n/a | gap: not reached |
| FR-006 existing three fields unchanged | adherence_instrument.cpp:617,630 | core.r6_requested_form (tier_gate, Passed) | n/a | met |
| FR-007 scope statement on results and counters | not reached | backlog.r8_375.ac03 (Passed) | scope arrays checked exactly, budget_form_ext_check.cpp:250; never shown to a person | gap: not reached |
| FR-008 truncation counters per class | recorded on real sends (recordStop from recordResult); output countersJson not reached | backlog.r8_375.ac04 (Passed) | n/a | gap: not reached (output) |
| FR-009 retry rule unchanged | budget.cpp (no resend added) | core.r6_cap_hits, core.r6_plan_budget_precheck (tier_gate, Passed) | n/a | met |
| FR-010 Qt-free, labels only, no CLI/GUI | src/ai/keys, src/analysis are mg_core | governance.qt_free_core (gate guard) | n/a | met |
| SC-001 three verdicts per planted case | not reached | backlog.r8_375.ac01 (Passed) | n/a | gap: not reached |
| SC-002 late cancels 100% / pre-send 0% | partial (see FR-004) | backlog.r8_375.ac01 (Passed) | n/a | gap: partial |
| SC-003 swapped order incomplete | not reached | backlog.r8_375.ac02 (Passed) | n/a | gap: not reached |
| SC-004 scope statement 100% | not reached | backlog.r8_375.ac03 (Passed) | n/a | gap: not reached |
| SC-005 truncation counts exact | not reached (output) | backlog.r8_375.ac04 (Passed) | n/a | gap: not reached |
| SC-006 MG-678 tests unchanged | n/a | core.r6_cap_hits, core.r6_plan_budget_precheck, core.r6_requested_form (tier_gate, Passed) | n/a | met |
| T014 plan Results | plan.md has no Results section filled | n/a | n/a | gap: open task (low) |

Gaps: 13 (FR-001..FR-005, FR-007, FR-008, SC-001..SC-005 not reached or partial; T014 open). First gap: the plan
precheck with step/wait bounds has no product caller.

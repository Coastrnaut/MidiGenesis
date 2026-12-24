# Converge MG-2354
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points: (P) every studio, studio-CLI and factory send through the provider chain: src/gui/ai_connection.cpp:350,
src/qt/cli_studio_route.cpp:770, src/qt/factory_cli_route.cpp:74 -> ProviderFactory::build src/qt/provider_factory.cpp:277
-> BudgetedProvider :437 -> send loop src/ai/keys/budget.cpp:661-677 (decideRetry src/ai/provider/resilience.cpp:90-93;
held mark :672-676). (T) the outcome tally: tallyOutcomes src/ai/provider/outcome_tally.cpp and tallyBatch
src/ai/provider/batch_send.cpp:537-556 have no caller outside tests; the studio batch view src/gui/provider_studio.cpp:736
collects a BatchCollected without tallying it.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | T: classifyUnitOutcome outcome_tally.cpp; no product caller | backlog.r8_081.ac01 (tier_gate) Passed | group names music_kept ... not_attempted (checked by ac01) | not reached |
| FR-002 | T: as FR-001 | backlog.r8_081.ac01 Passed (ok without stored music = answered_no_music) | none | not reached |
| FR-003 | T: tallyOutcomes / tallyBatch batch_send.cpp:537; no product caller | backlog.r8_081.ac01 Passed (1, 12, 10,000; 0 and 10,001, duplicates, unplanned refused) | outcome.tally_invalid messages (code checked) | not reached |
| FR-004 | T: keptShare over the planned denominator | backlog.r8_081.ac01 Passed (8/12; planted MG-177 summary fails) | none | not reached |
| FR-005 | P: decideRetry resilience.cpp:92-93 (never resend a non-auto-resendable kind, whatever the policy); validateRetryPolicy :69-80 | backlog.r8_081.ac02 (tier_gate) Passed (1 inner call per kind, 2 for a rate limit, three policies); core.retry_policy_standalone, test_resilience (tier_gate) Passed | "only rate limits are resent automatically; ... is held for you instead" resilience.cpp:78-79 (ac02 checks "held") | - |
| FR-006 | P: budget.cpp:672-676 held = true + kHeldSuffix | backlog.r8_081.ac02 Passed (BudgetedProvider over FaultInjectionProvider; fallback notice keeps held) | kHeldSuffix resilience.h:40-41 " (held for you: it may have been processed and charged; ...)" (checked by ac02 on BudgetedProvider only, not through a studio route) | partial: product route untested |
| FR-007 | possiblyProcessed resilience.cpp vs mg::ws::classifyFailure | backlog.r8_081.ac02 Passed (containment table over every kind) | none | - |
| FR-008 | P: held only when ledger_.attempts().back().sent budget.cpp:673 | backlog.r8_081.ac02 Passed (offline, consent, credential, budget, spend limit not held) | none | - |
| FR-009 | tally holds names, groups, kinds and codes only (outcome_tally.h) | backlog.r8_081.ac01 Passed (planted prompt/answer text absent) | none | - (tally itself not reached, see FR-001) |
| FR-010 | held is an added field; MG-177 paths unchanged | core.provider_ops, core.retry_policy_standalone, test_resilience, test_qnam_no_resend, test_local_compatible (tier_gate) Passed | none | - |
| FR-011 | scripted and fault-injection providers only | backlog.r8_081.ac01/ac02 Passed (mg_core only) | none | - |
| SC-001 | as FR-003 | backlog.r8_081.ac01 Passed | none | not reached |
| SC-002 | as FR-005 | backlog.r8_081.ac02 Passed | none | - |
| SC-003 | as FR-007 | backlog.r8_081.ac02 Passed | none | - |
| SC-004 | as FR-010 | tests listed at FR-010 Passed | none | - |
| SC-005 | planted reverts in both parts | backlog.r8_081.ac01, backlog.r8_081.ac02 Passed | none | - |

## Gaps
1. FR-001..FR-004, SC-001 (missing): the outcome tally is not reached from any product entry point. tallyOutcomes and
   tallyBatch are called only by tests; the studio batch view (src/gui/provider_studio.cpp:736) collects without
   tallying. The spec's Assumptions defer other callers but say the feature delivers "the batch collection's tally".
   Convergence task T019.
2. FR-006 (partial, test): the held mark and its text are tested on BudgetedProvider alone, not through a chain built by
   ProviderFactory::build for a studio route. Task T020.

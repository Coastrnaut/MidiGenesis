# Outside converge: MG-3943

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: Models > Provider studio (studio window) -> the label `providerReasoningVerdict` created at
src/gui/provider_studio.cpp:171-173 with noCallYetLine(); Check connection -> ProviderStudio::checkStatus -> runProvider ->
after `chain.send(req)` the line is set from the call's own audit record at :1361 (reasoningVerdictLine,
src/gui/reasoning_verdict_text.cpp).

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 "Reasoning setting: <verdict>. <reasons>" line | provider_studio.cpp:171-173, :1361 | test_reasoning_verdict_line (tier_gate) Passed (checkSetsTheLine drives a real ProviderStudio check, Local mode, loopback) | checked |
| FR-002 verdict = core verdict | reasoning_verdict_text.cpp (r.effortAccepted) | same, Passed (fifteenCombinationsFollowTheCore) | checked |
| FR-003 / FR-004 reasons wording | reasoning_verdict_text.cpp | same, Passed (wordingsMatchTheScenarios) | exact texts checked |
| FR-005 before any call: "not audited. No call has been made ..." | :171 | same, Passed (noVerdictIsNotAudited, checkSetsTheLine start state) | checked |
| FR-006 text, accessible | :171 accessible description "Reasoning setting verdict" | same, Passed | - |
| FR-007 no reasoning/prompt/answer/key text | helper builds only setting + counts | same, Passed | - |
| FR-008 showing makes no request | label set only from the existing audit record (:1361) | same, Passed | - |
| FR-009 verdict without breakdown | reasoning_verdict_text.cpp | same, Passed (verdictWithoutBreakdown) | checked |
| SC-001..SC-003 | as above | test_reasoning_verdict_line Passed | SC-003 by checkSetsTheLine |
| SC-004 old checks unchanged | - | test_provider_studio (tier_gate) Passed | - |

Privacy: the line holds no prompt, answer or key (FR-007, tested). The check itself stays behind the existing consent
(provider_studio.cpp:1225-1228). No gap.

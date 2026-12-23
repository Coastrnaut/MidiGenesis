# Specification Analysis Report: MG-1316

Artifacts: spec.md, plan.md, research.md, data-model.md, contracts/plan-retry.md, quickstart.md, tasks.md (T001-T013),
checklists requirements.md 16/16 and resend-safety.md 26/26.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec Edge Case "reopen"; tasks T005 | The reopen path (fresh planner on the same store, base rebuilt from the stored brief) has no test step. | T005: open a second `SongSessionPlanner` on the same service, rebuild the base from `composer::loadBriefDraft`, retry: same digest, 2 calls; and the mismatch case (brief saved again with other content) refused with `retry_changed`. |
| C2 | Coverage | MEDIUM | spec Edge Case "no provider"; tasks T007 | `retryPlanStep` with no connected provider is not described. | T007: when `provider_()` gives no provider, `announceFallback(c.unavailable)` as `askForPlan` does, nothing recorded. |
| U1 | Underspecification | LOW | spec FR-006 | "No switch to another key": plan requests record the provider label and model, not the key, so a key the person changed is not detectable. | Spec FR-006 wording: the retry itself never changes the provider, model or key; it uses the connection the person has set (the studio changes no key on its own). |
| U2 | Underspecification | LOW | tasks T007 | The output limit and the consent/budget chain of the retry are implicit. | T007: take `provider`, `model` and `maxTokens` from the same `provider_()` source as `askForPlan` (the studio's provider chain, so consent, budget and privacy apply, FR-007). |
| W1 | Wording | LOW | tasks T012 | Confusing build sentence. | Reword: re-run `cmake --preset windows-msvc-ninja` (tests/ai_song_flow.cmake changed), then build Release. |

No duplication, no placeholders, terms consistent ("rate limited", "the failed request", "stored plan").

**Constitution alignment**: none. The rule lives in mg_core orchestration (Qt-free); write-ahead record before send; no
automatic resend; no silent switch; mock providers only in tests.

## Coverage Summary

| Requirement | Has task? | Task IDs |
|-------------|-----------|----------|
| FR-001 no send until retry | yes | T005, T010 |
| FR-002 offered only when rate limited | yes | T004, T007, T009, T005 |
| FR-003 one press, one recorded request | yes | T003, T004, T007, T005, T010 |
| FR-004 same request | yes | T004, T005 |
| FR-005 brief and plans unchanged | yes | T007, T005, T010 |
| FR-006 same provider, no switch | yes | T004, T005 |
| FR-007 same consent/budget chain | yes | T007 (after U2) |
| FR-008 status text | yes | T008 |
| FR-009 mocks only | yes | T005, T010 |
| SC-001..004 | yes | T005, T010 |

**Unmapped tasks**: none. **Metrics**: 9 FR + 4 SC; 13 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

## Next actions

C1, C2, U1, U2 and W1 fixed in the same commit (spec FR-006, tasks T005, T007, T012). Ready for implement.

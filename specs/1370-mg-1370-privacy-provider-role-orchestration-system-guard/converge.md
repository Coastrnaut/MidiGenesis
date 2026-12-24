# Outside converge: MG-1370

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (9)

The feature is not implemented at fc642405e1: `ProviderResponse` has no `refused` field (include/midigenesis/ai/ai.h),
`requestPlan` (src/ai/ai.cpp:315-346) has no `plan.refused` branch, `ModelPlanProvider::complete`
(src/ai/provider/provider.cpp:271-291) does not look at the stop reason, `planWithFallback` (ai.cpp:348-366) and
`planWithStructuredFallback` (structured.cpp:501-530) still fall back to the algorithmic plan after a refusal, the check
`tests/core_standalone/mg1370_refusal_stop_check.cpp` does not exist, and none of the `backlog.cap_0084.ac01_*` names of
T008 except the unrelated `backlog.cap_0084.ac01_full_song` (tests/orchestration/song_outcome/song_outcome.cmake:13) is
registered. Every task box is `[ ]`.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 refusal known through 3 adapters | studio window "Plan with local LLM and compose" mainwindow.cpp:2211 -> composeWithLocalLlm :2322 -> ai::planWithFallback :2367 -> requestPlan ai.cpp:315; adapters provider.cpp:271-291, provider_factory.cpp ProviderChain::complete, llm.cpp OpenAiCompatibleProvider::complete: no refused flag | none (backlog.cap_0084.ac01_stop_song_api_refusal_stop_reason not registered) | - | yes: missing |
| FR-002 end with plan.refused, no repair | studio window "Plan with local LLM and compose" mainwindow.cpp:2211 -> composeWithLocalLlm :2322 -> ai::planWithFallback :2367 -> requestPlan ai.cpp:315: an answered refusal gets the repair turn ai.cpp:324; a failed one ends with plan.retries_exhausted :331 | none | "plan.refused" message (research R3) absent | yes: missing |
| FR-003 repair still runs for non-refusal | studio window "Plan with local LLM and compose" mainwindow.cpp:2211 -> composeWithLocalLlm :2322 -> ai::planWithFallback :2367 -> requestPlan ai.cpp:315 ai.cpp:334-341 (existing behaviour) | core.llm_song_plan named by the plan is not registered under that name; no MG-1370 case | - | yes: no gate test for this feature's case |
| FR-004 no offline plan after a refusal (both routes) | studio window "Plan with local LLM and compose" mainwindow.cpp:2211 -> composeWithLocalLlm :2322 -> ai::planWithFallback :2367 -> requestPlan ai.cpp:315 ai.cpp:357-365 and studio window "Plan with Claude and compose" mainwindow.cpp:2262 -> ai::planWithStructuredFallback :2286 -> structured.cpp:501 structured.cpp:518-528 both fall back to planFromConstraints after a refusal | none | note "...algorithmic fallback; nothing was sent again" is shown instead of "the model declined, reword the brief" | yes: contradicts (offline song made after a refusal) |
| FR-005 replay unchanged, no stored field | n/a: nothing changed, so trivially met | backlog.r8_297.ac01; tier_gate; Passed (MG-2570, unchanged) | - | no |
| FR-006 scripted providers only | n/a (test constraint); the test does not exist | none | - | yes: missing |
| SC-001 1 call per refusal, 3 shapes | as FR-002 | none | - | yes: missing |
| SC-002 bounded repair 1 of 1 | as FR-003 | none for this feature | - | yes |
| SC-003 planted fault + 4 existing refusal checks | n/a (test) | test_structured; tier_gate; Passed and core.role_fallback_outcomes; tier_gate; Passed exist, but no alias names and no planted-fault check | - | yes: missing |

## Gaps

1. Nothing of T002-T008 is in the code: no refused flag, no `plan.refused`, no new check, no cap_0084 alias names.
2. FR-004 (no silent fallback / consent rule): after a model refusal both studio planner routes still make the song with
   the offline planner (announced as a provider failure, not as a refusal).

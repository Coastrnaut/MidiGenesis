# Tasks: A model refusal stops the song plan without repair (MG-1370)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-refusal.md
**Tests**: requested (ledger test name, planted fault).

**CTest regex**: `^backlog\.cap_0084\.|^backlog\.r8_297\.ac01$|^core\.llm_song_plan$|^core\.role_fallback_outcomes$|^core\.factory_run$|^test_structured$`

**Planted faults** (test-only switches in the new check; each must make the named case fail):
- PF-1 refusal dropped: the scripted `ModelPlanProvider` path with the flag ignored (pre-change behaviour); the "1 call" case fails with 2 calls and a repair turn ("previous reply was rejected") in the second user text.
- PF-2 offline plan after a refusal: `planWithFallback` returns an algorithmic plan; the "no offline plan" case fails.
- PF-3 repair skipped for every stop: a malformed non-refusal reply ends after 1 call; the "repair still runs" case fails.

## Phase 1: Setup

- [ ] T001 Re-read `include/midigenesis/ai/ai.h:56-113`, `src/ai/ai.cpp:315-366`, `src/ai/provider/provider.cpp:242-279`, `src/ai/provider/structured.cpp:477-499`, `src/qt/provider_factory.cpp:177-190`, `src/qt/llm.cpp:688-701`; list the existing tests that call `planWithFallback`/`planWithStructuredFallback`/`planWithModelFallback` (file names first, holdout dropped) and note any that expect an offline plan after a refusal (a first search of test_llm_client, test_provider_integration_gate, test_audit_replay and test_provider_smoke found none) (they change with FR-004 and must be updated in the same commit, with the owner ruling named in the commit).

## Phase 2: Foundational

- [ ] T002 Add `bool refused = false;  // MG-1370: the reply ended with a refusal; then ok is false` to `ProviderResponse` in `include/midigenesis/ai/ai.h` ("not serialised anywhere; the MockProvider default stays false").

## Phase 3: User Story 1 - a refusal ends the plan request at once (P1) MVP

- [ ] T003 [P] [US1] `ModelPlanProvider::complete` in `src/ai/provider/provider.cpp`: when `r.stopReason == StopReason::Refusal || r.failure.kind == FailureKind::Refusal` set `refused = true`, `ok = false`, `text` cleared, `error` = `describeFailure(r.failure)` or "the model declined the request".
- [ ] T004 [P] [US1] Same in `ProviderChain::complete` (`src/qt/provider_factory.cpp:177`) and `OpenAiCompatibleProvider::complete` (`src/qt/llm.cpp:688`).
- [ ] T005 [US1] `requestPlan` in `src/ai/ai.cpp`: before the `!resp.ok` branch, `if (resp.refused)` push "refused by the model (not repaired)" to `rep.failures` and return `plan.refused` with the message of research R3.
- [ ] T006 [US1] `planWithFallback` in `src/ai/ai.cpp`: on `plan.refused` set `rep.note = "refused by the model; nothing more was sent"` and return the failure (no `planFromConstraints`). `planWithStructuredFallback` in `src/ai/provider/structured.cpp`: on `sr.failure.kind == FailureKind::Refusal` return `Result<SongPlan>::fail("plan.refused", ...)` with the same note, like the cancel branch at :491.
- [ ] T007 [US1] Write `tests/core_standalone/mg1370_refusal_stop_check.cpp` (Qt-free; a scripted `ModelProvider` like `mg2570_no_resend_check.cpp:38`): (a) answered + `StopReason::Refusal` + text, maxAttempts 3 → 1 call, `plan.refused`; (b) a reply whose stop reason is built with `stopReasonFromFinishReason("content_filter")` (asserted equal to `StopReason::Refusal`, the compatible adapter's mapping) → same; (c) failed reply with kind Refusal (`claude.refusal`) → 1 call, `plan.refused`; (d) empty-text refusal → same; (e) malformed non-refusal then a valid plan → 2 calls, a plan; (f) `planWithModelFallback` and `planWithStructuredFallback` after a refusal → failure `plan.refused` whose message is exactly the research R3 text, `usedProvider == false`, no plan; (g) a non-refusal provider failure still gives the announced offline plan; PF-1..PF-3. Prints "mg1370_refusal_stop_check: OK".

## Phase 4: User Story 2 - existing paths stay guarded (P2)

- [ ] T008 [US2] In `tests/privacy_provider_r7.cmake`: register the new check as `backlog.cap_0084.ac01_stop_song_api_refusal_stop_reason` (PASS "mg1370_refusal_stop_check: OK"), and add aliases running the existing executables unchanged: `backlog.cap_0084.ac01_llm_song_plan` (`mg_core_tests llm_song_plan_check`), `backlog.cap_0084.ac01_role_fallback` (`mg_core_tests role_fallback_check`), `backlog.cap_0084.ac01_factory_run` (`mg_core_tests factory_run_check`), and inside the Qt guard `backlog.cap_0084.ac01_structured` (`mg_qt_tests test_structured`, offscreen environment as at :55-62).

## Phase 5: Polish

- [ ] T009 Build through the build token; run the regex through the test token; enable each planted fault once.
- [ ] T010 Update the tests found in T001 that expected an offline plan after a refusal; confirm `backlog.r8_297.ac01` (MG-2570) is unchanged; mg_core links no Qt; no metric rows; no src/gui change.

## Dependencies

T001 → T002 → US1 (T003-T007) → US2 (T008) → T009 → T010.

## Parallel

T003 ‖ T004 (different files).

## Strategy

MVP: US1. 10 tasks (US1 5, US2 1). About 1.5 h; no split.

## Phase 6: Convergence

- [ ] T011 Add `ProviderResponse::refused` and set it in `ModelPlanProvider::complete`, `ProviderChain::complete` and `OpenAiCompatibleProvider::complete` from the refusal stop reason or failure kind per FR-001 (missing)
- [ ] T012 Return `plan.refused` from `requestPlan` on a refusal with no repair turn, and stop `planWithFallback` and `planWithStructuredFallback` from making an offline plan after it (the studio's "Plan with local LLM / Claude and compose" routes, mainwindow.cpp:2367 and :2286) per FR-002, FR-004 (contradicts)
- [ ] T013 Write `tests/core_standalone/mg1370_refusal_stop_check.cpp` with the three refusal shapes, the repair case and PF-1..PF-3, and register `backlog.cap_0084.ac01_stop_song_api_refusal_stop_reason` plus the alias names of T008 in tests/privacy_provider_r7.cmake per FR-003, FR-006, SC-001..SC-003 (missing)

# Tasks: Provider cancel and timeouts: one cancel stops one request, paid answers are kept (MG-832, R6-256)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cancel-and-late-results.md, quickstart.md
**Tests**: required (preamble S5, test-first). Each named test is written first and run red on the pre-feature code.

## Phase 1: Setup

- [X] T001 Create the scripted slow provider (programmable delay, blocks until released or cancelled, counts sends and cancels, sticky own cancel flag cleared only by resetCancel) in tests/r6/provider_cancel/slow_provider.h
- [X] T002 Register core.r6_cancel_is_per_request and core.r6_role_late_answer_kept (mg_core_tests, Qt-free, PASS_REGULAR_EXPRESSION "...: OK", TIMEOUT 120) in tests/core/CMakeLists.txt, and gui.r6_composer_cancel_stops_request (mg_studio_tests, QT_QPA_PLATFORM=offscreen, RUN_SERIAL, TIMEOUT 120) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Add `virtual void resetCancel() {}` to ModelProvider and clear the flag in ScriptedModelProvider in include/midigenesis/ai/provider.h (contract item 1)

## Phase 3: User Story 1 - A cancel stops one request (P1)

**Independent test**: core.r6_cancel_is_per_request

- [X] T004 [US1] Write core.r6_cancel_is_per_request (US1 scenarios 1-5: cancel in flight, next request sent and ok, idle cancel consumed by one request, send count equals requests, reset reaches the adapter through a forwarding decorator) in tests/r6/provider_cancel/cancel_is_per_request_check.cpp; build and run it red on the pre-feature BudgetedProvider (second send refused budget.cancelled), log to the evidence folder
- [X] T005 [US1] Consume the cancel per request in BudgetedProvider::send (exchange(false) on every return path, then inner_.resetCancel()) and override resetCancel in include/midigenesis/ai/budget.h and src/ai/budget.cpp
- [X] T006 [P] [US1] Forward resetCancel in the core decorators: include/midigenesis/ai/audit.h, include/midigenesis/ai/keyfile.h, include/midigenesis/ai/privacy.h, include/midigenesis/ai/fault_injection_provider.h (also clears its own flag), include/midigenesis/orchestration/parallel_roles.h, include/midigenesis/workspace/provider_audit.h, include/midigenesis/workspace/provider_budget.h, include/midigenesis/workspace/provider_pause.h, src/evolution/comparative_benchmark.cpp, src/orchestration/role.cpp (LoopBudgetGuard)
- [X] T007 [P] [US1] Clear the adapters' own cancel flags in resetCancel and forward it in the Qt decorators and chain (reset the top layer after a send during which cancel was called): include/midigenesis/qt/claude.h, include/midigenesis/qt/llm.h, include/midigenesis/qt/consent.h, include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp
- [X] T008 [US1] Build Release and run core.r6_cancel_is_per_request green

## Phase 4: User Story 2 - Composer Cancel and close stop the request (P1)

**Independent test**: gui.r6_composer_cancel_stops_request

- [X] T009 [US2] Write gui.r6_composer_cancel_stops_request (US2 scenarios 1-5: Cancel returns within 2 s and the provider saw cancel; status names unknown outcome, may be charged, not resent; send count does not grow on its own; new session's first request reaches the provider; destroying a running service returns within 2 s; Cancel has an accessible name and is keyboard focusable) in tests/r6/provider_cancel/test_composer_cancel_stops_request.cpp; run red on the pre-feature composer (the run waits for the provider's 30 s), log to the evidence folder
- [X] T010 [US2] Add a per-run orch::CancellationSignal, provider binding (bindProvider) and in-flight tracker decorator; trip the signal in cancel() and the destructor; status "Cancelling: waiting for the provider to stop; a request already sent may be charged" while running and the unknown-outcome / may be charged / not resent text when the run ends after an in-flight cancel, in src/gui/composer_session.h and src/gui/composer_session.cpp
- [X] T011 [US2] Record an in-flight cancellation in the role's fallback reason as "cancelled in flight: outcome unknown (may be charged); not resent" in src/orchestration/role.cpp
- [X] T012 [US2] Build Release and run gui.r6_composer_cancel_stops_request green, plus test_composer_session and test_ai_song_flow

## Phase 5: User Story 3 - A slow answer that arrived is kept (P2)

**Independent test**: core.r6_role_late_answer_kept

- [X] T013 [US3] Write core.r6_role_late_answer_kept (US3 scenarios 1-5: 90 s answer kept with tokens at the default deadline, ledger attempt sent with known cost, 60 s deadline keeps it with lateMillis 90000 and the label "late answer kept", default deadline >= 300000 and >= 120000, late tool-loop turn kept) in tests/r6/provider_cancel/role_late_answer_kept_check.cpp; run red on the pre-feature role (fallback "time budget exceeded"), log to the evidence folder
- [X] T014 [US3] Add kRoleDeadlineMs = 300000 as the ProviderBudget::maxMillis default, the optional injected clock `nowMs`, and Provenance::lateMillis (JSON field only when > 0; label suffix) in include/midigenesis/orchestration/role.h
- [X] T015 [US3] Keep late ok answers in askProvider and LoopBudgetGuard (no budget.time conversion), set lateMillis, use the injected clock, in src/orchestration/role.cpp
- [X] T016 [US3] Update the old assertion that a late answer is discarded to the new rule (kept, marked late) in tests/unit/test_orch_lead_composer.cpp
- [X] T017 [US3] Build Release and run core.r6_role_late_answer_kept green, plus test_orch_lead_composer and the orchestration suites (ctest -R "orch|role")

## Phase 6: Polish and cross-cutting

- [X] T018 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_cancel_is_per_request|gui\.r6_composer_cancel_stops_request|core\.r6_role_late_answer_kept)"` reports Total Tests: 3
- [X] T019 Merge main (commit at once), build Release, run the three named tests and the full Release ctest (-j 8, below normal); rerun load timeouts alone; core-release build and tests skipped (B6, gate covers)
- [X] T020 Write .autonomy/evidence/MG-832/provider-cancel.md (commands, exit codes, log sha256, revision, red-before and green runs; no credentials, prompt text or provider URLs)
- [X] T021 Confirm `grep -c "\- \[ \]" specs/832-mg-832-provider-cancel-and-timeouts-one-cancel-stops-on/checklists/*.md` prints 0 for each file
- [ ] T022 Final P9 report to the lead

## Dependencies

- T001-T003 before all stories. US1 (T004-T008) before US2 (T009-T012): the composer's next session relies on per-request cancel. US3 (T013-T017) is independent of US1/US2 except T011 and T015 share src/orchestration/role.cpp (do T011 and T015 sequentially).
- Polish after all stories.

## Parallel examples

- T006 and T007 touch disjoint files.
- T013 (test writing) can be written while US2 is built.

## Implementation strategy

MVP = US1 (per-request cancel fixes the poisoned connection everywhere). Then US2 (composer), then US3 (late answers).

## Phase 7: Convergence

- [X] T023 Name the provenance JSON field `late_ms` (as written by src/orchestration/role.cpp and tested) in specs/832-mg-832-provider-cancel-and-timeouts-one-cancel-stops-on/plan.md and data-model.md per plan: provenance decision (contradicts)

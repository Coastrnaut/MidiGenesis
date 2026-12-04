# Tasks: Spend safety: limits, cost panel and request journal on every AI path (MG-833, R6-257)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/spend-safety.md, quickstart.md
**Tests**: required (test-first). Named tests: `gui.r6_composer_respects_session_limits`, `gui.r6_cost_panel_shows_spend`,
`core.r6_role_request_journalled`. Existing suites named as prefixes stay green (`test_provider_entrypoints`,
`test_ai_connection_wiring`, `test_cost_token_panel`, `qt.provider_factory`, `core.` provider budget checks).

## Phase 1: Setup

- [X] T001 Register the three named tests: core program `r6_role_request_journalled_check` in tests/core/CMakeLists.txt (ctest `core.r6_role_request_journalled`, PASS_REGULAR_EXPRESSION "r6_role_request_journalled_check: OK") and QtTest program `test_r6_spend_safety` in tests/qt/CMakeLists.txt with one ctest per slot group (`gui.r6_composer_respects_session_limits`, `gui.r6_cost_panel_shows_spend`; RUN_SERIAL, offscreen, timeout 300); re-run `cmake --preset windows-msvc`

## Phase 2: Foundational (Qt-free core)

- [X] T002 [P] Add `ai::stricterLimits(a, b)` (per dimension: 0 = unlimited, so the stricter of 0 and n is n; otherwise the minimum; retry fields from `a`) in include/midigenesis/ai/budget.h and src/ai/budget.cpp
- [X] T003 [P] Add `StructuredRequest::role` ("0..32 printable label; never serialised to a provider, never hashed") in include/midigenesis/ai/provider.h
- [X] T004 Add `ws::OpenOnUseBudgetPort(StoreOpener, sessionLabel, BudgetLimitValues)` (opens a connection per ledger call under a mutex; opens the record-only session budget before the first reservation) and use the request role (when a valid 1..32 label) in `PersistentBudgetProvider::reservationFor` in include/midigenesis/workspace/provider_budget.h and src/workspace/provider_budget.cpp

## Phase 3: User Story 3 - Every role request recorded before sending (P1)

**Independent test**: `core.r6_role_request_journalled`

- [X] T005 [US3] Write tests/r6/spend_safety/role_request_journalled_check.cpp first (US3 scenarios 1-4 + stricterLimits table): record exists, dispatched, role lead_composer at the scripted send; completed with tokens and cost; opener failure before sending -> 0 sends and `budget.persistent_unavailable`; settle failure -> recoverInterrupted marks 1 uncertain, no resend. Show it failing before T006 (evidence red log)
- [X] T006 [US3] In src/orchestration/role.cpp `askProvider`, set `req.role = prov.role` when the request has no role (single-request and tool paths)
- [X] T007 [US3] Run ledger recovery (`ProviderBudgetLedger::recoverInterrupted`) when a writable song workspace is attached in src/gui/document.cpp

## Phase 4: User Story 1 - Limits hold for AI composition (P1)

**Independent test**: `gui.r6_composer_respects_session_limits`

- [X] T008 [US1] Write the US1 slots in tests/r6/spend_safety/test_spend_safety.cpp first: cost limit below one worst case -> 0 sends; max requests 1 with calls 4 -> exactly 1 send; unlimited -> > 1 send; AI song flow connection refuses beyond the Provider Studio request limit and is rebuilt after the limit changes; save failure -> composer start refused, 0 sends, status names the save failure. Show failing before T009-T012
- [X] T009 [P] [US1] Add `qt::studioChainLimits(prefs, derived)` (stricterLimits of `budgetLimitsFor(prefs)` and derived; maxRateLimitRetries 0) in include/midigenesis/qt/studioprefs.h and src/qt/studioprefs.cpp
- [X] T010 [US1] Add `MainWindow::applySpendSafety(o, role, derived)` (prefs from the settings file -> `o.budget`, `o.prices`; with a workspace -> `o.persistentBudget` on the window's period `studio <yyyy-MM-dd HH:mm:ss>Z`) and a `spendSafetyKey()`; use it in the composer supplier in src/gui/mainwindow.h and src/gui/mainwindow.cpp
- [X] T011 [US1] Use `applySpendSafety` with the MG-588 derived limits in the AI song flow chain and add the key to the chain cache key in src/gui/ai_connection.cpp
- [X] T012 [US1] Refuse a provider composer start while `criticalPersistenceAvailable()` is false (plain-text status naming the save failure; nothing sent) in src/gui/composer_session.cpp

## Phase 5: User Story 2 - The Cost and tokens panel shows spend (P1)

**Independent test**: `gui.r6_cost_panel_shows_spend`

- [X] T013 [US2] Write the US2 slots in tests/r6/spend_safety/test_spend_safety.cpp first: composer session with calls 2 in a song workspace, scripted usage and prices -> 2 recorded attempts, totals contain the micro-unit sum, no "Nothing has been spent"; reopen with a planted dispatched attempt -> shown uncertain; panel controls have accessible names and Tab focus. Show failing before T010/T014
- [X] T014 [US2] Change the empty-state text (no AI request is recorded in this song yet) and note where limits are set in src/gui/cost_token_panel.cpp

## Phase 6: Polish and evidence

- [X] T015 Build Release (belownormal, -j 8); test-count check `ctest --preset windows-msvc-release -N -R "^(gui\.r6_composer_respects_session_limits|gui\.r6_cost_panel_shows_spend|core\.r6_role_request_journalled)"` = 3; run the named tests
- [X] T016 Core-release build and tests: skipped in the slot (B6, gate covers); report so
- [X] T017 Merge main (commit at once), rebuild, full Release ctest (-j 8, belownormal); rerun load timeouts alone
- [X] T018 Write .autonomy/evidence/MG-833/spend-safety.md (commands, exit codes, log sha256, revision, red-before logs)
- [X] T019 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final P9 report

## Dependencies

T001 -> T002..T004 -> US3 (T005-T007), US1 (T008-T012), US2 (T013-T014; needs T010) -> T015-T019.
Tests (T005, T008, T013) precede their implementation tasks.

## Parallel opportunities

T002 and T003 (different headers); T009 alongside T005-T007.

## Implementation strategy

MVP = core recording (US3) + limits (US1); then the panel (US2). One commit per phase.

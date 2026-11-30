# Tasks: MG-292 Provider studio UX

**Input**: Design documents from `specs/292-mg-292-provider-studio-ux/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/provider-studio.md, quickstart.md
**Tests**: required (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create evidence folder `.autonomy/evidence/MG-292/` and record the source revision in `.autonomy/evidence/MG-292/README.md`

## Phase 2: Foundational (tests first, then shared service code)

- [X] T002 [P] Write service tests for `StudioProviderPrefs` (defaults: retention 0, mockMode false, prices unset, currency "USD"; ranges "0..10000" requests, "0..1e9" tokens, "finite, 0..1e6" cost/prices, "0..365" retention, currency "1..8 chars [A-Z]"; future version -> defaults; no secret written; parsePrice blank -> unknown, negative/non-numeric rejected; worstCaseCostText "unknown" vs 0.015000 USD for 15/MTok x 1000) and `transportCounters()` in tests/qt/test_studio_prefs.cpp
- [X] T003 [P] Write GUI tests in tests/gui/test_provider_studio.cpp: startup offline default (SC-004), zero counters at startup + 1.2 s idle + settings edits in all four modes (SC-001), no QNetworkAccessManager child and repository scan that only src/qt/llm.cpp constructs one, consent declined -> 0 attempts for Local and Claude (SC-002), allowed -> exactly one request to the 127.0.0.1 mock and grant reused, revoke -> asks again, gate failure -> no prompt, masked keys only and no key text anywhere (SC-003), switch account, prices/limits/retention/sharing persisted across restart (SC-005), transcript off by default and redacted entry when enabled, mock mode labelled mock with 0 attempts, accessible names on all controls
- [X] T004 Build and capture the failing (red) build to `.autonomy/evidence/MG-292/red-phase-build.log`
- [X] T005 Add `include/midigenesis/qt/transport_counters.h` and `src/qt/transport_counters.cpp` (attempts, hostLookups, networkObjects atomics); increment in `guardedPostJson` (src/qt/llm.cpp) and `systemHostResolver` (src/qt/netpolicy.cpp)
- [X] T006 Add `include/midigenesis/qt/studioprefs.h` and `src/qt/studioprefs.cpp` (load/save group `studio/` version 1, validate, parsePrice, priceTableFor, budgetLimitsFor, worstCaseCostText)

## Phase 3: User Story 1 - Offline by default, no background network (P1)

**Independent test**: counters unchanged after startup, idle and edits in every mode.

- [X] T007 [US1] Create `ProviderStudio` widget skeleton with mode selector (Offline default, Mock, Local, Claude) and status section in src/gui/provider_studio.h and src/gui/provider_studio.cpp; no timers, no network objects
- [X] T008 [US1] Wire the panel into MainWindow as a dock "Provider studio" with accessor `providerStudio()` in src/gui/mainwindow.h and src/gui/mainwindow.cpp (minimal hunks)

## Phase 4: User Story 2 - Consent for every provider action (P1)

**Independent test**: declining prompter -> 0 attempts; allowing -> one request to the loopback mock.

- [X] T009 [US2] Implement consent section (state, Revoke, Revoke all, data categories, retention disclosure) and the injectable prompter defaulting to ConsentDialog in src/gui/provider_studio.cpp
- [X] T010 [US2] Implement `checkStatus()`: gate reason -> Gated; consent -> prompter; Claude chain privacy -> budget -> account failover -> ClaudeMessagesProvider; Local chain privacy -> budget -> OpenAiCompatibleProvider; 8-token fixed request; status text and time in src/gui/provider_studio.cpp

## Phase 5: User Story 3 - Credentials and accounts (P2)

**Independent test**: fixture key file with fake keys shows masked keys only; switch account persists.

- [X] T011 [US3] Implement credential section (source, active account e-mail + masked key, account list, Switch account, Load key file, notices; never key text) in src/gui/provider_studio.cpp

## Phase 6: User Story 4 - Cost and transcripts (P2)

**Independent test**: prices/limits/retention persisted; estimate unknown vs value; redacted transcript only when enabled.

- [X] T012 [US4] Implement cost section (price fields blank = unknown, currency, limits, worst-case text) using studioprefs in src/gui/provider_studio.cpp
- [X] T013 [US4] Implement transcript section (retention 0..365, share title/track names, delete all) and append redacted entries after successful checks in src/gui/provider_studio.cpp

## Phase 7: User Story 5 - Mock mode (P3)

**Independent test**: mock check labelled "mock - not a real model", 0 attempts.

- [X] T014 [US5] Implement mock mode with an in-process ScriptedModelProvider (isMock true), no consent prompt, label in status in src/gui/provider_studio.cpp

## Phase 8: Polish & Cross-Cutting

- [X] T015 Register tests (auto-glob) and confirm names in tests/CMakeLists.txt; run Debug+Release builds, `ctest --preset windows-msvc-release -R` targeted suites and the Qt-free core build; save logs to `.autonomy/evidence/MG-292/`
- [X] T016 [P] Add the MG-292 entry (S072, S074; no new source) to docs/research/round2-musical-intelligence.md
- [X] T017 Converge: compare spec FRs/SCs with code and tests; append any gaps as tasks

## Dependencies

T001 -> T002/T003 (parallel) -> T004 -> T005/T006 -> T007 -> T008 -> T009 -> T010 -> T011..T014 (same file, sequential) -> T015 -> T016/T017.
US1 is the MVP; US2 depends on US1's widget; US3-US5 are independent of each other but share src/gui/provider_studio.cpp.

## Parallel examples

- T002 and T003 (different test files).
- T005 and T006 (different service files).
- T016 alongside T015.

## Requirement map

FR-001 T007, FR-002 T005/T007/T008, FR-003 T010, FR-004 T009, FR-005/FR-006 T011, FR-007 T010, FR-008 T006/T012,
FR-009 T010, FR-010 T013, FR-011 T014, FR-012 T006, FR-013 T007-T014; SC-001..SC-005 T003.

## Implementation strategy

MVP = US1 (offline default and proof of no background network), then US2 (consent gate), then credentials,
cost/transcripts and mock in one panel file.

## Phase 9: Convergence

- [X] T018 Add a test that an unwritable transcript location is reported in the transcript note while the status check still succeeds, in tests/gui/test_provider_studio.cpp per Spec Edge Cases (partial)

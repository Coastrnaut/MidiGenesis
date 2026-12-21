# Tasks: Declined consent suggests offline compose (MG-2574, AC-1)

**Input**: specs/2574-mg-2574-declined-consent-offline-compose/ (spec, plan, data-model, contracts/declined-consent.md)

**Tests**: requested by the ledger acceptance (`backlog.r8_301.ac01`).

## Phase 1: Setup

- (none: tests/privacy_provider.cmake exists from MG-2299)

## Phase 2: Foundational

- [x] T001 Add `FallbackReason::ConsentDeclined` to include/midigenesis/ai/online_offer.h (appended to `kAllFallbackReasons`) and to src/ai/provider/online_offer.cpp: id "consent_declined", message "Network use was not allowed, so nothing was sent. The studio composes offline with its own algorithms.", retry hint "Choose Continue offline to make the song now, or allow network use the next time you ask for AI."

## Phase 3: User Story 1 - declining consent leads straight to offline composing (P1)

**Goal**: decline -> recorded fallback -> suggestion -> offline plan, nothing sent. **Independent test**: `backlog.r8_301.ac01`.

- [x] T002 [US1] In src/gui/ai_connection.cpp `StudioAiConnection::route`: when the consent answer is None, call `policy_->fallback(mg::ai::FallbackReason::ConsentDeclined)` and return unavailable "network use was not allowed, so nothing was sent; choose Continue offline to compose with the built-in planner now"
- [x] T003 [US1] Write tests/gui/test_declined_consent_offline.cpp (offscreen): MainWindow with Claude provider settings saved, planted consent prompter returning None (counted), mock models port and provider-factory observer counting; offer mode Offered at start; brief set; ask for the plan; check the policy's one consent_declined announcement, the flow status text and visible Continue offline; click it; check offline plan provenance (source offline, fallbackReason = the route text), 0 model-list calls, 0 chains, 0 plan request events, no consent grant, indicator text "AI: offline"
- [x] T004 [US1] Register `backlog.r8_301.ac01` as a named test of mg_studio_tests program test_declined_consent_offline in tests/qt/CMakeLists.txt (offscreen environment as the glob tests)

## Phase 4: User Story 2 - the rule is one policy decision (P2)

- [x] T005 [P] [US2] Write tests/core_standalone/online_offer_consent_declined_check.cpp ("online_offer_consent_declined_check: OK"): from Offered, Accepted and Connected -> Fallback with one consent_declined announcement naming the provider, contact refused; repeat adds none; Offline unchanged; texts contain no planted secret; register `core.online_offer_consent_declined` in tests/privacy_provider.cmake

## Phase 5: Polish

- [x] T006 Build mg_core_tests and mg_studio_tests through the token; run `^(core\.online_offer_consent_declined|backlog\.r8_301\.ac01|core\.online_offer|test_declined_consent_offline|test_ai_song_flow|test_ai_connection_e2e)$`; add gate-core dropped-list rows if required; commit

## Dependencies

T001 -> T002 -> T003 -> T004; T005 after T001 (parallel with T002..T004). T006 last.

## Implementation strategy

MVP = US1; US2 is the core guard of the same rule.

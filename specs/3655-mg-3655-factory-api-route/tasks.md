# Tasks: Claude API route for Create beside the CLI route (MG-3655)

**Input**: specs/3655-mg-3655-factory-api-route/ (spec.md, plan.md, research.md, data-model.md, contracts/)
**Tests**: required by the spec (FR-013, SC-001..SC-006); scripted mock provider only.

## Phase 1: Setup

- [x] T001 Add `ProviderEntryPoint::StudioVerbApi` named `studio_verb_api` in include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp
- [x] T002 Declare the route API (options, preview, outcome, open-call scan, arm label, pooling check) in include/midigenesis/ai/api_verb_route.h and add src/ai/api_verb_route.cpp to the mg_core sources (src/CMakeLists or the ai source list)

## Phase 2: Foundational

- [x] T003 Implement route creation refusals in src/ai/api_verb_route.cpp: `route.api.key_ring` when the chain layers include `key_ring`, `route.api.no_cap` when capMicros is 0
- [x] T004 Implement the arm label `<route>/<sheet>/<model>` and `checkArmsNotPooled` (`gen.arms_mixed`; records without `arm` take `route`, `mg.studio_cli*` schemas read as `cli`) in src/ai/api_verb_route.cpp

## Phase 3: User Story 1 - Create through the Claude API (P1)

Independent test: the scripted mock gets one call with one user turn and no tools; journal reservation and open record precede it.

- [x] T005 [US1] Implement `preview` (worst case = estimateInputTokensUpperBound + maxOutputTokens priced by estimateCost; `route.api.unpriced`) in src/ai/api_verb_route.cpp
- [x] T006 [US1] Implement per-project consent `consent.json` (`mg.studio_api_consent/1`: model, cap_micros, key_label, at; covers only when all three match) with `consentCovers` and `grantConsent` in src/ai/api_verb_route.cpp
- [x] T007 [US1] Implement `send`: busy check (`route.api.busy`), stop check, consent check (`route.api.consent_required`), `reserveAndDispatch` in `claude-api/budget-journal.jsonl` pot `create` with potCapMicros = cap, open record (`route.api.record_unwritable`), one provider call with one user turn, settle, close record in src/ai/api_verb_route.cpp
- [x] T008 [US1] Core test cases (send, consent missing/other model/other cap, budget over cap, unpriced, zero calls on refusals, a re-entrant send refused `route.api.busy`) in tests/ai/budget/api_verb_route_check.cpp; register `core.api_verb_route` in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - One key, spend refusal stops (P1)

- [x] T009 [US2] Map outcomes: SpendLimit -> close `spend_refused`, settle SpendRefused, stop the route (reason = code and call id); RateLimited -> `failed`, settle RateLimited, no stop; failures before contact -> settle NotSent; others -> settle Uncertain in src/ai/api_verb_route.cpp
- [x] T010 [US2] Core test cases: key ring refused, spend refusal stops and the next send is `route.api.stopped` with no provider call, 429 does not stop, key label on every record and no key text in tests/ai/budget/api_verb_route_check.cpp

## Phase 5: User Story 3 - Uncertain record, no resend (P1)

- [x] T011 [US3] Implement `openCalls(folder)` scanning `claude-api/projects/*/calls.jsonl` for open lines without a close, and cancel handling (close `cancelled`, settle Uncertain); a failed close write leaves the record open and still returns the outcome (FR-016) in src/ai/api_verb_route.cpp
- [x] T012 [US3] Core test cases: planted open line reported, failed send closes `failed` with one call, cancel closes `cancelled`, a failed close write is reported open by the next scan (FR-016) in tests/ai/budget/api_verb_route_check.cpp

## Phase 6: User Story 4 - Never pooled (P2)

- [x] T013 [US4] Core test cases: one api and one cli record refused `gen.arms_mixed`; equal labels pass in tests/ai/budget/api_verb_route_check.cpp

## Phase 7: GUI route and studio wiring

- [x] T014 Named verb routes (`setVerbRoute`/`clearVerbRoute`, order cli then api; the test override kept) in src/gui/ai_verb_transport.h; installCliVerbTransport uses the `cli` slot in src/gui/cli_verb_transport.cpp
- [x] T015 ApiRouteVerbTransport (label "Claude API <model> (key <label>)", " mock" for a mock; consent asked on the GUI thread; send through the route) and installApiVerbTransport in src/gui/api_verb_transport.h and src/gui/api_verb_transport.cpp; add to the mg_gui sources
- [x] T016 StudioAiConnection: a separate cached verb chain built with entry `studio_verb_api`, the cap from the Provider Studio cost limit, key label `studio`, and the `api` route installed while the provider choice is Claude in src/gui/ai_connection.h and src/gui/ai_connection.cpp
- [x] T017 Offscreen GUI test: Create through the API route with the scripted mock (one call after consent and confirm), declined consent sends nothing, chosen-but-missing Claude Code never uses the API in tests/gui/test_api_verb_route.cpp

## Phase 8: Polish

- [x] T018 Regenerate generated files the new test and entry point need (test audit, census) and run the targeted tests: `core.api_verb_route`, `test_api_verb_route`, `test_ai_verbs_gui`, `test_simple_mode`, `test_claude_cli_studio_entry`, the provider factory tests

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T008) -> US2 (T009-T010) and US3 (T011-T012) -> US4 (T013) -> T014-T017 -> T018.
Parallel: T010, T012 and T013 touch only the test file after their implementation tasks; T014 and T015 are separate files.

## Implementation strategy

MVP: US1 + US2 in the core (the safety rules), then the GUI adapter and wiring, then polish.

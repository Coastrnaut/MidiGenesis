# Tasks: MG-2528 Role routing privacy and next steps (extends MG-484)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/routing-privacy.md, quickstart.md

**Feature test regex**: `^(backlog\.r8_255\.ac0[1-4]|core\.provider_routing|test_sent_effort_adapters|test_consent_dialog|test_consent)$`

**Planted faults** (research.md):
- P1 the summary includes the system text -> `backlog.r8_255.ac01` fails (planted secret found).
- P2 the suggestion is added before the local dispatch or after a success -> `backlog.r8_255.ac02` fails.
- P3 the dispatcher clears `req.reasoning` -> `backlog.r8_255.ac03` fails (mock receives "").
- P4 the kept request is dropped (MG-484 state) -> `backlog.r8_255.ac04` fails.
- P5 the hint is added on `routing.profile_missing` -> `backlog.r8_255.ac04` fails.

Tests are requested (FR-011).

## Phase 1: Setup

- [ ] T001 Add `include/midigenesis/ai/outbound_summary.h`: `OutboundSummary { fields [{name,count}], tools }`, `outboundSummary(const ai::StructuredRequest&)`, `outboundSummaryText`, `outboundSummaryToJson` (Qt-free)

## Phase 2: Foundational

- [ ] T002 Extend `include/midigenesis/orchestration/routing.h`: `DispatchRecord` optional `outbound`, `nextStep {reasonClass, text}` ("not_running | not_configured | consent_declined | other"), `suggestedProfile`; `DispatchResult` optional `keptRequest`, `keptDigest` (64 lowercase hex); `dispatchRecordToJson` in `src/orchestration/routing.cpp` writes `outbound`, `nextStep`, `suggestedProfile` only when set (FR-009)

## Phase 3: User Story 1 - Outbound summary before a remote job (P1)

- [ ] T003 [US1] Implement `src/ai/consent/outbound_summary.cpp`: fixed field list system, turns, earlier tool calls, tool results, tools (names), output limit, reasoning, response format, grammar; no content; "no tools" when empty
- [ ] T004 [US1] In `RoutedDispatcher::dispatch` (`src/orchestration/routing.cpp`) set `rec.outbound` before the availability check for every server that is not this computer
- [ ] T005 [US1] Add `QStringList outboundFields` to `ConsentRequest` in `include/midigenesis/qt/consent.h` (not part of `consentKey`) list it in `describeConsentRequest` in `src/qt/consent.cpp`, fill it in `consentRequestFor` (every part, every role tool) and add the job at hand in `MainWindow::composeWithProvider` (`structuredPlanRequest`); assert it in `tests/gui/test_consent_dialog.cpp`
- [ ] T006 [US1] Write case ac01 in `tests/core_standalone/routing_privacy_check.cpp` (mock providers; planted secret in system text must not appear; declined availability -> zero sends and one `routing.profile_unavailable` record with next step `consent_declined`; P1)

## Phase 4: User Story 2 - Remote suggested only after local failure (P1)

- [ ] T007 [US2] In `src/orchestration/routing.cpp` after a failed, not cancelled, local dispatch append one suggestion `DispatchRecord` (`sent=false`) naming the first remote profile in the registry, once per role per dispatcher; nothing else changes
- [ ] T008 [US2] Write case ac02 in `tests/core_standalone/routing_privacy_check.cpp` (success -> 0 suggestions; failure -> 1 after the failure entry; no remote profile -> 0; remote mock sends 0; P2)

## Phase 5: User Story 4 - Kept prompt and next step (P1)

- [ ] T009 [US4] In `src/orchestration/routing.cpp` on `routing.profile_unavailable` fill `keptRequest`, `keptDigest` (`ai::requestHash`) and `nextStep` from the reason (case-insensitive "not running", "not configured", "consent declined", else other); `routing.profile_missing` unchanged
- [ ] T010 [US4] Write case ac04 in `tests/core_standalone/routing_privacy_check.cpp` (digest equal; hint per class; missing profile has no hint; zero sends; P4, P5)

## Phase 6: User Story 3 - Low local reasoning (P2)

- [ ] T011 [US3] Write case ac03 in `tests/core_standalone/routing_privacy_check.cpp`: a plan request from `llm_song_plan` with default options routed to a local mock arrives with reasoning "low"; "medium" kept; P3
- [ ] T012 [US3] Make the studio's local song plan ask for "low" (`src/qt/provider_factory.cpp`, entry `StudioComposeLocal` on loopback) and assert its body in `tests/qt/test_sent_effort_adapters.cpp` (loopback mock server; the connection check stays without the field)

## Phase 7: Polish

- [ ] T013 Register in `tests/core/CMakeLists.txt`: `mg_test_program(mg_core_tests routing_privacy_check core_standalone/routing_privacy_check.cpp)` and `backlog.r8_255.ac01`..`ac04` (args ac01..ac04) with `PASS_REGULAR_EXPRESSION "routing_privacy_check: OK"`
- [ ] T014 Add sorted rows to `tests/governance/gate_core_step/core-step-dropped-tests.tsv` if the core filter drops any new test; run `^governance\.(interface_index|r6_test_honesty)$`
- [ ] T015 Run the feature regex plus `core.provider_routing` through the test token

## Dependencies

T001 -> T002 -> (T003 -> T004 -> T006), (T007 -> T008), (T009 -> T010), T011, T005 [P], T012 [P]; all -> T013 -> T014 -> T015.
T005 and T012 touch other files and can run in parallel with the core tasks.

## Implementation Strategy

MVP: US1 + US4 (privacy and kept prompt). Then US2, then US3. No product caller uses the dispatcher yet (spec, Assumptions;
proposed as a new id).

## Phase 8: Convergence

- [ ] T016 Adopt `RoutedDispatcher` in a product route (the studio's role runs, or a CLI/MCP role command) so the suggestion, kept request, next step and per-job outbound summary reach a person, or record the proposed new id for it, per FR-004, FR-005, FR-007, FR-008, FR-012, SC-003, SC-005 (missing)
- [ ] T017 Check the studio consent line "This job sends: ..." (src/gui/mainwindow.cpp:2229) in a gate test per FR-001 (partial)
- [ ] T018 Check in a gate test that a declined studio consent sends nothing and shows "Not sent: network use was not allowed." per FR-002 and SC-001 (partial)
- [ ] T019 Cover the routed local plan's "low" reasoning through a product route once the dispatcher has one per FR-006 (partial)

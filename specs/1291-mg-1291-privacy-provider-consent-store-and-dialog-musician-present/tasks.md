# Tasks: MG-1291 Switch disclosure and explicit cloud offer

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/online-offer-additions.md.

**Feature test regex**: `^(backlog\.mg_1291\.ac01_switch_disclosure_cloud_offer|core\.online_offer|core\.r6_online_offer_withdraw|core\.shell_start_screen|test_ai_connection_e2e|test_consent_dialog|test_batch_control)$`

**Planted faults** (research.md R4), inside `mg1291_disclosure_offer_check`:
- P1 stale old-model disclosure: an acknowledge rule that ignores destination and model -> the stale-refusal assertion fails.
- P2 implicit fallback: a mayContact rule that allows the set-up cloud recipient in Fallback without an accepted offer -> the "0 cloud sends after decline" assertion fails.

Counting mock providers only (no transport), 0 outbound connections, 0 USD; mocks never count as real models.

## Phase 1: Foundational

- [ ] T001 `ProviderTarget::model` and `destination`, `sameRecipient`, `SendDisclosure`, `sendDisclosureFor`, `sendDisclosureLines` in include/midigenesis/ai/online_offer.h and src/ai/provider/online_offer.cpp

## Phase 2: User Story 1 - Disclosure on switch (P1)

- [ ] T002 [US1] The recipient shown last in the policy: `connected`, `sendStarted`, `acknowledgeDisclosure` (`offer.no_disclosure_pending`, `offer.disclosure_stale`); `mayContact` refuses `offer.disclosure_pending` after its existing checks

## Phase 3: User Story 2 - Explicit cloud offer (P1)

- [ ] T003 [US2] `offerCloud`, `answerCloudOffer` and the one-request scope in `sendStarted` and `mayContact`; `accept` and `withdraw` end them
- [ ] T004 [US2] `OneRequestProvider`: one request of the shown size, refused before the inner provider otherwise

## Phase 4: User Story 3 - Window (P1)

- [ ] T005 [US3] `isSwitch`/`noteRecipient` in include/midigenesis/qt/consent.h and `confirmRecipient`, `recipientOf` in src/gui/consentdialog.h/.cpp
- [ ] T006 [US3] Use it in src/gui/mainwindow.cpp (Claude and local planning), src/gui/provider_studio.cpp (status check and batch), src/gui/composer_session.cpp and `StudioAiConnection::route`
- [ ] T007 [US3] `offeredCloudRoute` in src/gui/ai_connection.cpp with its question box and test seam; `contextReply` asks for one alternative on an accepted offer

## Phase 5: Tests and documentation

- [ ] T008 tests/core_standalone/mg1291_disclosure_offer_check.cpp with counting mocks and the plants P1, P2; registered as `backlog.mg_1291.ac01_switch_disclosure_cloud_offer` in tests/online_offer.cmake
- [ ] T009 tests/gui/test_ai_connection_e2e.cpp: `anotherRecipientIsShownFirst`, `localFailureOffersClaudeOnce`
- [ ] T011 `aBatchAfterASwitchShowsTheRecipientFirst` in tests/gui/test_batch_control.cpp (FR-008: the batch route)
- [ ] T010 [P] docs/guides/privacy-security.md: what is shown on a switch and when the cloud is offered

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007; T008 after T004; T009 after T007.

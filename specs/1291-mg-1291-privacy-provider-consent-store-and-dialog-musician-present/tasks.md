# Tasks: MG-1291 Switch disclosure and explicit cloud offer

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/online-offer-additions.md.

**Feature test regex**: `^(backlog\.mg_1291\.ac01_switch_disclosure_cloud_offer|core\.online_offer|core\.r6_online_offer_withdraw|core\.shell_start_screen)$`

**Planted faults** (research.md R4), modes of `mg1291_disclosure_offer_check`:
- P1 stale old-model disclosure: an acknowledge rule that ignores destination and model -> the stale-refusal assertion fails.
- P2 implicit fallback: a mayContact rule that allows the set-up cloud recipient in Fallback without an accepted offer -> the "0 cloud sends after decline" assertion fails.

Counting mock providers only (no transport), 0 outbound connections, 0 USD; mocks never count as real models.

## Phase 1: Foundational

- [ ] T001 Add `std::string model` to `ProviderTarget` and `bool sameRecipient(const ProviderTarget&, const ProviderTarget&)` (sameTarget and equal model) in include/midigenesis/ai/online_offer.h and src/ai/provider/online_offer.cpp; `sameTarget` (online_offer.cpp:46) unchanged
- [ ] T002 Add `struct SendDisclosure` and `SendDisclosure sendDisclosureFor(const ProviderTarget&, std::string_view destination, std::string_view feature)` to online_offer.h/.cpp, filling retention from `retentionDisclosure(kind, remote)` (src/ai/consent/privacy.cpp:423) and the uncertainty line exactly as plan.md Design ("As the provider's documentation stated on <checkedOn> (<source>); not confirmed for <model>." for recipients that leave the computer; "Nothing leaves this computer." otherwise)

## Phase 2: User Story 1 - Disclosure on switch (P1, MG-1291a)

- [ ] T003 [US1] Give `requestSwitch` (online_offer.cpp:146) an optional `std::string_view destination = {}` and, after a successful PersonChoice switch from a target in use to a recipient that is not `sameRecipient`, set the pending disclosure; first `accept` sets none; `withdraw` (MG-828) clears the pending disclosure and the once scope
- [ ] T004 [US1] Add `Status acknowledgeDisclosure(const SendDisclosure&)`: `offer.no_disclosure_pending` when none pending, `offer.disclosure_stale` when destination or model differ, else clears the pending disclosure
- [ ] T005 [US1] In `mayContact` (online_offer.cpp:138) refuse `offer.disclosure_pending` after the existing checks (their order and codes unchanged)

## Phase 3: User Story 2 - Explicit cloud offer (P1, MG-1291b)

- [ ] T006 [US2] Add `std::optional<CloudOffer> offerCloud(const ProviderTarget& cloud, std::string_view destination, std::string_view feature, int maxOutputTokens)`: only in Fallback whose last announcement is `connection_failed` for a target with kind LocalCompatible and not remote, and not declined for that announcement; opens the offer
- [ ] T007 [US2] Add `Status answerCloudOffer(bool accept, bool consentRecorded)`: decline closes the offer, records the failure as declined, mode stays Fallback, no announcement; accept calls `requestSwitch(cloud, PersonChoice, consentRecorded, destination)` (consent error returned, offer kept open), treats the offer's disclosure as acknowledged and sets the once scope {target, destination, feature, maxOutputTokens}
- [ ] T008 [US2] Add `Status sendStarted(const ProviderTarget&, std::string_view feature, int maxOutputTokens)` marking the once scope used, refusing `offer.limit_exceeded` (nothing marked) when maxOutputTokens exceeds the offer's; `mayContact` refuses `offer.feature_mismatch` for another feature and `offer.decision_needed` once used; `mayAutoResend` unchanged

## Phase 4: Tests

- [ ] T009 Add tests/core_standalone/mg1291_disclosure_offer_check.cpp with counting mock providers: US1 grants A and B, A in use, switch to B, send refused `offer.disclosure_pending` (0 sends), A's disclosure refused `offer.disclosure_stale`, B's accepted, then 1 send to B; switch back to A needs A's disclosure; first accept needs none. US2 local `connection_failed` then decline gives 0 cloud sends and no repeated offer for the same failure; a new failure offers again; no set-up cloud gives no offer; accept gives exactly 1 send with destination, model and feature equal to the offer, then `offer.decision_needed`; a larger output limit than offered is refused `offer.limit_exceeded`; after `chooseOffline` `offerCloud` returns none; `withdraw` leaves no pending disclosure; `requestSwitch(Automatic)` still `offer.switch_refused`; plants P1, P2 (`--plant P1|P2`)
- [ ] T010 Register `backlog.mg_1291.ac01_switch_disclosure_cloud_offer` in tests/online_offer.cmake beside `core.online_offer` (line 8): `mg_test_program(mg_core_tests mg1291_disclosure_offer_check core_standalone/mg1291_disclosure_offer_check.cpp)`, link mg_core, `PASS_REGULAR_EXPRESSION "mg1291_disclosure_offer_check: OK"`, TIMEOUT 300

## Phase 5: User Story 3 - studio-window split MG-1291-gui (P2, separate id)

- [ ] T011 [US3] In src/gui/ai_connection.cpp, near the contact check at line 347: on `offer.disclosure_pending` show the disclosure built by `sendDisclosureFor` and call `acknowledgeDisclosure` with exactly what was shown; after a local `connection_failed` fallback show `offerCloud`'s offer and pass the answer to `answerCloudOffer`; call `sendStarted` with the request's maximum output before each send and send nothing when it refuses
- [ ] T012 [US3] Offscreen window test (QT_QPA_PLATFORM=offscreen, timeout) with scripted mock adapters: the disclosure text names the new model; decline gives 0 cloud sends; accept gives 1

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006 -> T007 -> T008 after T005; T009 -> T010 after T008. MG-1291-gui (T011-T012)
after T010.

## Implementation Strategy

MG-1291a = T001-T005 plus the US1 part of T009 (~1.5 h); MG-1291b = T006-T008 plus the US2 part (~1.5 h); one test
program serves both. MG-1291-gui = T011-T012 (~1-1.5 h).

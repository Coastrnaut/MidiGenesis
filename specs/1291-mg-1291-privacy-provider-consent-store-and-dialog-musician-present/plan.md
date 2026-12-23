# Implementation Plan: MG-1291 Switch disclosure and explicit cloud offer

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The rule goes into the one online-offer policy that already decides contact (include/midigenesis/ai/online_offer.h,
src/ai/provider/online_offer.cpp; the studio window asks it in `StudioAiConnection::route`, src/gui/ai_connection.cpp).
`ProviderTarget` gains `model` and `destination`. The policy remembers the recipient the person used or confirmed last
(`shown_`); `mayContact` refuses `offer.disclosure_pending` for any other one until `acknowledgeDisclosure` gets the
disclosure of the recipient now in use. This also covers a switch through `accept`, which is what the window calls. After
the fallback `connection_failed` of a local model, `offerCloud` returns an offer and `answerCloudOffer` either keeps the
fallback or allows one request. In the window one function, `confirmRecipient` (src/gui/consentdialog.h), is the check of
all five ways to a provider.

## Technical Context

**Language**: C++20, mg_core (Qt-free, no network). **Testing**: new
`tests/core_standalone/mg1291_disclosure_offer_check.cpp`, registered in tests/online_offer.cmake beside
`core.online_offer` (line 8), with a counting mock provider (no transport). It also runs the existing `core.online_offer`
and `core.r6_online_offer_withdraw` (tests/core/CMakeLists.txt:486), which must stay green with behaviour unchanged for
first accept and Automatic switches. **Constraints**: offline, mocks only.

## Constitution Check

Qt-free core: PASS. No silent fallback or switch (strengthened): PASS. Consent before first call unchanged (`offer.consent_missing`
still checked first for a new recipient): PASS. Stored choice (`ai/onlineOffer/choice`) unchanged; nothing new stored: PASS.
No registry rows: PASS. Post-design: PASS.

## Design

- `sameRecipient(a, b)` = `sameTarget` and equal destination and model; `sameTarget` unchanged.
- `SendDisclosure {provider, destination, model, feature, retention, uncertainty}`, `sendDisclosureFor(target, feature)`,
  `sendDisclosureLines` (the three lines every dialog shows). Uncertainty: "As the provider's documentation stated on
  <date> (<source>); not confirmed for <model>."; a server on another computer: "How long this recipient keeps the request
  is not known to MidiGenesis."; this computer: "Nothing leaves this computer."
- Policy: `shown_` is set by `connected()` (first recipient, presented by the connection), by the first `sendStarted` and
  by `acknowledgeDisclosure`. `mayContact` keeps its existing checks and their order; then `offer.disclosure_pending`, then
  `offer.decision_needed`.
- `sendStarted(target, feature, maxOutputTokens)`: `offer.disclosure_pending`; for an accepted offer
  `offer.decision_needed`, `offer.feature_mismatch`, `offer.limit_exceeded`.
- `offerCloud(cloud, feature, maxOutputTokens)`, `answerCloudOffer(accept, consentRecorded)`; `accept` and `withdraw` end
  an open offer and a one-request permission. An offer is not repeated for the announcement it was declined for.
- `OneRequestProvider`: the provider handed out for an accepted offer lets one request of the shown size through.
- Window: `qt::ConsentStore::isSwitch/noteRecipient` (in memory) and `confirmRecipient(store, request, needed, feature,
  prompter, parent)`: asks with the MG-171 dialog when consent is missing or the recipient is another one, with the
  disclosure lines; a grant is recorded only when it was needed and missing. Used by `StudioAiConnection::route`,
  `MainWindow::ensureConsent` (Claude and local planning), `ProviderStudio::ensureConsent` (status check and batch),
  `ComposerSessionService::grantProvider`.
- `StudioAiConnection::offeredCloudRoute`: due when the MG-590 status says the local model is unavailable or slow, Claude
  is set up (key, model, network mode approved remote) and this failure was not offered yet; a question box with No as
  default; consent asked when missing; the settings stay as they are; one alternative instead of up to eight.

## Project Structure

```text
include/midigenesis/ai/online_offer.h, src/ai/provider/online_offer.cpp
include/midigenesis/qt/consent.h
src/gui/consentdialog.h/.cpp, src/gui/ai_connection.h/.cpp, src/gui/mainwindow.h/.cpp, src/gui/provider_studio.cpp,
src/gui/composer_session.cpp
tests/core_standalone/mg1291_disclosure_offer_check.cpp, tests/online_offer.cmake
tests/gui/test_ai_connection_e2e.cpp (anotherRecipientIsShownFirst, localFailureOffersClaudeOnce)
```

## Complexity Tracking

The window memory (`ConsentStore`) and the policy memory (`shown_`) hold the same fact: the classic window has no online
offer policy, and three of the four ways to a provider do not pass it.

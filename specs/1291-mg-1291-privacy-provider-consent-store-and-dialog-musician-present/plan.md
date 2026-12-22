# Implementation Plan: MG-1291 Switch disclosure and explicit cloud offer

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Both rules go into the one online-offer policy that already decides contact (include/midigenesis/ai/online_offer.h,
src/ai/provider/online_offer.cpp; the studio window asks it before every send at src/gui/ai_connection.cpp:347).
`ProviderTarget` gains `model`. A person's switch to a different recipient (`requestSwitch`, line 146) leaves a pending
disclosure, and `mayContact` (line 138) refuses `offer.disclosure_pending` until `acknowledgeDisclosure` receives a
disclosure that names the current destination and model. The disclosure is built by a new pure function from the
recipient, the feature and `retentionDisclosure` (src/ai/consent/privacy.cpp:423). After a local `connection_failed`
fallback, `offerCloud` returns a cloud offer for a recipient the window says is set up. `answerCloudOffer` declines,
which keeps Fallback and sends nothing, or accepts, which switches with the offer as the acknowledged disclosure and
allows exactly one send of the offered feature (`sendStarted` counts it). Automatic switches stay refused (line 147).
The window parts are MG-1291-gui.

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

- `ProviderTarget::model` (default ""); `sameTarget` unchanged; new `sameRecipient(a, b)` = sameTarget and equal model.
- `struct SendDisclosure {destination, model, feature, retentionSummary, retentionFacts, retentionSource,
  retentionCheckedOn, uncertainty}`; `sendDisclosureFor(const ProviderTarget&, std::string_view destination,
  std::string_view feature)`. `uncertainty` = "As the provider's documentation stated on <checkedOn> (<source>); not
  confirmed for <model>." (the clause "not confirmed for" always, since the facts never name a model; offline and local
  recipients: "Nothing leaves this computer." with no clause).
- Policy state: `pendingDisclosure_` (optional ProviderTarget + destination), `onceScope_` (optional {target,
  destination, feature}, `onceUsed_`), `offerOpen_`, `declinedFailures_` (announcement indices declined).
- `requestSwitch(to, PersonChoice, consent, destination)`: on success, when a target was in use and
  `!sameRecipient(old, to)`, set `pendingDisclosure_` for `to`. First `accept` sets none (existing flow).
- `acknowledgeDisclosure(const SendDisclosure& d)`: ok only when a disclosure is pending and d.destination and d.model
  equal it; else `offer.disclosure_stale` (mismatch) or `offer.no_disclosure_pending`.
- `mayContact`: after the existing checks (order kept, consent first), `offer.disclosure_pending`; with `onceScope_` for
  this target: `offer.feature_mismatch` for another feature and `offer.decision_needed` once used.
- `offerCloud(cloud, destination, feature, maxOutputTokens)`: only in Fallback whose last reason is ConnectionFailed for a
  local target (kind LocalCompatible, not remote), and not declined for that failure; returns `CloudOffer {reasonId,
  disclosure, maxOutputTokens}` and opens it. Else nullopt.
- `answerCloudOffer(bool accept, bool consentRecorded)`: decline closes the offer and records the failure as declined
  (mode stays Fallback, no announcement). Accept goes through `requestSwitch(cloud, PersonChoice, consentRecorded)`
  (consent errors returned unchanged, offer kept open), marks the offer's disclosure acknowledged and sets `onceScope_`.
- `sendStarted(target, feature, maxOutputTokens)`: marks `onceUsed_` for the once scope; `offer.limit_exceeded` (nothing
  marked) above the offer's limit. `withdraw` clears the pending disclosure and the once scope. A failed or uncertain send is never resent
  (MG-585 `mayAutoResend` unchanged).

## Project Structure

```text
include/midigenesis/ai/online_offer.h, src/ai/provider/online_offer.cpp
tests/core_standalone/mg1291_disclosure_offer_check.cpp, tests/online_offer.cmake
MG-1291-gui: src/gui/ai_connection.cpp (show disclosure on switch, cloud offer dialog, call sendStarted), its gui test
```

## Complexity Tracking

None. Split: MG-1291a (disclosure), MG-1291b (offer), MG-1291-gui.

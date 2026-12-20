# Implementation Plan: Declined consent suggests offline compose

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2574-mg-2574-declined-consent-offline-compose/spec.md`

## Summary

`mg::ai::OnlineOfferPolicy` (Qt-free, MG-585) gains the fallback reason `ConsentDeclined` (id `consent_declined`, fixed
message and retry hint) appended to `kAllFallbackReasons`. `StudioAiConnection::route` (src/gui/ai_connection.cpp)
records `policy_->fallback(FallbackReason::ConsentDeclined)` when the consent answer is None and returns an unavailable
reason naming the decline and suggesting Continue offline. The AI song flow already announces that reason and offers
Continue offline, which makes the offline plan with the reason as its fallback reason. Tests: a Qt-free policy check
and an offscreen studio journey registered as `backlog.r8_301.ac01`.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (policy), mg_gui/Qt 6 Widgets (route and the journey test)

**Storage**: none new (the consent store is checked to stay empty)

**Testing**: `core.online_offer_consent_declined` (mg_core_tests program `online_offer_consent_declined_check`);
`backlog.r8_301.ac01` (mg_studio_tests `test_declined_consent_offline`, offscreen, glob-registered program, extra
named test)

**Target Platform**: Windows x64 record; Linux and macOS development

**Project Type**: desktop studio with Qt-free core

**Performance Goals**: n/a

**Constraints**: zero outbound contact (counted with mock models port, provider-factory observer, mock loopback none);
no consent stored; announcement text fixed (no key, prompt or provider message); mg_core Qt-free

**Scale/Scope**: 2 product files plus header; 2 tests; 1 CMake registration line pair

## Constitution Check

- I Native toolchains: PASS. II Offline-first core: the policy rule is in the core; nothing is contacted. PASS.
- III Safe integrations: the fallback is announced, no switch, no resend; consent never granted without Allow. PASS.
- IV MIDI correctness: untouched. V Verification: planted prompt and mocks only. VI No claims. VII Privacy: fixed texts.
  PASS. Post-design: unchanged.

## Project Structure

```text
specs/2574-mg-2574-declined-consent-offline-compose/  plan.md research.md data-model.md quickstart.md contracts/ tasks.md
include/midigenesis/ai/online_offer.h          # FallbackReason::ConsentDeclined, kAllFallbackReasons
src/ai/provider/online_offer.cpp               # id and fixed words
src/gui/ai_connection.cpp                      # route(): record the fallback and suggest Continue offline
tests/core_standalone/online_offer_consent_declined_check.cpp
tests/gui/test_declined_consent_offline.cpp
tests/privacy_provider.cmake                   # core check registration
tests/qt/CMakeLists.txt                        # backlog.r8_301.ac01 named test of the GUI program
```

**Structure Decision**: existing policy and route; tests beside their peers.

## Complexity Tracking

None.

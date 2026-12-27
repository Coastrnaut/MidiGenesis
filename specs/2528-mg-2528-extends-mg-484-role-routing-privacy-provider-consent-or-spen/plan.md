# Implementation Plan: MG-2528 Role routing privacy and next steps (extends MG-484)

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Four residual asks on the MG-484 `RoutedDispatcher` (`src/orchestration/routing.cpp`):
1. A Qt-free outbound summary of a `StructuredRequest` (field names, counts, tool names, no content) that the qt consent
   request text shows and that every remote dispatch records in its `DispatchRecord`.
2. A remote suggestion entry in the dispatcher's call log (`records()`), added only after a failed, not cancelled, local
   dispatch of the same role, once per role per dispatcher (session), when a remote profile is in the registry.
3. A test that a plan request (`llm_song_plan.cpp`, reasoning default `kDefaultPlanReasoning` = "low") routed through the
   dispatcher to a local mock keeps "low", and that the local adapter body (`src/qt/llm.cpp`, `reasoning_effort`) carries it.
4. On `routing.profile_unavailable`, `DispatchResult` returns the unchanged request and its digest, and the record gets a
   next-step hint chosen from the availability reason; `routing.profile_missing` stays as it is.
5. The studio's consent request lists every part and tool a request can hold, plus the song plan at hand; the studio's
   local song plan asks for low reasoning (`ProviderChain::complete` for the entry `StudioComposeLocal` on loopback).

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core orchestration and ai modules; mg_qtsupport only for
`src/qt/consent.cpp` and the local body check. **Storage**: none new; `DispatchRecord` JSON gains optional keys written
only when set (`dispatchRecordToJson`). **Testing**: CTest; a Qt-free standalone check in `mg_core_tests` for ac01, ac02,
ac04 and the dispatcher half of ac03; the local body half of ac03 in the existing Qt provider tests (mock transport, no
network). **Target Platform**: Windows of record, Linux/macOS dev. **Performance Goals**: none beyond MG-484. **Constraints**: mg_core Qt-free; no outbound connections; no switch, no automatic resend. **Scale/Scope**:
at most 20 tools per role (MG-375 cap).

## Constitution Check

- II deterministic core: summary and hint text are fixed, no network. PASS
- III optional integrations, no silent fallback: suggestion is log-only; no route change. PASS
- VII privacy: summary and hint carry names and counts only. PASS
- Offline default / consent before first call: declined consent -> zero sends (existing availability path). PASS
Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/outbound_summary.h              # new: OutboundSummary, outboundSummary(req), its sentence and JSON
src/ai/consent/outbound_summary.cpp                    # new (globbed into mg_core)
src/ai/provider/structured.cpp                         # structuredPlanRequest: the plan request as sent, for the dialog
src/qt/providersettings.cpp, src/gui/mainwindow.cpp    # consentRequestFor fills the lines; the Claude plan adds its own
src/qt/provider_factory.cpp                            # low reasoning of the studio's local plan
include/midigenesis/orchestration/routing.h            # DispatchRecord: optional outbound, nextStep, suggestedProfile; DispatchResult: keptRequest, keptDigest
src/orchestration/routing.cpp                          # dispatch(): summary on remote send, hint + kept request on unavailable, suggestion after local failure
include/midigenesis/qt/consent.h, src/qt/consent.cpp   # ConsentRequest::outboundFields (not part of consentKey); describeConsentRequest lists them
tests/core_standalone/routing_privacy_check.cpp        # new: ac01, ac02, ac03 (dispatcher half), ac04 + planted reversions
tests/core/CMakeLists.txt                              # register backlog.r8_255.ac01..ac04 (beside core.provider_routing)
tests/qt/test_sent_effort_adapters.cpp                 # ac03 body half: one routed local plan case (mock transport)
```

**Structure Decision**: keep everything on the MG-484 dispatcher; no new store. The consent dialog
renders `describeConsentRequest`, so it needs no change of its own.

## Complexity Tracking

None.

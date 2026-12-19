# Tasks: Provider latency excludes the key lookup (MG-1356)

**Input**: Design documents from `specs/1356-mg-1356-privacy-provider-performance-bench-system-interact/`

**Tests**: requested by the acceptance item (test of record `backlog.cap_0070.ac01_start_latency_timer_after_credential`).

## Phase 1: Setup

- [X] T001 Read the timers in src/ai/consent/audit.cpp (RecordingProvider::send) and src/qt/provider_factory.cpp (ProviderChain::send) and the key reads in src/qt/claude.cpp and src/qt/llm.cpp (no change)

## Phase 2: Foundational

- [X] T002 Add `std::int64_t credentialReadMs = 0;` to `StructuredResponse` in include/midigenesis/ai/provider.h with the rule ">= 0; time the adapter spent reading its key for this request; 0 when no key was read; never serialised, hashed, logged or shown"

## Phase 3: User Story 1 - The recorded latency is the provider's time (P1)

**Goal**: audit latency and chain elapsed time exclude the key lookup.
**Independent test**: 400 ms lookup, fake server on 127.0.0.1, both figures under 400 ms.

- [X] T003 [US1] In src/qt/claude.cpp time `cfg_.credential()` with steady_clock and set `credentialReadMs` on every result returned after the read (missing key, cancelled before request, and through `scrub` for all later results)
- [X] T004 [US1] In src/qt/llm.cpp do the same for `cfg_.apiToken()` in OpenAiCompatibleProvider::send (every return after the token read)
- [X] T005 [US1] In src/ai/consent/audit.cpp set `rec.latencyMs = max(0, span - r.credentialReadMs)`
- [X] T006 [US1] In src/qt/provider_factory.cpp set `lastWallMs_ = max(0, elapsed - r.credentialReadMs)`
- [X] T007 [US1] Create tests/qt/test_provider_latency.cpp: Claude and compatible chains built by ProviderFactory to a MockHttpServer on 127.0.0.1 (LocalOnly network, consent granted, fake keys only), key lookup sleeping 400 ms, session audit supplied; assert audit `latencyMs < 400` and `adapterElapsedMs() < 400`, and `credentialReadMs >= 400` on the response
- [X] T008 [US1] Register `backlog.cap_0070.ac01_start_latency_timer_after_credential` running `mg_qt_tests test_provider_latency` (offscreen environment, timeout 300) in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - Failures after the key read are timed the same way (P2)

- [X] T009 [US2] In src/ai/keys/keyfile.cpp (AccountFailoverProvider::send) and src/ai/keys/budget.cpp (BudgetedProvider::sendOnce retry loop, refusals after an attempt included) add up `credentialReadMs` over all attempts into the returned result
- [X] T010 [US2] In tests/qt/test_provider_latency.cpp add: a 500 answer after a slow lookup (latency < 400, lookup counted); a request refused before the key read (consent false: `credentialReadMs == 0`); a missing key (`claude.credential_missing`, lookup excluded)

## Phase 5: Polish

- [X] T011 Build `mg_qt_tests`; run `ctest -R "backlog\.cap_0070\.|^test_provider_latency$|^test_cloud_regression$|^test_provider_factory$|^test_audit"`; confirm the planted early timer (subtraction removed in audit.cpp) fails the check, then restore

## Dependencies

T001 → T002 → T003..T006 → T007 → T008; T009 and T010 after T007. T011 last.

## Parallel Example

T003 (claude.cpp), T004 (llm.cpp), T005 (audit.cpp) and T006 (provider_factory.cpp) touch different files.

## Implementation Strategy

MVP is US1 (T001-T008); US2 follows in the same change.

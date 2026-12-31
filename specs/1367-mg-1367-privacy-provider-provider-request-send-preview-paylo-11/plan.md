# Implementation Plan: Offline silence, no timing text, key-check audit, egress events (MG-1367)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Five criteria, one of them existing:

- **AC-1 (test only)**: an offscreen studio walk of the eight offline states, reading `mg::qt::transportCounters()`
  (`include/midigenesis/qt/transport_counters.h`, MG-292) before and after each state, in the
  pattern of `TestProviderStudio::offlineIsTheDefaultAndStartupIsSilent` (`tests/gui/test_provider_studio.cpp:143-160`,
  `opts()` at :62). The planted fault is a test-only guarded request in one state.
- **AC-2**: new Qt-free `include/midigenesis/ai/timing_terms.h` + `src/ai/consent/timing_terms.cpp`:
  `findTimingTerms(const StructuredRequest&)` returns the whole-word, case-insensitive matches of elapsed / remaining /
  allowance with their place (system, turn n, tool result n). The check records requests from the plan request
  (`llmPlanRequest`, `src/orchestration/llm_song_plan.cpp`), the long plan outline (`src/orchestration/long_plan.cpp:100`)
  and the sentence brief (`prepareBrief`/`sendBrief`, `src/orchestration/sentence_song.cpp:155-185`) through a scripted
  provider and scans them; a planted builder appends "remaining budget: 900 tokens" to `system`. The MG-1371 line, when
  that feature lands with its option on, is exempt by its declared category (ruling needed).
- **AC-3**: `KeyTestResult` (`include/midigenesis/qt/ai_account.h:22-26`) gains `int httpStatus = 0` (0 = unknown).
  `AiAccountService::testKey` (`src/qt/ai_account.cpp:44-56`) records one `KeyCheckEntry` for every outcome (missing,
  invalid_format, no_tester, the tester's result) into a bounded session list (`keyCheckEntries()`, 100) and, when an
  `AuditStore` (`include/midigenesis/qt/auditstore.h`) is attached with `setKeyCheckAudit(store, encrypt)`, saves a
  `SessionAudit` "key-check-<utc>" with one `AuditRecord` (provider "claude", provider_kind claude, failure_code = the
  code, failure_status = httpStatus, no request text, no key). The key is passed through `redactSecrets` as today and
  is never part of the entry. `StudioAiConnection::keyTester` (`src/gui/ai_connection.cpp:489-509`) fills
  `httpStatus` where its connect error carries one (GUI split).
- **AC-4 (moved to MG-4764)**: new Qt-free `include/midigenesis/ai/egress_events.h` + `src/ai/consent/egress_events.cpp`: `EgressEvent`
  and a thread-safe bounded `EgressEventLog` (1000, drop-oldest with a dropped count). `src/qt/transport_counters.cpp`
  holds the process-wide log (`egressEvents()` accessor in `transport_counters.h`). `guardedPostJson`
  (`src/qt/llm.cpp:310-429`) records `open` right after `detail::countNetworkObject()` (:337) and `end` at each return
  after it (plain GET branch :339-343, and the NAM path's single exit :428), with destination host:port from
  `out.decision.url`, the request's new `purpose` field (`GuardedHttpRequest`, `include/midigenesis/qt/llm.h:59-95`;
  default "unspecified"), the result code and the steady-clock duration. Events are written synchronously; nothing polls.
- **AC-5 (existing)**: MG-1228 `ai.call_identity` (`tests/ai/identity/identity.cmake`); add the ledger name.

Old projects, songs and audits replay unchanged: no record format changes; key-check audits are new sessions; egress
events are in-process only.

## Split (lead decision 2026-12-25)

- **MG-4764** AC-4 (egress events), built on the per-call log of MG-1228. The AC-4 design above, and the egress files listed
  below, are its starting point; nothing of them is built here.
- **Here** AC-1 (the offline walk, over the transport counters) and AC-2 (timing terms).
- **Here** AC-3 (key-check audit) + GUI split for the page's "not saved" text (`src/gui/ai_settings_page.cpp:225-249`)
  and `httpStatus` in `src/gui/ai_connection.cpp`, about 1.5 h. Coordinate with R7-G018 (agent-spec-3, provider keys).
- AC-5: alias only.

## Technical Context

**Language/Version**: C++20, Qt 6 for src/qt and the GUI test. **Dependencies**: mg_core, mg_qt, mg_gui.
**Testing**: Qt-free checks in `tests/ai/privacy/`, a Qt test in `tests/qt/`, a GUI test in `tests/gui/`, registered in
`tests/privacy_provider_r7.cmake` (its Qt guard at :55 for the Qt and GUI tests). Loopback stand-in:
`tests/support/mock_http_server.h`. **Constraints**: mg_core stays Qt-free (the new headers are in mg_core); the
network census (`tests/governance/network_census/network_census.cmake`) still passes: no new network object.

## Constitution Check

- Qt-free core: timing_terms and egress_events in mg_core, no Qt. PASS.
- Offline default and no silent contact: AC-1 proves it across states; AC-4 (MG-4764) records every contact. PASS.
- No secrets: key-check entry holds no key; events hold host:port only (no path, query or credentials; a user-info part
  of a URL is dropped). PASS.
- No metric rows; mocks never real models. PASS.

Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/timing_terms.h, egress_events.h      (new, mg_core)
src/ai/consent/timing_terms.cpp, egress_events.cpp          (new, globbed)
include/midigenesis/qt/transport_counters.h, src/qt/transport_counters.cpp
include/midigenesis/qt/llm.h, src/qt/llm.cpp
include/midigenesis/qt/ai_account.h, src/qt/ai_account.cpp
src/gui/ai_settings_page.cpp, src/gui/ai_connection.cpp     (GUI split)
tests/ai/privacy/mg1367_timing_terms_check.cpp, mg1367_egress_events_check.cpp
tests/qt/test_mg1367_key_check_audit.cpp, test_mg1367_egress_loopback.cpp
tests/gui/test_mg1367_offline_states.cpp
tests/privacy_provider_r7.cmake
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|------|-----|------------------------------|
| OS packet capture replaced by in-process counters + census | CTest has no admin rights or capture driver | a capture test that cannot run in CI |

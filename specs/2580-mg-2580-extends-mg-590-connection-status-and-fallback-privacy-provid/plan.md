# Implementation Plan: Timeout told apart from a connection failure (MG-2580)

**Branch**: `feat/r7-g002-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The MG-590 status machine maps both `FailureKind::Network` and `FailureKind::Timeout` of a remote provider to the cause
`Network` ("not reachable"). MG-2299 already split them for the local provider (LocalUnavailable / LocalSlow). This
feature adds the cause `Timeout` ("no answer in time", announcement "<provider> did not answer in time") for remote
providers, keeps the offline fallback and Retry, and proves Retry by the scripted adapter's send count in a studio window.

## Technical Context

**Language/Version**: C++20 (MSVC), Qt 6 Widgets for the studio test only
**Primary Dependencies**: mg_core (`connection_status`), mg_gui (`ConnectionStatusIndicator`, `AiConnectionWiring`)
**Storage**: none
**Testing**: CTest; core check `backlog.r8_307.ac01` (mg_core_tests), studio test `test_connection_timeout_status` (globbed)
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same sources)
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: n/a
**Constraints**: mg_core stays Qt-free and network-free; mock providers only; no resend, no provider switch
**Scale/Scope**: one enum value, two strings, one announcement branch, two tests, two changed expectations

## Constitution Check

- Qt-free core: the change is in `src/ai/provider/connection_status.cpp` (mg_core, no Qt). PASS
- Offline default, no silent fallback, no resend, no switch: the fallback is announced; Retry stays a check of the same
  provider and the send count proves no resend. PASS
- Mocks never count as real models: scripted adapter through the factory test seam only. PASS
- Goldens: only the two expectations that named a remote timeout "not reachable" change (research R2). PASS

## Project Structure

```text
include/midigenesis/ai/connection_status.h      # ConnectionCause::Timeout
src/ai/provider/connection_status.cpp           # name, short text, announcement, remote mapping
tests/core_standalone/connection_timeout_check.cpp   # backlog.r8_307.ac01 (+ planted MG-590 mapping)
tests/gui/test_connection_timeout_status.cpp     # studio window: texts, Retry, send count
tests/core_standalone/connection_status_check.cpp     # MG-590 expectation for Timeout updated
tests/core_standalone/local_request_status_check.cpp  # MG-2299 remote expectation updated
tests/privacy_provider.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Results

Targeted run 2026-12-22: backlog.r8_307.ac01, test_connection_timeout_status, test_ai_connection_wiring, test_connection_status_indicator, test_local_request_status, core.connection_status, backlog.r8_026.ac01 passed. Planted MG-590 mapping refused. Send count unchanged after Retry (one check of the same provider). Changed expectations: tests/core_standalone/connection_status_check.cpp Timeout row (Network/"not reachable" -> Timeout/"no answer in time") and tests/core_standalone/local_request_status_check.cpp remote loop (Timeout now "no answer in time"). No golden file changed. Split: AC-2, AC-3, AC-4 (Continue offline is pressed in test_ai_song_flow and test_ai_connection_e2e).

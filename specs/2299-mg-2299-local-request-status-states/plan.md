# Implementation Plan: Local request status names unavailable, slow and cancelled

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2299-mg-2299-local-request-status-states/spec.md`

## Summary

The Qt-free connection status machine (`src/ai/provider/connection_status.cpp`, MG-590) gains two causes for the local
provider kind (`local_unavailable` for network failures, `local_slow` for timeouts) and a "last request cancelled" mark
set by a cancelled failure while a local provider is connected. The status text and announcements name each state. The
remote mapping is untouched. The studio's `ConnectionStatusIndicator` already renders the machine's text, so the UI
gains the states without a widget change; a new offscreen GUI test drives the indicator through the three failures.
The backlog test `backlog.r8_026.ac01` runs a new Qt-free check program.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang/AppleClang development)

**Primary Dependencies**: mg_core (Qt-free) for the rule; Qt 6 Widgets only in the existing indicator and its test

**Storage**: none (session state only)

**Testing**: CTest: `backlog.r8_026.ac01` (mg_core_tests program `local_request_status_check`), GUI test
`test_local_request_status` (offscreen, glob-registered), existing `core.connection_status` and
`test_connection_status_indicator` unchanged

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application (studio) with a Qt-free core

**Performance Goals**: n/a (a few string operations per status change)

**Constraints**: mg_core links no Qt; remote-provider texts byte-identical; no resend, no provider switch; no prompt or
key text in status or announcements; planted failures only

**Scale/Scope**: 1 header, 1 core source, 1 new core check, 1 new GUI test, 1 CMake include file

## Constitution Check

- **I Native toolchains**: C++/CMake only. PASS.
- **II Local-first, offline, deterministic core**: the rule stays in the Qt-free core; nothing contacts a server. PASS.
- **III Safe optional integrations**: offline fallback stays announced; Retry checks the same provider; no switch. PASS.
- **IV MIDI correctness**: untouched. PASS.
- **V Proportionate verification**: core check plus one GUI test, planted failures only; the restored MG-062 mapping is
  shown to fail the backlog test. PASS.
- **VI No unsupported claims**: none. PASS.
- **VII Privacy**: texts carry no failure message, prompt or key. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2299-mg-2299-local-request-status-states/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/local-request-status.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/connection_status.h   # causes local_unavailable, local_slow; lastRequestCancelled flag
src/ai/provider/connection_status.cpp        # mapping by provider kind, texts, cancel handling
tests/core_standalone/local_request_status_check.cpp   # backlog.r8_026.ac01 (Qt-free)
tests/gui/test_local_request_status.cpp      # indicator shows the three states (offscreen)
tests/privacy_provider.cmake                 # registration of this group's Qt-free checks
tests/CMakeLists.txt                         # include of privacy_provider.cmake
```

**Structure Decision**: core rule in the existing status machine; tests in the existing core_standalone and gui
folders; one group CMake include file for the privacy and provider group's Qt-free checks.

## Complexity Tracking

None.

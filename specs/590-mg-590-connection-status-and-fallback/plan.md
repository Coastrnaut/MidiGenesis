# Implementation Plan: MG-590 Connection status and fallback

**Branch**: `590-mg-590-connection-status-and-fallback` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/590-mg-590-connection-status-and-fallback/spec.md`

## Summary

A Qt-free state machine `mg::ai::ConnectionStatusMachine` (mg_core) holds the connection state, maps provider failures
(through the MG-493 `decideFailover` rule) to paused / error / offline with the offline fallback, produces fixed-text
announcements and a `CheckConnection` action for Retry, and asserts it never resends or switches provider. A Qt Widgets
`ConnectionStatusIndicator` (mg_gui) renders it as status-bar text with a Retry button and posts announcements to the
MG-537 alert center. The provider factory gains an optional outcome observer (send started / finished) so the studio
shell feeds the indicator from real exchanges without adding a chain layer; the shell runs the Retry check (loopback
model list for a local server; the checker seam for Claude).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Qt 6 Widgets
**Primary Dependencies**: `mg::ai::decideFailover` (MG-493), `ProviderFactory` (MG-482), `AlertCenter` (MG-537),
`listCompatibleModels` (MG-178)
**Storage**: none (session state)
**Testing**: `core.connection_status` (Qt-free standalone check, every preset including core-only),
`test_connection_status_indicator` (tests/gui), `test_provider_factory_outcome` (tests/qt, mock adapters)
**Target Platform**: Windows x64
**Project Type**: desktop application
**Performance Goals**: n/a (event-driven, no polling)
**Constraints**: mg_core stays Qt/network-free; no new chain layer (MG-482 layer lists unchanged); no automatic resend
**Scale/Scope**: one indicator per main window

## Constitution Check

| Principle | Status |
|---|---|
| II Offline core | pass: state machine in mg_core without Qt/network; nothing contacts a provider at reopen |
| V Test-first | pass: red logs for the core check and both Qt suites before implementation |
| VI Honest claims | pass: status shows only observed outcomes; "connecting" never claims success |
| VII Privacy | pass: codes and fixed text only; provider messages never copied |
| Studio 2.0 human control | pass: Retry is a person's action; paused requests stay with the MG-493 decision |

Post-design re-check: no violations.

## Design

See [research.md](research.md), [data-model.md](data-model.md), [contracts/connection-status.md](contracts/connection-status.md).

- Thread boundary: the outcome observer is called on the job thread that sends; the shell forwards with
  `QMetaObject::invokeMethod(indicator, ..., Qt::QueuedConnection)` guarded by `QPointer`.
- Feed: Started for a provider/model the indicator is not connected to → `onConnectRequested`; Finished ok →
  `onConnected(model)`; Finished failed → `onFailure(failure)`; mock adapters are reported too but labelled by the
  chain (tests only).
- Retry: `retryRequested(kind)` → shell `checkConnection(kind)` on a worker: local → `listCompatibleModels` with the
  saved local settings (loopback only); Claude → `claudeChecker_` when set (MG-587), otherwise left "connecting" for the
  next request's outcome.

## Project Structure

```text
include/midigenesis/ai/connection_status.h, src/ai/connection_status.cpp     state machine (mg_core)
tests/core_standalone/connection_status_check.cpp                           core.connection_status
src/gui/connection_status_indicator.{h,cpp}                                 widget
tests/gui/test_connection_status_indicator.cpp
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp      outcome observer (no new layer)
tests/qt/test_provider_factory_outcome.cpp
src/gui/studio_shell.{h,cpp}                                                install widget, feed, Retry check
docs/guides/provider-operations.md                                          connection status section
docs/round4/research/mg-590-connection-status-and-fallback.md; S1042
```

## Complexity Tracking

None.

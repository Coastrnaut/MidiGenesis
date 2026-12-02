---

description: "Task list for MG-590 Connection status and fallback"
---

# Tasks: MG-590 Connection status and fallback

**Input**: Design documents from `specs/590-mg-590-connection-status-and-fallback/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/connection-status.md
**Tests**: test-first (constitution V); red logs in `.autonomy/evidence/MG-590/`.

## Phase 1: Setup

- [X] T001 Declare the core contract with stubs in include/midigenesis/ai/connection_status.h and src/ai/connection_status.cpp; declare the widget with stubs in src/gui/connection_status_indicator.{h,cpp}; declare `ChainOutcome` and `ProviderFactory::setOutcomeObserver` in include/midigenesis/qt/provider_factory.h with a no-op body
- [X] T002 Write tests/core_standalone/connection_status_check.cpp (every transition of the data-model table, MG-493 agreement, announcement contents, invariants) and register `core.connection_status` in tests/CMakeLists.txt
- [X] T003 [P] Write tests/gui/test_connection_status_indicator.cpp (texts, accessible description, keyboard focus, Retry visibility, alert posts, one-click Retry emits one check)
- [X] T004 [P] Write tests/qt/test_provider_factory_outcome.cpp (mock adapter chain: started/finished ok and failed, layer list unchanged, no observer = no call)
- [X] T005 Record the red runs in .autonomy/evidence/MG-590/red-phase.log

## Phase 2: Foundational

- [X] T006 Implement `connectionConsequence` (MG-493 `decideFailover` first, then the failure-kind table of spec clarification 3), `connectionStatusText` and the names in src/ai/connection_status.cpp

## Phase 3: User Story 1 - Status always visible (P1)

- [X] T007 [US1] Implement `ConnectionStatusMachine::connectRequested`, `connected`, `wentOffline` with "identical repeats are no change" and sequence +1 per change in src/ai/connection_status.cpp
- [X] T008 [US1] Implement `ConnectionStatusIndicator` (label `aiConnectionStatusText` Qt::TabFocus with accessible description = text; button `aiConnectionRetry` Qt::StrongFocus, visible only when Retry is available) in src/gui/connection_status_indicator.cpp
- [X] T009 [US1] Install the indicator as a permanent status-bar widget and post announcements to `MainWindow::alertCenter()` (AlertKind::Provider) in src/gui/studio_shell.cpp

## Phase 4: User Story 2 - Announced fallback with one-click Retry (P1)

- [X] T010 [US2] Implement `failed`, `budgetStopped`, `retryRequested` (CheckConnection, same provider, fallback kept, Retry hidden while checking) in src/ai/connection_status.cpp
- [X] T011 [US2] Implement `setOutcomeObserver` (copied into each chain at build; called before and after `ProviderChain::send` on the sending thread; no layer added) in src/qt/provider_factory.cpp
- [X] T012 [US2] Feed the indicator from the factory outcome observer through `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` with `QPointer`, and run the Retry check (local: `listCompatibleModels` on a worker with the saved local settings; Claude: `setClaudeConnectionChecker` seam, else wait for the next request) in src/gui/studio_shell.cpp

## Phase 5: User Story 3 - Request-level failures do not flap (P2)

- [X] T013 [US3] Cover request-level kinds (invalid request, refusal, malformed, unsupported, context exhausted, cancelled) as "no change, no announcement" in tests/core_standalone/connection_status_check.cpp and tests/gui/test_connection_status_indicator.cpp

## Phase 6: Polish

- [X] T014 [P] Document the connection status and Retry in docs/guides/provider-operations.md
- [X] T015 [P] Add S1042 to docs/research/sources.json and docs/research/source-register.md; write docs/round4/research/mg-590-connection-status-and-fallback.md; run `python -I scripts/research_check.py`
- [X] T016 Build Release and core Release (-j 6); run core.connection_status, test_connection_status_indicator, test_provider_factory_outcome, test_provider_factory, test_accessible_alerts and test_studio_shell-related suites; save logs in .autonomy/evidence/MG-590/

## Dependencies

T001 → T002..T005 (red) → T006 → T007..T012 → T013 → T014..T016.

## Parallel opportunities

T003 and T004 (different test files); T014 and T015 (docs).

## Implementation strategy

MVP = US1 + US2 (both P1). US3 is covered by the same suites.

## Requirement → test map

| Requirement | Test |
|---|---|
| FR-001 | core.connection_status (texts), test_connection_status_indicator connectingThenConnected |
| FR-002 | test_connection_status_indicator startsOfflineWithoutRetry, everyFailureFallsBackAnnouncedWithRetry (focus policies) |
| FR-003, FR-004 | core.connection_status failure table; indicator everyFailureFallsBackAnnouncedWithRetry |
| FR-005 | core.connection_status retry section; indicator retryChecksSameProviderOnce |
| FR-006 | core.connection_status MG-493 agreement |
| FR-007 | requestLevelFailureIsSilent; core request-level loop |
| FR-008 | budgetStopAndGoingOffline; core user-offline section |
| FR-009 | announcement must not contain the failure message (core, indicator) |
| FR-010 | test_provider_factory_outcome |

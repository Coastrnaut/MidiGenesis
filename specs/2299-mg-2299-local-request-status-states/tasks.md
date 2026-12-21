# Tasks: Local request status names unavailable, slow and cancelled (MG-2299)

**Input**: specs/2299-mg-2299-local-request-status-states/ (spec, plan, data-model, contracts/local-request-status.md)

**Tests**: requested by the ledger acceptance (`backlog.r8_026.ac01`) and the spec's success criteria.

## Phase 1: Setup

- [x] T001 Create the group CMake include tests/privacy_provider.cmake (header comment, Qt-free checks of the privacy and provider group) and include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Add `ConnectionCause::LocalUnavailable` ("local_unavailable", text "local model unavailable") and `ConnectionCause::LocalSlow` ("local_slow", text "local model slow") and the `ConnectionStatus::lastRequestCancelled` flag (bool, default false) in include/midigenesis/ai/connection_status.h, with names in connectionCauseName in src/ai/provider/connection_status.cpp

## Phase 3: User Story 1 - the musician can tell why the local model did not answer (P1)

**Goal**: three distinct local states in status text and announcements. **Independent test**: `backlog.r8_026.ac01` and `test_local_request_status`.

- [x] T003 [US1] In src/ai/provider/connection_status.cpp `ConnectionStatusMachine::failed`: for provider kind LocalCompatible map Network -> Error/LocalUnavailable and Timeout -> Error/LocalSlow, with assertive announcements naming "unavailable" / "slow" ("did not answer in time") plus "nothing was resent and no other provider was used"
- [x] T004 [US1] In src/ai/provider/connection_status.cpp: a Cancelled failure for a LocalCompatible provider in state Connected sets lastRequestCancelled and makes one polite announcement naming "cancelled" and "nothing was resent"; a second identical cancel adds none; in any other state it is ignored
- [x] T005 [US1] In src/ai/provider/connection_status.cpp `connectionStatusText`: append " (last request cancelled)" while Connected with the mark; every other transition (connectRequested, connected, failed non-cancel, budgetStopped, retryRequested, wentOffline) clears the mark; `apply`'s sameness test includes the mark
- [x] T006 [P] [US1] Write tests/core_standalone/local_request_status_check.cpp (prints "local_request_status_check: OK"): the three texts and ids, pairwise distinct; announcements name their state and carry no failure message text; invariants resendsRequest/switchesProvider false; edge cases (repeat, change of state, cancel while not connected, offline choice, success clears mark); register `backlog.r8_026.ac01` in tests/privacy_provider.cmake
- [x] T007 [P] [US1] Write tests/gui/test_local_request_status.cpp (offscreen QtTest): a ConnectionStatusIndicator with a local provider shows the three state texts and posts the matching alerts; Retry is offered for unavailable and slow, not for the cancel mark

## Phase 4: User Story 2 - other providers keep their status (P2)

**Goal**: remote texts unchanged. **Independent test**: remote cases in local_request_status_check plus existing `core.connection_status` and `test_connection_status_indicator`.

- [x] T008 [US2] Add the remote cases to tests/core_standalone/local_request_status_check.cpp: Claude Network/Timeout -> "AI: error (not reachable), working offline"; Claude Cancelled leaves the status unchanged

## Phase 5: Polish

- [x] T009 Add a row for `backlog.r8_026.ac01` to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it (check the filter), and any interface-index or honesty entries the governance checks require
- [x] T010 Build the targets (mg_core_tests, mg_studio_tests) through the token and run `^(backlog\.r8_026\.ac01|test_local_request_status|core\.connection_status|test_connection_status_indicator)$`; commit

## Dependencies

T001, T002 -> T003..T005 -> T006, T007, T008 -> T009 -> T010. T006 and T007 touch different files ([P]).

## Implementation strategy

MVP = US1 (core rule plus its check); US2 is the regression guard on the same file.

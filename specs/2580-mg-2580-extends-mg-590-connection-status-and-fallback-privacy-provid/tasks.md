# Tasks: Timeout told apart from a connection failure (MG-2580)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/connection-timeout.md

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/2580-mg-2580-extends-mg-590-connection-status-and-fallback-privacy-provid/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add `ConnectionCause::Timeout` (name `timeout`, short text "no answer in time") in include/midigenesis/ai/connection_status.h and src/ai/provider/connection_status.cpp
- [ ] T003 Map a remote `FailureKind::Timeout` to `{Error, Timeout}` and announce "<label> did not answer in time" in src/ai/provider/connection_status.cpp (local stays LocalSlow)

## Phase 3: User Story 1 - slow or unreachable (P1)

**Independent test**: backlog.r8_307.ac01

- [ ] T004 [US1] Core check with both failures, texts, announcements, Retry and the planted MG-590 mapping in tests/core_standalone/connection_timeout_check.cpp
- [ ] T005 [US1] Register backlog.r8_307.ac01 in tests/privacy_provider.cmake and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T006 [US1] Update the remote-timeout expectations in tests/core_standalone/connection_status_check.cpp and tests/core_standalone/local_request_status_check.cpp

## Phase 4: User Story 2 - Retry checks, never resends (P2)

**Independent test**: test_connection_timeout_status

- [ ] T007 [US2] Studio-window test: scripted counting adapter times out, status and alert, Retry runs one local check, send count unchanged, Claude checker unused, in tests/gui/test_connection_timeout_status.cpp

## Phase 5: Polish

- [ ] T008 Build, run the quickstart regex plus `^governance\.(interface_index|r6_test_honesty|gate_core_step)`, fill plan Results in specs/2580-mg-2580-extends-mg-590-connection-status-and-fallback-privacy-provid/plan.md, delete RESUME.md

## Dependencies

T002 -> T003 -> T004..T007 -> T008. T004/T006/T007 touch different files ([P] after T003).

## Strategy

MVP is US1 (AC-1). US2 adds the send-count proof (AC-5/AC-6).

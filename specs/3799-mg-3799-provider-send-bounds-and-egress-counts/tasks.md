# Tasks: Bounds and separate counts for requests to AI providers

**Input**: Design documents from `/specs/3799-mg-3799-provider-send-bounds-and-egress-counts/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/send-report.md

## Phase 1: Setup

- [X] T001 Register `backlog.r8_350.ac02_allowlist_no_bypass`, `backlog.r8_350.ac03_cumulative_input_bound`, `backlog.r8_350.ac04_separate_counts_per_route` and the companion `backlog.r8_350.ac04_window` in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 The report of contracts/send-report.md ("0 <= cut <= prepared; never added up over models"; "the worse finding wins"; "none is never written as 0"), safe to use from several threads, in include/midigenesis/ai/send_report.h and src/ai/consent/send_report.cpp (FR-004, FR-005, FR-006, FR-009)
- [X] T003 [P] Per-thread count of started network requests in include/midigenesis/qt/transport_counters.h and src/qt/transport_counters.cpp (FR-007)
- [X] T004 [P] Number of prepared requests in PrivacyFilteredProvider in include/midigenesis/ai/privacy.h and src/ai/consent/privacy.cpp (FR-004)
- [X] T005 The factory's report, filled by the chain after each request, in include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp (FR-005, FR-007)

## Phase 3: User Story 1 - An allowed host cannot lead anywhere else (P1)

**Independent test**: `backlog.r8_350.ac02_allowlist_no_bypass`

- [X] T006 [US1] Scenarios 1 to 4 over the Claude and local routes, the key check and the local model list, with stand-ins that count connections, in tests/qt/test_allowlist_no_bypass.cpp (FR-001, FR-002)

## Phase 4: User Story 2 - The input limit holds before each request (P1)

**Independent test**: `backlog.r8_350.ac03_cumulative_input_bound`

- [X] T007 [US2] Scenarios 1 to 4 through the full chain on both routes in tests/qt/test_send_report.cpp (FR-003, FR-004)

## Phase 5: User Story 3 - Three separate figures for each route (P2)

**Independent test**: `backlog.r8_350.ac04_separate_counts_per_route`

- [X] T008 [US3] Scenarios 1 to 4 and the edge cases "two routes at the same moment", "stand-in inside the program" and "repeated after a rate limit" in tests/qt/test_send_report.cpp (FR-005 to FR-007, FR-009)
- [X] T009 [US3] The report in words in src/gui/provider_studio.h and src/gui/provider_studio.cpp (FR-008)
- [X] T010 [US3] Scenario 5 in tests/gui/test_send_report_window.cpp (FR-008)

## Phase 6: Polish

- [X] T011 One paragraph on the report in docs/guides/privacy-security.md; interface index entries for the new schema name
- [X] T012 Build; run the four tests and the existing address rule, chain, budget, privacy, consent and provider window tests (FR-010, SC-001 to SC-003)
- [X] T013 The four fail checks of quickstart.md; results in specs/3799-mg-3799-provider-send-bounds-and-egress-counts/analysis.md (SC-004)

## Dependencies

- T002 to T005 come before T007 to T010. T006 needs none of them.
- User Story 1 is independent. User Story 3 uses the same report as User Story 2.

## Parallel example

T003, T004 and T006 touch different files and can be done together after T001.

## Implementation strategy

First User Story 1 (no product change), then the report with User Story 2, then the window.

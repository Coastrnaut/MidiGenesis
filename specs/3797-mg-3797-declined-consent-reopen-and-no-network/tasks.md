# Tasks: Reopening after a declined AI offer, and no contact from ordinary actions

**Input**: Design documents from `/specs/3797-mg-3797-declined-consent-reopen-and-no-network/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, quickstart.md

**Tests**: named by the ledger, so they are required.

## Phase 1: Setup

- [ ] T001 Window set-up, in-memory key store that counts reads, and contact counts (attempts, name lookups, network objects, provider chains, key reads; whole numbers that only grow) in tests/gui/test_declined_offer_reopen.cpp
- [ ] T002 Register `backlog.r8_301.ac02_reopen_no_key_prompt_no_tour` and `backlog.r8_301.ac03_no_request_on_any_route` in tests/qt/CMakeLists.txt

## Phase 2: Foundational

None: both stories need only Phase 1.

## Phase 3: User Story 1 - The studio respects a "no" after a restart (P1)

**Goal**: no key dialog, no consent dialog, no repeated tour, same song after a restart.

**Independent test**: `backlog.r8_301.ac02_reopen_no_key_prompt_no_tour`

- [ ] T003 [US1] Scenarios 1 to 5, with the tour offered and refused, and with the studio closed while the tour is open, in tests/gui/test_declined_offer_reopen.cpp (FR-001 to FR-005)
- [ ] T004 [US1] End an open tour when the window closes in src/gui/mainwindow.cpp (FR-002)

## Phase 4: User Story 2 - Ordinary actions contact nobody and touch no stored key (P1)

**Goal**: level, tour, panel help and project file cause no contact and no key lookup.

**Independent test**: `backlog.r8_301.ac03_no_request_on_any_route`

- [ ] T005 [US2] Scenarios 1 to 4, one result per action, with a planted key lookup and a planted refused request, in tests/gui/test_declined_offer_reopen.cpp (FR-006, FR-007)

## Phase 5: Polish

- [ ] T006 Tour rule for closing the studio in docs/guides/quickstart.md
- [ ] T007 Build and run both tests and the existing tour, start screen, level and MG-2574 tests (FR-008, SC-003)
- [ ] T008 The four fail checks of quickstart.md; results in specs/3797-mg-3797-declined-consent-reopen-and-no-network/analysis.md (SC-001, SC-002)

## Dependencies

T001 and T002 first. T003 before T004, so that the gap is seen to fail. T005 needs only Phase 1. T007 after T003 to T006;
T008 last. T003 and T005 share a file, so they run one after the other; T006 can run beside them.

## Implementation strategy

US1 alone is a usable step (it holds the product fix). US2 adds the per-action check.

## Phase 6: Convergence

- [ ] T009 Open a project file in a studio without an open song folder too, in tests/gui/test_declined_offer_reopen.cpp per FR-006 (partial)

# Tasks: MG-484 Role routing

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/routing.md
**Tests**: required (test-first, with a red-phase log)

## Phase 1: Setup
- [X] T001 Register S406 (and add MG-484 to S400's informs) in docs/research/sources.json and source-register.md; run `python -I scripts/research_check.py`

## Phase 2: Foundational tests (red)
- [X] T002 [P] Write tests/unit/test_role_routing.cpp: table validation (unknown role, offline-only role refusing a profile, bad profile id, task id `[A-Za-z0-9._:-]{1,128}`, at most 1024 overrides); precedence and sources; all 20 roles resolvable; JSON round trip and all-or-nothing import; dispatch to the chosen mock with the profile model; record fields; unavailable, missing and null-provider cases with 0 sends while another remote mock is available; offline route sends nothing
- [X] T003 [P] Extend tests/core_standalone/provider_routing_check.cpp with a routing and dispatch smoke (Qt-free)
- [X] T004 [P] Extend tests/qt/test_provider_profiles_store.cpp with a routing table save/load round trip, invalid stored data giving the default table, and no secrets in settings
- [X] T005 [P] Extend tests/gui/test_provider_entrypoints.cpp: MainWindow loads the saved routing table and exposes it
- [X] T006 Build the red phase; save logs to .autonomy/evidence/MG-484/red-phase-build.log

## Phase 3: US1/US2 - per-role choice and per-task override (P1)
- [X] T007 [US1] Implement RouteTarget, RoutingTable and select in include/midigenesis/orchestration/routing.h and src/orchestration/routing.cpp
- [X] T008 [US2] Implement task overrides and JSON in src/orchestration/routing.cpp

## Phase 4: US3 - recorded dispatch and safe failure (P1)
- [X] T009 [US3] Implement RoutedDispatcher, DispatchRecord and dispatchRecordToJson in src/orchestration/routing.cpp

## Phase 5: US4 - persistence (P2)
- [X] T010 [US4] Implement load/saveRoutingTable in src/qt/provider_profiles.cpp; MainWindow loads them (routingTable(), providerProfiles()) in src/gui/mainwindow.{h,cpp}

## Phase 6: Polish
- [X] T011 Builds (Release and core-only; Debug is skipped in worktrees by the lead rule of 2026-11-30), targeted ctest, arch check, evidence README in .autonomy/evidence/MG-484/
- [X] T012 Scoped commit

## Requirement map
FR-001/002/003 → T002, T007, T008; FR-004/005/006 → T002, T003, T009; FR-007 → T004, T005, T010; FR-008 → T002 (mocks only), the arch check in T011.

## Phase 7: Convergence

- [X] T013 Add the `providerProfiles()` accessor named by the plan to MainWindow (src/gui/mainwindow.h, delegating to the Models panel registry) and assert it in tests/gui/test_provider_entrypoints.cpp per plan: Summary / T010 (partial)

# Tasks: Role screen facts before a run (MG-1599)

## Phase 1: Foundational

- [X] T001 Header include/midigenesis/orchestration/role_screen.h and source src/orchestration/role_screen.cpp skeleton (FR-005)

## Phase 2: User Story 1 (P1)

- [X] T002 [US1] `effectiveRoleRanges(song, overrides)` + text; overrides "MIDI 0..127, low <= high" else orch.roles.range; empty song line "No roles in this song" (FR-001)
- [X] T003 [US1] `roleToolListing(roles, toolsOn)` + text; unknown role orch.roles.unknown (FR-002)
- [X] T004 [US1] stored example table and `roleExampleOutput(role)` ("none" for contract-only) (FR-003)

## Phase 3: User Story 2 (P2)

- [X] T005 [US2] `diffTaskGraphs(before, after)` + text ("No difference") (FR-004)

## Phase 4: Tests and polish

- [X] T006 tests/core_standalone/role_screen_check.cpp (args ac1..ac4) and four registrations backlog.cap_0219.* in tests/core/CMakeLists.txt (SC-001..004)
- [X] T007 Build the check's target and run the four tests

## Dependencies

T001 first; T002-T004 (US1) and T005 (US2) touch only the one module and follow T001 in order; T006 after T002-T005; T007
last. MVP: US1 (T001-T004).

## Phase 5: Convergence

- [X] T008 Report a task as changed in `diffTaskGraphs` only when its prerequisites differ, not when only its role or kind differs, in src/orchestration/role_screen.cpp per FR-004 (unrequested)

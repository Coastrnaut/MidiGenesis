# Tasks: MG-2967 arrangement additions

**Input**: [spec.md](spec.md), [plan.md](plan.md)

## Phase 1: Setup

- [X] T001 Write the window rig and fixture song in tests/gui/test_arrangement_additions.cpp and register `gui.arrangement_additions` in tests/qt/CMakeLists.txt

## Phase 2: User Story 1 - change with a look first (P1)

- [X] T002 [US1] Slot `sectionInspector` in tests/gui/test_arrangement_additions.cpp (FR-001, FR-007)
- [X] T003 [US1] Slot `trackManager` in tests/gui/test_arrangement_additions.cpp (FR-002, FR-007)
- [X] T004 [US1] Slot `harmonyLane` in tests/gui/test_arrangement_additions.cpp (FR-003, FR-007)
- [X] T005 [US1] Slot `energyCurve` in tests/gui/test_arrangement_additions.cpp (FR-005, FR-007)

## Phase 3: User Story 2 - find a motif (P2)

- [X] T006 [US2] Slot `motifLane` in tests/gui/test_arrangement_additions.cpp (FR-004, FR-007)
- [X] T007 [US2] Listen to the motif lane in src/gui/studio_shell.cpp: active track and exact shared range (FR-004)

## Phase 4: Close

- [X] T008 Correct the 46 rows of the four panels in tools/repo_check/data/ux/capability-map.md (FR-006, SC-003)
- [X] T009 One sentence on choosing an occurrence in docs/guides/professional.md
- [X] T010 Planted failures: switch all five off in a throwaway build, see all five slots fail, revert (SC-002)
- [X] T011 Run `gui.arrangement_additions`, the five panel tests and the capability check (SC-001, SC-003)

**Order**: T001 first; T006 before T007; T010 and T011 last. **First useful part**: User Story 1.

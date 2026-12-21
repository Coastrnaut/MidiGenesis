# Tasks: The transform report names transposed notes that leave the key (MG-2279)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/left-key-warning.md](contracts/left-key-warning.md)

## Phase 1: Setup

- [X] T001 Register `mg2279_left_key` (CTest `backlog.r8_006.ac01`) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Helper `leftKeyWarning` in include/midigenesis/generators/motif_develop.h and src/generators/motif_develop.cpp

## Phase 3: User Story 1 - The motif answer names notes outside the key (P1)

**Independent test**: +5 on C, F, B names B flat; +5 on C, E, B names nothing.

- [X] T003 [US1] Fill `RelationReport::warnings` in `answer` and print it in src/generators/motif_develop.cpp
- [ ] T004 [US1] Checks of FR-001, FR-004, FR-006 in tests/cli/studio/edit/test_mg2279_left_key.cpp

## Phase 4: User Story 2 - A transposing edit names notes outside the key (P1)

**Independent test**: a transpose of 1 semitone on C warns; on E it does not.

- [X] T005 [US2] One warning per transposing operation in src/cli/studio/studio_edit.cpp
- [ ] T006 [US2] Checks of FR-002, FR-003, FR-005 in tests/cli/studio/edit/test_mg2279_left_key.cpp

## Phase 5: Polish

- [ ] T007 Run the feature test, the motif tests and the studio edit tests

## Dependencies

T002 before T003 and T005; T007 last. US1 and US2 are independent after T002.

## Implementation strategy

MVP is US1; US2 follows with the same helper.

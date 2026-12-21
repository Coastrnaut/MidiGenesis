# Tasks: The architecture check finds indirect forbidden dependencies

**Input**: Design documents from `specs/2005-mg-2005-build-gate-and-release-system-guard-part-2/`

**Tests**: requested by the ledger acceptance (`governance.architecture_indirect`).

## Phase 1: Setup

- (none: the check exists)

## Phase 2: Foundational

- [X] T001 Read each file's includes once (name, line, quoted or angle) and resolve them to repository files in tools/repo_check/checks/architecture.cpp (folder of the file, include/, src/, then path end for quoted names)

## Phase 3: User Story 1 - A helper header cannot hide a forbidden include (P1)

**Goal**: FR-001, FR-002, FR-006. **Independent test**: planted trees with one helper, two helpers, a cycle, a clean helper.

- [X] T002 [US1] Add the planted cases for US1 to tools/repo_check/checks/architecture.cpp (one helper, chain of two in order, cycle passes, clean helper passes, helper named only in a comment passes, shared helper gives one finding)
- [X] T003 [US1] Add the breadth-first walk per include rule and the `ARCH ... through ...` line in tools/repo_check/checks/architecture.cpp

## Phase 4: User Story 2 - A helper target cannot hide a forbidden link (P2)

**Goal**: FR-003. **Independent test**: planted build files with helper, conditional link and alias.

- [X] T004 [US2] Add the planted cases for US2 and unwrap conditional link items and follow aliases in `linkEdges`, tools/repo_check/checks/architecture.cpp

## Phase 5: User Story 3 - An approved exception stays visible (P3)

**Goal**: FR-005. **Independent test**: planted approved file with a note; the same header through a helper elsewhere fails.

- [X] T005 [US3] Add the planted cases for US3 and the walk behind approved includes with `NOTE` lines in tools/repo_check/checks/architecture.cpp

## Phase 6: Polish

- [X] T006 Add `--indirect`, register governance.architecture_indirect in tests/repo_check/batches/mg-2005.cmake and list it in tests/gate_scope.cmake (FR-007)
- [X] T007 Update "How the rules are enforced" in docs/architecture/README.md
- [X] T008 Run the three architecture tests, the check of the present tree and docs.guide_developer_architecture; record violations and notes in quickstart.md (SC-001, SC-003, SC-004)
- [X] T009 Fail check: put the former behaviour back, see governance.architecture_indirect fail, restore, record in quickstart.md (SC-002)

## Dependencies

T001 -> T003 -> T005; T002 before T003; T004 independent of T003 in content, same file; T006 after T002..T005; T008 and T009 last.

## Parallel opportunities

T007 beside any code task.

## Implementation strategy

MVP is US1.

# Tasks: No include loop between the arrange and analysis modules

**Input**: design documents in `specs/2009-mg-2009-build-gate-and-release-system-persist-part-2/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

None: sources are collected by pattern.

## Phase 2: Foundational

- [X] T001 Create include/midigenesis/theory/register_window.h and src/theory/register_window.cpp with `RegisterBand`,
  `bandText`, `roleWindow` and `isPitchedTrack`, the bodies copied unchanged from src/arrange/register_planner.cpp (FR-002)

## Phase 3: User Story 1 - The two modules depend one way (P1)

**Independent test**: no arrange include under analysis; the edge table matches the tree.

- [X] T002 [US1] Include the theory header in src/analysis/findings.cpp and use the theory names (FR-001)
- [X] T003 [US1] Delete the analysis-to-arrange row and the loop mark of the arrange-to-analysis row in
  tests/governance/repo_structure/module-edges.tsv; the file counts are a measurement of an older base and stay (FR-004, FR-006)

## Phase 4: User Story 2 - Nothing else changes (P1)

**Independent test**: existing callers compile unedited; both names give the same windows.

- [X] T004 [US2] Replace the four declarations with using-declarations in include/midigenesis/arrange/register_planner.h and
  remove the bodies and the unused pitch-name helper from src/arrange/register_planner.cpp (FR-003, FR-005)
- [X] T005 [US2] Add to tests/core_standalone/register_planner_check.cpp: same type by both names, the documented window of
  every role, the empty text of an invalid band, drums and percussion not pitched (SC-004)

## Phase 5: Polish

- [X] T006 Compile `mg_core_tests` and the studio library with the changed files, warnings as errors (SC-003)
- [X] T007 Scan by `git grep` that no arrange include is left in src/analysis and include/midigenesis/analysis (SC-001)
- [x] T008 Run `core.register_planner` and `governance.r8_module_edges` (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001 first; T002 and T004 need T001; T003 needs T002; T005 needs T004; T006 to T008 last.

## Parallel example

T002 and T004 touch different files and can be done together after T001.

## Implementation strategy

One step: the moves and the table edit land in one commit, so the tree never holds two definitions.

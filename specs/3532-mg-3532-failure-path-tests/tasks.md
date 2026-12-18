# Tasks: Each failure, cancel and recovery path names its test (MG-3532)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/check-output.md, quickstart.md
**Tests**: docs.failure_paths is itself the test; its planted cases prove the refusals (FR-006).

## Phase 1: Setup

- [x] T001 Create tests/docs/failure_paths/ and list the source sections and test names per research.md "Sources of paths"

## Phase 2: User Story 1 - the table (P1)

**Independent test**: every studio, cli and tools path from the sources has one row; covered rows name tests and a guide heading; open rows say what is missing.

- [x] T002 [US1] Write tests/docs/failure_paths/failure-paths.tsv: header comment (scope, syntax rules "No `;`, `[` or `]` anywhere in the file"), header row `id area kind path tests guide status reason`, studio rows S-NN
- [x] T003 [US1] Add the song command-line rows C-NN and tool-server rows T-NN to tests/docs/failure_paths/failure-paths.tsv, including the open rows found in research.md

## Phase 3: User Story 2 - the check (P1)

**Independent test**: quickstart.md steps 2 and 3.

- [x] T004 [US2] Write tests/docs/failure_paths/failure_paths.cmake: registration (docs.failure_paths, LABELS docs, TIMEOUT 60) and, in script mode, the row checks of FR-004 and FR-005 against `ctest -N` of the build tree and the guide headings
- [x] T005 [US2] Add the six planted cases of SC-003 to tests/docs/failure_paths/failure_paths.cmake and print the contract's OK line only after all pass
- [x] T006 [US2] Include the script from tests/repo_check/CMakeLists.txt and add failure_paths to MG_GATE_DOCS in tests/gate_scope.cmake

## Phase 4: Polish

- [x] T007 Re-configure, build through the build token, run docs.failure_paths -V and build.tiers, then agent-ninja-product (tests/ and CMake files changed)
- [x] T008 Write the results into specs/3532-mg-3532-failure-path-tests/quickstart.md "## Result"

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008. US2 needs the table of US1 to run on.

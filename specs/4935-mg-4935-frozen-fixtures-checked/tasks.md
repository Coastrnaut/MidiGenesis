# Tasks: The frozen fixture files are checked in every gate (MG-4935)

**Input**: Design documents from `specs/4935-mg-4935-frozen-fixtures-checked/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/fixture-manifest-main.md

**Tests**: asked for by the feature itself.

## Phase 1: Setup

Nothing to set up.

## Phase 2: Foundational

Nothing shared.

## Phase 3: User Story 1 - A changed fixture file stops the gate (P1)

**Goal**: every gate compares the 74 files. **Independent test**: `backlog.mg_4935.ac01_frozen_fixtures_checked`.

- [ ] T001 [US1] Add the option `--main` as in the contract, in tools/repo_check/checks/fixture_manifest.cpp
- [ ] T002 [P] [US1] Write the test on the committed files, an untouched copy, four changed copies and the refused combination in tests/repo_check/mg_4935/frozen_fixtures.cmake, and register it in tests/repo_check/batches/mg-4935.cmake
- [ ] T003 [US1] Clean run in the shared build: the test passes, 7 of 7 cases, in at most 10 s (SC-001 to SC-004), with a named log
- [ ] T004 [US1] Red run 1, wrong hash ignored in tools/repo_check/checks/fixture_manifest.cpp: the case "one character of a song changed" is red, with a named log
- [ ] T005 [US1] Red run 2, the seal row opened with `--main` in tools/repo_check/checks/fixture_manifest.cpp: the case "untouched copy" is red, with a named log

## Phase 4: User Story 2 - The page beside the files tells the truth (P2)

**Goal**: the page names the test that runs. **Independent test**: the named test is listed by `ctest -N`.

- [ ] T006 [P] [US2] Name the test, and what it does not read, in tests/fixtures/r6/README.md

## Phase 5: Polish

- [ ] T007 Add the test's row to tests/governance/gate_core_step/core-step-dropped-tests.tsv in a separate last commit
- [ ] T008 The existing check without `--main`: its planted cases pass as before (FR-005), shown by the named log of a CI run, because those cases copy the seal file and are not run by the author

## Dependencies

T001 before T003 to T005; T002 before T003; T006 after T002. User Story 2 needs the test name only.

## Parallel example

T002 and T006 touch different files from T001.

## Implementation strategy

User Story 1 alone is the useful part; User Story 2 follows in the same commit range.

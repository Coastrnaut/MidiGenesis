# Tasks: Hashed research and evidence files keep their hash in a Windows checkout

**Input**: Design documents from `specs/2003-mg-2003-build-gate-and-release-system-create/`

**Tests**: requested by the ledger acceptance (`governance.hashed_files_lf`).

## Phase 1: Setup

- (none)

## Phase 2: Foundational

- (none)

## Phase 3: User Story 1 - A Windows checkout gives the recorded hash (P1)

**Goal**: FR-001..FR-004, FR-006. **Independent test**: the check on this repository and on the planted ones.

- [X] T001 [US1] Write tests/governance/hashed_files_lf.cmake: planted repository without the pin (refused), with the pin (passes), then the scope of this repository and the recorded hashes
- [X] T002 [US1] Register governance.hashed_files_lf in tests/governance/CMakeLists.txt when Git and a Git checkout are there; list it in tests/gate_scope.cmake (FR-007)
- [X] T003 [US1] Run the check before the pins and record the failure in quickstart.md (SC-003)
- [X] T004 [US1] Add the pins above the exact rules in .gitattributes

## Phase 4: User Story 2 - Nothing stored changes (P1)

**Goal**: FR-005. **Independent test**: the tree identifier before and after storing all files again.

- [X] T005 [US2] Store all tracked files again in a temporary index under the new .gitattributes, compare the tree identifiers and record them in quickstart.md (SC-002)

## Phase 5: Polish

- [X] T006 Renew the pinned files of the working folder, run governance.hashed_files_lf (SC-001), governance.frozen_files and the other governance tests (the batch gate runs the product guards); record the results in quickstart.md (SC-004)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.

## Parallel opportunities

None: one short chain.

## Implementation strategy

One increment.

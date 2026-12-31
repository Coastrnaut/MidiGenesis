# Tasks: A rejected proposal stays rejected at every door

**Input**: Design documents from `specs/4888-mg-4888-rejected-stays-rejected/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: asked for by the task: reject through each door, promote through each door.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.rejected_proposal_records no. 5776, backlog.mg_4888.* no. 2941 to 2946 and test_mg4888_rejected_everywhere no. 1977 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Name the command's rejection record in include/midigenesis/workspace/storage_budget.h and use that name in src/cli/studio/studio_proposal_records.h

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Let the promotion check and the list of rejected versions read both kinds in src/workspace/storage_budget.cpp (FR-002, FR-003, FR-005, FR-007)
- [x] T003 (gate 32; g34d) Read the older record in the rejection fold and give the record's text one builder in src/orchestration/candidates/candidate_rejection.cpp and its header (FR-001, FR-005)

## Phase 3: User Story 1 - Rejected on the command line, refused everywhere (P1)

**Goal**: no door promotes a rejected version. **Independent test**: `backlog.mg_4888.ac01_*`, `core.rejected_proposal_records`.

- [x] T004 (gate 32; g34d) [P] [US1] Check the records, the fold, damaged records and older songs in memory in tests/core_standalone/rejected_proposal_records_check.cpp, registered in tests/candidate_decisions.cmake
- [x] T005 (gate 32; g34d) [US1] Test reject by command, by an older record and in the window, then promotion in the window, by `studio branch promote`, `midigenesis_ws promote` and `song.promote`, on real song folders in tests/gui/test_mg4888_rejected_everywhere.cpp, registered in tests/qt/CMakeLists.txt (SC-001)
- [x] T006 (gate 32; g34d) [US1] Write both records in one transaction in src/cli/studio/studio_proposals.cpp (FR-001, SC-004)

## Phase 4: User Story 2 - The list tells the truth (P2)

**Goal**: both lists agree. **Independent test**: `backlog.mg_4888.ac02_rejected_in_window`.

- [x] T007 (gate 32; g34d) [US2] Read the window's rejection in `loadProposals` in src/cli/studio/studio_proposals.cpp (FR-004, SC-003)

## Phase 5: User Story 3 - A rejection can still be withdrawn (P2)

**Goal**: a withdrawn rejection stops nothing. **Independent test**: `backlog.mg_4888.ac03_withdrawn`.

- [x] T008 (gate 32; g34d) [US3] Read the withdrawal in `loadProposals` in src/cli/studio/studio_proposals.cpp and in `recordProposalAccepted` in src/gui/document.cpp (FR-004, FR-006, SC-002)
- [x] T009 (gate 32; g34d) [US3] Test withdraw, list and promote in tests/gui/test_mg4888_rejected_everywhere.cpp

## Phase 6: Polish

- [ ] T010 Write plants P1 to P3 as patch files outside the repository and show that each turns its test red
- [x] T011 (gate 32; g34d) Run the regression tests of quickstart.md and check that the feature makes no network call (FR-008)
- [x] T012 (gate 32; g34d) Bring the reason text of `proposals reject` in the generated parity files up to date in tests/cli/studio/parity/parity-map.json and tests/resources/generated/reference/cli/parity-report.md

## Dependencies

T001 → T002, T003 → T006 → T007 → T008. T004 needs T002 and T003; T005 needs T006; T009 needs T008. T010 and T011 need a build.

## Parallel example

T004 and T006 touch different files and can be written side by side.

## Implementation strategy

User Story 1 alone closes the loss of work; stories 2 and 3 follow in the same branch.

## Phase 7: Convergence

- [x] T013 (gate 32; g34d) Count a rejection with a damaged record as a rejection, without a reason, in src/orchestration/candidates/candidate_rejection.cpp and in `loadProposals` in src/cli/studio/studio_proposals.cpp per FR-009 (missing)
- [ ] T014 Test a damaged record of each kind at every door, in both lists and through the withdrawal in tests/core_standalone/rejected_proposal_records_check.cpp and tests/gui/test_mg4888_rejected_everywhere.cpp, with plant P4, per SC-005 (missing)

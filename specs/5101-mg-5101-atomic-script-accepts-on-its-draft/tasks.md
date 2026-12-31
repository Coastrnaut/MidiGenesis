# Tasks: An atomic script decides on proposals only when it has ended well

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/results.md, quickstart.md

**Tests**: asked for by SC-001 to SC-003.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_5101.failed_script_decides_nothing` and `backlog.mg_5101.committed_script_decides` in tests/cli/studio/reports/reports.cmake with tests/cli/studio/reports/atomic_decisions_check.cpp

## Phase 2: Foundational

- [ ] T002 Declare the script's decisions in src/cli/studio/studio_proposal_records.h and hand them from `execute()` to each line through src/cli/studio/studio_core.h and .cpp; null outside an atomic script (FR-007)

## Phase 3: User Story 1 - A failed script leaves the song alone (P1)

**Goal**: nothing in the main line and no decision after a failure. **Independent test**: the failing cases of T003.

- [ ] T003 [US1] Cases in tests/cli/studio/reports/atomic_decisions_check.cpp: accept then a failing line; reject then a failing line; the program ended at the script probe's "commit" point; main moved by another program before the commit; a target other than main. Compare main's version and `proposals list` before and after (FR-001, FR-004, FR-006)
- [ ] T004 [US1] Merge into the draft and look at the target in `cmdProposalsAccept`, src/cli/studio/studio_proposals.cpp (FR-001, FR-002, FR-006, FR-008)
- [ ] T005 [US1] Keep the decision of accept and reject in the list instead of recording it, src/cli/studio/studio_proposals.cpp (FR-003, FR-005)

## Phase 4: User Story 2 - A successful script commits everything at once (P1)

**Goal**: one new version with everything, and the decisions recorded. **Independent test**: the successful cases of T006. Needs phase 3.

- [ ] T006 [US2] Cases in tests/cli/studio/reports/atomic_decisions_check.cpp: accept then an edit; an edit then an accept against the draft's newest version; an old `--base` refused; a proposal decided twice; rejections only; a script that isn't atomic and a single accept as today (FR-002, FR-003, FR-005, FR-007)
- [ ] T007 [US2] Record the decisions after the commit and at an unchanged end, with a warning when a record fails, src/cli/studio/studio_proposals.cpp and src/cli/studio/studio_script.cpp (FR-003)

## Phase 5: Polish

- [ ] T008 Run the planted faults of quickstart.md, each red, then the tests of tests/cli/studio green
- [ ] T009 Renew the generated lists in a separate last commit when a check names them

## Dependencies

T001 and T002 first; T003 before T004 and T005; phase 3 before phase 4; T008 and T009 last. Everything shares two files, so nothing runs in parallel. The first useful step is phases 1 to 3 together with T007: without T007 an accept in a successful script would never be recorded, so the two stories are delivered together.

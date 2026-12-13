# Tasks: Remove the unused comparison mode in the CI evidence test (MG-3463)

**Input**: spec.md, plan.md, research.md

## Phase 1: Setup

- [ ] T001 Confirm with `git grep` that nothing passes `-DPARITY`, `-DPYTHON` or `-DPARITY_REPORT` to tests/ledger_cpp/ci_evidence.cmake

## Phase 2: User Story 1 - The test says only what it tests (P1)

**Goal**: the script holds the seven cases and nothing else. **Independent test**: the searches of quickstart.md.

- [ ] T002 [US1] In tests/ledger_cpp/ci_evidence.cmake remove the three options from the head, the comparison block, `_rows` and the report (FR-001, FR-004)
- [ ] T003 [US1] Read the remaining tests/ledger_cpp/ci_evidence.cmake: the seven `_mg_case` lines are unchanged and a failing case still reaches the final message (FR-002, FR-003)

## Phase 3: Polish

- [ ] T004 Confirm that tests/ledger_cpp/CMakeLists.txt is unchanged and that the search for `PARITY` in tests/ledger_cpp finds nothing (FR-005, SC-001, SC-003)
- [ ] T005 Run `governance.ci_evidence` _[run deferred to the final test run]_

**Order**: T001, T002, T003, T004; T005 in the full run. One file, nothing in parallel. The MVP is the whole feature.

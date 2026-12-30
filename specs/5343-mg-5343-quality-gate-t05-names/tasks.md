---
description: "Task list for MG-5343: criterion T05 of the release quality report names only tests that exist"
---

# Tasks: Criterion T05 of the release quality report names only tests that exist

**Input**: `specs/5343-mg-5343-quality-gate-t05-names/` (spec.md, plan.md, research.md, data-model.md, quickstart.md)

**Tests**: required and first. The commit with the tests stands before the commit with the repair.

**Boxes**: this branch does not build. A box is ticked only from a build or test log, with its path (tick rule of 2026-12-26).

## Phase 1: User Story 1 - a good test run meets T05 (P1)

**Goal**: FR-001, FR-002, FR-004, FR-006. **Independent test**: `governance.quality_gate_negative` and the self-test shards

- [ ] T001 [US1] Test first, in `tools/repo_check/checks/quality_gate.cpp`: the negative suite's case `t05_names_registered_tests`; the self-test expects 23 recorded tests and T05 met with 3 of 3 (SC-001)
- [ ] T002 [US1] In `tools/repo_check/checks/quality_gate.cpp`, T05 names the three registered tests and has the new title
- [ ] T003 [US1] The entry T05 in `docs/lab/engineering/release/quality-gate.json` and `docs/lab/engineering/release/quality-gate.md`

## Phase 2: User Story 2 - a missing or failed test still fails T05 (P1)

**Goal**: FR-003, FR-005. **Independent test**: the same

- [ ] T004 [US2] In `tools/repo_check/checks/quality_gate.cpp`: the self-test's run without `governance.threat_model`, and the negative suite's case `t05_test_missing` (SC-002); both are green before and after the repair

## Phase 3: Polish

- [ ] T005 Build and run the tests of quickstart.md: red on the test commit, green at the tip (SC-003, SC-004). Whoever builds the branch does this

## Dependencies

T001 and T004 (one file, one commit) → T002 and T003 (one commit) → T005.

## Implementation strategy

Both stories are delivered together.

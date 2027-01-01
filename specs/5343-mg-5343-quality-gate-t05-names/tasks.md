---
description: "Task list for MG-5343: criterion T05 of the release quality report names only tests that exist"
---

# Tasks: Criterion T05 of the release quality report names only tests that exist

**Input**: `specs/5343-mg-5343-quality-gate-t05-names/` (spec.md, plan.md, research.md, data-model.md, quickstart.md)

**Tests**: required and first. The commit with the tests stands before the commit with the repair.

**Boxes**: this branch does not build. A box is ticked only from a build or test log, with its path (tick rule of 2026-12-26).

## Phase 1: User Story 1 - a good test run meets T05 (P1)

**Goal**: FR-001, FR-002, FR-004, FR-006. **Independent test**: `governance.quality_gate_negative` and the self-test shards

- [x] T001 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with amendment 001 (four tests, not three); gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.quality_gate no. 3729, governance.quality_gate_negative no. 3730 Passed) Test first, in `tools/repo_check/checks/quality_gate.cpp`: the negative suite's case `t05_names_registered_tests`; the self-test expects 23 recorded tests and T05 met with 3 of 3 (SC-001)
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with amendment 001 (four tests, not three); gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.quality_gate no. 3729, governance.quality_gate_negative no. 3730 Passed) In `tools/repo_check/checks/quality_gate.cpp`, T05 names the three registered tests and has the new title
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with amendment 001 (four tests, not three); gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.quality_gate no. 3729, governance.quality_gate_negative no. 3730 Passed) The entry T05 in `docs/lab/engineering/release/quality-gate.json` and `docs/lab/engineering/release/quality-gate.md`

## Phase 2: User Story 2 - a missing or failed test still fails T05 (P1)

**Goal**: FR-003, FR-005. **Independent test**: the same

- [x] T004 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with amendment 001; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.quality_gate no. 3729, governance.quality_gate_negative no. 3730 Passed) In `tools/repo_check/checks/quality_gate.cpp`: the self-test's run without `governance.threat_model`, and the negative suite's case `t05_test_missing` (SC-002); both are green before and after the repair

## Phase 3: Polish

- [x] T005 (red at the test commit feb33725d3: C:/GIT/MidiGenesis-tmp/closeout/red-MG-5343-feb33725d3.log, sha256 8ad5aad660: governance.quality_gate_negative Failed at t05_names_registered_tests; green in gate 37, run 20261231T091106Z at 68740bde79, C:/GIT/MidiGenesis-tmp/evidence-backup-g37/test-product.log, sha256 78a706ac24: governance.quality_gate no. 3741, governance.quality_gate_negative no. 3742 Passed; NOT shown red: the self-test shard that the quickstart also promises (`run/report-shape`, `run/t05-met`) and the changed self-test of amendment 001; both only green, in linux-ci run 52946003357 at 9106d3ae71: governance.r6_repo_check_helpers no. 3567, repo_check_helpers_shard2 no. 3568, shard3 no. 3569; ticked with this note on the lead's word of 2026-12-31; independent reader: met for the feature's own commit, with this note, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-5343, sha256 7a7634b9c5, read at 8bac560fe5) Build and run the tests of quickstart.md: red on the test commit, green at the tip (SC-003, SC-004). Whoever builds the branch does this

## Dependencies

T001 and T004 (one file, one commit) → T002 and T003 (one commit) → T005.

## Implementation strategy

Both stories are delivered together.

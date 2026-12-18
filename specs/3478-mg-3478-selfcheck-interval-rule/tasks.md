# Tasks: The result check wants an interval only where one exists

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [contracts/results-complete.md](contracts/results-complete.md)

## Phase 1: Setup

- [X] T001 Record the "before" `results_complete` verdict of each of the 48 stored offline self-check records and the
  sha256 of every file in those run folders into specs/3478-mg-3478-selfcheck-interval-rule/evidence/stored-verdicts.md

## Phase 2: User Story 1 - A verification entry passes the post-run check (P1)

**Independent test**: `ctest --preset agent-ninja-release -R "^evidence\.r7_selfcheck$"`

- [X] T002 [US1] In tools/evidence/selfcheck.cpp `results_complete`, after the not_run/not_estimable rule, treat a
  result whose `weight` is exactly "census", "check" or "by_construction" as complete; any other or absent weight
  keeps the interval and MDE demands with the unchanged messages (contract rules 5-7)
- [X] T003 [US1] In tests/evidence/registry/oracle.py, make the planted "result without MDE" case set `weight` to
  "contrast" before removing `primary.mde`, so the frozen oracle and mg_evidence still agree (research R3)
- [X] T004 [US1] In tests/evidence/registry/selfcheck.cmake, add C++-only cases on a copy of the real E35 fixture with
  outcome "support" and a primary without interval and MDE: weights census, check and by_construction pass
  `results_complete`; weight contrast and no weight fail with "E35: result without interval"; a contrast result with
  an interval and no MDE fails with "E35: result without MDE"
- [X] T005 [US1] Build through the build token and run `evidence.r7_selfcheck` and the product guards
  (`ctest --preset agent-ninja-product`, tests/ changed)

## Phase 3: User Story 2 - Stored verdicts are shown, not rewritten (P2)

- [X] T006 [US2] Run a copied-out new mg_evidence `selfcheck --phase post` on a temporary copy of each stored run
  folder, add the "after" column to evidence/stored-verdicts.md, and re-hash the stored folders (SC-002, SC-003)

## Phase 4: Polish

- [X] T007 Add MG-3478 to C:/GIT/MidiGenesis-tmp/f-programme/record-pm.md with the regex `^evidence\.r7_selfcheck$`
  checked by `ctest -N`

## Dependencies

T001 before T002 (before verdicts from the stored records need no binary, but are taken first). T002-T004 then T005.
T006 needs T005's binary. T007 last.

## Run record (2026-12-18, slot-4)

- Targeted: `evidence.r7_selfcheck`, `test_real_validation_role_outcomes`, `oracle.q11_planted`: 3 of 3 passed.
- Product guards (`ctest --preset agent-ninja-product`): 2393 of 2394 passed. The one failure, `governance.interface_index`,
  reports 3 stale index rows (cli `midigenesis chart-write`, schemas `mg.cli_usage_reading/1` and `mg.factory.ask/1`).
  This branch touches none of them, so the stale rows come from base 6e8dba723.

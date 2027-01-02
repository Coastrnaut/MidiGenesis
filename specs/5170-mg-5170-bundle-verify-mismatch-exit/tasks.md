# Tasks: A failed bundle check ends with a failing exit code (MG-5170)

**Input**: [spec.md](spec.md), [plan.md](plan.md). Boxes are open for the independent reader; the log is that of the first
gate that holds this commit.
Ticked from the reader's report closeout/reads-g45-b.md (sha256 0c15fccb3a), which names the logs of candidate 45.

## User Story 1

- [x] T001 [US1] The bundle check ends with 5 on a mismatch: `tools/evidence/bundle_commands.cpp`; `tests/r6/pipeline/bundle/bundle_verify.cpp`. Test `governance.r6_bundle_verify`.
- [x] T002 [US1] The comparisons with the frozen program name this one difference: `tests/evidence/bundle/oracle.py`; the intact bundles of the other comparison stay at 0. Tests `evidence.r7_bundle`, `research.r7_evidence_slim`.

## User Story 2

- [x] T003 [US2] The release check ends with 5 on a defect: `tools/evidence/release.cpp`; `tests/r6/release/release.cpp`, `tests/r6/r7/repro_harness.cpp`, `tests/evidence/run_all_skips/run_all_skips.cpp`. Tests `evidence.r7_release`, `evidence.run_all_*`.
- [x] T004 [US2] The table of exit codes names the change: `docs/lab/engineering/rounds/round7/equivalence/evidence-slim.md`.

## Dependencies

None outside the order of the list.

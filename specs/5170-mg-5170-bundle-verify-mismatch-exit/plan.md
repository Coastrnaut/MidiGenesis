# Implementation Plan: A failed bundle check ends with a failing exit code (MG-5170)

**Branch**: `feat/small-3-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

`bundle verify` and `release check` end with exit code 5 when their record names a difference. The record is unchanged. The
history check (`tools/evidence/history.cpp`) already does the same. The release check is MG-4993.

## Technical Context

C++ command line program `mg_evidence`. No stored song data and no risk area, so there is no research.md, data-model.md or contracts folder.

## Constitution Check

V (honest verification): no build or test has run yet; the log of the first green run is named when it exists. All other
principles: untouched. Pass.

## What proves each requirement

Code: `bundleVerifyCommand` in `tools/evidence/bundle_commands.cpp`, `releaseCommand` in `tools/evidence/release.cpp`.

| Requirement | Test | Where |
|---|---|---|
| FR-001 | `governance.r6_bundle_verify` | `tests/r6/pipeline/bundle/bundle_verify.cpp`: every planted mismatch is expected with exit code 5 and its named entry |
| FR-001, FR-003 | `evidence.r7_bundle`, `research.r7_evidence_slim` | `tests/evidence/bundle/oracle.py`: text equal to the frozen Python program; exit 0 there, 5 here, named as a declared difference. The bundles of `research.r7_evidence_slim` are intact in themselves (`verify-byte` too), so it expects 0 on both sides, unchanged |
| FR-002, FR-003 | `evidence.r7_release` | `tests/r6/r7/repro_harness.cpp`: each planted defect gives the same text as the frozen program, exit 0 there and 5 here |
| FR-002 | `evidence.run_all_skips` family | `tests/evidence/run_all_skips/run_all_skips.cpp`: a release made from a development run has defects, exit code 5 |
| FR-004 | all of the above | the intact bundle and the intact release are expected with 0 |

Not covered: `bundle compare` and the lineage check still end with 0 on a difference.
`tests/r6/release/release.cpp` is changed too, so that it stays true, but no CMake file registers it: it is not run.

## Project Structure

`specs/5170-mg-5170-bundle-verify-mismatch-exit/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
Changed: the two sources, the test files above (not those of `research.r7_evidence_slim`), `docs/lab/engineering/rounds/round7/equivalence/evidence-slim.md`.

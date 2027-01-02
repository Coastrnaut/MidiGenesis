# Implementation Plan: The theory-checker analysis counts planted negatives (MG-4624)

**Branch**: `feat/small-3-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

The run folder's step list may name `analysis_version`. Without it, or with 1, the analysis is the recorded one. With 2 it
looks for the word the labels carry, "hard_negative". New runs name 2.

## Technical Context

C++ command line program `mg_evidence`, one short Python step list. No stored song data and no risk area, so there is no research.md, data-model.md or contracts folder.

## Constitution Check

V (honest verification): no build or test has run yet; the log of the first green run is named when it exists. All other
principles: untouched. Pass.

## What proves each requirement

Code: `analysisVersion`, `analyze` and `tally` in `tools/evidence/entries/e51.cpp`; `ANALYSIS_VERSION` in
`scripts/experiments/e51/analysis.py`.

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-003 | `research.r6_e51` | `versionBlock` in `tests/r6/e51/test_e51.cpp`, E51-V03 and V04: 12 near misses for each of nine rules, no false alarm by a perfect checker, the version in the result |
| FR-002 | `research.r6_e51` | E51-V01 and V02: no version and version 1 give the same result, 0 near misses, no version named |
| FR-002 | `research.r7_equiv_e51` | `tests/evidence/entries/m4/equiv_m4.py`: version 1 against the frozen Python analysis |
| FR-004 | `research.r6_e51` | E51-V05: version 3 is refused with exit code 5 |
| FR-005 | `research.r6_e51` | E51-B8: the fingerprint of `scripts/experiments/frozen.json`; for the recorded results: the diff of this feature |

Not covered: No run was made again, and the sealed passages were not read. The older equivalence test and the real-program run are
only built where Python and the studio program exist.

## Project Structure

`specs/4624-mg-4624-e51-analysis-counts-hard-negatives/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
Changed: the two sources and two tests above, a note in
`docs/lab/engineering/rounds/round7/equivalence/e51.md`.

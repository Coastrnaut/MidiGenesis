# Implementation Plan: The recheck of a song index names every changed file (MG-1766)

**Branch**: `feat/small-3-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

The check is on main (MG-1506). Its test used one changed file and a list without sizes; this feature adds the list with
sizes and two files changed to an equal size.

## Technical Context

CMake test script with the `mg_evidence` program. No stored song data and no risk area, so there is no research.md, data-model.md or contracts folder.

## Constitution Check

V (honest verification): no build or test has run yet; the log of the first green run is named when it exists. All other
principles: untouched. Pass.

## What proves each requirement

Code: `kit verify --index` in `tools/evidence/kit/` (unchanged).

| Requirement | Test | Where |
|---|---|---|
| FR-001 | `evidence.kit_records_sha256sums` | `tests/evidence/kit/records.cmake`, mode sha256sums: one.txt and three.txt are changed, their sizes are compared with the listed ones first |
| FR-002 | same | the message is exactly "2 finding(s): sha256_mismatch one.txt; sha256_mismatch three.txt" |
| FR-003 | same | exit code 5 with `evidence.kit.verify`; the clean folder ends with 0 first |

Not covered: Short text files stand for songs; the check compares bytes only.

## Project Structure

`specs/1766-mg-1766-experiment-runner-mg-evidence-operator-create-part-3/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
Changed: `tests/evidence/kit/records.cmake`.

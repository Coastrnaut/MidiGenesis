# Implementation Plan: A trumpet lead is checked against the trumpet's range (MG-2007)

**Branch**: `feat/small-3-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

The range by instrument is on main (MG-3722). Only the trumpet in the lead role had no test; this feature adds it.

## Technical Context

Qt-free C++ core; a test only. No stored song data and no risk area, so there is no research.md, data-model.md or contracts folder.

## Constitution Check

V (honest verification): no build or test has run yet; the log of the first green run is named when it exists. All other
principles: untouched. Pass.

## What proves each requirement

Code: `case 56: case 59: return bounded("brass", 54, 82)` in `src/analysis/v4_target_faults.cpp` (unchanged).

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-003 | `analysis.range_bounds_program` | `rangeBoundsCase` in `tests/analysis/v4_target_check.cpp`: note 90 is allowed for a lead with synth program 81 and not for a lead with trumpet program 56 |
| FR-002 | `analysis.range_bounds_program` | same case: 54 and 82 allowed, 53 and 83 not, 90 counted as exactly one range fault |

Not covered: The other brass program of the same line (59, muted trumpet) is not tried in the lead role.

## Project Structure

`specs/2007-mg-2007-build-gate-and-release-system-guard-part-4/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
Changed: `tests/analysis/v4_target_check.cpp`.

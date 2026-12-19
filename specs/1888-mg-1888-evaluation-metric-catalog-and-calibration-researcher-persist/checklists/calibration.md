# Calibration Requirements Quality Checklist: MG-1888

**Purpose**: Validate requirements for the richer set, the degenerate flag and reader scope
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met.

## Requirement Completeness

- [x] CHK001 - Are the dimensions the derived variants vary listed? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the split of a derived variant defined? [Completeness, Clarifications, §FR-001]
- [x] CHK003 - Are the readers that move to the richer set, and those that stay, named? [Completeness, Spec §FR-002, §FR-005]

## Requirement Clarity

- [x] CHK004 - Is "degenerate band" defined with a measurable rule? [Clarity, Spec §FR-004]
- [x] CHK005 - Is "fewer degenerate bands" defined per style against a stated baseline? [Clarity, Spec §FR-003, Assumptions]

## Requirement Consistency

- [x] CHK006 - Are the acceptance's counts consistent with comparing against the original set at test time? [Consistency, Assumptions]
- [x] CHK007 - Does the plan's reader scope match FR-005 (original set readers unchanged)? [Consistency, plan.md]

## Acceptance Criteria Quality

- [x] CHK008 - Does the check's failure condition match the acceptance (unflagged degenerate band, not any degenerate band)? [Measurability, Spec §FR-006]
- [x] CHK009 - Is the byte-identity of the original set measurable? [Measurability, Spec §SC-003]

## Edge Cases and Boundaries

- [x] CHK010 - Are constant-by-construction and insufficient metrics distinguished? [Edge Case]
- [x] CHK011 - Is the CHART / metric-value boundary stated? [Edge Case, Spec §FR-005]
- [x] CHK012 - Is the material's provenance (synthetic, no corpus) stated for the derived variants? [Assumption, Spec §FR-001]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

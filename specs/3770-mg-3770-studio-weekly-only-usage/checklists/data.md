# usage.json Compatibility Checklist: Studio weekly-only usage (MG-3770)

**Purpose**: Unit tests for the requirements on usage.json compatibility (old form, weekly-only form, reader, guard)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are both forms of usage.json (with and without a five-hour figure) specified field by field? [Completeness, Spec §Key Entities, data-model.md]
- [x] CHK002 - Is the runner's reading of each form specified, including the invalid null-without-flag case? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK003 - Is the source field's value for the view's readings stated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "unchanged byte for byte" tied to a concrete list of fields and the absence of five_hour_reported? [Clarity, Spec §FR-002]
- [x] CHK005 - Is it explicit which guard rules apply to a weekly-only reading (weekly stop yes, five-hour pause no)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Is the weekly-only form consistent with MG-3769's attempt-record and reader representation (null plus five_hour_reported false)? [Consistency, Spec §Background, research.md R2]
- [x] CHK007 - Is the typed `factory usage` command's behaviour stated so it does not conflict with the new form? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK008 - Are AC-1..AC-3 each measurable with a named file field or diagnostic code? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK009 - Are the 79% weekly stop and an out-of-range weekly figure covered for weekly-only readings? [Coverage, Spec §US2, §Edge Cases]

## Dependencies & Assumptions

- [x] CHK010 - Is the dependency on MG-3769's in-memory weekly-only reading (five-hour 0, not reported) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

# Report Requirements Quality Checklist: Memory growth and withheld claim (MG-2561)

**Purpose**: Unit tests for the requirements of the growth record, the claim rules, report versioning and test boundedness
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all fields of the growth record listed, including how totals and per-edit growth are derived? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is the edit applied at each step specified exactly enough to predict the final song? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the claim's allowed statuses and the content of a withheld reason specified? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is every refusal the report check makes for current-format reports enumerated? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "memory" defined as current resident and private bytes (not peak)? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is the rounding of the per-edit figure stated so a checker can compare it? [Clarity, Gap]
- [ ] CHK007 - Is "loaded host" tied to the existing threshold and stored figures? [Clarity, Spec §Edge Cases]
- [ ] CHK008 - Are "many edits" and the sampling step quantified with defaults and valid ranges? [Clarity, Spec §FR-002, §FR-002a]

## Requirement Consistency

- [ ] CHK009 - Is the versioning rule (old reports keep old rules) consistent between FR-001, Edge Cases and SC-004? [Consistency]
- [ ] CHK010 - Is the absence of latency percentiles for the growth journey consistent with the check rules? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK011 - Does each planted refusal case have a stated expected error? [Measurability, Spec §SC-003]
- [ ] CHK012 - Is the sample count formula stated as a measurable criterion? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Is a failed edit or save during the growth journey addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is negative growth (memory trimmed) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the use of a withheld report as a recorded baseline addressed? [Coverage, Spec §US2]

## Non-Functional

- [ ] CHK016 - Is the 60-second bound and the no-timing-assertion rule stated for the tests? [Non-Functional, Spec §FR-007]
- [ ] CHK017 - Are the offline and synthetic-song constraints stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

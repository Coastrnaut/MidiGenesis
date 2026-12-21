# Fields Checklist: Album slot fields

**Purpose**: Quality of the requirements for the six fields, their check and old albums
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written. It does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are the allowed values of all six fields listed? [Completeness, Spec §FR-002 table]
- [x] CHK002 Is a rule given for each field that decides pass or fail? [Completeness, Spec §FR-003 table]
- [x] CHK003 Is it stated what happens to the whole check when a field fails or is not measured? [Completeness, Spec §FR-004]
- [x] CHK004 Is it stated where the fields are written and where the report is read? [Completeness, Spec §Assumptions, Clarifications]

## Requirement Clarity

- [x] CHK005 Is brightness defined with numbers and with its limits as a measure? [Clarity, Spec §Assumptions]
- [x] CHK006 Does each transform name have a plain meaning? [Clarity, Spec §Requirements]
- [x] CHK007 Is it clear whether another accepted name of a form template may be written? [Ambiguity, Spec §FR-002, data-model]

## Requirement Consistency

- [x] CHK008 Do spec, data model and contract use the same field and outcome names? [Consistency]
- [x] CHK009 Is "slot" used in one meaning, and is its move with the song explained? [Consistency, Spec §FR-006, Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK010 Are the cases listed in which a song exists but a field cannot be measured? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is a later change of the album that breaks a stated field covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are old albums covered for storing and for checking? [Coverage, Spec §FR-005]

## Acceptance Criteria, Dependencies

- [x] CHK013 Is there a measurable criterion for the planted fault? [Measurability, Spec §SC-004]
- [x] CHK014 Is it stated that generating a song from the fields is not included? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21: CHK007 was not met; the spec now says that only the main name of a template is taken. All other items were met.

# Sources Checklist: MG-3385 Explicit metre or length overrides a preset default

**Purpose**: Requirements quality for control sources, word lengths and preset precedence
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are the three sources (explicit, inherited, default) defined for both controls? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK002 - Is the full list of number words, and the joining forms (space, hyphen), written out? [Completeness, Spec Edge Cases, §FR-003]
- [x] CHK003 - Are the columns and item forms of the sources line specified, including "none" and option-set items? [Completeness, Spec §FR-006, contracts/sources.md]

## Requirement Clarity

- [x] CHK004 - Is it stated which length wins when digits and words both appear? [Clarity, Spec Edge Cases]
- [x] CHK005 - Is the preset-chosen-by-hand precedence stated for metre and for length, with how the length is kept? [Clarity, Spec §FR-005, Clarifications]

## Scenario Coverage

- [x] CHK006 - Are the three draft fixtures and their failing fixtures each a scenario? [Coverage, Spec US1-US3]
- [x] CHK007 - Is the no-metre, no-genre-word case (default) covered? [Coverage, Spec US2]
- [x] CHK008 - Is an option-set control (--meter, --bars, --duration) covered? [Edge Case, Spec Edge Cases]

## Consistency and Constraints

- [x] CHK009 - Is replay of stored requests and briefs required to be byte-identical, with the marker that separates new briefs named? [Consistency, Spec §FR-007, plan.md]
- [x] CHK010 - Are the saved field's validation errors and the "absent loads as before" rule stated? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK011 - Is the effect on existing printed lines and tests stated (only the waltz-word line changes)? [Assumption, Spec §FR-004, SC-003]

## Notes

- `/speckit-implement` reads this state; it does not change markers.

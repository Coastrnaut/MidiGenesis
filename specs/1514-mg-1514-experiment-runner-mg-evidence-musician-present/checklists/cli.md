# Requirements review checklist: CLI contract, refusals, privacy and testability (MG-1514)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-18

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement quality

- [x] CHK001 - Are "authored" and "engine" defined for every kind of built note (written, take, derived, layer)? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the note identity used for deltas specified field by field? [Clarity, Spec §FR-004]
- [x] CHK003 - Is section matching between versions defined for repeated section names? [Edge Case, Spec §Edge Cases]
- [x] CHK004 - Is the behaviour defined when the earlier chart cannot be built? [Exception Flow, Gap]
- [x] CHK005 - Is the vocabulary of unknowns closed and each unknown defined? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK006 - Do the source labels and the two counts agree (counts add up to the section's notes)? [Consistency, Spec §FR-003, SC-001]
- [x] CHK007 - Is the dialect input required and its values listed? [Completeness, Spec §FR-001]
- [x] CHK008 - Are read-only and offline requirements stated? [Non-Functional, Spec §FR-006]
- [x] CHK009 - Are the success criteria measurable on the planted chart? [Measurability, Spec §SC-001..002]

## Notes

- `/speckit-implement` reads this state; it does not change the markers.

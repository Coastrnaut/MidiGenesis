# Change Walk Requirements Quality Checklist: MG-2498

**Purpose**: Unit tests for the requirements of walking and accepting a proposal's changes one by one
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the step order fully defined, including ties at the same bar and beat? [Completeness, Spec §FR-001, §Edge Cases]
- [x] CHK002 - Is the content of each step (label, cue, place) specified? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the cursor moves (next undecided, previous) specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the counts shown named (accepted, rejected, undecided)? [Completeness, Spec §FR-003]
- [x] CHK005 - Is every refusal of apply named with its code? [Completeness, Spec §FR-006]
- [x] CHK006 - Is the full-approval case defined as the existing approval? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK007 - Is the label of the applied version given exactly? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "the branch moved" defined? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the target branch of the apply defined? [Clarity, Spec §Clarifications]
- [x] CHK010 - Is a changed note with several changed fields defined as one step? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK011 - Do the refusals in User Story 2 match FR-006? [Consistency]
- [x] CHK012 - Is "the walk is not stored" consistent with FR-004's one written version? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK013 - Is the fixture outcome measurable note for note (3 of 5 accepted)? [Measurability, Spec §SC-001]
- [x] CHK014 - Is "nothing written" measurable for every refusal? [Measurability, Spec §SC-002]
- [x] CHK015 - Is the planted fault defined so its catch can be measured? [Measurability, Spec §SC-004]

## Non-Functional, Control and Scope

- [x] CHK016 - Is it stated that only the person applies and the proposal never changes? [Control, Spec §FR-006, §FR-007]
- [x] CHK017 - Are locks covered by the revalidation and service refusal? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Are the GUI, keyboard, workbench and command-line parts named as splits or as belonging to other features? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.

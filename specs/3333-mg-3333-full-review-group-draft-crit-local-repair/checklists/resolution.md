# Requirements Quality Checklist: round resolution (MG-3333)

**Purpose**: Validate that the requirements for counting a finding as resolved are complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are both versions a round is compared on (before and after) defined for the first and later kept rounds? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is every reason a finding is not counted resolved listed, with its order? [Completeness, Spec §FR-005]
- [ ] CHK003 - Is the count each list contributes to the counts text specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 - Is "in the cited bars" defined by onset bar and by which version holds the note? [Clarity, Spec §FR-003, Assumptions]
- [ ] CHK005 - Is "as requested" defined measurably? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is the track filter stated for track and non-track findings? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [ ] CHK007 - Do the clarifications (several rounds per citation, wording) agree with FR-005 and the edge cases? [Consistency]
- [ ] CHK008 - Is the still-measured case left unchanged consistently across scope, edge cases and FRs? [Consistency]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are rounds without a stored version and unreadable versions covered? [Exception Flow, Spec §US1-4]
- [ ] CHK010 - Are plan-only changes and notes moved across the bar boundary covered? [Edge Case]

## Non-Functional and Accessibility

- [ ] CHK011 - Are read-only and offline rules stated? [Privacy, Spec §FR-008]
- [ ] CHK012 - Is the panel presentation of not-resolved entries stated with its accessible text and keyboard route? [Accessibility, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK013 - Do the success criteria require one planted round per reason? [Measurability, Spec §SC-002]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.

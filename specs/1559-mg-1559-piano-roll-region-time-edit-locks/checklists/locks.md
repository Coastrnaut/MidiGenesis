# Lock Semantics Requirements Checklist: Time locks and edit locks

**Purpose**: Unit tests for the requirements of MG-1559 (lock semantics, refusals, compatibility)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the note attributes protected by a time lock listed exhaustively? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the note attributes protected by an edit lock listed exhaustively? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are additions and deletions of notes addressed for both kinds? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK004 - Is the content of a refusal message specified (id, kind, reason)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "move" defined so that pitch drags are classified unambiguously? [Clarity, Assumptions, Clarifications]
- [ ] CHK006 - Is it defined which notes an edit lock considers when a note leaves or enters the range? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is "sounds in the range" defined (zero-length notes, range end exclusive)? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK008 - Is AC-7 (move out refused) consistent with the time-lock rule and not applied to edit locks? [Consistency, Spec §US1, §US2]
- [ ] CHK009 - Are the edge cases consistent with FR-002/FR-003 (move into a time-locked region refused, into an edit-locked region accepted)? [Consistency]
- [ ] CHK010 - Is the statement that other paths treat the new kinds as full note locks consistent with FR-007? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 - Are SC-001's refused/accepted operation classes enumerated so they can be counted? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is "identical stored bytes" in SC-003 checkable against a named reference? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Is a request for a time/edit lock on chords or controller events covered with a defined refusal? [Edge Case, Spec §FR-005]
- [ ] CHK014 - Are tracks not covered by the lock addressed (changes there always accepted)? [Coverage, Gap]
- [ ] CHK015 - Is the behaviour for an unreadable stored lock unchanged and stated? [Edge Case, Gap]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 - Is it stated that the Song Workspace Service contracts do not change? [Dependency, Assumptions]
- [ ] CHK017 - Is the rule that only the person may add or remove these locks stated? [Security, Spec §FR-007]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.

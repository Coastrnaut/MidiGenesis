# Requirements Quality Checklist: MG-2287 melody conflict set and tied repeat pattern

**Purpose**: Unit tests for the requirements of the conflict report, repeat pattern and refusal text
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it is not an implementation status.

## Requirement Completeness

- [x] CHK001 Are all five constraint names and their loosened forms listed? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Are the three report statuses defined, including the budget case? [Completeness, Spec §Edge Cases]
- [x] CHK003 Are the three refusal endings stated verbatim? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Is "minimal" defined (no named constraint can be dropped) and distinguished from "smallest"? [Clarity, Spec §Clarifications]
- [x] CHK005 Is the tie merge rule (start, pitch, velocity, end) stated? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "satisfiable" tied to the exact check, not the beam? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Do US3 and FR-004 agree on the "a line exists" case? [Consistency]
- [x] CHK008 Does FR-005 (byte-identical defaults) agree with the only-message change in FR-004? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK009 Are invalid repeat entries (self, later, out of range, too long) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK010 Is the feasible request case of the report covered? [Coverage, Spec §US1]
- [x] CHK011 Is the no-pattern seed-equality case covered? [Coverage, Spec §US2]

## Non-Functional and Dependencies

- [x] CHK012 Is the search budget quantified? [Non-Functional, Spec §Assumptions]
- [x] CHK013 Is it stated that MGL syntax for the pattern is out of scope? [Dependency, Spec §Assumptions]
- [x] CHK014 Can each success criterion be checked by named tests or plants? [Measurability, Spec §SC-001..003]

## Notes

- `/speckit-implement` reads this checklist's state; it does not change the markers.

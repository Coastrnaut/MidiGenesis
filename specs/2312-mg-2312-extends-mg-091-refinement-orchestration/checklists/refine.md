# Refinement Trace and Rules Requirements Quality Checklist: MG-2312

**Purpose**: Unit tests for the requirements of the refinement trace and rule contracts
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all fields of a trace entry listed? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the note-matching rule for added, removed and changed stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Is it stated when a trace entry is written and that the first batch is excluded? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are the parts of a rule contract listed? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the check, repair, re-check order stated, with one repair per song? [Completeness, Spec §FR-005, §Edge Cases]
- [x] CHK006 - Are the report counters and the final-best flag specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK007 - Is "kept out of selection" defined precisely? [Clarity, Spec §Clarifications, §FR-006]
- [x] CHK008 - Is the logged counterexample wording given? [Clarity, Spec §US2 AS3]
- [x] CHK009 - Is "verified" defined by which songs are checked? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 - Are determinism statements consistent between FR-003, FR-008 and SC-002? [Consistency]
- [x] CHK011 - Is the crossover renumbering note consistent with the delta rule? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is the independent diff named as the oracle for trace counts? [Measurability, Spec §SC-001]
- [x] CHK013 - Are the planted faults defined for both acceptance criteria? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK014 - Are the no-improvement and all-songs-fail cases covered? [Coverage, Spec §US1 AS4, §US2 AS5]

## Scope and Assumptions

- [x] CHK015 - Is the absence of a command-line or tool surface stated with the proposed split? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is it stated that rules come from the caller and no rule library is in scope? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.

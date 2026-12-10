# Requirements Quality Checklist: stats oracle coverage and disposition (MG-1083e)

**Purpose**: Unit tests for the requirements of the coverage check and the disposition record
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all defect kinds the coverage check reports named in the spec, consistent with the data model and contract? [Consistency, Spec §FR-004, data-model.md]
- [ ] CHK002 - Is the set of files whose calls are counted stated exactly (the eight test files, helpers excluded)? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the source of the parity method names named as a committed file? [Completeness, Spec §Assumptions]
- [ ] CHK004 - Are the routes of the disposition record defined with a rule for which route applies to which subject? [Clarity, Spec §FR-001..002]

## Requirement Clarity

- [ ] CHK005 - Is "stats.py function" defined so a reviewer can decide membership without running code? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "assertion site" defined with a counting rule? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "every method covered" defined (which universe of methods, and the yes/no output)? [Ambiguity, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK008 - Does each user story have Given/When/Then scenarios with a measurable outcome? [Acceptance Criteria, Spec §US1..US3]
- [ ] CHK009 - Are the success criteria countable (percentages, defect counts) and tied to named CTest names? [Measurability, Spec §SC-001..004, §FR-008]

## Edge Cases and Constraints

- [ ] CHK010 - Are alias calls, private helpers and non-function attribute reads addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Are the offline, no-process, no-Python constraints of the check stated? [Non-Functional, Spec §FR-005]
- [ ] CHK012 - Are the prohibited edits (registration, deviation, frozen, gated specs, pinned paper files) and the "no Python deleted without full map" rule stated? [Completeness, Spec §FR-006..007]
- [ ] CHK013 - Is the effect on the slice row and the census (what changes and what stays) stated without contradicting FR-006? [Consistency, Spec §Clarifications, §FR-006]

## Notes

- Items reviewed before /speckit-analyze; failures fixed in the spec first.

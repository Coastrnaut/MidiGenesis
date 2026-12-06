# Statistics and Wording Requirements Quality Checklist: Equivalence testing (TOST) and null-result wording guard

**Purpose**: Unit tests for the requirements of MG-708 (TOST families, outcome labels, wording guard, margin rule)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all four TOST families named with their test and interval? [Completeness, Spec §FR-001..FR-003]
- [x] CHK002 - Are the fields of every TOST result listed? [Completeness, Spec §FR-004, Key Entities]
- [x] CHK003 - Are the exit codes of the wording command defined for clean, violation and unreadable input? [Gap, Spec §FR-007]
- [x] CHK004 - Is the evidence file of each test named? [Completeness, Spec §SC-005]

## Requirement Clarity

- [x] CHK005 - Is the decision rule for "equivalent" stated for paired location (TOST p and interval)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the difference test feeding the outcome label stated per family? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "next to an equivalent outcome" defined with a measurable scope? [Clarity, Spec §FR-005]
- [x] CHK008 - Are the guarded phrases' matching rules (case, word boundaries, "no effect size") defined? [Ambiguity, Spec §FR-005]
- [x] CHK009 - Is the margin syntax and unit defined for the freeze rule? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK010 - Is the runner's handling of its own guard failure consistent between spec and plan? [Conflict, Spec §FR-006, plan]
- [x] CHK011 - Are the four outcome labels spelled identically in scope, US1 and FR-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Is "match hand-computed values" defined as independent enumeration or formula with a tolerance? [Measurability, Spec §SC-001]
- [x] CHK013 - Does every acceptance scenario have Given, When and Then? [Acceptance Criteria, Spec §US1-US3]

## Edge Case Coverage

- [x] CHK014 - Are non-positive margins, too-small n, |r| = 1, n <= 3 and empty arms defined? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the behaviour for recorded entries without a margin defined? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the quoted preregistered consequence's status under the phrase rules defined? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK017 - Are offline operation, zero spend and no statistics import in the runner stated? [Non-Functional, Spec §Clarifications, plan]
- [x] CHK018 - Is the dependency on MG-710's Newcombe functions and MG-709's family ids recorded? [Dependency, plan]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

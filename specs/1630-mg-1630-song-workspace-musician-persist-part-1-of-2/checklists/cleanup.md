# Failed Compose Requirements Checklist: MG-1630

**Purpose**: Unit tests for the requirements on a failed compose leaving no files
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all three kinds of non-song folder named? [Completeness, Spec §User Story 1] (met: User Story 1 and Scenarios 1-3: missing, empty, other files)
- [x] CHK002 Is "no files behind" defined precisely? [Completeness, Spec §FR-002, Clarifications] (met: FR-002 plus Clarifications Q3: full listing with hidden files, database absent)

## Requirement Clarity

- [x] CHK003 Is it clear for which folders "a later create works" holds? [Clarity, Spec §FR-003, Edge Cases] (met: FR-003 missing and empty folders; Edge Cases: a folder with other files stays refused by create)
- [x] CHK004 Is the refusal message content stated? [Clarity, Spec §FR-002] (met: FR-002: says nothing was created and that create comes first)

## Requirement Consistency

- [x] CHK005 Does the On main paragraph agree with "no product change" in the Assumptions? [Consistency] (met: On main says met; Assumptions: no product change expected, a failing check is a separate fix)
- [x] CHK006 Is the scope of compose routes consistent between Clarifications and Scenarios? [Consistency, Clarifications] (met: Clarifications Q2 compose on a folder only; Scenarios use that route)

## Acceptance Criteria Quality

- [x] CHK007 Are the success criteria countable? [Measurability, Spec §SC-001, §SC-002] (met: SC-001 3 of 3 and 0 files; SC-002 2 of 2)
- [x] CHK008 Is the AC's own failure (a database left behind) named in a requirement? [Acceptance, Spec §FR-004] (met: FR-004: explicit check that no song database file exists)

## Dependencies and Constraints

- [x] CHK009 Is it stated what happens if the new check fails on main? [Assumption] (met: Assumptions: a separate routine change)
- [x] CHK010 Are song kinds, offline and no spend stated? [Assumption] (met: Assumptions: workspace songs, offline only, no provider or spend)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.

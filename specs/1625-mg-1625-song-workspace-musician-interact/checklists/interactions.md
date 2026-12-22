# Interaction Requirements Checklist: MG-1625

**Purpose**: Unit tests for the requirements on conflict audition, duplicate copies, onset locks and empty states
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are the sides that can be heard, and when the base side is missing, defined? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the shared phrase (bars, lead-in, track conflicts) defined for every audible conflict kind? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the four facts per location shown before the copy/relink choice listed? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is what "relink" and "keep as a separate copy" change (and do not change) stated? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK005 Are the two empty-state texts and their next actions defined? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK006 Is "audition changes nothing" consistent with the resolve-and-commit scenario? [Consistency, Spec §FR-003, US1 Scenario 3]
- [ ] CHK007 Is AC-3 consistent with the lock rules already on main (time lock accepts pitch, protects start and length)? [Consistency, Spec §On main, §FR-007]

## Scenario and Edge Coverage

- [ ] CHK008 Are no-sound conflicts, deleted sides and too-long songs covered? [Coverage, Spec §FR-004, Edge Cases]
- [ ] CHK009 Are moved (not duplicated) workspaces and unreadable locations covered? [Coverage, US2 Scenario 3, Edge Cases]

## Dependencies and Constraints

- [ ] CHK010 Are song kinds, the studio split, offline, no spend, no metric rows and unchanged stored library files stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.

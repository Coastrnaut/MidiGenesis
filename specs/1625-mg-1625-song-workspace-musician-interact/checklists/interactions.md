# Interaction Requirements Checklist: MG-1625

**Purpose**: Unit tests for the requirements on conflict audition, duplicate copies, onset locks and empty states
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are the sides that can be heard, and when the base side is missing, defined? [Completeness, Spec §FR-001] (met: FR-001 fixed in review: base side only when it exists and is an allowed choice)
- [x] CHK002 Is the shared phrase (bars, lead-in, track conflicts) defined for every audible conflict kind? [Completeness, Spec §FR-002] (met: FR-002: item span on every side plus 1 bar each way, clamped; track: first 8 bars with notes)
- [x] CHK003 Are the four facts per location shown before the copy/relink choice listed? [Completeness, Spec §FR-005] (met: FR-005: newest version number, versions, branches, last edit time, per path)

## Requirement Clarity

- [x] CHK004 Is what "relink" and "keep as a separate copy" change (and do not change) stated? [Clarity, Spec §FR-006, Clarifications] (met: FR-006 and Clarifications: library only; no workspace and no identity changed)
- [x] CHK005 Are the two empty-state texts and their next actions defined? [Clarity, Spec §FR-008] (met: FR-008 and US4: no songs + New song; no matches naming the text + Clear search)

## Requirement Consistency

- [x] CHK006 Is "audition changes nothing" consistent with the resolve-and-commit scenario? [Consistency, Spec §FR-003, US1 Scenario 3] (met: FR-003 nothing written; US1 Scenario 3 commit identical to one without audition)
- [x] CHK007 Is AC-3 consistent with the lock rules already on main (time lock accepts pitch, protects start and length)? [Consistency, Spec §On main, §FR-007] (met: On main paragraph and FR-007 match MG-1559 time locks)

## Scenario and Edge Coverage

- [x] CHK008 Are no-sound conflicts, deleted sides and too-long songs covered? [Coverage, Spec §FR-004, Edge Cases] (met: FR-004 no-sound text; Edge Cases deleted side and render limit)
- [x] CHK009 Are moved (not duplicated) workspaces and unreadable locations covered? [Coverage, US2 Scenario 3, Edge Cases] (met: US2 Scenario 3 move is not a duplicate; Edge Cases unreadable location, relink refused)

## Dependencies and Constraints

- [x] CHK010 Are song kinds, the studio split, offline, no spend, no metric rows and unchanged stored library files stated? [Assumption] (met: Assumptions: offline, no spend, no metric rows, song kinds, library files replay; SC-005 studio split)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.

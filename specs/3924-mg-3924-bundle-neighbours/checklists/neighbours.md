# Neighbours Checklist: Replacing a bundle never touches a neighbour (MG-3924)

**Purpose**: Unit tests for the requirements: fault points, neighbour set, unchanged rule, case edge, clip naming, planted fault
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are the fault points enumerated (which files, and the swap)? [Completeness, Spec §FR-001, Clarifications] — met: FR-001 and Clarifications: after each written file, and the swap
- [x] CHK002 - Is the neighbour set named, including the case-only neighbour and when it is left out? [Completeness, Spec §US1, Edge Cases] — met: US1 Independent Test names the four; Edge Cases: Song left out where the disk does not tell it apart
- [x] CHK003 - Is the successful replace covered as well as the failed ones? [Completeness, Spec §FR-002, US1/AC2] — met: FR-002 and US1/AC2

## Requirement Clarity

- [x] CHK004 - Is "unchanged" defined in checkable terms (names and bytes)? [Clarity, Spec §FR-001, Clarifications] — met: FR-001 and Clarifications: same relative names and bytes
- [x] CHK005 - Is "different folders" for the colliding section names defined against the folder each clip is written to? [Clarity, Spec §US2/AC1] — met: US2/AC1 now names the clips/<folder>/ written to (fixed in this review)

## Requirement Consistency

- [x] CHK006 - Does SC-001 ("every fault point") match the fault points of FR-001? [Consistency, Spec §SC-001, FR-001] — met: SC-001 every fault point = FR-001 list; consistent
- [x] CHK007 - Is the refusal wording (`duplicate name`) the same in US2/AC2, FR-003 and SC-002? [Consistency] — met: US2/AC2, FR-003 and the plan use duplicate name; SC-002 says 1 refusal; consistent

## Scenario and Edge Case Coverage

- [x] CHK008 - Is the link-neighbour case placed (covered here or by named existing tests)? [Coverage, Spec §Edge Cases] — met: Edge Cases now say the link case is out of scope and why, with no existing test (fixed in this review; the old text named a test that has no link case)
- [x] CHK009 - Is the planted fault defined with what it changes and that the check must report it? [Coverage, Spec §FR-004, US1/AC3] — met: FR-004 and US1/AC3

## Dependencies and Assumptions

- [x] CHK010 - Is it stated that product code changes only on a found gap, and which files that would be? [Assumption, Spec §FR-005, plan] — met: FR-005 and plan: bundle_recovery.cpp or production_midi.cpp only on a gap
- [x] CHK011 - Is the provisional status of the test name recorded with who confirms it? [Assumption, Spec §Input, Clarifications] — met: Input and Clarifications: provisional, the lead confirms; only the registration would change

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.

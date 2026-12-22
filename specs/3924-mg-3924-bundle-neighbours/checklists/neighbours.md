# Neighbours Checklist: Replacing a bundle never touches a neighbour (MG-3924)

**Purpose**: Unit tests for the requirements: fault points, neighbour set, unchanged rule, case edge, clip naming, planted fault
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are the fault points enumerated (which files, and the swap)? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the neighbour set named, including the case-only neighbour and when it is left out? [Completeness, Spec §US1, Edge Cases]
- [ ] CHK003 - Is the successful replace covered as well as the failed ones? [Completeness, Spec §FR-002, US1/AC2]

## Requirement Clarity

- [ ] CHK004 - Is "unchanged" defined in checkable terms (names and bytes)? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK005 - Is "different folders" for the colliding section names defined against the folder each clip is written to? [Clarity, Spec §US2/AC1]

## Requirement Consistency

- [ ] CHK006 - Does SC-001 ("every fault point") match the fault points of FR-001? [Consistency, Spec §SC-001, FR-001]
- [ ] CHK007 - Is the refusal wording (`duplicate name`) the same in US2/AC2, FR-003 and SC-002? [Consistency]

## Scenario and Edge Case Coverage

- [ ] CHK008 - Is the link-neighbour case placed (covered here or by named existing tests)? [Coverage, Spec §Edge Cases]
- [ ] CHK009 - Is the planted fault defined with what it changes and that the check must report it? [Coverage, Spec §FR-004, US1/AC3]

## Dependencies and Assumptions

- [ ] CHK010 - Is it stated that product code changes only on a found gap, and which files that would be? [Assumption, Spec §FR-005, plan]
- [ ] CHK011 - Is the provisional status of the test name recorded with who confirms it? [Assumption, Spec §Input, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.

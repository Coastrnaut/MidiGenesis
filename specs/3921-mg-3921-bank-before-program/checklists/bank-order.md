# Bank Order Checklist: Bank select comes before the program (MG-3921)

**Purpose**: Unit tests for the requirements: the order rule, the round trip, the role, the planted fault, the byte change
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is the full tick-0 order stated (MSB, LSB, program, other controls)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are both fixture parts given with channel, program and stored bank order? [Completeness, Spec §US1, Clarifications]
- [ ] CHK003 - Is the source of the imported role stated when the file has no role mark? [Completeness, Spec §FR-002, Assumptions]

## Requirement Clarity

- [ ] CHK004 - Is "byte-identical" stated for the re-export of the imported file, not for the first export against an old one? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is the planted fault defined by what it changes (program moved before the bank)? [Clarity, Spec §FR-003, US1/AC4]

## Requirement Consistency

- [ ] CHK006 - Do FR-004 (bytes kept) and the Assumption (songs storing the LSB first change) agree on which files change? [Consistency]
- [ ] CHK007 - Does the edge case "two MSB values" agree with FR-001's "every MSB, then every LSB"? [Consistency, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK008 - Are a lone MSB, a lone LSB and a bank change after tick 0 covered? [Coverage, Spec §Edge Cases]
- [ ] CHK009 - Is the case of a stored tick-0 program that differs from the part's program addressed? [Coverage, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..003 stated as counts? [Measurability, Spec §SC-001..003]

## Dependencies and Assumptions

- [ ] CHK011 - Is the file version that changes named, with the others kept? [Assumption, Spec §FR-004, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.

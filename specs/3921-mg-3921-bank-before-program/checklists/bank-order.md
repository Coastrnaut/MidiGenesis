# Bank Order Checklist: Bank select comes before the program (MG-3921)

**Purpose**: Unit tests for the requirements: the order rule, the round trip, the role, the planted fault, the byte change
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the full tick-0 order stated (MSB, LSB, program, other controls)? [Completeness, Spec §FR-001] — met: FR-001: MSB, LSB, program, then the other tick-0 controls
- [x] CHK002 - Are both fixture parts given with channel, program and stored bank order? [Completeness, Spec §US1, Clarifications] — met: US1/AC1-2 and Clarifications: channel 0 program 49 (program, LSB 2, MSB 1); channel 10 kit 25 (MSB 0, LSB 1)
- [x] CHK003 - Is the source of the imported role stated when the file has no role mark? [Completeness, Spec §FR-002, Assumptions] — met: FR-002 and Assumptions: channel and program, no mark

## Requirement Clarity

- [x] CHK004 - Is "byte-identical" stated for the re-export of the imported file, not for the first export against an old one? [Clarity, Spec §FR-002] — met: FR-002: reading the file back and exporting it again gives byte-identical output
- [x] CHK005 - Is the planted fault defined by what it changes (program moved before the bank)? [Clarity, Spec §FR-003, US1/AC4] — met: FR-003 and US1/AC4: the program moved before the bank

## Requirement Consistency

- [x] CHK006 - Do FR-004 (bytes kept) and the Assumption (songs storing the LSB first change) agree on which files change? [Consistency] — met: FR-004 keeps bytes for songs with the MSB first or no bank; the Assumption names LSB-first songs as the only change; consistent
- [x] CHK007 - Does the edge case "two MSB values" agree with FR-001's "every MSB, then every LSB"? [Consistency, Spec §Edge Cases] — met: two MSBs keep their order among themselves before every LSB; consistent with FR-001

## Scenario and Edge Case Coverage

- [x] CHK008 - Are a lone MSB, a lone LSB and a bank change after tick 0 covered? [Coverage, Spec §Edge Cases] — met: Edge Cases: lone MSB or LSB, bank after tick 0 not moved
- [x] CHK009 - Is the case of a stored tick-0 program that differs from the part's program addressed? [Coverage, Clarifications] — met: Clarifications: the stored program is written (existing rule, unchanged)

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..003 stated as counts? [Measurability, Spec §SC-001..003] — met: SC-001 2 of 2, SC-002 1 of 1, SC-003 1 of 1

## Dependencies and Assumptions

- [x] CHK011 - Is the file version that changes named, with the others kept? [Assumption, Spec §FR-004, Assumptions] — met: FR-004 and Assumptions: V3 changes, V1/V2 kept

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.

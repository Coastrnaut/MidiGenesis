# Audit-Record Requirements Checklist: MG-1163 every-test audit record (OD-R8-15)

**Purpose**: Unit tests for the requirements on row generation and stability, the completeness check, the sign-off rule, tier references and governance rows
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [x] CHK001 - Are the facts columns and their census sources named one by one? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the review columns and which of them are required named? [Completeness, Spec §FR-003, FR-004]
- [x] CHK003 - Is the allowed disposition vocabulary listed? [Gap, Spec §FR-007]
- [x] CHK004 - Is the source of the tier entries the check reads (file or listing) named? [Gap, Spec §FR-005]
- [x] CHK005 - Is the relation between the audit table's review columns and the census's own review columns stated (one home)? [Gap, Conflict]
- [x] CHK006 - Is it stated which configurations a single check run compares (only those in its census input)? [Gap, Spec §FR-001, SC-004]

## Requirement Clarity

- [x] CHK007 - Is "stable" id defined (format, assignment order, never reused)? [Clarity, Spec §FR-009]
- [x] CHK008 - Is the sign-off form and the header switch rule unambiguous? [Clarity, Spec §FR-010]
- [x] CHK009 - Is "properties" defined as a fixed set of CTest properties in a fixed form? [Clarity, Spec §FR-001]
- [x] CHK010 - Is the CPU time source defined when the census has none? [Clarity, Edge Case]

## Requirement Consistency

- [x] CHK011 - Do US2 scenario 4 (unsigned fails) and FR-010 (unsigned fails only with `yes`) agree? [Conflict, Spec §US2, FR-010]
- [x] CHK012 - Do the id examples agree (`R8-AUDIT-0123` in the input and story 3 vs `AUDIT-NNNNN` in FR-009)? [Consistency, Spec §FR-009, US3]
- [x] CHK013 - Is FR-008 (governance facts from MG-1004) consistent with FR-003 (review columns written by people)? [Consistency, Spec §FR-003, FR-008]

## Acceptance Criteria and Coverage

- [x] CHK014 - Are SC-001..SC-004 measurable on planted census and table files? [Measurability, Spec §SC-001..004]
- [x] CHK015 - Are vanished pairs, partial registrations, missing timing and unknown disposition addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the CTest's real-table run (not only planted) required, with the census it uses? [Gap, Spec §FR-004]

## Non-Functional and Dependencies

- [x] CHK017 - Is "reads only, builds nothing, runs no test" stated? [Non-Functional, Spec §Edge Cases]
- [x] CHK018 - Are the predecessors (MG-1005, MG-1004) and the touch on MG-1014's tiers file stated? [Dependency, Spec §Input]

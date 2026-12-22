# DEFLATE Requirements Quality Checklist: MG-3851

**Purpose**: Unit tests for the requirements of the compact archive, the in-house DEFLATE writer and reader, and the import rules
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Inflater coverage

- [x] CHK001 - Are all three RFC 1951 block types required, with the format description named as the source? [Completeness, Spec §FR-002, research.md]
- [x] CHK002 - Are the hand-written vectors specified per block type and for a mixed stream with overlapping and cross-block references? [Coverage, Spec §US2]
- [x] CHK003 - Is it stated that the vectors are written in the test, not downloaded? [Constraint, Spec §Input, research.md]

## Refusals

- [x] CHK004 - Is each planted corrupt stream named, with one refusal code and a reason? [Completeness, Spec §US3-AS1, Clarifications]
- [x] CHK005 - Is the bound on output (never more than the declared size) stated? [Clarity, Spec §Edge Cases, FR-002]
- [x] CHK006 - Is the treatment of a damaged compact archive on import specified, including that nothing is created? [Coverage, Spec §US3-AS2]

## Byte identity and options

- [x] CHK007 - Is byte identity without the option stated and tied to the existing tests? [Consistency, Spec §US1-AS3, SC-004]
- [x] CHK008 - Is the person's route to the option specified, with its behaviour for other formats? [Clarity, Spec §Clarifications, contracts]
- [x] CHK009 - Is the rule for which entries are compressed (strictly smaller, size and ratio bounds) stated? [Clarity, Spec §Clarifications, data-model.md]

## Bounds

- [x] CHK010 - Is the ratio limit's treatment for compressed entries consistent between writer and import? [Consistency, Spec §Clarifications, Edge Cases]
- [x] CHK011 - Is a memory bound for compression stated? [Non-functional, plan.md Constraints]

## Import acceptance

- [x] CHK012 - Are the import rules for every other method, encryption and data descriptors stated as unchanged? [Consistency, Spec §FR-004]
- [x] CHK013 - Is "smaller than the snapshot" defined with what is measured? [Measurability, Spec §Clarifications, SC-001]

## Evidence

- [x] CHK014 - Are the test names that hold the evidence named? [Traceability, plan.md]
- [x] CHK015 - Is encryption explicitly excluded? [Scope, Spec §Input, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.

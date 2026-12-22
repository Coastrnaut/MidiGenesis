# Archive Requirements Quality Checklist: MG-3850

**Purpose**: Unit tests for the requirements of the raised archive limits, the disk guard and the planted-field check
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the new limit stated as one number that applies to export and import alike? [Completeness, Spec §FR-001]
- [x] CHK002 - Is every limit that does not change listed by name? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK003 - Are the refusal codes and messages for archives over the new limit specified for both directions? [Completeness, Spec §US1-AS3, Clarifications]
- [x] CHK004 - Is "identical version hashes" defined in terms of what is compared? [Clarity, Spec §Clarifications, US1-AS2]

## Disk guard and clean-up

- [x] CHK005 - Is the free space needed stated as a number with its derivation? [Clarity, Spec §Assumptions, research.md]
- [x] CHK006 - Is it stated where the free space is measured and when (before any write)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the skip message content (free and needed space, unit) specified? [Completeness, Spec §US2-AS1]
- [x] CHK008 - Is clean-up required on failure as well as on success, with a measurable bound? [Coverage, Spec §US2-AS2, SC-005]

## Planted 32-bit fields

- [x] CHK009 - Are both planted fields (size and position) specified with their expected refusal code? [Coverage, Spec §US3]
- [x] CHK010 - Is the reader rule that catches the plant stated precisely enough to implement without guessing? [Clarity, Spec §FR-004, data-model.md]
- [x] CHK011 - Is it stated that the planted check runs on every build with small files? [Coverage, Spec §Clarifications, FR-007]

## Consistency and byte identity

- [x] CHK012 - Do FR-003 (byte identity) and the edge case on small archives agree? [Consistency]
- [x] CHK013 - Is the reversal of slice-1 FR-005 named explicitly, together with the slice-1 test that changes? [Consistency, Spec §FR-001, FR-006]
- [x] CHK014 - Does the export's own read-back use the same new limit, as stated? [Consistency, Spec §Edge Cases]

## Evidence

- [x] CHK015 - Are the test names that hold the evidence named, with their test set and timeout? [Traceability, plan.md]
- [x] CHK016 - Is the honest scope of the real test (about 4.5 GiB, not 64 GiB) stated? [Constitution VI, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.

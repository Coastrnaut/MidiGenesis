# Archive Format Requirements Quality Checklist: MG-1616 (ZIP64 slice)

**Purpose**: Unit tests for the requirements on the large archive form, byte identity, refusals, limits and tests
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the trigger for the large form stated for entries and for the archive end? [Completeness, Spec §FR-007, Edge Cases]
- [x] CHK002 Is the behaviour exactly at the threshold stated? [Edge Case, Spec §Edge Cases]
- [x] CHK003 Is byte identity under the threshold stated as a requirement with a measure? [Completeness, Spec §FR-002, SC-002]
- [x] CHK004 Are the reader refusals listed (pointer, signature, missing value, local/central disagreement)? [Completeness, Spec §FR-004]
- [x] CHK005 Is the error code of each refusal named? [Clarity, Spec §FR-004]

## Requirement Clarity and Consistency

- [x] CHK006 Is "threshold" defined with its value and who can change it? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK007 Are the import limits stated as unchanged, consistently with the contract? [Consistency, Spec §FR-005, contracts/container-zip64.md]
- [x] CHK008 Do the spec and plan agree on the real test's disk need and skip rule? [Consistency, Spec §Clarifications, plan.md]
- [x] CHK009 Are both test names stated in the spec? [Traceability, Spec §US1]

## Scope and Assumptions

- [x] CHK010 Is the split (compression, encryption, compact history, import limit) stated, with the ledger test name left unclaimed? [Scope, Spec §Scope]
- [x] CHK011 Is the format reference (APPNOTE sections) recorded? [Assumption, Spec §Assumptions, research.md]
- [x] CHK012 Is the entry-count bound (no ZIP64 count path needed) stated? [Edge Case, Spec §Edge Cases]

## Notes

- Reviewed 2026-12-20 by the feature agent before analyze: 12/12 met; CHK008 needed the skip rule aligned to 8 GiB and the disk need to 6.3 GiB, CHK009 the large test name in US1, CHK005 the code in scenario 3 (all fixed in spec.md).

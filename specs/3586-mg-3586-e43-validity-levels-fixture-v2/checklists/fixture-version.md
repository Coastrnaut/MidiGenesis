# Requirements Quality Checklist: fixture version (MG-3586)

**Purpose**: Review the requirement quality of the manifest pin, the kept old hash, the real old file, the only-MG-1253 rule and the planted faults
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 Is the digest the manifest must pin defined, including line-ending treatment? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 Are all fields of the kept old entry (digest, until, reason) stated? [Completeness, Spec §FR-002]
- [x] CHK003 Is the revision of the old file named, with the missing-history case? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 Are all of MG-1253's changes listed (column name, value per piece, per-level list, registry size, relation digest)? [Completeness, Spec §FR-004, US2]

## Requirement Clarity

- [x] CHK005 Is "differs only by MG-1253's changes" stated as exact data equality after undoing them, not a tolerance? [Clarity, Spec §Assumptions]
- [x] CHK006 Are the expected values of the new column (0.0 at every level) and the two scalars (132/133, dbace90d/28294001) given exactly? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK007 Do User Story 2's scenarios name the same changes as FR-004? [Consistency, Spec §US2, FR-004]
- [x] CHK008 Does each planted fault of FR-006 map to one of FR-001..FR-004? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-003 countable (pass with 0 bytes changed, 4 of 4, 0 numbers)? [Measurability, Spec §SC]
- [x] CHK010 Does the ledger acceptance ("registered beside the old hash, which stays") map to FR-001 and FR-002? [Traceability, Spec §Input]

## Scope and Assumptions

- [x] CHK011 Is the read-only rule for the fixture and manifest stated? [Scope, Spec §FR-005]
- [x] CHK012 Is the meaning of "registered beside" tied to the manifest's existing `superseded` form? [Assumption, Spec §Assumptions]

## Notes

- Reviewed by the feature agent before analyze; `/speckit-implement` reads checklist state but does not change markers.

# Requirements Quality Checklist: record check (MG-3585)

**Purpose**: Review the requirement quality of the frozen-record digest, the build-input facts, the planted faults and the no-change rule
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 Is the digest rule for the frozen MG-769 record fully stated (which file, which digest, line-ending treatment)? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 Is every record field the check holds named (schema, feature, source commit, configurations, build type, held status)? [Completeness, Spec §FR-002]
- [x] CHK003 Are the build-input files whose digests are compared named, with the revision they are read at? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is "matches the build inputs of its build" defined in checkable terms? [Clarity, Spec §Assumptions]
- [x] CHK005 Is "byte-unchanged" defined against the committed bytes rather than a platform working copy? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK006 Do the planted faults of FR-005 match the failure scenarios of User Story 1 and 2? [Consistency, Spec §FR-005, US1, US2]
- [x] CHK007 Is the no-change rule (records, waiver, live check) consistent with the Background and Assumptions? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 Are SC-001..SC-003 countable (pass, 4 of 4 planted, under 30 s)? [Measurability, Spec §SC]
- [x] CHK009 Does the ledger acceptance map to FR-001 (byte-unchanged) and FR-002/FR-003 (matches its build)? [Traceability, Spec §Input]

## Edge Cases, Dependencies and Scope

- [x] CHK010 Is the missing-history case specified as a failure? [Edge Case, Spec §Clarifications]
- [x] CHK011 Is the holdout boundary stated (only the committed hash file, never the set)? [Coverage, Spec §FR-004]
- [x] CHK012 Are the out-of-scope items (empty `checked` list, making the record live) named with their owners? [Scope, Spec §Assumptions]

## Notes

- Reviewed by the feature agent before analyze; `/speckit-implement` reads checklist state but does not change markers.

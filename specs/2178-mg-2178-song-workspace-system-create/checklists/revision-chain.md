# Version Record Chain Requirements Quality Checklist: MG-2178

**Purpose**: Unit tests for the requirements of the version record chain (coverage, old route, read-only validate, report contract, documented limit)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all record fields the fingerprint must cover listed, including the build record and engine version? [Completeness, Spec §FR-001]
- [ ] CHK002 Is every save path that writes a version named as recording a fingerprint (create, commit, merge, restore of one version)? [Completeness, Spec §Clarifications]
- [ ] CHK003 Are the broken-chain reasons enumerated with a meaning for each? [Completeness, Spec §FR-003, §FR-010]
- [ ] CHK004 Is the trusting-reader limit required in the user documentation with its wording intent? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "starting from the first revision" defined as an order (lowest sequence) rather than a branch head walk? [Clarity, Spec §FR-002]
- [ ] CHK006 Is the difference between an altered version and a later version that depends on it defined? [Clarity, Spec §FR-010]
- [ ] CHK007 Is "unchained" defined so that a pre-feature version is never reported as altered? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Do the report section (FR-005) and the existing audit-chain section keep separate, non-conflicting names? [Consistency, Spec §FR-005]
- [ ] CHK009 Is the data model's broken rule consistent with the spec's reason meanings? [Consistency, data-model.md §Rules]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001..SC-004 measurable with counts or time? [Measurability, Spec §SC]
- [ ] CHK011 Does the ledger test name map to a stated scenario and success criterion? [Traceability, Spec §Input, §SC-001]

## Scenario and Edge Coverage

- [ ] CHK012 Are delete, swap, damaged value and missing parent cases covered? [Coverage, Spec §US1, §Edge Cases]
- [ ] CHK013 Are merges with several parents and versions whose parent is unchained covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is the song kind scope stated (song folders only; classic .mgproj out)? [Scope, Spec §Edge Cases, §Assumptions]

## Non-Functional and Safety

- [ ] CHK015 Is validate required to stay read-only, never repair or recompute stored fingerprints, and stay offline? [Safety, Spec §FR-007]
- [ ] CHK016 Is a performance bound for large histories given? [Performance, Spec §SC-004]

## Compatibility

- [ ] CHK017 Is the old route for folders saved before the feature specified and measurable? [Compatibility, Spec §FR-004, §SC-002]
- [ ] CHK018 Is restore of a portable archive or backup required to keep fingerprints unchanged? [Compatibility, Spec §FR-009]

## Notes

- `/speckit-implement` reads these markers; it does not change them.

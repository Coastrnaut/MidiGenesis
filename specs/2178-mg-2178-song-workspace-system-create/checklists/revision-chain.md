# Version Record Chain Requirements Quality Checklist: MG-2178

**Purpose**: Unit tests for the requirements of the version record chain (coverage, old route, read-only validate, report contract, documented limit)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all record fields the fingerprint must cover listed, including the build record and engine version? [Completeness, Spec §FR-001] — met: FR-001 lists every field, incl. engine version and build record
- [x] CHK002 Is every save path that writes a version named as recording a fingerprint (create, commit, merge, restore of one version)? [Completeness, Spec §Clarifications] — met: Clarifications Q1 (create, commit, merge, restore of one version; drafts excluded)
- [x] CHK003 Are the broken-chain reasons enumerated with a meaning for each? [Completeness, Spec §FR-003, §FR-010] — met: FR-003 and FR-010, data-model Rules give each reason's meaning
- [x] CHK004 Is the trusting-reader limit required in the user documentation with its wording intent? [Completeness, Spec §FR-006] — met: FR-006; wording in contracts/validate-revision-chain.md

## Requirement Clarity

- [x] CHK005 Is "starting from the first revision" defined as an order (lowest sequence) rather than a branch head walk? [Clarity, Spec §FR-002] — met: FR-002 (lowest sequence first, every branch)
- [x] CHK006 Is the difference between an altered version and a later version that depends on it defined? [Clarity, Spec §FR-010] — met: FR-010 and Clarifications Q5 (fields_changed vs parent_link_changed)
- [x] CHK007 Is "unchained" defined so that a pre-feature version is never reported as altered? [Clarity, Spec §FR-004] — met: FR-004 and US2 scenario 1

## Requirement Consistency

- [x] CHK008 Do the report section (FR-005) and the existing audit-chain section keep separate, non-conflicting names? [Consistency, Spec §FR-005] — met: FR-005 adds a separate version-chain section; contract names it revisionChain beside auditChain
- [x] CHK009 Is the data model's broken rule consistent with the spec's reason meanings? [Consistency, data-model.md §Rules] — met after fix: data-model Rules rewritten to match FR-003/FR-010

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 measurable with counts or time? [Measurability, Spec §SC] — met: SC-001 24/24, SC-002 0 problems, SC-003 2/2, SC-004 2 s
- [x] CHK011 Does the ledger test name map to a stated scenario and success criterion? [Traceability, Spec §Input, §SC-001] — met: Input names backlog.cap_0542a.ac01; US1 and SC-001 carry its fail cases

## Scenario and Edge Coverage

- [x] CHK012 Are delete, swap, damaged value and missing parent cases covered? [Coverage, Spec §US1, §Edge Cases] — met: US1 scenario 4 (delete, swap), Edge Cases (damaged value, missing parent)
- [x] CHK013 Are merges with several parents and versions whose parent is unchained covered? [Coverage, Spec §Edge Cases] — met: Edge Cases (merge with up to 8 parents, unchained parent)
- [x] CHK014 Is the song kind scope stated (song folders only; classic .mgproj out)? [Scope, Spec §Edge Cases, §Assumptions] — met: Edge Cases and Assumptions (classic .mgproj out of scope)

## Non-Functional and Safety

- [x] CHK015 Is validate required to stay read-only, never repair or recompute stored fingerprints, and stay offline? [Safety, Spec §FR-007] — met: FR-007
- [x] CHK016 Is a performance bound for large histories given? [Performance, Spec §SC-004] — met: SC-004

## Compatibility

- [x] CHK017 Is the old route for folders saved before the feature specified and measurable? [Compatibility, Spec §FR-004, §SC-002] — met: FR-004, SC-002
- [x] CHK018 Is restore of a portable archive or backup required to keep fingerprints unchanged? [Compatibility, Spec §FR-009] — met: FR-009

## Notes

- `/speckit-implement` reads these markers; it does not change them.

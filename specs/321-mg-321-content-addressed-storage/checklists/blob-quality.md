# Blob Store Requirements Quality Checklist: MG-321 Content-addressed storage

**Purpose**: Reviewer-owned unit tests for the blob-layer requirements (dedupe, corruption, no hash authorization)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked.

## Requirement Completeness

- [ ] CHK001 - Are dedupe, verified read, verification sweep and size bound all required? [Completeness, Spec §FR-001..FR-006]
- [ ] CHK002 - Is every error outcome given a code? [Completeness, contracts/blob-store.md]
- [ ] CHK003 - Is the relationship to the SQLite adapter (same interface) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 - Is "no collision assumption" stated operationally (byte comparison on dedupe hits)? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "never authorization" stated operationally (store scope, verified claimed hashes, no approval from hashes)? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK006 - Do the size bound and kinds match the MG-319 blobs table? [Consistency, Spec §Edge Cases]
- [ ] CHK007 - Is the hash definition the MG-320 contentHash? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [ ] CHK008 - Are dedupe outcomes countable (objects added per version)? [Measurability, Spec §SC-001, §US1]
- [ ] CHK009 - Is corruption detection measurable on read and sweep? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are empty payloads, oversized payloads and kind mismatches covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Is concurrent storage of identical content covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is re-storing content over a corrupt copy covered? [Exception Flow, Spec §US2]

## Non-Functional and Assumptions

- [ ] CHK013 - Is garbage collection explicitly out of scope with no silent deletion? [Assumption, Spec §Assumptions]
- [ ] CHK014 - Is the Qt-free core-only build explicit? [Regression, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

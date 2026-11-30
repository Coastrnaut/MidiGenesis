# Blob Store Requirements Quality Checklist: MG-321 Content-addressed storage

**Purpose**: Reviewer-owned unit tests for the blob-layer requirements (dedupe, corruption, no hash authorization)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are dedupe, verified read, verification sweep and size bound all required? [Completeness, Spec §FR-001..FR-006]
- [x] CHK002 - Is every error outcome given a code? [Completeness, contracts/blob-store.md]
- [x] CHK003 - Is the relationship to the SQLite adapter (same interface) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 - Is "no collision assumption" stated operationally (byte comparison on dedupe hits)? [Clarity, Spec §FR-002]
- [x] CHK005 - Is "never authorization" stated operationally (store scope, verified claimed hashes, no approval from hashes)? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK006 - Do the size bound and kinds match the MG-319 blobs table? [Consistency, Spec §Edge Cases]
- [x] CHK007 - Is the hash definition the MG-320 contentHash? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK008 - Are dedupe outcomes countable (objects added per version)? [Measurability, Spec §SC-001, §US1]
- [x] CHK009 - Is corruption detection measurable on read and sweep? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are empty payloads, oversized payloads and kind mismatches covered? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is concurrent storage of identical content covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is re-storing content over a corrupt copy covered? [Exception Flow, Spec §US2]

## Non-Functional and Assumptions

- [x] CHK013 - Is garbage collection explicitly out of scope with no silent deletion? [Assumption, Spec §Assumptions]
- [x] CHK014 - Is the Qt-free core-only build explicit? [Regression, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spec cross-checked against the feature's checker or native tests and its research note.

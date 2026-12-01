# Workspace Service Requirements Quality Checklist: MG-322 Workspace service API

**Purpose**: Reviewer-owned unit tests for the service and command-contract requirements (compare-and-commit, locks,
caller permissions, shared contracts, no direct GUI database writes)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked;
`/speckit-implement` reads but does not modify these markers.

## Requirement Completeness

- [x] CHK001 - Are all eight operations (open, create, snapshot, stage, commit, branch, history, checkpoint) given a requirement? [Completeness, Spec §FR-001..FR-013]
- [x] CHK002 - Is every failure outcome mapped to a typed error code? [Completeness, contracts/service-api.md]
- [x] CHK003 - Is the storage port the adapter must implement specified (read snapshot, single write transaction, rollback on drop)? [Completeness, Spec §FR-016, plan.md]
- [x] CHK004 - Are the command names, parameters and result fields of the shared contract enumerated? [Completeness, Spec §FR-014]

## Requirement Clarity

- [x] CHK005 - Is "stale" defined operationally (token mismatch with the branch head, checked inside the write transaction)? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the revision token's composition (sequence plus content hash) stated so ABA reuse is excluded? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "caller bound by the host" stated so payload claims cannot raise privileges? [Clarity, Spec §Clarifications, §FR-006]
- [x] CHK008 - Is the no-op rule and its exceptions explicit? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK009 - Is the permission matrix consistent between spec FR-005/FR-006 and data-model.md? [Consistency]
- [x] CHK010 - Is the plan-detachment rule for score edits consistent with the MG-320 envelope transitions and ADR "Commit path"? [Consistency, Spec §FR-014]
- [x] CHK011 - Do the history ordering (newest first, first parents) and global sequence assumptions agree with the MG-319 schema? [Consistency, Spec §FR-011, §Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-005 objectively measurable by automated tests? [Measurability, Spec §SC]
- [x] CHK013 - Is "CLI, GUI and MCP use shared command contracts" demonstrable before the front ends are migrated, and is the limitation stated? [Acceptance, Spec §Clarifications]

## Scenario Coverage

- [x] CHK014 - Are concurrent conflicting commits covered? [Coverage, Spec §US2]
- [x] CHK015 - Are restore/undo as new versions (no history rewrite) covered? [Coverage, Spec §FR-012]
- [x] CHK016 - Is the read-only storage scenario covered for every mutation? [Coverage, Spec §FR-017]

## Edge Case Coverage

- [x] CHK017 - Are malformed ids/tokens, unknown branches, oversized texts, invalid merge parents and corrupt stored content addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is atomicity on mid-commit failure (nothing visible) required? [Edge Case, Spec §FR-008]

## Non-Functional Requirements

- [x] CHK019 - Is the absence of Qt, network and filesystem dependencies in the service a stated requirement? [NFR, Spec §FR-016, §SC-005]
- [x] CHK020 - Is the privacy rule (no credentials, keys, account e-mail or personal paths in records or events) stated? [NFR, Gap -> plan.md Constitution VII]
- [x] CHK021 - Is keyboard access explicitly out of scope for this non-UI feature, deferred to the studio features? [NFR, Gap]
- [x] CHK022 - Is durability (power cut, fsync) explicitly deferred to MG-323 rather than implied by the in-memory store? [NFR, Spec §Non-Goals]

## Dependencies & Assumptions

- [x] CHK023 - Are dependencies on MG-318..MG-321 contracts and the later MG-323..MG-327 features stated? [Dependency, Spec §Non-Goals]
- [x] CHK024 - Is the assumption that the change kind lives in the event payload (no schema column) recorded? [Assumption, Spec §Assumptions]

## Notes

- Prior regression coverage: existing workspace core checks (identity, schema, envelope, blob) remain unchanged and are
  rerun with the targeted tests.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; compare-and-commit, verified pragmas, single writer, OS lock release and immutable read models cross-checked against the native tests.

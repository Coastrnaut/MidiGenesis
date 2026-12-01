# Identity Requirements Quality Checklist: MG-318 Stable workspace identity

**Purpose**: Reviewer-owned unit tests for the identity requirements (rename, reopen, export/import, concurrency,
privacy, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are all record kinds named in autocreator.md section 5 (workspace, branch, revision, session, task, attempt, candidate, proposal, decision, event, checkpoint) given an ID kind? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the exact text form of each kind (prefix list) specified? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are the persistence carriers for "survive export/import" named (JSON identity record, v1 score metadata key)? [Completeness, Spec §FR-007, §FR-008]
- [x] CHK004 - Is the timestamp range and precision specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "minted once, never derived" stated so a reviewer can tell a violation (e.g. hashing a title)? [Clarity, Spec §FR-002]
- [x] CHK006 - Is the monotonic rule for a stalled or backwards clock defined precisely? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "reopening" defined for a feature that has no database yet? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Are ID format rules consistent with ADR R3-0001 (version 7, lowercase, never authorization)? [Consistency, Spec §FR-002]
- [x] CHK009 - Is the metadata key consistent with existing score metadata conventions (no clash with `mgl.plan` or `request`)? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK010 - Is the concurrency criterion quantified (threads x IDs, zero duplicates)? [Measurability, Spec §SC-001]
- [x] CHK011 - Is the malformed-input table enumerated with expected error codes? [Measurability, Spec §FR-003, §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are random-source failure and clock regressions covered by requirements? [Exception Flow, Spec §Edge Cases]
- [x] CHK013 - Is behaviour for a score without a stamp (absent) distinguished from a malformed stamp? [Edge Case, Spec §FR-008]
- [x] CHK014 - Are case-insensitive input and canonical lowercase output both required? [Edge Case, Spec §FR-003]

## Non-Functional, Privacy, Regression

- [x] CHK015 - Is it stated that IDs carry no user data, names or paths and are not authorization? [Privacy/Security, Spec §FR-002, §Edge Cases]
- [x] CHK016 - Is the Qt-free core-only build requirement explicit? [Regression, Spec §FR-010, §SC-004]
- [x] CHK017 - Is the no-network constraint implied or stated for minting? [Security, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spec cross-checked against the feature's checker or native tests and its research note.

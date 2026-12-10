# Resources Requirements Quality Checklist: MG-1018

**Purpose**: Unit tests for the requirements of the resource move, manifest validation, build-record input rule and
prompt unknown-id refusal
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean the code is done.
Defaults (no interaction): depth standard, audience PR reviewer, focus = manifest refusals and byte preservation.

## Requirement Completeness

- [x] CHK001 - Are all moved files and their exact destination paths listed? [Completeness, Spec §FR-001]
- [x] CHK002 - Are every manifest field and its allowed values specified? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 - Is every refusal reason that configure must report enumerated? [Completeness, Spec §FR-003]
- [x] CHK004 - Are all in-repo consumers that must switch to the new paths named? [Completeness, Spec §FR-007]
- [x] CHK005 - Are the records that must not be edited (frozen MG-769 record, evidence, registration files, gated specs) listed? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Is "bytes unchanged" defined precisely given line-ending conversion on checkout? [Clarity, Spec §Clarifications, Edge Cases]
- [x] CHK007 - Is "no partial registration" defined in observable terms (which outputs stay absent)? [Clarity, Spec §FR-003, SC-002]
- [x] CHK008 - Is the error text format of a refusal (row, id, path) specified? [Clarity, Spec §US2]
- [x] CHK009 - Is the unknown-prompt refusal defined with its code and the absence of fallback text? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK010 - Are the icon count and total file count consistent between FR-001 and SC-001? [Consistency]
- [x] CHK011 - Is the digest rule in FR-002 consistent with the Edge Cases line-ending statement? [Consistency]
- [x] CHK012 - Do the build-record requirements (FR-006) agree with US3 on old-path handling? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion countable (numbers of files, cases, digests)? [Measurability, Spec §SC-001..005]
- [x] CHK014 - Is the oracle for digest equality independent of the manifest under test? [Measurability, Spec §SC-001, Input]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are refusal scenarios defined for each malformed manifest class (schema, version, duplicate, absolute, traversal, mode, unlisted, missing, digest)? [Coverage, Spec §US2]
- [x] CHK016 - Is the behaviour for an `install` row with no consumer defined? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the treatment of historical mentions of the old paths (records, inventories) defined? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is reconfigure-on-edit of a resource specified? [Coverage, Spec §FR-005]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 - Is the Windows byte-identity constraint for embedded outputs stated? [Non-Functional, Spec §Clarifications]
- [x] CHK020 - Are the MG-1003/MG-1006 dependencies and the divergence for MG-1006 documented? [Dependency, Spec §Divergence note]
- [x] CHK021 - Are the deferred items (licence texts, generated docs views, prompts as data) recorded as assumptions with defaults? [Assumption, Spec §Assumptions]
- [x] CHK022 - Is the absence of secrets in the prompt payload stated as a requirement? [Security, Spec §US4]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

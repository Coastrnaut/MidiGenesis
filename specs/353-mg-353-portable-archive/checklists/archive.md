# Portable Archive Requirements Checklist: MG-353 Portable archive

**Purpose**: Reviewer-owned requirements-quality review (depth: standard; audience: lead reviewer at merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads checklist state but never changes markers.

## Requirement Completeness

- [x] CHK001 - Is the exact entry set of an archive enumerated, including the order and that nothing else may appear? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 - Are all `mg.archive/1` manifest fields and their value rules specified? [Completeness, Spec §FR-003, data-model]
- [x] CHK003 - Is "everything the history needs" (versions, branches, sessions, tasks, candidates, proposals, decisions, provenance) tied to the snapshot content? [Completeness, Spec §US1]
- [x] CHK004 - Are the asset rules (name, licence statement, file type, count) complete? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "no write-ahead side-file dependence" defined by observable properties (no side entries, rollback-journal header, opens alone)? [Clarity, Spec §Clarifications, SC-001]
- [x] CHK006 - Is "hash verified" defined as a specific check sequence (checksum while extracting, SHA-256 and size per entry, backup verification) and when it runs? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the default transcript policy stated with its manifest value? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Is the transcript exclusion consistent with the MG-347/MG-492 export exclusions rather than a second list? [Consistency, Spec §Design basis, FR-006]
- [x] CHK009 - Is the never-overwrite rule consistent between the archive target and the temporary files? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-004 countable in the test matrix (archives verified, forbidden strings found, leftover files, record counts)? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are failure outcomes defined for an existing target, a wrong extension, a missing folder, an oversize archive, a busy store and a failed verification? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is export from a read-only workspace addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Are asset refusals (no licence, unsafe or duplicate name, folder, link) specified to happen before any file is written? [Edge Case, Spec §US3]

## Non-Functional Requirements

- [x] CHK014 - Are privacy requirements explicit about keys, user-profile paths and source absolute paths inside the archive and in messages? [Privacy, Spec §FR-007, FR-010]
- [x] CHK015 - Is the studio action's keyboard reachability (menu access, no default shortcut) and plain result sentence specified? [Accessibility, Spec §FR-009, contracts]
- [x] CHK016 - Is the size limit (4 GiB, no ZIP64) stated with its user-visible refusal? [Limits, Spec §Assumptions, Edge Cases]

## Dependencies and Assumptions

- [x] CHK017 - Are the dependencies on MG-347 snapshot/verification and MG-492 exclusions named? [Dependency, Spec §Design basis]
- [x] CHK018 - Is the assumption that licence statements are the musician's own words (not validated) documented as a limitation? [Assumption, Spec §Assumptions]

## Notes

- Generated autonomously; every item left unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; simulated kills and hostile-archive fixtures only; no real power cut, second-machine DPAPI or third-party ZIP tools claimed

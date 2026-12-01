# Archive Import Requirements Checklist: MG-354 Archive import

**Purpose**: Reviewer-owned requirements-quality review (depth: standard; audience: lead reviewer at merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads checklist state but never changes markers.

## Requirement Completeness

- [x] CHK001 - Are all entry-name rules enumerated (characters, separators, components, device names, trailing dot/space, length)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are link, special-file and folder entries each given a defined refusal? [Completeness, Spec §FR-001, US2]
- [x] CHK003 - Is the exact allowed entry set specified, including the manifest's position? [Completeness, Spec §FR-002]
- [x] CHK004 - Are all limits given numeric defaults (archive, entries, names, manifest, snapshot, asset, total, ratio)? [Completeness, data-model]

## Requirement Clarity

- [x] CHK005 - Is "before extraction" defined as ordered gates with what each may read or write? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "compression ratio" defined by declared sizes with a numeric threshold, including the stored-data rule? [Clarity, Spec §FR-001]
- [x] CHK007 - Is "fresh workspace" defined (new folder only, existing even-empty folder refused)? [Clarity, Spec §US1, FR-005]

## Requirement Consistency

- [x] CHK008 - Is workspace creation delegated to the MG-349 restore path rather than a second creation route? [Consistency, Spec §FR-004]
- [x] CHK009 - Are the importer's limits consistent with what MG-353 can produce (4 GiB, 256 entries, 64 assets)? [Consistency, MG-353 data-model]

## Acceptance Criteria Quality

- [x] CHK010 - Is the hostile-case matrix size (at least 20) and its per-case pass condition (code, no target, no staging, nothing outside) measurable? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "unchanged" for the archive and source workspace defined by a byte-level measure? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are recovery requirements defined for failures after the workspace was restored (event or asset copy failing)? [Recovery, Spec §FR-004]
- [x] CHK013 - Are newer-schema archives, disk-full and permission failures addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are overlapping entries and header disagreement (non-recursive bombs) covered? [Edge Case, Spec §US2, research S773]

## Non-Functional Requirements

- [x] CHK015 - Are message requirements explicit about no absolute paths and escaped, truncated entry names? [Security, Spec §FR-006]
- [x] CHK016 - Is the studio action's keyboard access (menu, access key) and single-sentence result specified? [Accessibility, Spec §FR-007, contracts]
- [x] CHK017 - Is it stated that the archive file is opened read-only and the source workspace never opened? [Durability, Spec §FR-005]

## Dependencies and Assumptions

- [x] CHK018 - Is the restriction to MidiGenesis-written archives (no deflate, no generic ZIP) stated as a deliberate limitation? [Assumption, Spec §Non-goals]
- [x] CHK019 - Are dependencies on MG-353 inspection and MG-349 restore named? [Dependency, Spec §Design basis]

## Notes

- Generated autonomously; every item left unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; simulated kills and hostile-archive fixtures only; no real power cut, second-machine DPAPI or third-party ZIP tools claimed

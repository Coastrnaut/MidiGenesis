# Prompt history Checklist: MG-450 Prompt history

**Purpose**: Reviewer-owned requirements-quality review (durable user-authored history, search, reuse, deletion without losing the song, independence from transcripts, migration, privacy, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work is
implemented. Generated unchecked (autonomous run, standard depth, audience: lead reviewer).

## Requirement Completeness

- [x] CHK001 - Are all fields of a history entry enumerated, including the deletion marker? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the moment of recording defined relative to the brief save and the hand-off? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are the allowed entry sources enumerated? [Completeness, Spec §Assumptions]
- [x] CHK004 - Is the behaviour when recording fails (start refused, nothing dispatched) specified? [Exception Flow, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 - Is the search rule (case folding, fields searched, ordering, query limits) precise enough for an oracle? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "erase" defined as removing text and fields while keeping a dated marker? [Clarity, Spec §FR-006]
- [x] CHK007 - Is the list of records that deletion must leave unchanged explicit? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Is the history's independence from transcripts and audit consistent with MG-490/MG-491? [Consistency, Spec §FR-003]
- [x] CHK009 - Is the brief validation applied before recording the same as MG-447's? [Consistency, Spec §FR-008]
- [x] CHK010 - Is the copies notice consistent with the archive/backup behaviour stated in Clarifications? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-004 measurable (counts, byte absence, fingerprint equality, oracle equality)? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are the history bound and its refusal (no silent pruning) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are unreadable entries, unknown and already-deleted deletions addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is deletion on a read-only workspace addressed? [Exception Flow, Spec §US3]
- [x] CHK015 - Are requirements defined for upgrading an existing workspace to the new storage without changing existing rows? [Recovery, Spec §Assumptions]

## Non-Functional Requirements

- [x] CHK016 - Is it stated that no network activity occurs for recording, search, reuse or deletion? [Non-Functional, Gap]
- [x] CHK017 - Are privacy limits (copies in backups, exports and checkpoint drafts) disclosed to the musician? [Privacy, Spec §FR-007]
- [x] CHK018 - Are accessible names, keyboard access and deletion confirmation specified for the panel? [Accessibility, Spec §FR-009]
- [x] CHK019 - Is the absence of credentials in entries specified? [Security, Spec §FR-008]

## Dependencies and Evidence

- [x] CHK020 - Is the additive schema migration identified as a dependency with possible renumbering on merge? [Dependency, Plan §Complexity Tracking]
- [x] CHK021 - Are regression scopes (schema tests, SQLite adapter, backups/archives) identified? [Coverage, Plan §Project Structure]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline only; panels undocked pending the MG-466 journey gate placement

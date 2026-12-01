# Portability Requirements Quality Checklist: MG-390 Portable history

**Purpose**: Reviewer-owned unit tests for the MG-390 requirements (graph, heads and objects in the manifest; roundtrip;
secrets excluded; backward compatibility; evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. `/speckit-implement` reads these markers but never changes them.

## Completeness and Clarity

- [x] CHK001 - Are all parts of the history description enumerated (branches, versions, names, removed sequences, objects, digest)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "referenced objects" defined precisely enough to build an oracle? [Clarity, Spec §Clarifications]
- [x] CHK003 - Is "secret" defined with the excluded categories? [Clarity, Spec §FR-005]
- [x] CHK004 - Is determinism of the description stated? [Completeness, Spec §FR-006]

## Consistency

- [x] CHK005 - Is the placement consistent with MG-347/MG-353 manifests (no new schema version)? [Consistency, Spec §Assumptions]
- [x] CHK006 - Is the transcript policy consistent with MG-355 (excluded by default, never readable)? [Consistency, Spec §FR-005]

## Acceptance and Coverage

- [x] CHK007 - Is the roundtrip fixture specified with alternatives, promotion, merge, names and cleanup? [Coverage, Spec §User Story 1]
- [x] CHK008 - Are tampering and older-manifest cases both required? [Exception Flow, Spec §User Story 2]
- [x] CHK009 - Is the large-history bound marked as an estimate rather than a measured claim? [Honesty, Spec §Edge Cases]
- [x] CHK010 - Are SC-001..SC-004 measurable? [Measurability, Spec §Success Criteria]

## Non-Functional

- [x] CHK011 - Is "no migration, Qt-free core" stated? [Constraint, Spec §NFR-001]
- [x] CHK012 - Is the database stated as authoritative (description never used to rebuild)? [Data ownership, Spec §Data ownership]

## Notes

- Generated 2026-12-01 by the feature agent; all items left unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; MG-388 implement skill ran after the code was written (noted in its evidence); payload compression deferred

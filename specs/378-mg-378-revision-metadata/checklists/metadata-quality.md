# Revision Metadata Requirements Quality Checklist: MG-378 Revision metadata

**Purpose**: Reviewer-owned "unit tests for the requirements" of revision metadata (attribution without transcripts,
privacy, regression, durability, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are all seven required attributes (author type, role, provider/model, operation, base/result hash, scope, rationale) each mapped to a stated field? [Completeness, Spec §FR-001]
- [x] CHK002 Is the metadata of the initial version (no commit of its own) specified? [Completeness, Spec §US1/AC3]
- [x] CHK003 Are merge parents and restored targets part of the recorded derivation? [Completeness, Spec §FR-001, §US1/AC4]
- [x] CHK004 Is the behaviour for versions saved before this feature specified without rewriting them? [Completeness, Spec §FR-002, Clarifications]

## Requirement Clarity

- [x] CHK005 Are the allowed provider label formats (length, characters, forbidden prefixes) stated precisely enough to decide any input? [Clarity, Spec §FR-004, data-model.md]
- [x] CHK006 Is "traceable without raw transcript" defined as an observable property (fields present, no transcript text stored)? [Clarity, Spec §SC-002, §SC-004, Clarifications]
- [x] CHK007 Is it unambiguous which operations may carry provider details and why approvals may? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Is the author of an approval of agent content consistently the person (provider only as source)? [Consistency, Spec §Edge Cases, research Decision 2]
- [x] CHK009 Do the cross-check rules (author, branch, base, result) align with what the version record actually stores? [Consistency, Spec §FR-003, data-model.md]
- [x] CHK010 Are the error codes in the spec the same as those in the contract? [Consistency, contracts/revision-metadata.md]

## Acceptance Criteria Quality

- [x] CHK011 Is the all-operations fixture with its oracle table defined so each success criterion is countable? [Measurability, Spec §SC-001, plan "Fixture and oracle"]
- [x] CHK012 Is the sentinel-based privacy criterion objectively checkable? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 Are failure flows (invalid provider, failed save, damaged metadata) specified with the state afterwards? [Coverage, Spec §US2, §US3]
- [x] CHK014 Is the unknown-version case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Are existing agent paths that cannot yet supply provider details covered by an explicit "unknown" outcome? [Coverage, Spec §Assumptions]

## Non-Functional Requirements

- [x] CHK016 Are privacy exclusions (transcripts, prompts, credentials, account e-mail, paths) stated as requirements? [Privacy, Spec §FR-005]
- [x] CHK017 Is it required that metadata is written in the same save as the version (durability, no partial metadata)? [Durability, Spec §FR-001, §US2/AC2]
- [x] CHK018 Is the absence of network use and of UI (so no keyboard change) stated? [Non-functional, Spec §NFR-001, §Non-goals]
- [x] CHK019 Are lock and revision invariants (compare-and-commit, permissions) stated as unchanged? [Regression, Spec §FR-006]

## Dependencies and Assumptions

- [x] CHK020 Is the reliance on opaque provider profile ids (MG-483) documented? [Dependency, Spec §Assumptions]
- [x] CHK021 Is the decision not to add shared commands documented with its reason? [Scope, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent self-review (2026-12-01): CHK018's UI part was implicit; the spec's non-goals list a history UI as later work.
  Items remain unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; read-only graph verification, forward-only heads, attributed metadata, durable undo, immutable named versions and non-destructive branching cross-checked against tests.

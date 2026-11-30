# Research Quality Checklist: MG-306 DAW editing research

**Purpose**: Unit tests for the MG-306 requirements (convention coverage, provenance, copying, alternatives)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` = reviewer judged the requirement-quality criterion satisfied. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Is the minimum set of conventions to compare enumerated? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 - Are the DAWs and their versions to compare specified? [Completeness, Spec §FR-001]
- [x] CHK003 - Is an alternatives table with trade-offs and decision required? [Completeness, Spec §FR-004]
- [x] CHK004 - Are MidiGenesis decisions required to map to owning Round 3 features? [Traceability, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 - Is "copying" defined (what is and is not allowed)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the marking rule for unverified sources precise enough to check mechanically? [Clarity, Spec §FR-003]
- [x] CHK007 - Is "verified DAW" defined by source verification level? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK008 - Are decisions consistent with the AutoCreator layered piano roll section (active track default, explicit multi-edit, ghost layers read-only)? [Consistency, Gap]
- [x] CHK009 - Is the version/alternative convention consistent with the revision-graph features (MG-377..MG-391)? [Consistency, Gap]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-004 objectively checkable offline? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is the handling of an unreadable vendor page specified? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is the handling of undocumented behaviour specified (no guessing)? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the handling of version differences specified? [Edge Case, Spec §Edge Cases]

## Round 3 coverage

- [x] CHK014 - Do requirements cover noncolour cues for active/ghost/locked layers? [Coverage, Gap]
- [x] CHK015 - Do requirements cover keyboard switching of the active layer? [Coverage, Gap]
- [x] CHK016 - Do requirements cover that view changes are not score revisions (undo semantics)? [Coverage, Gap]

## Evidence honesty

- [x] CHK017 - Is it stated that vendor manuals are intent, not usability evidence? [Assumption, Spec §Assumptions]
- [x] CHK018 - Is forum or third-party material excluded from decisions? [Assumption, Spec §Assumptions]

## Notes

- Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spec cross-checked against the feature's checker or native tests and its research note.

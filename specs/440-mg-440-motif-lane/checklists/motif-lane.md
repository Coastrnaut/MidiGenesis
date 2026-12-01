# Motif Lane Requirements Quality Checklist: MG-440 Motif lane

**Purpose**: Reviewer-owned audit of the MG-440 requirements: derivation from stored motifs/lineage, labelled unknowns, read-only behaviour, privacy, keyboard access and evidence.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is done.
Generated unchecked; checkbox state belongs to the lead reviewer. `/speckit-implement` reads, never edits, these markers.
Defaults: standard depth, PR reviewer, focus on derivation and unknown labelling.

## Requirement Completeness

- [x] CHK001 - Are all fields of a motif entry and an occurrence listed? [Completeness, Spec §FR-001, FR-002]
- [x] CHK002 - Is the full set of supported relations enumerated? [Completeness, Spec §FR-003]
- [x] CHK003 - Is every unknown reason enumerated with its trigger? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "occurrence" defined precisely (contiguity, split at motif length)? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK005 - Is "lineage" defined in terms of what the song actually stores? [Clarity, Clarifications]
- [x] CHK006 - Is the comparison unit (scale steps in the key in force) explicit? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK007 - Is the ambiguity rule (fixed order plus "also matches") consistent with "never presents a guess as fact"? [Consistency, Spec §User Story 2, Clarifications]
- [x] CHK008 - Is the key lookup consistent with MG-439's key in force? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 - Can coverage of tagged notes be measured exactly? [Measurability, Spec §SC-001]
- [x] CHK010 - Can correct labelling be measured against an applied-transformation oracle? [Measurability, Spec §SC-002, SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are empty song, unknown motif id, gaps, chords and fragments covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is behaviour after the song changes (rebuild, no persistence) specified? [Coverage, Clarifications]

## Non-Functional Requirements

- [x] CHK013 - Are read-only, deterministic, no-network and no-GUI requirements stated? [Non-Functional, Spec §FR-005, FR-006]
- [x] CHK014 - Are screen-reader text and keyboard access required? [Accessibility, Spec §FR-007, User Story 3]
- [x] CHK015 - Is it stated that no provider or personal data is involved? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK016 - Are non-goals (pattern discovery, MGL lineage, editing, docking) explicit? [Scope, Spec §Assumptions]

## Notes

- Items left unchecked for the lead's review (worktree agent rule).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; preview-then-commit section edits, two-step track removal, version-checked chord references, read-only motif relations and target-only energy edits cross-checked against tests.

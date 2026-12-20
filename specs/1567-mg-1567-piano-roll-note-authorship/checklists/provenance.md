# Provenance and Display Requirements Checklist: Who wrote each note

**Purpose**: Unit tests for the requirements of MG-1567 (authorship rules and their display)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the note attributes whose change transfers authorship listed exhaustively? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are all three author values (person, model, unknown) defined with the version kinds that produce them? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the track-level summary content (names, counts, zero counts) specified? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is "a model wrote it" defined for a person's approval of a model's proposal? [Clarity, Edge Cases]
- [ ] CHK005 - Is the identity of "the same note" across versions defined? [Clarity, Assumptions]
- [ ] CHK006 - Are the text marks and their meaning specified exactly? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK007 - Is the restore/undo/redo rule consistent with FR-002 (changed notes take the version's author)? [Consistency, Edge Cases]
- [ ] CHK008 - Is the "unknown" rule for system versions consistent with FR-003 and the honesty principle? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 - Does SC-001 state exact counts before and after each version? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is the "last editor" failure mode of the ledger test excluded by an acceptance scenario? [Acceptance Criteria, Spec §US1]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is the no-history case specified, including its wording? [Edge Case, Spec §FR-007]
- [ ] CHK012 - Is the truncated-history case specified (limit and wording)? [Edge Case]
- [ ] CHK013 - Is a lock-only change addressed? [Edge Case]
- [ ] CHK014 - Are merges addressed? [Coverage, Clarifications]

## Non-Functional, Dependencies and Privacy

- [ ] CHK015 - Is it stated that authorship is display-only and never written or sent? [Privacy, Spec §FR-006]
- [ ] CHK016 - Is a non-colour presentation required for every mark? [Accessibility, Spec §FR-005, §SC-002]
- [ ] CHK017 - Is the dependency on the stored version history (read only, no contract change) stated? [Dependency, Plan]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.

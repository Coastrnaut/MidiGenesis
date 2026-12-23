# Requirements Review Checklist: MG-1453 Section reorder candidate

**Purpose**: Unit tests for the requirements of the section reorder candidate and its inverse
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is a valid permutation fully defined (every section once, identity refused)? [Completeness, Spec §FR-001]
- [x] CHK002 Is it specified what travels with a section (notes, chords, controllers, key changes) and what stays (tempo)? [Completeness, Spec §FR-003, §Edge Cases]
- [x] CHK003 Is the plan's behaviour specified, including a plan that does not match the sections? [Completeness, Spec §FR-006a, §Clarifications]

## Requirement Clarity

- [x] CHK004 Is "the SMF" defined so both sides are exported the same way? [Clarity, Spec §Clarifications]
- [x] CHK005 Is it clear whether the first section may move? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK006 Is the inverse-as-a-new-candidate rule consistent with "main never changes"? [Consistency, Spec §FR-002, §Clarifications]
- [x] CHK007 Is the tempo edge case consistent with the byte-exact inverse requirement? [Consistency, Spec §Edge Cases, §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 Are outcomes measurable as byte counts, with the planted faults named? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Coverage

- [x] CHK009 Are locked sections, mixed metres and songs without a plan covered? [Coverage, Spec §Edge Cases]

## Non-Functional and Safety

- [x] CHK010 Is it stated that no provider is called and stored songs replay unchanged? [Safety, Spec §FR-007]
- [x] CHK011 Is the studio screen marked as a split? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

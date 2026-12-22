# Test Oracle Requirements Checklist: MG-2674

**Purpose**: Requirements quality of the exact-site, classification, expected-count and repeat-artifact oracle
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all planted sites listed with bar, pitches, form, transposition and expected class? [Completeness, data-model.md, Spec §User Story 1]
- [ ] CHK002 Is every field compared per site named (track, voice, bar, form, type, semitones)? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the "no extra whole use" rule scoped to a named track? [Completeness, Spec §FR-002, §SC-001]

## Requirement Clarity

- [ ] CHK004 Is the exact/transposed/no recurrence rule stated without ambiguity? [Clarity, Spec §FR-003]
- [ ] CHK005 Is the expected-count oracle defined (sum of which rates, tolerance)? [Clarity, Spec §FR-005]
- [ ] CHK006 Is the expected voice of the planted sites defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 Is the no-op song definition consistent across spec, clarifications and data model (one held note)? [Consistency]
- [ ] CHK008 Is "songs searched" consistent with MG-703's definition (measured songs with a chance rate)? [Consistency, Spec §User Story 2]

## Acceptance Criteria Quality

- [ ] CHK009 Are the success criteria numeric (3 of 3, 0 extra, 1e-12, byte identity)? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are fragments addressed so they do not break the exact-count rule? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 Is site spacing specified so planted uses cannot merge? [Edge Case, Spec §Clarifications]

## Constraints and Scope

- [ ] CHK012 Is "no product change, MG-703 golden unchanged" stated? [Constraint, Spec §FR-007]
- [ ] CHK013 Is the synthetic-input rule stated? [Constraint, Spec §FR-001]
- [ ] CHK014 Are the AC-1 parts owned by other features named as a proposed split? [Scope, Spec §Assumptions]
- [ ] CHK015 Is the chance configuration (draws, seed) fixed? [Clarity, Spec §Clarifications, §Assumptions]

## Notes

- `/speckit-implement` reads checklist state and does not change the markers.

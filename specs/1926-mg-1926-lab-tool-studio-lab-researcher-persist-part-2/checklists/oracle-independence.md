# Oracle Independence Checklist: hand-checked planted value

**Purpose**: Requirements-quality review of the hand values, the negative case, the independence claim and test honesty
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Does the spec separate what is already met on main from what this feature adds? [Completeness, Spec §Current state]
- [ ] CHK002 Are the planted song's notes, durations and track role stated fully enough to recompute the values on paper? [Completeness, Spec §User Story 1]
- [ ] CHK003 Is a negative (wrong expected value) case required, not optional? [Coverage, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Are the hand values given with their working and units (semitones, bits)? [Clarity, Spec §User Story 1, Plan research D3]
- [ ] CHK005 Is the comparison tolerance stated per value (exact for the integer, absolute 1e-12 for the entropy)? [Clarity, Spec §FR-002]
- [ ] CHK006 Is the exact pass-line text defined so the test cannot pass on a partial run? [Clarity, Spec §FR-004]

## Consistency and Constraints

- [ ] CHK007 Is it stated that the existing link and planted-target checks stay unchanged? [Consistency, Spec §FR-005]
- [ ] CHK008 Is it stated that no product metric, metric version or locked CHART value changes? [Assumption, Spec §Clarifications]
- [ ] CHK009 Are unreadable input and an unknown value defined as failures, never passes? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is the test-honesty treatment of the new driver input addressed? [Gap, Plan research D5]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.

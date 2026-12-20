# Cadence Evidence Requirements Checklist: MG-2639

**Purpose**: Unit tests for the requirements of the cadence evidence report
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all evidence fields (type, harmony, section, phrase, bar, key, approach, arrival, realised) required? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the per-track fields and the deciding-note rule per role stated? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is a readable machine form of the evidence required? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "phrase" defined as a count rule? [Clarity, Spec §FR-001]
- [ ] CHK005 - Are the position and the key notation defined? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "realised" defined the same way as the existing MG-673 warning rule? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK007 - Is the length-at-check choice consistent with the realised-events test (no length comparison)? [Consistency, Spec §Clarifications, §US2]
- [ ] CHK008 - Do the contract field names match the data model? [Consistency, contracts/, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK009 - Are the planted plan grid and its size stated measurably? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is the realised-events re-derivation success rate stated (100%)? [Measurability, Spec §SC-002, §US2]

## Scenario and Edge Coverage

- [ ] CHK011 - Are no-previous-chord, key change, muted/drums-only, clipped note and locked-track cases addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is the no-CADENCE plan case defined (empty evidence)? [Coverage, Spec §US1 scenario 4]

## Non-Functional and Scope

- [ ] CHK013 - Is byte-identity of MIDI and diagnostics required and tied to existing pinned tests? [Non-Functional, Spec §FR-006, §SC-003]
- [ ] CHK014 - Are ACs 3-8 explicitly left for part 2? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

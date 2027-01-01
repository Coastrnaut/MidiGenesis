# Durations Requirements Quality Checklist: MG-3378

**Purpose**: Unit tests for the separate-duration requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Definitions

- [ ] **text changed 12-31, to be read again** CHK001 - Is note time defined precisely (written length, union across overlapping notes)? [Clarity, Spec §FR-001]
- [ ] **text changed 12-31, to be read again** CHK002 - Is pedal-sustained time defined consistently with the existing pedal_held share? [Consistency, Spec §FR-001, §Clarifications]
- [x] CHK003 - Is the arrangement length's end defined (later of last note end and last section end, or scope end)? [Clarity, Spec §FR-002]
- [ ] **text changed 12-31, to be read again** CHK004 - Are the four hanging-note values each defined, including where pedal-sustained time ends? [Clarity, Spec §FR-004]

## Separation

- [ ] **text changed 12-31, to be read again** CHK005 - Is "never summed" stated for both reports, JSON and text? [Completeness, Spec §FR-003]
- [ ] **text changed 12-31, to be read again** CHK006 - Is the per-track invariant (note + pedal + shortened + rest = arrangement) stated and consistent with SC-001? [Consistency, Spec §FR-001, §SC-001]

## Compatibility and fixtures

- [ ] **text changed 12-31, to be read again** CHK007 - Is the golden-fixture change named and limited to added fields? [Completeness, Spec §FR-005]
- [x] CHK008 - Is the not-located hanging case specified (absent, not zero)? [Edge Case, Spec §US2]
- [ ] **text changed 12-31, to be read again** CHK009 - Are seconds under tempo changes and beats under meter changes specified? [Edge Case, Spec §Edge Cases]

## Tests

- [ ] **text changed 12-31, to be read again** CHK010 - Are the test names and every planted fault listed? [Traceability, Spec §FR-008]
- [ ] **text changed 12-31, to be read again** CHK011 - Are the offline/read-only and no-registry constraints stated? [Constraint, Spec §FR-006, §FR-007]
- [x] CHK012 - Is the missing source trace stated as an assumption? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.

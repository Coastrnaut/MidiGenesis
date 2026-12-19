# Fill Requirements Quality Checklist: transactional fill

**Purpose**: Unit tests for the requirements of MG-3758 (grammar compatibility, safety, determinism, evidence)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 - Is the fill window defined exactly (which bars, from which section)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the bar-count limits and their refusal code specified? [Completeness, Spec §Edge Cases]

## Lock and Undo Safety

- [ ] CHK003 - Is every lock kind (note, track, section) mapped to a refusal that leaves the project unchanged? [Coverage, Spec §FR-004]
- [ ] CHK004 - Is exact undo to the before revision a stated requirement with a measurable criterion? [Measurability, Spec §FR-005, §SC-003]
- [ ] CHK005 - Is the dry-run behaviour on refusals specified? [Coverage, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is 'groove outside the window stays' defined at note level (ids included)? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is it stated that the track keeps its engine and nothing else changes? [Clarity, Spec §FR-007]

## Determinism and Evidence

- [ ] CHK008 - Is the seed a required input so the fill is reproducible? [Completeness, Spec §FR-001, §FR-006]
- [ ] CHK009 - Are the receipt fields and exit codes specified? [Completeness, Contracts §mgl-fill]
- [ ] CHK010 - Are the tests that carry the evidence named? [Traceability, Plan §Evidence]

## Notes

- `/speckit-implement` reads these markers but does not change them.

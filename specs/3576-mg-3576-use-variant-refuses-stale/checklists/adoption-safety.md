# Adoption Safety Checklist: "Use variant" refuses a stale variant

**Purpose**: Unit tests for the requirements of MG-3576 (stale, other song, scope, locks, undo, candidate untouched)
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the item met. Evaluated by the feature agent before implement (CLAUDE.md rule); items not met were fixed in the spec first.

## Requirement Completeness

- [x] CHK001 - Is the moment the base version is recorded specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "stale" defined by the song version, not by time or by note content? [Clarity, Spec §Clarifications]
- [x] CHK003 - Is what gets adopted (notes of changed parts) and what does not (lineage, engine name, chords, tempo) listed? [Completeness, Spec §Clarifications, §FR-004]
- [x] CHK004 - Is a candidate that is not a version of the song addressed? [Coverage, Spec §FR-003]
- [x] CHK005 - Is a variant that changes nothing addressed? [Edge Case, Spec §FR-005]

## Requirement Clarity and Consistency

- [x] CHK006 - Does every refusal have a named code and say that nothing changed? [Clarity, Spec §FR-002..005, contracts]
- [x] CHK007 - Is "part" (track) identity defined for comparing a candidate with the song? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are lock rules consistent with MG-3575's scoped check? [Consistency, Spec §Clarifications]

## Acceptance Criteria and Scenarios

- [x] CHK009 - Is undo after adoption measurable as an exact restore? [Measurability, Spec §FR-006, §SC-003]
- [x] CHK010 - Is the candidate staying unchanged stated? [Completeness, Spec §FR-007]
- [x] CHK011 - Is the fate of a stale list (kept, compare still allowed) stated? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is where the person reads the refusal specified? [Completeness, Spec §Clarifications]

## Dependencies and Assumptions

- [x] CHK013 - Is the change to existing studio tests stated? [Assumption, Spec §Assumptions]
- [x] CHK014 - Is "written, not run until the gate" stated? [Assumption, Spec §Assumptions]

## Notes

- All items met on the first evaluation after the clarify step (CHK011 was added there).
- `/speckit-implement` reads this state; it does not change the markers.

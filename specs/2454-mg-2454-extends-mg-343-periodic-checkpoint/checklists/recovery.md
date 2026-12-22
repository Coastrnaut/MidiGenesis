# Recovery and Persistence Requirements Checklist: MG-2454 Extends MG-343 Periodic checkpoint

**Purpose**: Unit tests for the requirements writing of MG-2454 (recovery times, per-item times, post-resume checkpoint)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Are both times of AC-1 (saved score and draft) named with their stored source? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the content of a "restored item" (key, checkpoint id, time) fully specified? [Completeness, Spec §FR-004]
- [ ] CHK003 - Does the spec say what the post-resume checkpoint holds, so drafts are not lost after it? [Gap, Spec §FR-005]
- [ ] CHK004 - Are the studio display parts named as a split with their target slot? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK005 - Is the draft age defined with a unit, sign and the three classes? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "item" defined in terms of the stored draft bundle? [Clarity, Assumption]
- [ ] CHK007 - Is it clear which resumes write the checkpoint and which do not? [Clarity, Spec §FR-005, §FR-007]

## Requirement Consistency

- [ ] CHK008 - Is the order "resume marked, then checkpoint" consistent between FR-005, FR-006 and the contract? [Consistency]
- [ ] CHK009 - Do the clarifications and FR-004 agree on where per-item times appear (report, not only after recover)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Does every AC name its CTest name and a planted fault that must be rejected? [Measurability, Spec §FR-009]
- [ ] CHK011 - Can SC-001..SC-003 be decided from stored records alone, without listening or a person? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are the no-checkpoint and non-bundle-draft cases specified? [Coverage, Spec §FR-003]
- [ ] CHK013 - Are refusal and storage-failure paths of resume specified with their outcome? [Exception Flow, Spec §FR-006, §FR-007]
- [ ] CHK014 - Are same-second and clock-skew cases specified? [Edge Case]

## Non-Functional and Constraints

- [ ] CHK015 - Is replay of stored projects without new stored fields stated (missing field takes the old route)? [Spec §FR-008]
- [ ] CHK016 - Are "no provider call, no spend in tests" and the Qt-free core stated? [Spec §FR-009, Plan]
- [ ] CHK017 - Is it stated that the report carries no draft text or paths (privacy)? [Gap]

## Notes

- Reviewed in a separate step after generation; items are ticked only when met.

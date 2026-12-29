# Earlier Changes Checklist: A resumed run keeps the earlier changes

**Purpose**: Are the requirements on which earlier changes stay, when they are offered and when they are replaced complete and clear?
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an outside judge. `[x]` means that the requirement is well written, not that it is built.

## Requirement Completeness

- [x] CHK001 Is "earlier change" defined so that changes without a stored draft are clearly outside? [Completeness, Spec §Key Entities, §Edge Cases]
- [x] CHK002 Is every way in which a resumed run can end covered: finished, cancelled, failed, out of budget, program closed or ended? [Coverage, Spec §FR-002, §FR-003, §FR-005]
- [x] CHK003 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: spec.md Clarifications line 30 and Edge Cases lines 114-120) Is it stated what happens to changes that were already rejected or approved before the resume? [Coverage, Spec §Clarifications, §Edge Cases]

## Requirement Clarity

- [x] CHK004 Is it clear when a change counts as replaced, and by what mark the two are matched? [Clarity, Spec §FR-004, §Assumptions]
- [x] CHK005 Is it stated why a resumed run never waits for the decision on a plan? [Clarity, Spec §Clarifications, §Assumptions]
- [x] CHK006 Are the two counts, in the end text and while the run goes on, told apart? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK007 Do "nothing is lost" and "a finished run shows only its own changes" agree, and is it said where the dropped drafts stay? [Consistency, Spec §FR-001, §FR-005, §Assumptions]
- [x] CHK008 Do the requirements agree with MG-4749 (when Resume is offered) and MG-4319 (which draft stands for a change)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 Can each success criterion be decided by counting, without knowing the code? [Measurability, Spec §SC-001 to §SC-004]
- [x] CHK010 Is it stated what a person can and can't do with the "session/" branches today? [Completeness, Spec §What was found]

## Notes

- `/speckit-implement` reads these boxes but never changes them.

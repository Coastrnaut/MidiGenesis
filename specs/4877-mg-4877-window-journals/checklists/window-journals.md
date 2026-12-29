# Window Journals Checklist: Every studio window keeps its unsaved song in a journal of its own

**Purpose**: Check that the requirements for owning, offering and deleting journals are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Is it stated for every kind of file whether a new window may write there? [Completeness, Spec §FR-001, §FR-004]
- [ ] CHK002 Are all moments named at which a recovery file is deleted? [Completeness, Spec §FR-006]
- [ ] CHK003 Is it stated what a window with a song folder does with the files? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is it clear when a window owns a file and when it gives it back? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK005 Is it clear what happens to an autosave while the question is open? [Clarity, Spec §FR-004, Clarifications]

## Requirement Consistency

- [ ] CHK006 Is the split of the work with MG-4496 free of gaps and overlaps? [Consistency, Spec "What MG-4496 already does"]
- [ ] CHK007 Does FR-008 agree with the one sentence that is shown in one more case? [Consistency, Spec §FR-008, plan]

## Acceptance Criteria Quality

- [ ] CHK008 Can the success criteria be measured with counts and bytes? [Measurability, Spec §SC-001 to §SC-004]

## Scenario Coverage

- [ ] CHK009 Are normal close, crash and kill of one of two windows covered? [Coverage, Spec §US1]
- [ ] CHK010 Are a read-only restored file with a save and with a stop covered? [Coverage, Spec §US2]

## Edge Case Coverage

- [ ] CHK011 Are no free name, a second file that can't be written and two starts at the same moment covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is it named what happens when the locks can't be made? [Coverage, Spec Clarifications]

## Dependencies & Assumptions

- [ ] CHK013 Are older versions and two sign-in sessions named as limits? [Assumption, Spec §Assumptions]

## Notes

- Items stay open for the outside judge. `/speckit-implement` reads this state and doesn't change it.

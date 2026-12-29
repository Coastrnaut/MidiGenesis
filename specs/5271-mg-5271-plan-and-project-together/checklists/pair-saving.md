# Pair Saving Checklist: The plan and the project of a change are saved together

**Purpose**: Review the quality of the requirements, not the code
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Ownership**: a reviewer ticks these boxes. `[x]` means that the requirement is written well enough, not that the work is done.

## Whole or not at all

- [ ] CHK001 Is "as before" defined for a plan that didn't exist? [Clarity, Spec §US1/AC3]
- [ ] CHK002 Is the state after a failure of either file specified? [Coverage, Spec §US1/AC1, AC5]
- [ ] CHK003 Is the one exception to "both or neither" named, with what is said then? [Consistency, Spec §FR-001, §FR-002]
- [ ] CHK004 Are both commands with this fault in scope? [Completeness, Spec §Background]

## After a stop

- [ ] CHK005 Is every moment of a stop covered, not only the one between the files? [Coverage, Spec §US2/AC1, AC5]
- [ ] CHK006 Is it decided when a save is finished and when it is dropped? [Clarity, Spec §Clarifications, data-model]
- [ ] CHK007 Is a file that somebody changed afterwards protected? [Edge Case, Spec §FR-006]
- [ ] CHK008 Do the rules for reading commands agree with their promise to write nothing? [Consistency, Spec §FR-005]
- [ ] CHK009 Is it stated which programs don't look for an unfinished save? [Boundary, Spec §Limits]

## Two programs, and the normal case

- [ ] CHK010 Are two saves of the same project at the same time addressed? [Edge Case, Spec §FR-008]
- [ ] CHK011 Can "as before this change" be checked objectively? [Measurability, Spec §FR-009, §SC-004]
- [ ] CHK012 Is it said what the file beside the project holds and who may read it? [Privacy, Spec §Assumptions, plan]

## Notes

- The boxes stay open; the lead has them ticked from outside.

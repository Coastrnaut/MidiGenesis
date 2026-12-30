# Pair Saving Checklist: The plan and the project of a change are saved together

**Purpose**: Review the quality of the requirements, not the code
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Ownership**: a reviewer ticks these boxes. `[x]` means that the requirement is written well enough, not that the work is done.

## Whole or not at all

- [x] CHK001 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b) Is "as before" defined for a plan that didn't exist? [Clarity, Spec §US1/AC3]
- [x] CHK002 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b) Is the state after a failure of either file specified? [Coverage, Spec §US1/AC1, AC5]
- [x] CHK003 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b) Is the one exception to "both or neither" named, with what is said then? [Consistency, Spec §FR-001, §FR-002]
- [x] CHK004 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b) Are both commands with this fault in scope? [Completeness, Spec §Background]

## After a stop

- [x] CHK005 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b; since then only the order of AC5 and AC6 changed, as its N8 asks) Is every moment of a stop covered, not only the one between the files? [Coverage, Spec §US2/AC1, AC5]
- [x] CHK006 (C:/GIT/MidiGenesis-tmp/closeout/reads-g32-specs.md, sha256 e88792baae, read at cd0451833d) Is it decided when a save is finished and when it is dropped? [Clarity, Spec §Clarifications, data-model]
- [x] CHK007 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b) Is a file that somebody changed afterwards protected? [Edge Case, Spec §FR-006]
- [x] CHK008 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b) Do the rules for reading commands agree with their promise to write nothing? [Consistency, Spec §FR-005]
- [x] CHK009 (C:/GIT/MidiGenesis-tmp/closeout/reads-g32-specs.md, sha256 e88792baae, read at cd0451833d) Is it stated which programs don't look for an unfinished save? [Boundary, Spec §Limits]

## Two programs, and the normal case

- [x] CHK010 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b) Are two saves of the same project at the same time addressed? [Edge Case, Spec §FR-008]
- [x] CHK011 (C:/GIT/MidiGenesis-tmp/closeout/reads-g32-specs.md, sha256 e88792baae, read at cd0451833d) Can "as before this change" be checked objectively? [Measurability, Spec §FR-009, §SC-004]
- [x] CHK012 (C:/GIT/MidiGenesis-tmp/closeout/converge-5271-g14.md, read at 3014cc9e8b) Is it said what the file beside the project holds and who may read it? [Privacy, Spec §Assumptions, plan]

## Notes

- The boxes stay open; the lead has them ticked from outside.

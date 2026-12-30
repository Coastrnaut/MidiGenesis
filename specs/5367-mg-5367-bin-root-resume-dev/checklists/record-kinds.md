# Record Kinds Checklist: A registered summary never holds results of a development run

**Purpose**: Are the refusal, the mixed folder and the unchanged right resume complete, clear and consistent?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader. `[x]` means that the requirement is well written, not that the code works.

## Completeness

- [x] CHK001 Are all places named that can say that a run was a development run, and those that don't count? [Completeness, Spec §FR-005, data-model]
- [x] CHK002 Is it stated what the operator reads in each case of a refusal? [Completeness, Spec §FR-002, §FR-004, contract]
- [x] CHK003 Is every change that a resume makes covered by "create, change or remove any file"? [Completeness, Spec §FR-003]

## Clarity

- [x] CHK004 Would two readers sort the same folder alike: development, registered, mixed, without a mark? [Clarity, data-model]
- [x] CHK005 Is it clear which file a message names when several have a mark? [Clarity, data-model]

## Consistency

- [x] CHK006 Do the rules agree with MG-5366's for the same folder and the other kind of resume? [Consistency, data-model]
- [ ] CHK007 Is the one change to MG-5366 (the message for a mixed folder) named as such? [Consistency, Spec §FR-004]
- [x] CHK008 Is the different treatment of a folder without a mark in the two resumes explained? [Consistency, Spec §Clarifications, research R3]

## Coverage

- [x] CHK009 Are stopped, finished, older and mixed folders each covered by a scenario? [Coverage, Spec §User Story 1, §User Story 2]
- [x] CHK010 Is the older registered run with an unmarked unfinished entry covered? [Coverage, Spec §User Story 3]
- [x] CHK011 Are a damaged record, a damaged result and a self-check run later addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the case that still can't be told named, with its effect? [Assumption, Spec §Assumptions]

## Measurability

- [x] CHK013 Can each success criterion be measured by comparing files and exit codes? [Measurability, Spec §SC-001 to §SC-003]

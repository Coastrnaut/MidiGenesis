# Recovery Checklist: The recovery file of an unsaved song stays readable

**Purpose**: Judge whether the requirements protect the only copy of unsaved work
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer who didn't write the spec finds the requirement well written. It doesn't mean that the code works.

## Requirement Completeness

- [ ] CHK001 Is it stated what is left after a stop at any moment of the cutting? [Completeness, Spec §FR-003]
- [ ] CHK002 Is it stated what happens when the file can't be replaced? [Completeness, Spec §FR-004]
- [ ] CHK003 Are the requirements for an old file that is already too large stated? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK004 Are both sizes given as numbers, and is it clear which one is for reading and which one for writing? [Clarity, Spec §FR-001, §FR-002]
- [ ] CHK005 Is "unchanged song" defined by something that can be compared? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK006 Do FR-002 and SC-002 agree for songs that are larger than 32 MiB? [Consistency, Spec §FR-002, §SC-002]
- [ ] CHK007 Does FR-006 agree with the existing rule that a window deletes only its own recovery file? [Consistency, Spec §FR-006]

## Edge Case Coverage

- [ ] CHK008 Is the remaining risk with two windows stated, and is it acceptable? [Coverage, Spec §Edge Cases]
- [ ] CHK009 Is it stated how the person gets rid of a file that gives no song? [Coverage, Spec §Clarifications]

## Dependencies & Assumptions

- [ ] CHK010 Is it marked which parts of the fault were run and which were only read? [Assumption, Spec §The fault in this version]
- [ ] CHK011 Which public page names this behaviour, and does it change with this feature? [Completeness, Plan §Public pages]

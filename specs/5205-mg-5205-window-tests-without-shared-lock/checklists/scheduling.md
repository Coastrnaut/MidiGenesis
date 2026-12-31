# Scheduling Checklist: Window tests no longer wait for each other

**Purpose**: Check that the requirements for removing the shared lock are complete, clear and measurable
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: The boxes belong to the outside reviewer. `[x]` means that the requirement is well written, not that the work is done.

## Reasons

- [ ] CHK001 Is it defined which tests lose the lock, by a property that can be checked for each program? [Clarity, Spec §FR-002]
- [ ] CHK002 Is every test that keeps the lock named, and is a written reason required for it? [Completeness, Spec §FR-003]
- [ ] CHK003 Is a decision and a reason required for each test that held the lock in gate 7? [Completeness, Spec §FR-001, §SC-001]
- [ ] CHK004 Are the places that programs still share listed, with what happens if a test uses one? [Edge Cases, Spec §Edge Cases]

## Checks that stay

- [ ] CHK005 Is it stated what must not change in the tests, and how that is shown? [Measurability, Spec §FR-004, §SC-002]
- [ ] CHK006 Do the requirements for tests that run alone agree with leaving MG-4181 out of scope? [Consistency, Spec §Edge Cases, §Assumptions]

## Proof runs and putting the lock back

- [ ] CHK007 Are the number of runs, the load beside them and the setting for reruns given? [Clarity, Spec §FR-006, §Clarifications]
- [ ] CHK008 Is it defined what one failure means, also when it can't be repeated or has another cause? [Coverage, Spec §US2, §Clarifications]
- [ ] CHK009 Is it defined what applies on Linux and macOS? [Coverage, Spec §Edge Cases]

## Guard

- [ ] CHK010 Is it defined what the guard refuses, what it accepts and what its message names? [Completeness, Spec §FR-005, §US3]
- [ ] CHK011 Is it required that the guard shows it can fail, also when it reads nothing? [Coverage, Spec §FR-005, §Edge Cases]

## Measured saving

- [ ] CHK012 Is the saving measured by something that doesn't depend on what else runs, with the starting value given? [Measurability, Spec §SC-004]
- [ ] CHK013 Are estimates marked as estimates? [Clarity, Spec §Assumptions]
- [ ] CHK014 Is it stated who runs the proof runs and gates? [Dependency, Spec §Assumptions]

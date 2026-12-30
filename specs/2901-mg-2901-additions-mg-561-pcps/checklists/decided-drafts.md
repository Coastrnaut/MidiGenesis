# Decided Drafts Checklist: An approved change is never shown as waiting after a stop

**Purpose**: Quality of the requirements on stops, state rules and safety
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer finds the requirement well written; it does not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are the moments of a stop named for every write of an approval? [Completeness, Spec §US1, §SC-001]
- [ ] CHK002 Is it defined for all three kinds of session rows (running, reopened, stored during a run) what is shown? [Completeness, Spec §SC-001]
- [ ] CHK003 Are all three ways to accept a listed proposal covered? [Completeness, Spec §FR-006]
- [ ] CHK004 Is it defined what happens to the other waiting proposals? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is it unambiguous which fact decides that a change is in the song? [Clarity, Spec §FR-001, §FR-002]
- [ ] CHK006 Is "not known" limited to a stated condition? [Clarity, Spec §FR-005]
- [ ] CHK007 Is the exact visible sentence for the unknown state given? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK008 Do the rules for the session and for the proposal list agree on a part that was taken, or is the difference explained? [Consistency, Spec §Clarifications, §FR-006]
- [ ] CHK009 Is the order of the rules defined when two of them fit one row? [Consistency, data-model.md]
- [ ] CHK010 Is "neither approvable nor rejectable" consistent with the promise that the music stays reachable? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK011 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK012 Is the state before the version is stored part of the criteria? [Acceptance Criteria, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are later edits, an undo, another branch and a hand edit covered? [Coverage, Spec §US1, §Edge Cases]
- [ ] CHK014 Is a failure to work the state out covered, with what the person reads? [Exception Flow, Spec §Edge Cases]
- [ ] CHK015 Are songs of older programs covered? [Coverage, Spec §US3]

## Safety and Dependencies

- [ ] CHK016 Is it stated that working out the state neither writes nor sends? [Safety, Spec §FR-007]
- [ ] CHK017 Is it stated what stays unchanged for the approval inbox? [Dependency, Spec §FR-009]
- [ ] CHK018 Is the dependency on MG-2900 stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of the boxes and never changes it.

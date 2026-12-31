# Decided Drafts Checklist: An approved change is never shown as waiting after a stop

**Purpose**: Quality of the requirements on stops, state rules and safety
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer finds the requirement well written; it does not mean that the work is done.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1 (kept as reads-g34d-block1.md, sha256 e95547ca30), read at cd0451833d. Ticked by hand from that report on 2026-12-30. CHK008 is a no there: a sentence in the spec is missing.

## Requirement Completeness

- [x] CHK001 (g34d) Are the moments of a stop named for every write of an approval? [Completeness, Spec §US1, §SC-001]
- [x] CHK002 (g34d) Is it defined for all three kinds of session rows (running, reopened, stored during a run) what is shown? [Completeness, Spec §SC-001]
- [x] CHK003 (g34d) Are all three ways to accept a listed proposal covered? [Completeness, Spec §FR-006]
- [x] CHK004 (g34d) Is it defined what happens to the other waiting proposals? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 (g34d) Is it unambiguous which fact decides that a change is in the song? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK006 (g34d) Is "not known" limited to a stated condition? [Clarity, Spec §FR-005]
- [x] CHK007 (g34d) Is the exact visible sentence for the unknown state given? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK008 Do the rules for the session and for the proposal list agree on a part that was taken, or is the difference explained? [Consistency, Spec §Clarifications, §FR-006]
- [x] CHK009 (g34d) Is the order of the rules defined when two of them fit one row? [Consistency, data-model.md]
- [x] CHK010 (g34d) Is "neither approvable nor rejectable" consistent with the promise that the music stays reachable? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 (g34d) Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-005]
- [x] CHK012 (g34d) Is the state before the version is stored part of the criteria? [Acceptance Criteria, Spec §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK013 (g34d) Are later edits, an undo, another branch and a hand edit covered? [Coverage, Spec §US1, §Edge Cases]
- [x] CHK014 (g34d) Is a failure to work the state out covered, with what the person reads? [Exception Flow, Spec §Edge Cases]
- [x] CHK015 (g34d) Are songs of older programs covered? [Coverage, Spec §US3]

## Safety and Dependencies

- [x] CHK016 (g34d) Is it stated that working out the state neither writes nor sends? [Safety, Spec §FR-007]
- [x] CHK017 (g34d) Is it stated what stays unchanged for the approval inbox? [Dependency, Spec §FR-009]
- [x] CHK018 (g34d) Is the dependency on MG-2900 stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of the boxes and never changes it.

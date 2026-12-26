# File Safety Requirements Checklist: MG-4846 a failed second output puts the first one back

**Purpose**: Unit tests for the requirements: which files belong together, what a failed write leaves behind, what the person is told
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

## Requirement Completeness

- [ ] CHK001 Are all files of each of the four commands named, with their order? [Completeness, Spec §Background, §FR-001, §FR-002]
- [ ] CHK002 Is the state of every file specified after each kind of failure? [Completeness, Spec §FR-001, §FR-003, §Edge Cases]
- [ ] CHK003 Is it specified what a failed command prints on the standard output? [Completeness, Spec §FR-005, §Clarifications]

## Requirement Clarity

- [ ] CHK004 Is the message specified for a set that was put back and for one that could not be? [Clarity, Spec §FR-003, contracts/files-of-one-command.md]
- [ ] CHK005 Is it stated what is not promised when the program is killed between two files? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK006 Do the exit codes agree between the background, the requirements and the contract? [Consistency, Spec §Background, §FR-004]
- [ ] CHK007 Does replacing an unrelated older file agree with keeping older files after a failure? [Consistency, Spec §FR-006, §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 Can each success criterion be decided from bytes, exit codes and the message? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK009 Is a planted fault asked for in each of the four commands? [Acceptance Criteria, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK010 Is a failed run without an older file covered? [Coverage, Spec §US1]
- [ ] CHK011 Are a command with one output and a disk that does not confirm the write covered? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK012 Is the changed case of the MIDI report of `recipes compose` named with its reason? [Assumption, Spec §Assumptions]

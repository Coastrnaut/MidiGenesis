# File Safety Requirements Checklist: MG-4846 a failed second output puts the first one back

**Purpose**: Unit tests for the requirements: which files belong together, what a failed write leaves behind, what the person is told
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Judged from outside at c3426d0c43 (judge-files/4846.md, 25 December 2026): 12 of 12 met, 0 blocking.

## Requirement Completeness

- [x] CHK001 Are all files of each of the four commands named, with their order? [Completeness, Spec §Background, §FR-001, §FR-002] - met: the table and data-model.md give the files and their order, and they match the code
- [x] CHK002 Is the state of every file specified after each kind of failure? [Completeness, Spec §FR-001, §FR-003, §Edge Cases] - met: put back, not put back, not confirmed and killed are all described
- [x] CHK003 Is it specified what a failed command prints on the standard output? [Completeness, Spec §FR-005, §Clarifications] - met: FR-005; the report of a refused import is settled in the Clarifications

## Requirement Clarity

- [x] CHK004 Is the message specified for a set that was put back and for one that could not be? [Clarity, Spec §FR-003, contracts/files-of-one-command.md] - met: FR-003 and the contract give both forms
- [x] CHK005 Is it stated what is not promised when the program is killed between two files? [Clarity, Spec §Edge Cases] - met: each name holds a whole file, old or new

## Requirement Consistency

- [x] CHK006 Do the exit codes agree between the background, the requirements and the contract? [Consistency, Spec §Background, §FR-004] - met: 6, 6, 3, 3 everywhere
- [x] CHK007 Does replacing an unrelated older file agree with keeping older files after a failure? [Consistency, Spec §FR-006, §Clarifications] - met: only a failed run keeps the older file

## Acceptance Criteria Quality

- [x] CHK008 Can each success criterion be decided from bytes, exit codes and the message? [Measurability, Spec §SC-001..SC-004] - met: bytes, exit code, text
- [x] CHK009 Is a planted fault asked for in each of the four commands? [Acceptance Criteria, Spec §SC-004] - met: SC-004 asks for one per command

## Scenario and Edge Case Coverage

- [x] CHK010 Is a failed run without an older file covered? [Coverage, Spec §US1] - met: US1 scenario 2
- [x] CHK011 Are a command with one output and a disk that does not confirm the write covered? [Edge Case, Spec §Edge Cases] - met: both are edge cases

## Dependencies & Assumptions

- [x] CHK012 Is the changed case of the MIDI report of `recipes compose` named with its reason? [Assumption, Spec §Assumptions] - met: named, with the reason

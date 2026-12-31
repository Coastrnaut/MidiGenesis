# File Safety Requirements Checklist: MG-4759 plan and project together

**Purpose**: Unit tests for the requirements: which names are compared, when a person is asked, what a failed write leaves behind
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Is the state of the plan, the project and the backup specified after every kind of failure? [Completeness, Spec §FR-001, §FR-002, §FR-003]
- [x] CHK002 (g34d) Is every wrong pairing of the two outputs with the three inputs listed? [Completeness, Spec §FR-004, contracts/pair-writing.md]
- [x] CHK003 (g34d) Are both commands covered by every requirement? [Completeness, Spec §FR-001, §FR-004]

## Requirement Clarity

- [x] CHK004 (g34d) Is the message specified for a set that was put back and for one that could not be? [Clarity, Spec §FR-003]
- [x] CHK005 (g34d) Is it stated what is not promised when the program is killed between two replacements? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK006 (g34d) Does allowing edits in place agree with refusing the crossed names? [Consistency, Spec §FR-004, §FR-005]
- [x] CHK007 (g34d) Do the exit codes agree with the other commands of this group? [Consistency, Spec §FR-003, §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 (g34d) Can each success criterion be decided from bytes, exit codes and a file list? [Measurability, Spec §SC-001..SC-005]
- [x] CHK009 (g34d) Is a planted fault named for each user story? [Acceptance Criteria, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK010 (g34d) Is a new (not yet existing) plan output covered for a failed run? [Coverage, Spec §US1]
- [x] CHK011 (g34d) Is a disk that cannot confirm the write covered? [Edge Case, Spec §Clarifications]

## Dependencies & Assumptions

- [x] CHK012 (g34d) Are the other commands with two outputs named as out of scope, with a reason? [Assumption, Spec §Assumptions]

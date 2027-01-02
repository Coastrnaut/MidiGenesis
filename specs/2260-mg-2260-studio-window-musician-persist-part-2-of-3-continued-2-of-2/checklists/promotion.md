# Promotion Checklist: Promoting a draft makes one version of the song

**Purpose**: quality of the requirements for taking a draft over
**Created**: 2027-01-01
**Feature**: [spec.md](../spec.md)

**Note**: an independent reader ticks these boxes; `[x]` means that the requirement is well written, not that code is done.

## Completeness and clarity

- [ ] CHK001 Is it defined what "equals the draft" compares? [Clarity, Spec §Clarifications, FR-002]
- [ ] CHK002 Is a main that moved meanwhile specified, without contradicting the equality? [Consistency, Spec §FR-002, FR-004]
- [ ] CHK003 Is the state after a failed store specified? [Coverage, Spec §FR-003, SC-003]

## Measurability and scope

- [ ] CHK004 Can "one revision" be counted? [Measurability, Spec §FR-001, SC-001]
- [ ] CHK005 Does the spec say openly under which ids the work was done, and that one of them is still pending? [Assumption, Spec §Background]
- [ ] CHK006 Is it named which planted faults have a log and which don't? [Assumption, Spec §Assumptions, SC-004]

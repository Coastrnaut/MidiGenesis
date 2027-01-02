# Help Checklist: Every --help prints to the output and exits 0

**Purpose**: quality of the requirements for the help of every command
**Created**: 2027-01-01
**Feature**: [spec.md](../spec.md)

**Note**: an independent reader ticks these boxes; `[x]` means that the requirement is well written, not that code is done.

## Completeness and clarity

- [ ] CHK001 Is it defined whose list of commands counts? [Clarity, Spec §Clarifications, FR-001]
- [ ] CHK002 Are the output channel and the exit code both specified for a request for help? [Completeness, Spec §FR-001]
- [ ] CHK003 Is the case of a command that isn't in the list specified? [Coverage, Spec §FR-003]

## Measurability and scope

- [ ] CHK004 Can "every command" be measured without a fixed list that grows old? [Measurability, Spec §FR-002, SC-001]
- [ ] CHK005 Does the spec say openly that the work was done under MG-4144 and that the planted fault isn't run? [Assumption, Spec §Background, Assumptions]

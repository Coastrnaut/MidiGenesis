# Profile Checklist: The studio starts with a profile of its own

**Purpose**: quality of the requirements for separate settings and keys
**Created**: 2027-01-01
**Feature**: [spec.md](../spec.md)

**Note**: an independent reader ticks these boxes; `[x]` means that the requirement is well written, not that code is done.

## Completeness and clarity

- [ ] CHK001 Is it clear that the value of the switch is a folder and not a bare name? [Clarity, Spec §Clarifications, FR-001]
- [ ] CHK002 Is it specified where keys go with a profile, and for how long? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the refusal of an unusable profile specified, with no fall back to the person's settings? [Coverage, Spec §FR-004]
- [ ] CHK004 Is the one thing that is shared on purpose named, with its reason? [Consistency, Spec §Edge Cases, FR-002]

## Measurability and scope

- [ ] CHK005 Can "leaves the person's things alone" be measured? [Measurability, Spec §SC-001, SC-002]
- [ ] CHK006 Does the spec say openly that no planted-fault log exists and that no test starts two profiles? [Assumption, Spec §Clarifications, Assumptions]

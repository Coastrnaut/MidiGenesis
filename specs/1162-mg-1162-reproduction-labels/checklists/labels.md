# Label-Contract Requirements Checklist: MG-1162 reproduction labels

**Purpose**: Unit tests for the requirements on origin and outcome rules, the RP-222 fields, the patched rule, the conflict flag and the refusal cases
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [ ] CHK001 - Is every leg record field named, including the RP-222 fields of FR-011, FR-012 and FR-015? [Completeness, Spec §FR-008, FR-011, FR-012, FR-015]
- [ ] CHK002 - Are the exact value spellings of `entry_verdicts` given, and is their relation to the MG-954 per-entry tokens stated? [Gap, Spec §FR-011]
- [ ] CHK003 - Is the order in which origin rules apply (when more than one could match) defined? [Gap, Spec §FR-001, FR-013]
- [ ] CHK004 - Is the order in which outcome rules apply defined, including zero entries and patched-with-failed? [Completeness, Spec §US3, Edge Cases]
- [ ] CHK005 - Is the origin of a Windows leg that is not on the record host defined? [Gap, Spec §FR-013]
- [ ] CHK006 - Are the inputs of the command (leg record source, per-entry verdict source, protocol leg map) named? [Gap, Spec §Assumptions]
- [ ] CHK007 - Is the form of a "request to label same-host or same-commit" specified? [Clarity, Spec §FR-004, US2]

## Requirement Clarity

- [ ] CHK008 - Is "patched" defined by observable facts (tree hash difference, applied patch list) and is a missing tree hash handled? [Clarity, Spec §FR-009]
- [ ] CHK009 - Is "independent (verified)" defined by the presence of two sha256 values and the build of the leg's own `source_sha`? [Clarity, Spec §FR-015]
- [ ] CHK010 - Is "disagrees with the RP-222 rules" for `label_conflict` defined in terms of data the command can read? [Clarity, Spec §FR-012]

## Requirement Consistency

- [ ] CHK011 - Do FR-003 and FR-015 state the same evidence for `independent (verified)`? [Consistency, Spec §FR-003, FR-015]
- [ ] CHK012 - Does the outcome set (with `failed`) agree with the original drafted acceptance (exact/tolerance/unavailable) through a stated decision? [Consistency, Spec §Input, Assumptions]
- [ ] CHK013 - Do FR-010 and FR-013 agree on native Linux legs? [Consistency, Spec §FR-010, FR-013]

## Acceptance Criteria Quality

- [ ] CHK014 - Are SC-001..SC-005 measurable over a named planted leg set? [Measurability, Spec §SC-001..005]
- [ ] CHK015 - Does FR-007 enumerate the refusal cases the test must contain? [Acceptance Criteria, Spec §FR-007]

## Edge Cases and Safety

- [ ] CHK016 - Are unknown verdicts, zero entries, the MG-1094 matrix and the never-write-over-records rule addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is overwriting an existing leg record addressed? [Gap, Edge Case]
- [ ] CHK018 - Is the leg list stated as research data, not hard-coded? [Assumption, Spec §Assumptions]

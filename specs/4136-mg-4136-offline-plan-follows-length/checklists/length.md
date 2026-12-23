# Length Requirements Quality Checklist: MG-4136 the offline plan follows a length given in the text

**Purpose**: Unit tests for the requirements of the length readers, the plan's length row, replay and the person's-way evidence
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality question satisfied; it says nothing about the implementation.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 Are the three length forms (seconds, minutes, bars) and their allowed ranges specified? [Completeness, Spec §FR-001, §FR-002, §Edge Cases]
- [ ] CHK002 Is the rule for which "N bars" phrase is the song's length written out word by word? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is what the plan's report shows for each form (the row's brief and plan values, kept or changed) specified? [Completeness, Spec §FR-004, contracts/length.md]

## Requirement Clarity

- [ ] CHK004 Is "within one section's rounding" defined with a number and a unit? [Clarity, Spec §FR-003, §Clarifications]
- [ ] CHK005 Is the choice between two stated lengths in one text defined? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK006 Do FR-006 (stored briefs unchanged) and US3 agree on which stored briefs get the note (no field vs reading 2)? [Consistency, Spec §FR-006, §US3]
- [ ] CHK007 Does FR-007 (the field wins) agree with the contract's first rule? [Consistency, Spec §FR-007, contracts/length.md]

## Acceptance Criteria Quality

- [ ] CHK008 Does each acceptance scenario of US1 name its stated length, its expected plan length and its row text? [Measurability, Spec §US1]
- [ ] CHK009 Is the planted fault (today's fixed 20 bars) tied to a countable outcome? [Measurability, Spec §SC-001]

## Scenario Coverage

- [ ] CHK010 Is the brief without a length (AC-2) covered with what its report must say? [Coverage, Spec §US2, §FR-005]
- [ ] CHK011 Is the case where sections are given separately (they win over a stated bar count) addressed? [Coverage, Gap]
- [ ] CHK012 Is a person's-way check required with its planted fault? [Coverage, Spec §SC-005]

## Edge Case Coverage

- [ ] CHK013 Are out-of-range lengths (over 3600 seconds, over 2048 bars, zero) defined, including what the plan says? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK014 Is the dependency on the pending MG-3949 stated with its scope boundary? [Dependency, Spec §Assumptions]
- [ ] CHK015 Is the compose route's existing handling of minutes and seconds stated, so that the stored-brief note does not claim otherwise? [Assumption, Spec §Assumptions, §Clarifications]

## Notes

- Judged one by one on 2026-12-22. Met as written: CHK001-010, 012, 014, 015. Fixed in the spec first, then ticked: CHK011 (given
  sections win, no bars row), CHK013 (out-of-range lengths are not read; the plan says "default", no unspecified message).

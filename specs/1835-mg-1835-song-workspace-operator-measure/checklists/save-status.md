# Save Status Requirements Quality Checklist: MG-1835

**Purpose**: Unit tests for the requirements of the confirmed save time
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Clarity

- [ ] CHK001 - Are "confirmed time" and "delay" defined with their start and end points? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is "during audition" defined so a test can set it up? [Clarity, Spec §Clarifications]
- [ ] CHK003 - Is the clock source stated? [Clarity, Spec §FR-001, Assumptions]

## Honesty and Coverage

- [ ] CHK004 - Are the unconfirmed cases (failed, refused, in flight) each stated? [Coverage, Spec §FR-003, Story 2]
- [ ] CHK005 - Is the read-back confirmation case stated with its source mark? [Coverage, Spec §FR-004]
- [ ] CHK006 - Is the behaviour while newer edits are pending stated? [Edge Case, Spec §FR-007]
- [ ] CHK007 - Are both store paths (immediate and writer thread) covered? [Coverage, Spec §Edge Cases]

## Compatibility

- [ ] CHK008 - Is the old route without a clock stated? [Consistency, Spec §FR-005]
- [ ] CHK009 - Is it stated that stored songs and the badge text are unchanged, and which song kinds are covered? [Consistency, Spec §FR-006, Input]

## Acceptance

- [ ] CHK010 - Are SC-001..SC-004 exact and checkable on a simulated clock? [Measurability, Spec §Success Criteria]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.

# Heard Checklist: shape, harmonize and restyle refuse a change that alters how region-locked bars sound

**Purpose**: Requirements quality of the shared refusal for the three commands
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 Is it specified for each of the three options of shape when it is refused? [Completeness, Spec §US1]
- [ ] CHK002 Are code, exit code and text of the refusal specified for all three commands? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the refusals that come first, and stay, listed? [Completeness, Spec §FR-003]
- [ ] CHK004 Is it specified that nothing is written when a run is refused? [Completeness, Spec §US1, §FR-001]

## Requirement Clarity

- [ ] CHK005 Is "heard as before" defined by the things that are compared? [Clarity, Spec §US1, data model]
- [ ] CHK006 Is it clear which kinds of region lock protect against a pedal or an expression value? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK007 Does the early refusal for locked sections agree with the shared check? [Consistency, Spec §Clarifications]
- [ ] CHK008 Do FR-003 and FR-004 leave no change unassigned? [Consistency, Spec §FR-003, §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK009 Is a change that ends before the locked bars addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK010 Is a lock on another track addressed, for the tempo and for controllers? [Coverage, Spec §Edge Cases]
- [ ] CHK011 Is an existing pedal or expression that the run takes away addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Are unreadable region locks addressed? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK013 Does each acceptance point of the ledger have a success criterion or a requirement? [Traceability, Spec §SC-001 to §SC-004]
- [ ] CHK014 Can the requirement for harmonize and restyle be shown, although neither makes such a change? [Measurability, Spec §Clarifications]

## Assumptions

- [ ] CHK015 Is the boundary to the pending MG-2272 stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.

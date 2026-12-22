# Kept Reply Checklist: A paid AI reply that cannot be used is kept and shown

**Purpose**: requirements quality of keeping, saving, privacy and closing
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer judged the requirement text to be good enough. It says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 Are all three failures of the ledger (refused, not saved, not applied) named with what the person can then do? [Completeness, Spec §FR-002]
- [ ] CHK002 Is it defined for both connections who writes the file and when? [Completeness, Spec §FR-001]
- [ ] CHK003 Is every moment listed at which the only copy could be lost? [Completeness, Spec §FR-004]
- [ ] CHK004 Is it said what happens when deleting the file fails? [Gap]

## Requirement Clarity

- [ ] CHK005 Is "saved in full" defined, so that a redacted file is not mistaken for the whole reply? [Clarity, Spec §FR-003]
- [ ] CHK006 Is "the place" limited to values that a person can act on? [Clarity, Spec §FR-003]
- [ ] CHK007 Is the default answer of the question given? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Do the rules for the Claude API files and for the Claude Code files agree with MG-3588 FR-016? [Consistency, Spec §FR-006]
- [ ] CHK009 Is deleting consistent with the need to keep call records for the budget? [Consistency, Spec §FR-007]
- [ ] CHK010 Do the requirements agree with the rule that nothing is sent again by itself? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK011 Can "still available" be measured without judgement? [Measurability, Spec §SC-001]
- [ ] CHK012 Is there a criterion that fails for a panel that forgets the text? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are a failed call with text, a cancelled call and a deliberate discard told apart? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is it defined what the next reply does to an earlier kept one? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is a result that no store can take before Apply covered? [Coverage, Spec §1.2]

## Dependencies and Assumptions

- [ ] CHK016 Is the brief part of the same panel explicitly in or out? [Assumption, Spec §Assumptions]
- [ ] CHK017 Is it stated how long saved replies stay? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.

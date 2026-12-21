# Records Checklist: Served and pinned model shown and recorded everywhere

**Purpose**: Check how well the requirements for field meaning, missing names, older records, the check and drafts are written
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that code exists or works.

## Requirement Completeness

- [ ] CHK001 Are the outputs that must carry both names listed one by one? [Completeness, Spec §US2]
- [ ] CHK002 Is it stated which outputs are left out, and why? [Completeness, Spec §Assumptions]
- [ ] CHK003 Is it stated what a finding of the check must name? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Are "served" and "pinned" defined before they are used? [Clarity, Spec §Input]
- [ ] CHK005 Is "not reported" separated from "nothing answered"? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is it clear which name is the pinned one in a run whose settings hold the exact name? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 Do the rules for a call without an answer agree between the edge cases, the clarifications and the contract of the check? [Consistency, Spec §Edge Cases]
- [ ] CHK008 Does the studio wording rule for "no pin" agree with the empty pinned name in the records? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Is the number of findings given for good outputs and for each planted fault? [Measurability, Spec §SC-002]
- [ ] CHK010 Does each criterion name the change that must make its test fail? [Measurability, Spec §SC-001 to §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the case covered where two drafts have different pins but the same served model? [Coverage, Spec §US3]
- [ ] CHK012 Is it stated what readers and the check do with outputs from before this feature? [Coverage, Spec §FR-006]
- [ ] CHK013 Is it stated that stored drafts with equal names keep their bytes? [Coverage, Spec §FR-006]

## Privacy

- [ ] CHK014 Is it stated that no key, hint or request text is added, with a scenario that decides it? [Privacy, Spec §FR-007]

## Notes

- `/speckit-implement` reads these marks and does not change them.

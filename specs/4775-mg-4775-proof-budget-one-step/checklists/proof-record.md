# Proof Record Checklist: The last proof send can't be taken twice, and a cut-off line doesn't stop all proof sends

**Purpose**: Check that the requirements for the one booking step, cut-off lines, damage and unchanged limits are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all steps that must happen under one lock named? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it stated what is refused, and what isn't counted, when the limit is used up? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all places that count used sends named and bound to one rule? [Completeness, Spec §FR-007, §FR-010, §FR-011]

## Requirement Clarity

- [ ] CHK004 Is "cut-off line" defined so that two readers would sort every line the same way: booking, cut off or damage? [Clarity, Spec §FR-003, §FR-006, data-model]
- [ ] CHK005 Is the value of a cut-off line a number, for the total and for each share? [Clarity, Spec §FR-003, Assumptions]
- [ ] CHK006 Is it clear what the message about damage must hold? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 Do "counts in every share" and "doesn't stop later sends" fit together, also when several lines are cut off? [Consistency, Spec §FR-003, §FR-004]
- [ ] CHK008 Do the shares (4, 6, 4, 10) and the total (24) agree everywhere? [Consistency, Overview, Key Entities]
- [ ] CHK009 Does the report rule in FR-010 fit the rule for a spent share? [Consistency, Spec §FR-010, §FR-011]

## Acceptance Criteria Quality

- [ ] CHK010 Can each success criterion be measured with a count? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK011 Does the race criterion cover both limits, the share and the total? [Measurability, Spec §SC-001, User Story 1]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are a missing record, a record held by another program and a booking that can't be written covered? [Coverage, Edge Cases]
- [ ] CHK013 Are a whole last line without a line end and a line of empty bytes covered? [Edge Case]
- [ ] CHK014 Is an older version of the studio that books at the same time covered? [Edge Case, Gap]
- [ ] CHK015 Is it stated how a person goes on after damage, without a repair by the studio? [Recovery, Spec §FR-006, Assumptions]

## Limits, Privacy and Wording

- [ ] CHK016 Is it excluded that a limit is raised, reset or given back? [Coverage, Spec §FR-008]
- [ ] CHK017 Is it stated that old records stay readable and normal bytes don't change? [Completeness, Spec §FR-009, §SC-004]
- [ ] CHK018 Are the new texts that a person can see listed for the owner? [Traceability, research R5]

## Notes

- Items stay open for the outside judge. `/speckit-implement` reads this state and doesn't change it.

# Ledger Checklist: An egress capture names the attempt it observed

**Purpose**: Check how well the requirements for captures, the two refusals and the ledger file are written
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that code exists or works.

## Requirement Completeness

- [ ] CHK001 Are all four names that a capture must hold listed? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it specified what a refusal tells the operator? [Completeness, Spec §FR-002, §US2]
- [ ] CHK003 Is the fate of captures in the earlier version specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Is "another attempt" defined, the stage included? [Clarity, Spec §FR-004]
- [ ] CHK005 Is it clear which folder name counts when the folder is typed in different ways? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is the comparison of names defined for upper and lower case? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK007 Is one reason fixed for a capture that breaks two rules at once? [Consistency, Spec §Clarifications, §Edge Cases]
- [ ] CHK008 Do the new refusals leave the existing refusals and their codes alone? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK009 Does each criterion name the test that decides it and what makes it fail? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 Can the second rule be decided apart from the first one? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is reuse of a capture within one attempt covered? [Coverage, Spec §US2]
- [ ] CHK012 Are ledgers written before the feature covered? [Coverage, Spec §FR-006]
- [ ] CHK013 Is a run folder without a name of its own, such as the root of a drive, covered? [Edge Case, Gap]

## Dependencies and Assumptions

- [ ] CHK014 Is it stated what the check cannot prove? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these marks and does not change them.

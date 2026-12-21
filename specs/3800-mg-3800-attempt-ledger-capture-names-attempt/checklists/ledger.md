# Ledger Checklist: An egress capture names the attempt it observed

**Purpose**: Check how well the requirements for captures, the two refusals and the ledger file are written
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that code exists or works.

## Requirement Completeness

- [x] CHK001 Are all four names that a capture must hold listed? [Completeness, Spec §FR-001]
- [x] CHK002 Is it specified what a refusal tells the operator? [Completeness, Spec §FR-002, §US2]
- [x] CHK003 Is the fate of captures in the earlier version specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is "another attempt" defined, the stage included? [Clarity, Spec §FR-004]
- [x] CHK005 Is it clear which folder name counts when the folder is typed in different ways? [Clarity, Spec §Edge Cases]
- [x] CHK006 Is the comparison of names defined for upper and lower case? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 Is one reason fixed for a capture that breaks two rules at once? [Consistency, Spec §Clarifications, §Edge Cases]
- [x] CHK008 Do the new refusals leave the existing refusals and their codes alone? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK009 Does each criterion name the test that decides it and what makes it fail? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK010 Can the second rule be decided apart from the first one? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [x] CHK011 Is reuse of a capture within one attempt covered? [Coverage, Spec §US2]
- [x] CHK012 Are ledgers written before the feature covered? [Coverage, Spec §FR-006]
- [x] CHK013 Is a run folder without a name of its own, such as the root of a drive, covered? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK014 Is it stated what the check cannot prove? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these marks and does not change them.
- Reviewed on 2026-12-21, item by item against the spec. 13 items held as written. CHK013 did not: the edge case was missing
  and was added to the spec first.

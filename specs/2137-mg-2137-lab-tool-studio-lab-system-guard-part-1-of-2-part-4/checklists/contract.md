# Contract Checklist: A renamed lab output field fails its reader's contract test

**Purpose**: Review whether the requirements for the contract check are complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. The lead's brief asks the feature agent to review.

## Requirement Completeness

- [x] CHK001 Are the outputs that belong to the contract named one by one? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 Is it stated what the refusal message must hold? [Completeness, Spec §FR-003]
- [x] CHK003 Is it stated that the output must be new and not recorded, with the reason? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK004 Is "renamed" clear as the old name being absent, so that no guess about the new name is needed? [Clarity, Spec §FR-003]
- [x] CHK005 Is the rule for fields inside lists unambiguous, the empty list included? [Clarity, Spec §Edge Cases, §FR-007]

## Consistency and Measurability

- [x] CHK006 Do the added-field rule and the rename rule agree? [Consistency, Spec §FR-003, §FR-005]
- [x] CHK007 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]

## Coverage

- [x] CHK008 Are requirements written for a contract row that no longer matches its reader? [Coverage, Spec §FR-006]
- [x] CHK009 Is a lab command that fails covered? [Coverage, Spec §Edge Cases]
- [x] CHK010 Are privacy, provider and held-out limits stated? [Coverage, Spec §FR-008]

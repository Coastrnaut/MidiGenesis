# Guards Checklist: Four guards on lab candidates

**Purpose**: Review whether the requirements for the four guards are complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. The lead's brief asks the feature agent to review.

## Requirement Completeness

- [x] CHK001 Is every reason for a stale rank named? [Completeness, Spec §FR-002]
- [x] CHK002 Is it stated which duplicate is listed and what it says about the others? [Completeness, Spec §FR-005]
- [x] CHK003 Is it stated where the warnings are shown? [Completeness, Spec §FR-007, §FR-008]

## Requirement Clarity

- [x] CHK004 Is "identical across seeds" defined by strategy, role, parameter values and fingerprint? [Clarity, Spec §Clarifications]
- [x] CHK005 Is "does not separate" defined by a value that can be compared? [Clarity, Spec §Clarifications, §FR-007]
- [x] CHK006 Is "unvaried" defined per strategy, with the reason? [Clarity, Spec §Clarifications, §FR-008]

## Consistency

- [x] CHK007 Do the skipped candidates and the unchanged ids agree with the budget rule? [Consistency, Spec §Clarifications, §FR-006]
- [x] CHK008 Does the unchanged `lab rank` output agree with the new option? [Consistency, Spec §FR-004]

## Coverage and Measurability

- [x] CHK009 Are the cases without a warning stated (one candidate, unknown values, no factor named)? [Coverage, Spec §Edge Cases]
- [x] CHK010 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]
- [x] CHK011 Is it stated which recorded files may change and which may not? [Coverage, Spec §FR-009, §SC-004]

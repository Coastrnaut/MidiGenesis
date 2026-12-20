# Reopen and Parity Requirements Quality Checklist: MG-3775

**Purpose**: Unit tests for the requirements of the reopened plan view and the plan-value parity
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the work is done. `/speckit-implement`
reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Is the closed list of section states defined with a rule order? [Completeness, Spec §Clarifications]
- [x] CHK002 - Is it stated which tasks belong to a section (bar overlap, song-wide tasks excluded)? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is it stated when the list is shown and when it is hidden? [Completeness, Spec §FR-001, §FR-004]
- [x] CHK004 - Is what the plan card shows after a reopen specified, with its source wording? [Completeness, Spec §FR-002, contracts/plan-sections-list.md]

## Requirement Clarity

- [x] CHK005 - Is "exactly as the CLI's accept-plan-value list does" made concrete (same decisions, same adopted tempo and metre)? [Clarity, Spec §FR-005]
- [x] CHK006 - Is the row format of the list specified? [Clarity, contracts/plan-sections-list.md]
- [x] CHK007 - Is it clear which part of AC-4 is already met and which is new? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Do the "approved" state and guided mode's rule (a task succeeds only after approval) agree? [Consistency, Spec §Clarifications]
- [x] CHK009 - Is the list's refresh rule consistent with "no provider contact on reopen"? [Consistency, Spec §FR-003, §FR-007]

## Acceptance Criteria Quality

- [x] CHK010 - Are both acceptance tests named with measurable outcomes (all sections listed, 4 of 4 lists equal, 0 calls)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is the not-yet-adopted case (plan review on reopen) covered? [Coverage, Spec §US1 scenario 3]
- [x] CHK012 - Are unreadable session and unreadable adopted plan cases specified without invented states? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the no-conflict plan case covered for the choice? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [x] CHK014 - Is accessibility specified (states in words, a named list)? [Accessibility, Spec §FR-006, contracts]
- [x] CHK015 - Is the offline, mock-only test setup stated? [Privacy, Spec §Assumptions]

## Notes

- Reviewed by the feature agent before analyze; items are ticked only when the spec, plan or contract meets them.

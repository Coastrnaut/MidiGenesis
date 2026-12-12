# Requirements Review Checklist: Keep the plan value per conflicting field in the AI song flow

**Purpose**: Requirements-quality review (UI completeness, clarity, consistency, accessibility, edge cases, offline)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Is the content of each conflict control (field, brief value, plan value) specified? [Completeness, Spec §FR-001]
- [x] CHK002 Is the default state of each choice specified? [Completeness, Spec §FR-001]
- [x] CHK003 Are the decision record fields at adoption specified? [Completeness, Spec §FR-003]
- [x] CHK004 Is the lifetime of the choices (cleared on approval and on a new plan) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is the placement of the choices in the step panel defined? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the precedence between a choice and the Plan editor's typed value unambiguous? [Clarity, Spec §US3]
- [x] CHK007 Is the status feedback after approval defined well enough to test? [Clarity, Spec §US3, Gap]

## Requirement Consistency

- [x] CHK008 Is the reopen edge case consistent with "choices not remembered on reopen"? [Consistency]
- [x] CHK009 Is the decision vocabulary the same as MG-674 and MG-1279 (plan_accepted/brief_kept; accept_plan_value/default/invalid_plan_value)? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-003 countable? [Measurability]
- [x] CHK011 Does each AC include the failing behaviour of today (generic text, single choice, silent switch)? [Acceptance]

## Scenario, Edge Case and Accessibility Coverage

- [x] CHK012 Is the no-conflict case defined? [Edge Case, Spec §US1]
- [x] CHK013 Is the unappliable plan value case defined? [Edge Case]
- [x] CHK014 Are keyboard reachability and non-colour cues required? [Accessibility]

## Offline and Owner Decisions

- [x] CHK015 Is "no provider contact from choices" stated? [Spec §FR-005]
- [x] CHK016 Is FC-039 stated? [Spec §FR-005]
- [x] CHK017 Is the offscreen, mock-only test rule stated? [Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
- Review 2026-12-12 (lead agent): 17/17 met after two spec fixes. CHK007: FR-004a defines the status line after
  approval (each conflicting field, value used, plan or brief). CHK008: the reopen edge case now says choices are shown
  off and not remembered, matching the Clarifications.

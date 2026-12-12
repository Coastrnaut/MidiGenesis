# Requirements Review Checklist: Keep the plan value per conflicting field in the AI song flow

**Purpose**: Requirements-quality review (UI completeness, clarity, consistency, accessibility, edge cases, offline)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 Is the content of each conflict control (field, brief value, plan value) specified? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the default state of each choice specified? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the decision record fields at adoption specified? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the lifetime of the choices (cleared on approval and on a new plan) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is the placement of the choices in the step panel defined? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is the precedence between a choice and the Plan editor's typed value unambiguous? [Clarity, Spec §US3]
- [ ] CHK007 Is the status feedback after approval defined well enough to test? [Clarity, Spec §US3, Gap]

## Requirement Consistency

- [ ] CHK008 Is the reopen edge case consistent with "choices not remembered on reopen"? [Consistency]
- [ ] CHK009 Is the decision vocabulary the same as MG-674 and MG-1279 (plan_accepted/brief_kept; accept_plan_value/default/invalid_plan_value)? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001..SC-003 countable? [Measurability]
- [ ] CHK011 Does each AC include the failing behaviour of today (generic text, single choice, silent switch)? [Acceptance]

## Scenario, Edge Case and Accessibility Coverage

- [ ] CHK012 Is the no-conflict case defined? [Edge Case, Spec §US1]
- [ ] CHK013 Is the unappliable plan value case defined? [Edge Case]
- [ ] CHK014 Are keyboard reachability and non-colour cues required? [Accessibility]

## Offline and Owner Decisions

- [ ] CHK015 Is "no provider contact from choices" stated? [Spec §FR-005]
- [ ] CHK016 Is FC-039 stated? [Spec §FR-005]
- [ ] CHK017 Is the offscreen, mock-only test rule stated? [Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.

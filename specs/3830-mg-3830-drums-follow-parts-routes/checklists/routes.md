# Routes Checklist: Drums that follow the parts in the tools and the window

**Purpose**: Review the quality of the requirements for the tool and window routes
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text good enough, not that the work is done.

## Requirement Completeness

- [x] CHK001 Is every way the dialog can create a song named, so none can ignore the switch without a word? [Completeness, Spec §FR-002]
- [x] CHK002 Are the refusal of a value that is not true or false and its effect (nothing written) a requirement, not only an edge case? [Completeness, Spec §FR-003]
- [x] CHK003 Is it stated where a person can see afterwards that the rule was used, for both routes? [Completeness, Spec §Clarifications, §FR-006]
- [x] CHK004 Are the provider rules stated: no changed text, no added request, no resend, no switch of provider? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 Is "the notes equal" defined with the fields compared, for each route? [Clarity, Spec §FR-004]
- [x] CHK006 Are "the window" and "the tools that make a song" bounded, with what is left out named? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK007 Does the comparison before revision rounds agree with the edge case that rounds may change notes? [Consistency, Spec §FR-004, §Edge Cases]
- [x] CHK008 Do the titles in the edge case, the contract and the present title rule agree? [Consistency, Spec §Edge Cases, contracts/routes.md]

## Acceptance Criteria Quality

- [x] CHK009 Can a route that ignores the switch be told apart from a working one by the success criteria? [Measurability, Spec §SC-002]
- [x] CHK010 Is "unchanged without the rule" measurable for requests, songs and tool results? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 Are songs without drums or without other parts covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is the case where the model's plan is replaced by the offline plan covered? [Coverage, Spec §US1]

## Non-Functional Requirements

- [x] CHK013 Are a spoken name and keyboard use required for the switch? [Accessibility, Spec §FR-001]
- [x] CHK014 Are the permission and the untouched main version stated for the tool? [Security, Spec §US2, §Assumptions]

## Notes

- Reviewed 2026-12-21 against spec, plan and contract. CHK002 and CHK004 were not met at first: FR-003 and FR-002 were extended.

# Template Screening Requirements Checklist: The template panel shows the screening result and its explanation

**Purpose**: Requirements-quality review of the row and area wordings, the core match, the no-guess rule, typed values and
accessibility of MG-3944
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is the row wording specified for no finding, one finding and several findings? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Is the area wording specified for no finding, one, several, and no template listed? [Gap fixed, Spec §FR-002]
- [x] CHK003 - Is the typed-value part specified, including which values and in what order? [Completeness, Spec §FR-003, §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is it clear that the explanation lines are the core notice text unchanged? [Clarity, Spec §FR-002, §SC-001]
- [x] CHK005 - Is it clear which refusal codes count as screening refusals? [Clarity, data-model.md]
- [x] CHK006 - Is it clear that rows describe the template's own texts, never typed values? [Clarity, Spec §FR-001, §Clarifications]

## Requirement Consistency

- [x] CHK007 - Do the spec scenarios, the data model and the contract give the same wordings? [Consistency, contracts/template-screening.md]
- [x] CHK008 - Is the status line's behaviour consistent between the spec (kept) and the plan (unchanged messages)? [Consistency, Spec §FR-003, contracts]

## Scenario and Edge Case Coverage

- [x] CHK009 - Is the no-guess case (a refusal the core does not explain) specified with its expected result? [Coverage, Spec §US2, §FR-004]
- [x] CHK010 - Are long runs of hidden characters covered by the core's shortened text? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is the built-in catalogue's expected result (all nothing found) measurable? [Measurability, Spec §SC-002]

## Non-Functional (Accessibility, Safety)

- [x] CHK012 - Are the area's accessible name and the row tooltip specified, text not colour? [Accessibility, Spec §FR-005, §FR-006]
- [x] CHK013 - Is it stated that the hidden character itself is never shown? [Safety, Spec §Edge Cases, plan Constraints]
- [x] CHK014 - Is it stated that nothing else changes and nothing is sent? [Scope, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK015 - Is the test seam for planted templates documented as replacing the source in tests only, with the built-in catalogue unchanged? [Assumption, Spec §Assumptions, research.md R2]

## Notes

- Reviewed 2026-12-22 against spec, plan, data model and contract. Fix made during review: the area's singular and plural
  wording and the empty area with no template listed (FR-002, data-model; CHK002).

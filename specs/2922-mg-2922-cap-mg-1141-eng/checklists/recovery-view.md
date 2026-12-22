# Recovery View Checklist: MG-2922

**Purpose**: Requirements quality review for the recovery view of an AI song run
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Requirement Completeness

- [x] CHK001 Is "complete" defined in terms the record can decide (every requested role has an outcome)? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK002 Is the skipped list required even when the run is complete, including the empty case? [Completeness, Spec §FR-001, US1 scenario 2]
- [x] CHK003 Is every field of the view listed, including unknown roles? [Completeness, Spec §Key Entities]

## Requirement Clarity

- [x] CHK004 Is "damaged part" defined (fallback outcome) and its reason code source named? [Clarity, Clarifications]
- [x] CHK005 Is "run order" defined by reference to an existing order? [Clarity, Spec §Assumptions]
- [x] CHK006 Is the damaged count defined as a count of roles, not of outcomes? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK007 Do the recover rules in FR-004 and the edge case "not run before the damage" agree? [Consistency, Spec §FR-004, Edge Cases]
- [x] CHK008 Does "never attempted" exclude roles before the damaged part, as the edge case says? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK009 Are the counts in SC-001 and SC-002 tied to named fixtures? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK010 Are both planted views described precisely enough to build? [Measurability, Spec §FR-005]

## Scenario and Edge Coverage

- [x] CHK011 Are the no-damage, damage-with-later-roles and damage-without-later-roles cases each covered? [Coverage, US2 scenarios 1-3]
- [x] CHK012 Are more than one damaged part and unknown roles covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK013 Is it stated that the view sends nothing and changes no existing record? [Non-functional, Spec §SC-004, Clarifications]
- [x] CHK014 Is the dependency on the MG-1141 outcome fields and the MG-2826 requested/optional rule recorded? [Assumption]

## Notes

- Reviewed by the feature agent before analyze; fixes made in spec.md where an item failed.

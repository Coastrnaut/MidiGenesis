# Test-Quality Checklist: Window user flows (MG-3840)

**Purpose**: Review whether the requirements for the window flow tests are complete, clear and honest about scope
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Does every one of the seven named rows have either a requirement for a test or a stated reason it stays open? [Completeness, Spec §Scope finding, §FR-007]
- [ ] CHK002 Are the 12 View > Panels commands named individually? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the starting state and expected end state given for each covered flow? [Completeness, Spec §US1-US5]
- [ ] CHK004 Is the failure-paths row S-19 named as changing together with W7-118? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 Is "planted fault" defined, including where the planted run happens? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "the window's song shows it" defined measurably for W7-67? [Clarity, Spec §Clarifications]
- [ ] CHK007 Are the time bounds for the W7-118 starts given as numbers? [Clarity, Spec §US5, §FR-006]
- [ ] CHK008 Is the shell used by the window tests stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 Do the plants in the user stories, the data model and the contract agree for every row? [Consistency]
- [ ] CHK010 Is the count of covered rows consistent between the scope finding, FR-007 and SC-001? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 Does each covered row name the failing step text its plant must produce? [Measurability, contracts/flow-steps.md]
- [ ] CHK012 Is there a control for W7-118 so a non-start is not mistaken for every start? [Measurability, Spec §US5 AS4]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are modal dialogs that never appear required to fail rather than hang? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is a hung child program bounded and stopped, and only that program? [Edge Case, Spec §Edge Cases, §FR-008]
- [ ] CHK015 Is the undo step after the register planner covered? [Coverage, Spec §US2 AS2]

## Non-Functional Requirements

- [ ] CHK016 Are offline/no-provider and no-network constraints stated? [Privacy, Spec §FR-008, §SC-004]
- [ ] CHK017 Is it stated that the tests never use the person's real settings store? [Privacy, Spec §Assumptions, plan Constraints]
- [ ] CHK018 Is the Windows-only scope of W7-118 justified? [Platform, Spec §Clarifications]

## Scope Honesty

- [ ] CHK019 Are the reasons for keeping W7-01 and W7-117 open specific and measured, not assumed? [Assumption, Spec §Scope finding]
- [ ] CHK020 Is each open row given a proposed next step (split) the lead can allocate? [Traceability, Spec §Scope finding, §SC-002]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.

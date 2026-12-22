# Requirement Quality Checklist: MG-2469 stale palette runs and late results after a cancel

**Purpose**: Unit tests for the requirements writing of MG-2469 (completeness, clarity, consistency, coverage)
**Created**: 2026-12-21

`[x]` means the reviewer found the requirement-quality criterion satisfied; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the code and the exact reason text of a stale palette refusal specified? [Completeness, Spec §FR-002]
- [x] CHK002 - Is what the studio does after a refusal (list, query, status, open state) specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the rule that decides a late candidate defined without undefined terms? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the planted faults for all three tests named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "stale" defined for every combination of recorded and current revision, including none? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "material committed before the cancel is still present" stated measurably (note for note, every branch head)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the order of the late list stated? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 - Do FR-005, the data model and the contract give the same late rule and order? [Consistency, Plan, Contract]
- [x] CHK009 - Does the reason text match between FR-002 and the data model? [Consistency, Spec §FR-002]
- [x] CHK010 - Do the user stories map one to one onto backlog.r8_196.ac01..ac03? [Consistency, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are the no-song, panel/setting entry, two-late-results and duplicate-result cases addressed? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the never-cancelled session case for the late list covered? [Coverage, Spec §US3]

## Non-Functional (no resend, privacy, Qt-free)

- [x] CHK013 - Is it stated that a refused run and a late-list read send and resend nothing and admit no request? [Coverage, Spec §FR-003, §FR-006]
- [x] CHK014 - Is it stated that the late list carries ids and hashes only (no musical or transcript content)? [Privacy, Plan §Constitution]
- [x] CHK015 - Is it stated that the check and the list are Qt-free core and that goldens stay byte-identical? [Constraint, Spec §SC-003, §Assumptions]

## Acceptance Criteria Quality

- [x] CHK016 - Are the test names and the pass condition (3 of 3 planted faults caught) measurable? [Measurability, Spec §SC-001, §SC-002]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.

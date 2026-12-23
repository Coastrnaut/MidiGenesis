# Answers-Kept Checklist: A composer run without tools keeps each paid proposal (MG-4103)

**Purpose**: Review the quality of the requirements for keeping tools-off composer answers as they arrive
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/composer-answers.md](../contracts/composer-answers.md)

**Note**: `[x]` means a reviewer judged the requirement text to meet the item; it does not mean the code is done. Boxes
are left open for a reader who did not write the spec.

## Requirement Completeness

- [ ] CHK001 - Is the moment an answer must be stored stated (before the next request of the run)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it stated which answers are stored (those that bring proposals) and what happens with an answer without proposals? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK003 - Is the content of the run's record named (every request, a failed one included, and the failure)? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the behaviour on a storing failure fully stated (stop before the next request, failed state, reason in the status)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "shown" defined (listed for approval, and when)? [Clarity, Spec §FR-002, §Assumptions, Clarifications]
- [ ] CHK006 - Is "a crash" defined for the tests (how it is simulated)? [Clarity, Spec §Assumptions]
- [ ] CHK007 - Is "nothing is sent again by itself" stated as a count (0 requests on reopening)? [Clarity, Spec §SC-002]

## Requirement Consistency

- [ ] CHK008 - Is "exactly once each" consistent with storing during the run and again at its end? [Consistency, Spec §FR-002, §Edge Cases]
- [ ] CHK009 - Is the out-of-scope resume consistent between the clarifications, US2 and FR-005? [Consistency, Spec §FR-005, Clarifications]
- [ ] CHK010 - Are the counts of SC-003 (2 requests, 1 kept) consistent with US3's scenario? [Consistency, Spec §SC-003, §US3]

## Acceptance Criteria Quality

- [ ] CHK011 - Can each of SC-001..SC-003 be counted from the test without judgement? [Measurability, Spec §SC]
- [ ] CHK012 - Is the planted fault named and tied to the tests that must detect it? [Acceptance, Spec §FR-008, §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Is cancellation during a run covered (kept answers, nothing further sent)? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Are locks and a stale reviewed version covered as unchanged refusals? [Coverage, Spec §Edge Cases, §FR-007]
- [ ] CHK015 - Are runs with tools on and offline runs stated as unchanged? [Coverage, Spec §FR-007]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 - Are the tests described as the person's way through the composer session with a stand-in model and no network or spend? [Non-functional, Spec §FR-008]
- [ ] CHK017 - Is "no change to stored formats" stated and consistent with the plan's data model? [Assumption, Spec §Assumptions, Data model]
- [ ] CHK018 - Is the dependency (MG-4048) named? [Dependency, Spec §Input]

## Notes

- `/speckit-implement` reads this checklist and does not change its markers.

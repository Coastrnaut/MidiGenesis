# Branch Backup Requirements Quality Checklist: MG-2458

**Purpose**: Unit tests for the requirements of branch backup, rotation guard, restore and the planted fault
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the branches a scheduled backup must hold stated for every branch kind, not only the edit branch? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "every version on it" defined, including versions shared with main from before the branch was made? [Completeness, Spec §Key Entities]
- [x] CHK003 - Are the restore outcomes for the edit branch (head version and content) both stated? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the rotation outcome stated for both the guarded case and the control case? [Completeness, Spec §FR-003]
- [x] CHK005 - Are the live-song outcomes of a restore as a new workspace stated (main head, other edits)? [Completeness, Spec §FR-004]
- [x] CHK006 - Is the effect of an in-song restore on other branches' heads stated? [Completeness, Spec §US2 scenario 2]

## Requirement Clarity

- [x] CHK007 - Is "unpromoted edit branch" defined by its kind and by how it is created? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are tick times, the interval and the keep counts given as numbers? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "only the oldest backup holds it" defined in a way a test can set up without discarding branches? [Clarity, Spec §Assumptions]
- [x] CHK010 - Is "same content" defined through a measurable identity? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK011 - Do the keep counts in US1 scenarios 1 and 3 agree with the clarifications (7 during ticks, 2 for the plan)? [Consistency]
- [x] CHK012 - Do FR-005 and SC-003 agree on exactly one new version and one undo? [Consistency, Spec §FR-005, §SC-003]

## Acceptance Criteria Quality

- [x] CHK013 - Are SC-001..SC-004 stated as counts that can be checked objectively? [Measurability, Spec §SC]
- [x] CHK014 - Is each acceptance test name tied to its acceptance criterion? [Traceability, Spec §US1, §US2]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is a tick that is not due covered, with its expected outcome? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the planted fault of the ledger ("MG-348 behaviour reverted") required to make each test fail? [Coverage, Spec §FR-007]
- [x] CHK017 - Are out-of-scope failures (power loss) named? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 - Are offline and no-provider constraints stated? [Non-Functional, Spec §Assumptions]
- [x] CHK019 - Is byte-identity of goldens, fixtures and schema required? [Non-Functional, Spec §FR-006, §SC-004]
- [x] CHK020 - Is the predecessor (MG-348, pass) named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state but does not change its markers.

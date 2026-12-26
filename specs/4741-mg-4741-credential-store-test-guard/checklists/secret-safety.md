# Secret Safety Checklist: A test run can never read, overwrite or delete the person's stored keys

**Purpose**: Check that the requirements for protecting stored keys during test runs are complete, clear and measurable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This custom checklist is reviewer-owned. `[x]` means the reviewer judged that the requirement text meets the
criterion; it does not mean the code is done. The builder leaves every box open for an outside judge.

## Requirement Completeness

- [x] CHK001 - Are all three actions (read, write, delete) covered for each platform store and the command-line key ring? [Completeness, Spec §FR-001, §FR-005]
- [x] CHK002 - Is every kind of stored secret either named as covered or named as outside with a reason? [Completeness, Spec §FR-006, §Assumptions]
- [x] CHK003 - Is the behaviour with the guard off specified as fully as the behaviour with it on? [Completeness, Spec §FR-007]
- [x] CHK004 - Is it specified what happens to existing tests whose targets do not follow the rule? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK005 - Is "test target" defined so that two readers would accept and refuse the same names? [Clarity, Spec §FR-002]
- [x] CHK006 - Is "before any call to the operating system" clear enough to be counted? [Clarity, Spec §FR-001, §SC-001]
- [x] CHK007 - Is the refusal's code given exactly, and is what the message must and must not contain stated? [Clarity, Spec §FR-004]
- [x] CHK008 - Is the exact value that turns the guard on stated? [Clarity, Spec §FR-001, §Edge Cases]

## Requirement Consistency

- [x] CHK009 - Do the clarification on in-memory stand-ins and FR-001 say the same thing about what the rule covers? [Consistency, Spec §Clarifications, §FR-001]
- [x] CHK010 - Is the answer for a refused read consistent between the user stories, FR-003 and the key-ring rule? [Consistency, Spec §FR-003, §FR-005]
- [x] CHK011 - Is the order of the key-shape answer and the refusal consistent with "same codes as before"? [Consistency, Spec §Edge Cases, §FR-007]

## Acceptance Criteria Quality

- [x] CHK012 - Can each success criterion be decided by a count or a pass/fail result? [Measurability, Spec §SC-001..SC-005]
- [x] CHK013 - Is it stated how a deliberately broken guard is shown without risk to a real key? [Measurability, Spec §FR-009, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are names that nearly match a test target listed with their expected result? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is a change of the variable during a run addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is it specified what the person sees when a save or a removal is refused? [Coverage, Spec §US1, §FR-008]

## Dependencies & Assumptions

- [x] CHK017 - Is the limit of the feature stated for programs started without the variable? [Assumption, Spec §Assumptions]
- [x] CHK018 - Is the reuse of the existing variable, with its existing meaning, stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Judged by the outside judge (a936c37bff2abf778), judge-files/4741.md: CHK001 and CHK003 to CHK018 met at a71737b63f, CHK002
  met at the second look, 7212758e37. Ticked on 2026-12-25 on the lead's word.

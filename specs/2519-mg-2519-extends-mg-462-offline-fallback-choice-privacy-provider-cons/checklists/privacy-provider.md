# Privacy and Provider Requirements Checklist: MG-2519 offline finish after a stop

**Purpose**: Unit tests for the requirements of the offline finish (announced, explicit choice, no resend, unchanged wording,
no-equivalence wording, planted reverted behaviour)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Is every stop kind given a defined song source and reason? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK002 - Is the announcement wording for each offline finish stated (budget, brief, stopped run)? [Completeness, Spec §FR-002, §Clarifications]
- [ ] CHK003 - Is the offer text and when it applies defined? [Completeness, Spec §FR-003, US2/AC1]
- [ ] CHK004 - Are the comparison's per-track and total fields all named? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "accepted plan" defined? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the form of the explicit choice and the handling of other values stated? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "shared note" defined by the values compared? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 - Are the reasons in FR-001 consistent with the edge cases and US1/US2? [Consistency]
- [ ] CHK009 - Is the "only by explicit choice" rule of US2 consistent with MG-462's explicit-decision rule? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the three planted faults named, one per test? [Acceptance Criteria, Spec §FR-006]
- [ ] CHK011 - Are success criteria countable (100% of stop kinds, 3 of 3 planted, 0 calls)? [Measurability, Spec §SC-001..SC-003]

## Offline, Provider and Privacy Rules

- [ ] CHK012 - Does the spec require that the choice run sends and resends nothing? [Coverage, Spec §FR-003]
- [ ] CHK013 - Does the spec keep existing summary fields and wording unchanged? [Scope, Spec §FR-004]
- [ ] CHK014 - Does the spec forbid any equivalence claim, including when notes match? [Coverage, Spec §US3/AC2]
- [ ] CHK015 - Does the spec say that mocks only are used and keys are planted at run time? [Coverage, Spec §FR-007]
- [ ] CHK016 - Is the save-failure stop excluded from an offline finish? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is it stated that the fixtures and mock runs are not evidence? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.

# Budget Requirements Quality Checklist: MG-2980

**Purpose**: Requirements quality for the allowance plan, skip reasons, the send guard, the old route and planted
rejection
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that code is done. `/speckit-implement` reads
checklist state but does not change markers.

## Allowance plan

- [x] CHK001 - Are "session output limit", "planned allowance", "minimum", "granted allowance" and "rest" defined? [Clarity, Spec §Input terms]
- [x] CHK002 - Is the grant rule stated for all three outcomes (full, reduced, skipped) with the condition for each? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the order in which roles are granted specified? [Clarity, Spec §FR-001]
- [x] CHK004 - Is it specified that a later smaller role can still be granted after a skip? [Edge Case, Spec §US2-2]
- [x] CHK005 - Is it measurable that granted allowances never exceed the limit? [Measurability, Spec §SC-004]
- [x] CHK006 - Is the plan's displayed content (planned, granted, status, reason, limit, total, rest) fully listed? [Completeness, Spec §FR-003]
- [x] CHK007 - Is the card line format exact? [Clarity, Spec §Clarifications, US1-3]

## Skip reasons and refusals

- [x] CHK008 - Is each reason (`reduced_to_rest`, `budget_exhausted`, `disabled`) tied to one condition? [Clarity, Spec §FR-001, FR-002]
- [x] CHK009 - Is it stated which roles carry no reason (full grants)? [Consistency, Spec §FR-003, data-model]
- [x] CHK010 - Are invalid plan inputs (limit, planned, minimum, duplicate role) refused with named errors? [Completeness, Spec §FR-004, data-model]

## Send guard

- [x] CHK011 - Is "reserve before any send" stated with what is reserved and against what? [Clarity, Spec §FR-006]
- [x] CHK012 - Are all guard refusals listed with their codes? [Completeness, Spec §Clarifications, contract]
- [x] CHK013 - Is the fate of a reservation after a failed, cancelled or short reply decided? [Edge Case, Spec §Clarifications]
- [x] CHK014 - Is concurrent use of one guard addressed? [Coverage, Spec §Clarifications, Edge Cases]
- [x] CHK015 - Is "nothing sent on refusal" measurable? [Measurability, Spec §SC-002]
- [x] CHK016 - Is it stated that tests use a mock only and that mocks never count as real models? [Non-Functional, Spec §FR-008]

## Old route, planted faults, scope

- [x] CHK017 - Is the old route for an entry without a minimum defined? [Completeness, Spec §FR-005, Edge Cases]
- [x] CHK018 - Are the three planted faults named and required to be printed as caught? [Measurability, Spec §US4, FR-009]
- [x] CHK019 - Is the relation to the existing shared budget and role shares stated (unchanged)? [Dependency, research R1]
- [x] CHK020 - Is the GUI display excluded and named as a split? [Scope, Spec §Assumptions, plan]

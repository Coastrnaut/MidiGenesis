# Resilience outcomes checklist: MG-2354

**Purpose**: Unit tests for the requirements of the outcome denominator and the held mark (requirements quality, not
implementation)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all six outcome groups named, with one rule deciding each? [Completeness, Spec §FR-001, research R2]
- [ ] CHK002 - Is the denominator defined from the planned units rather than from the answers received? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the full list of possibly processed failure kinds stated? [Completeness, Spec §FR-006]
- [ ] CHK004 - Is the corrected resend rule written out so it can replace MG-177 FR-006 word for word? [Completeness, Spec §FR-005, contract]
- [ ] CHK005 - Is the hold text the person sees specified? [Completeness, contract]

## Requirement Clarity

- [ ] CHK006 - Is "music kept" defined by validation and storage, not by a successful answer? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "sent" defined for the in-memory pipeline (which record says the attempt left this computer)? [Clarity, data-model]
- [ ] CHK008 - Is the agreement with the durable policy stated as a checkable rule? [Clarity, Spec §FR-007, Clarifications]
- [ ] CHK009 - Is the unit counted for a unit with several attempts stated? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK010 - Do the edge cases (rate limit exhausted, spend limit, cancel before/after sending) agree with the group rules? [Consistency, Spec §Edge Cases, research R2]
- [ ] CHK011 - Does the held list agree between spec FR-006, the contract table and research R2? [Consistency]
- [ ] CHK012 - Is the overload (529) case consistent between "held" here and "pause" in the durable policy? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK013 - Are SC-001..SC-003 measurable with exact counts? [Measurability, Spec §SC]
- [ ] CHK014 - Does a planted revert prove both tests detect the old behaviour? [Acceptance Criteria, Spec §SC-005]

## Scenario and Edge Coverage

- [ ] CHK015 - Are refused and invalid tallies (unplanned, duplicate, empty, oversized, pending batch) covered? [Coverage, Spec §FR-003, data-model]
- [ ] CHK016 - Is the local-only fallback after a held primary covered? [Coverage, Spec §Edge Cases]
- [ ] CHK017 - Are mock and replay results kept apart from real model results? [Coverage, Spec §US1]

## Non-Functional, Privacy and Old Route

- [ ] CHK018 - Is the content of a tally and a held mark limited to names, groups, kinds and codes? [Privacy, Spec §FR-009]
- [ ] CHK019 - Is the old route (no tally, no held mark) required to behave as before, with its tests unchanged? [Compatibility, Spec §FR-010, SC-004]
- [ ] CHK020 - Is it stated that tests contact no provider and that no request is ever resent by this feature? [Safety, Spec §FR-011, FR-005]

## Dependencies and Assumptions

- [ ] CHK021 - Is the handling of MG-177's frozen spec folder (wording supersession recorded by the lead, no edit) stated? [Dependency, Spec §Dependencies]
- [ ] CHK022 - Are callers other than the batch named as follow-up work rather than silently in scope? [Scope, Spec §Assumptions, plan Splits]

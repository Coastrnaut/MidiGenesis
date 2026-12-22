# Correctness and Honesty Checklist: MG-2577

**Purpose**: Requirements-quality review of the context-fit warning, limit authority, the wire effort proof and unchanged goldens
**Created**: 2026-12-21

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all three context-fit states (fits, too small, unknown) defined with their conditions? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the content of the too-small warning (numbers and remedy) specified exactly? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are both limits (context window, model output maximum) covered by the authority rule? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 - Is "the plan" defined with a concrete input estimate and its origin? [Clarity, Spec §FR-003, Assumptions]
- [ ] CHK005 - Is "authoritative" defined by named sources, and are the non-authoritative sources named? [Clarity, Spec §FR-004, FR-005]
- [ ] CHK006 - Is the boundary case (context exactly equal to the need) decided? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK007 - Is the statement that panel rows stay unchanged consistent with showing the warning? [Consistency, Spec §FR-002, FR-007]
- [ ] CHK008 - Is the AC-3 proof requirement (body from saved settings) consistent with the user story's independent test? [Consistency, Spec §FR-006, US3]

## Acceptance Criteria Quality

- [ ] CHK009 - Is the planted fault for AC-1 defined so that it fails a named test? [Measurability, Spec §SC-002]
- [ ] CHK010 - Are the counts in SC-001, SC-003 and SC-004 objectively checkable? [Measurability]

## Scenario and Edge Coverage

- [ ] CHK011 - Is the retired-newest selection scenario part of the same flow as the limits display? [Coverage, Spec §US2 AC1]
- [ ] CHK012 - Is an unsupported explicit effort's refusal kept and stated? [Coverage, Spec §US3 AC3]
- [ ] CHK013 - Is the unknown-context case stated to give no warning? [Edge Case, Spec §US1 AC3]

## Non-Functional

- [ ] CHK014 - Are no-network and mock-only rules stated for every test? [Security, Spec §FR-008]
- [ ] CHK015 - Is it stated which saved layouts and goldens must stay byte-identical? [Constraint, Spec §FR-007]

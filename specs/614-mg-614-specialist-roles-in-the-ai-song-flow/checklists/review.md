# Requirements Review Checklist: Specialist roles in the AI song flow (MG-614)

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md: acceptance, regression, invariants, network, durability, human control, privacy, accessibility and evidence.
**Created**: 2026-12-02
**Audience**: Lead reviewer (merge gate). Depth: standard.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done.
Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all five specialist roles named with the exact role profile that fills each slot (rhythm/percussion, form/genre)? [Completeness, Spec §Clarifications, FR-001]
- [x] CHK002 - Is the track assignment rule specified for every specialist, including the no-track case? [Completeness, Spec §Clarifications, FR-004]
- [x] CHK003 - Is every guard fact listed with its meaning and the case where it does not apply (drums, no chords)? [Completeness, Spec §Clarifications, data-model]
- [x] CHK004 - Are the stage and order of the specialists relative to the existing roles specified? [Completeness, Spec §FR-001]
- [x] CHK005 - Is the content of a specialist's output (native candidate, tool proposals, fallback regeneration) specified? [Completeness, Spec §Clarifications]
- [x] CHK006 - Is the persistence of the role list for resumed runs specified, including old records? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 - Is "fair share" of the 32-call budget defined in measurable terms for 11 provider roles? [Clarity, Spec §US2, FR-008]
- [x] CHK008 - Is "the plan's full length within 10%" defined against a precise length measure (plan total bars vs song bars)? [Clarity, Spec §SC-004]
- [x] CHK009 - Is "the six coordinator roles" enumerated by role id? [Clarity, Spec §US1 scenario 3, SC-005]
- [x] CHK010 - Is "with tool access" defined (tool loop offered with the role's MG-611 set vs single request without tool use)? [Clarity, Spec §FR-005]
- [x] CHK011 - Is "recording how many proposals each role staged" defined as to where (report, log, status) and whether zero counts appear? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK012 - Is the unchanged default session (FR-002) consistent with SC-006's allowance to update the one test that asserted the melody specialist is not runnable? [Consistency, Spec §FR-002, SC-006]
- [x] CHK013 - Are the 16-step budget and 12 role steps consistent with the role list size? [Consistency, Spec §Edge Cases]
- [x] CHK014 - Are disjoint windows (FR-004) consistent with the first-wins review rule for the transition and revision specialists? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK015 - Can SC-001..SC-005 each be decided by a mocked run without human judgement? [Measurability, Spec §SC]
- [x] CHK016 - Is the "no benefit is claimed" constraint stated so evidence wording can be checked against it? [Measurability, Spec §FR-011]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are requirements defined for locked tracks, missing tracks, providers without tool use and offline plans? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is behaviour defined when the budget runs out before later specialists (announced offline, not silent)? [Coverage, Spec §US2 scenario 2]
- [x] CHK019 - Is the unusable-answer path defined (native candidate kept, reason logged, no resend)? [Exception Flow, Spec §Clarifications]
- [x] CHK020 - Is cancellation before or during a specialist covered? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK021 - Are lock and revision invariants (dry run, lock check, stale base refused) required for every specialist proposal? [Invariant, Spec §FR-007]
- [x] CHK022 - Is "no unintended network" stated (no connection without consent; offline runs make no call; tests use mocks)? [Security, Spec §FR-012]
- [x] CHK023 - Are privacy limits on the specialist request content stated? [Privacy, Spec §FR-012]
- [x] CHK024 - Are keyboard and assistive-technology requirements stated for the new status content? [Accessibility, Spec §FR-013]
- [x] CHK025 - Is a performance bound stated for assignment and guard facts? [Performance, plan §Technical Context]
- [x] CHK026 - Is human control explicit (nothing applied without approval; per-proposal decisions)? [Human control, Spec §FR-007]

## Dependencies, Regression and Evidence

- [x] CHK027 - Is the predecessor MG-613 divergence documented? [Dependency, Spec §Assumptions]
- [x] CHK028 - Are the regression suites that must stay green named (coordinator, role tool use, AI song flow, journeys, usability smoke ≤ 32 calls)? [Regression, Spec §SC-006, quickstart]
- [x] CHK029 - Is the evidence required (red-phase log, raw test logs, mock labelling, source revision) specified? [Evidence, plan §Constitution Check]
- [x] CHK030 - Is real-provider validation explicitly out of scope pending an owner cap? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Items are for the lead.
